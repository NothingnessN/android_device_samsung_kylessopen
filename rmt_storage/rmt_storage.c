/*
 * Minimal userspace daemon for the MSM7x27A remote-storage client.
 *
 * The kernel driver (arch/arm/mach-msm/rmt_storage_client.c) exposes
 * /dev/rmt_storage and forwards the modem filesystem requests as events.
 * The stock Samsung daemon is a non-PIE binary and cannot run on Android 6,
 * so this is a source build against the same ioctl ABI.
 *
 * The stock daemon ignores its command line and walks the Samsung MBR/EBR
 * chain on /dev/block/mmcblk0.  Each EBR entry carries the Samsung partition
 * ID in the normal "type" byte, and logical partitions are numbered p5..pN
 * in chain order.  The modem filesystems are located by ID 0x2a (fs1),
 * 0x2b (fs2) and 0x39 (fsg).  Passing p10/p11 explicitly is wrong on this
 * device, so we reproduce the stock lookup instead.  Command-line arguments
 * remain available as an explicit override for testing.
 */

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define RMT_STORAGE_IOCTL_MAGIC 0xC2

struct rmt_storage_iovec_desc {
	uint32_t sector_addr;
	uint32_t data_phy_addr;
	uint32_t num_sector;
};

#define RMT_STORAGE_MAX_IOVEC_XFR_CNT 5
#define MAX_NUM_CLIENTS 10
#define MAX_PATH_NAME 32

struct rmt_storage_event {
	uint32_t id;
	uint32_t sid;
	uint32_t handle;
	char path[MAX_PATH_NAME];
	struct rmt_storage_iovec_desc xfer_desc[RMT_STORAGE_MAX_IOVEC_XFR_CNT];
	uint32_t xfer_cnt;
	uint32_t usr_data;
};

struct rmt_storage_send_sts {
	uint32_t err_code;
	uint32_t data;
	uint32_t handle;
	uint32_t xfer_dir;
};

struct rmt_shrd_mem_param {
	uint32_t sid;
	uint32_t start;
	uint32_t size;
	void *base;
};

#define RMT_STORAGE_OPEN 0
#define RMT_STORAGE_WRITE 1
#define RMT_STORAGE_CLOSE 2
#define RMT_STORAGE_SEND_USER_DATA 3
#define RMT_STORAGE_READ 4
#define RMT_STORAGE_NOOP 255

#define RMT_STORAGE_SHRD_MEM_PARAM \
	_IOWR(RMT_STORAGE_IOCTL_MAGIC, 0, struct rmt_shrd_mem_param)
#define RMT_STORAGE_WAIT_FOR_REQ \
	_IOR(RMT_STORAGE_IOCTL_MAGIC, 1, struct rmt_storage_event)
#define RMT_STORAGE_SEND_STATUS \
	_IOW(RMT_STORAGE_IOCTL_MAGIC, 2, struct rmt_storage_send_sts)

#define RAMFS_BLOCK_SIZE 512

/* Samsung partition IDs carried in the EBR type byte. */
#define PART_ID_FS1 0x2a
#define PART_ID_FS2 0x2b
#define PART_ID_FSG 0x39

static int kmsg_fd = -1;

static void klog(const char *fmt, ...)
{
	char buf[320];
	va_list ap;
	int n;

	if (kmsg_fd < 0)
		return;
	n = snprintf(buf, sizeof(buf), "<6>rmt_storage: ");
	va_start(ap, fmt);
	n += vsnprintf(buf + n, sizeof(buf) - n, fmt, ap);
	va_end(ap);
	if (n > (int)sizeof(buf) - 2)
		n = sizeof(buf) - 2;
	buf[n++] = '\n';
	write(kmsg_fd, buf, n);
}

#define KLOG(fmt, ...) klog(fmt, ##__VA_ARGS__)

/*
 * Bounded transfer logging: the modem can issue many small transfers, so
 * only the first ones (and then a rare sample) are printed.  Errors get
 * their own small budget so a persistent failure cannot flood kmsg either.
 */
static unsigned long io_total;
static unsigned long err_logged;
#define IO_LOG_FIRST 64UL
#define IO_LOG_EVERY 4096UL
#define ERR_LOG_LIMIT 32UL

static int io_should_log(void)
{
	io_total++;
	if (io_total <= IO_LOG_FIRST)
		return 1;
	return (io_total % IO_LOG_EVERY) == 0;
}

static int err_should_log(void)
{
	if (err_logged < ERR_LOG_LIMIT) {
		err_logged++;
		return 1;
	}
	return 0;
}

struct client {
	int fd;
	uint32_t sid;
	uint32_t usr_data;
	int valid;
};

static struct client clients[MAX_NUM_CLIENTS + 1];

struct part {
	const char *path;
	uint8_t id;
	char dev[32];
	int fd;
	/* Absolute start and size in 512-byte sectors, as walked from the
	 * EBR chain.  Zero means "not derived here" (command-line override);
	 * sysfs values are still enforced by verify_partitions(). */
	unsigned long long start;
	unsigned long long size;
};

static struct part parts[] = {
	{ "/boot/modem_fs1", PART_ID_FS1, "", -1, 0, 0 },
	{ "/boot/modem_fs2", PART_ID_FS2, "", -1, 0, 0 },
	{ "/boot/modem_fsg", PART_ID_FSG, "", -1, 0, 0 },
};

/*
 * Never open these read-write.  p8/p12 are boot/recovery, p11 is persist,
 * p16/p17 are system/cache, p19 is EFS and p25 is data.  A modem filesystem
 * should never resolve to any of them.
 */
static const int protected_parts[] = { 8, 11, 12, 16, 17, 19, 25 };
#define PROTECTED_MAX_SECTORS (16ULL * 1024 * 1024 / RAMFS_BLOCK_SIZE)

#define NUM_PARTS (int)(sizeof(parts) / sizeof(parts[0]))

struct shm {
	uint32_t sid;
	uint32_t start;
	uint32_t size;
	void *base;
};

static struct shm shms[4];
static int shm_count;

static uint32_t le32(const uint8_t *p)
{
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
	       ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/*
 * Extended-partition type bytes, exactly as fs/partitions/msdos.c treats them.
 */
static int is_extended_type(uint8_t type)
{
	return type == 0x05 || type == 0x0f || type == 0x85;
}

/*
 * Walk the Samsung MBR/EBR chain and fill in the /dev node for each modem
 * filesystem.  This mirrors the kernel's parse_extended() so the logical
 * partition numbers we derive are exactly the mmcblk0pN numbers the kernel
 * created.  The stock daemon's static table maps the EBR type byte to the
 * path: 0x2a -> /boot/modem_fs1, 0x2b -> /boot/modem_fs2,
 * 0x39 -> /boot/modem_fsg.
 */
static int find_modem_partitions(void)
{
	uint8_t mbr[512], buf[512];
	uint32_t first_sector, first_size, this_sector, this_size;
	int fd, ext = -1, pnum, i, t, loopct = 0, found = 0;

	fd = open("/dev/block/mmcblk0", O_RDONLY | O_CLOEXEC);
	if (fd < 0) {
		KLOG("cannot open /dev/block/mmcblk0: %s", strerror(errno));
		return -1;
	}

	if (pread(fd, mbr, sizeof(mbr), 0) != (ssize_t)sizeof(mbr)) {
		KLOG("cannot read MBR: %s", strerror(errno));
		close(fd);
		return -1;
	}
	if (mbr[510] != 0x55 || mbr[511] != 0xaa) {
		KLOG("invalid MBR signature");
		close(fd);
		return -1;
	}

	for (i = 0; i < 4; i++) {
		uint32_t size = le32(mbr + 0x1be + i * 16 + 12);

		if (!size)
			continue;
		if (is_extended_type(mbr[0x1be + i * 16 + 4])) {
			ext = i;
			break;
		}
	}
	if (ext < 0) {
		KLOG("no extended partition in MBR");
		close(fd);
		return -1;
	}

	first_sector = le32(mbr + 0x1be + ext * 16 + 8);
	first_size = le32(mbr + 0x1be + ext * 16 + 12);
	this_sector = first_sector;
	this_size = first_size;
	pnum = 4;		/* first logical partition is p5 */

	while (1) {
		int link = -1;

		if (++loopct > 100)
			break;
		if (pread(fd, buf, sizeof(buf), (off_t)this_sector * 512) !=
		    (ssize_t)sizeof(buf)) {
			KLOG("cannot read EBR at sector %u: %s", this_sector,
			     strerror(errno));
			break;
		}
		if (buf[510] != 0x55 || buf[511] != 0xaa) {
			KLOG("invalid EBR signature at sector %u",
			     this_sector);
			break;
		}

		/* Data partitions, counted in entry order like the kernel. */
		for (i = 0; i < 4; i++) {
			const uint8_t *e = buf + 0x1be + i * 16;
			uint8_t type = e[4];
			uint32_t offs = le32(e + 8);
			uint32_t size = le32(e + 12);
			uint64_t next = (uint64_t)this_sector + offs;

			if (!size || is_extended_type(type))
				continue;
			/* Drop the random garbage the kernel also rejects. */
			if (i >= 2) {
				if ((uint64_t)offs + size > this_size)
					continue;
				if (next < first_sector)
					continue;
				if (next + size >
				    (uint64_t)first_sector + first_size)
					continue;
			}
			pnum++;
			KLOG("EBR id=0x%02x -> mmcblk0p%d", type, pnum);
			for (t = 0; t < NUM_PARTS; t++) {
				if (parts[t].id != type)
					continue;
				snprintf(parts[t].dev, sizeof(parts[t].dev),
					 "/dev/block/mmcblk0p%d", pnum);
				parts[t].start = next;
				parts[t].size = size;
				found++;
				KLOG("  %s = %s start=%llu size=%llu",
				     parts[t].path, parts[t].dev,
				     (unsigned long long)next,
				     (unsigned long long)size);
			}
		}

		/* The link LBA is relative to the extended partition base. */
		for (i = 0; i < 4; i++) {
			const uint8_t *e = buf + 0x1be + i * 16;
			uint32_t size = le32(e + 12);

			if (size && is_extended_type(e[4])) {
				link = i;
				break;
			}
		}
		if (link < 0)
			break;
		this_sector = first_sector +
			      le32(buf + 0x1be + link * 16 + 8);
		this_size = le32(buf + 0x1be + link * 16 + 12);
	}

	close(fd);

	if (!parts[0].dev[0] || !parts[1].dev[0]) {
		KLOG("modem partitions not found (fs1='%s' fs2='%s')",
		     parts[0].dev, parts[1].dev);
		return -1;
	}
	if (!strcmp(parts[0].dev, parts[1].dev)) {
		KLOG("fs1 and fs2 resolved to the same node %s",
		     parts[0].dev);
		return -1;
	}
	KLOG("found %d modem partition(s)", found);
	return 0;
}

static int read_sysfs_ull(const char *path, unsigned long long *out)
{
	char buf[32];
	ssize_t n;
	int fd;
	char *end;
	unsigned long long val;

	fd = open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return -1;
	n = read(fd, buf, sizeof(buf) - 1);
	close(fd);
	if (n <= 0)
		return -1;
	buf[n] = '\0';

	errno = 0;
	val = strtoull(buf, &end, 10);
	if (errno || end == buf)
		return -1;
	*out = val;
	return 0;
}

/* "mmcblk0p19" -> 19.  Returns -1 if the node name is not a partition. */
static int part_number(const char *dev)
{
	const char *p = strrchr(dev, 'p');
	char *end;
	long n;

	if (!p || !p[1])
		return -1;
	errno = 0;
	n = strtol(p + 1, &end, 10);
	if (errno || *end || end == p + 1 || n <= 0 || n > 9999)
		return -1;
	return (int)n;
}

static int partition_is_protected(int pnum, unsigned long long size)
{
	size_t i;

	for (i = 0; i < sizeof(protected_parts) / sizeof(protected_parts[0]);
	     i++) {
		if (protected_parts[i] == pnum)
			return 1;
	}
	if (size > PROTECTED_MAX_SECTORS)
		return 1;
	return 0;
}

/*
 * Cross-check every node we resolved against the kernel's view.  The EBR
 * walk and the kernel's parse_extended() must agree on the absolute start
 * and the size, or we refuse to open anything.  This is the last line of
 * defense against writing to the wrong partition.
 */
static int verify_partitions(void)
{
	int i, bad = 0;

	for (i = 0; i < NUM_PARTS; i++) {
		char path[64];
		unsigned long long sys_start, sys_size;
		int pnum;

		if (!parts[i].dev[0])
			continue;

		pnum = part_number(parts[i].dev);
		if (pnum < 0) {
			KLOG("cannot parse partition number from %s",
			     parts[i].dev);
			bad = 1;
			continue;
		}

		snprintf(path, sizeof(path),
			 "/sys/class/block/mmcblk0p%d/start", pnum);
		if (read_sysfs_ull(path, &sys_start)) {
			KLOG("cannot read %s: %s", path, strerror(errno));
			bad = 1;
			continue;
		}
		snprintf(path, sizeof(path),
			 "/sys/class/block/mmcblk0p%d/size", pnum);
		if (read_sysfs_ull(path, &sys_size)) {
			KLOG("cannot read %s: %s", path, strerror(errno));
			bad = 1;
			continue;
		}

		if (parts[i].size && (parts[i].start != sys_start ||
				      parts[i].size != sys_size)) {
			KLOG("mismatch for %s (%s): EBR start=%llu size=%llu,"
			     " sysfs start=%llu size=%llu", parts[i].path,
			     parts[i].dev, parts[i].start, parts[i].size,
			     sys_start, sys_size);
			bad = 1;
			continue;
		}

		if (partition_is_protected(pnum, sys_size)) {
			KLOG("refusing protected %s = %s (p%d, size=%llu)",
			     parts[i].path, parts[i].dev, pnum, sys_size);
			bad = 1;
			continue;
		}

		KLOG("resolved %s = %s start=%llu size=%llu (sectors)",
		     parts[i].path, parts[i].dev, sys_start, sys_size);
	}

	return bad ? -1 : 0;
}

static struct shm *get_shm(int fd, uint32_t sid)
{
	struct shm *s;
	struct rmt_shrd_mem_param p;
	void *base;
	int i;

	for (i = 0; i < shm_count; i++) {
		if (shms[i].sid == sid)
			return &shms[i];
	}

	if (shm_count >= (int)(sizeof(shms) / sizeof(shms[0]))) {
		KLOG("too many shared-memory regions");
		return NULL;
	}

	memset(&p, 0, sizeof(p));
	p.sid = sid;
	if (ioctl(fd, RMT_STORAGE_SHRD_MEM_PARAM, &p) < 0) {
		KLOG("shared-memory ioctl for sid=0x%x failed: %s", sid,
		     strerror(errno));
		return NULL;
	}
	if (!p.size) {
		KLOG("shared-memory region sid=0x%x is empty", sid);
		return NULL;
	}

	base = mmap(NULL, p.size, PROT_READ | PROT_WRITE, MAP_SHARED, fd,
		    (off_t)p.start);
	if (base == MAP_FAILED) {
		KLOG("mmap for sid=0x%x (0x%x+0x%x) failed: %s", sid,
		     p.start, p.size, strerror(errno));
		return NULL;
	}

	s = &shms[shm_count++];
	s->sid = sid;
	s->start = p.start;
	s->size = p.size;
	s->base = base;
	KLOG("mapped sid=0x%x at 0x%x size=0x%x", sid, p.start, p.size);
	return s;
}

static void *shm_ptr(int fd, uint32_t sid, uint32_t addr, uint32_t len)
{
	struct shm *s = get_shm(fd, sid);

	if (!s)
		return NULL;
	if (addr < s->start || addr + len > s->start + s->size) {
		KLOG("xfer 0x%x+0x%x outside sid=0x%x (0x%x+0x%x)", addr,
		     len, sid, s->start, s->size);
		return NULL;
	}
	return (uint8_t *)s->base + (addr - s->start);
}

static void send_status(int fd, uint32_t handle, int err, uint32_t data,
			uint32_t dir)
{
	struct rmt_storage_send_sts st;

	st.err_code = (uint32_t)err;
	st.data = data;
	st.handle = handle;
	st.xfer_dir = dir;
	if (ioctl(fd, RMT_STORAGE_SEND_STATUS, &st) < 0)
		KLOG("send status handle=%u dir=%u failed: %s", handle, dir,
		     strerror(errno));
}

static int find_part(const char *path)
{
	int i;

	for (i = 0; i < NUM_PARTS; i++) {
		if (!strncmp(path, parts[i].path, MAX_PATH_NAME))
			return i;
	}
	return -1;
}

static void handle_event(int fd, const struct rmt_storage_event *ev)
{
	struct client *c;
	int p;
	uint32_t i;
	int err;

	if (ev->handle > MAX_NUM_CLIENTS) {
		KLOG("bad handle %u", ev->handle);
		return;
	}
	c = &clients[ev->handle];

	switch (ev->id) {
	case RMT_STORAGE_OPEN:
		p = find_part(ev->path);
		if (p < 0) {
			KLOG("open unknown path '%s'", ev->path);
			c->fd = -1;
			c->valid = 0;
			return;
		}
		if (parts[p].fd < 0) {
			KLOG("open %s: partition %s unavailable", ev->path,
			     parts[p].dev[0] ? parts[p].dev : "(none)");
			c->fd = -1;
			c->valid = 0;
			return;
		}
		c->fd = dup(parts[p].fd);
		c->usr_data = 0;
		c->sid = ev->sid;
		c->valid = c->fd >= 0 && c->sid != 0;
		if (c->sid == 0) {
			KLOG("open '%s': kernel supplied no storage id",
			     ev->path);
			if (c->fd >= 0)
				close(c->fd);
			c->fd = -1;
		}
		KLOG("open '%s' -> %s handle=%u fd=%d sid=0x%x", ev->path,
		     parts[p].dev, ev->handle, c->fd, c->sid);
		return;

	case RMT_STORAGE_SEND_USER_DATA:
		if (c->valid)
			c->usr_data = ev->usr_data;
		KLOG("user data handle=%u data=0x%x", ev->handle,
		     ev->usr_data);
		return;

	case RMT_STORAGE_CLOSE:
		if (c->fd >= 0)
			close(c->fd);
		c->fd = -1;
		c->valid = 0;
		KLOG("close handle=%u", ev->handle);
		return;

	case RMT_STORAGE_NOOP:
		KLOG("noop handle=%u", ev->handle);
		return;

	case RMT_STORAGE_WRITE:
	case RMT_STORAGE_READ:
		break;

	default:
		KLOG("ignoring event id=%u handle=%u", ev->id, ev->handle);
		return;
	}

	if (!c->valid || c->fd < 0) {
		KLOG("io handle=%u but no open partition", ev->handle);
		send_status(fd, ev->handle, -EBADF, c->usr_data, ev->id);
		return;
	}

	err = 0;
	for (i = 0; i < ev->xfer_cnt && i < RMT_STORAGE_MAX_IOVEC_XFR_CNT;
	     i++) {
		uint32_t len = ev->xfer_desc[i].num_sector * RAMFS_BLOCK_SIZE;
		off_t off = (off_t)ev->xfer_desc[i].sector_addr *
			    RAMFS_BLOCK_SIZE;
		void *buf = shm_ptr(fd, c->sid,
				    ev->xfer_desc[i].data_phy_addr, len);
		ssize_t n;

		if (!buf) {
			err = -EFAULT;
			break;
		}
		if (ev->id == RMT_STORAGE_WRITE)
			n = pwrite(c->fd, buf, len, off);
		else
			n = pread(c->fd, buf, len, off);
		if (n < 0) {
			err = -errno;
			if (err_should_log())
				KLOG("%s handle=%u sec=%u len=%u failed: %s",
				     ev->id == RMT_STORAGE_WRITE ? "write" :
				     "read", ev->handle,
				     ev->xfer_desc[i].sector_addr, len,
				     strerror(errno));
			break;
		}
		if ((uint32_t)n != len) {
			err = -EIO;
			if (err_should_log())
				KLOG("%s short handle=%u sec=%u len=%u got=%zd",
				     ev->id == RMT_STORAGE_WRITE ? "write" :
				     "read", ev->handle,
				     ev->xfer_desc[i].sector_addr, len, n);
			break;
		}
		if (io_should_log())
			KLOG("%s handle=%u sec=%u len=%u ok",
			     ev->id == RMT_STORAGE_WRITE ? "write" : "read",
			     ev->handle, ev->xfer_desc[i].sector_addr, len);
	}

	send_status(fd, ev->handle, err, c->usr_data, ev->id);
}

int main(int argc, char **argv)
{
	struct rmt_storage_event ev;
	int fd, i, tries;

	prctl(PR_SET_NAME, "rmt_storage", 0, 0, 0);
	kmsg_fd = open("/dev/kmsg", O_WRONLY | O_CLOEXEC);

	for (i = 0; i <= MAX_NUM_CLIENTS; i++)
		clients[i].fd = -1;

	if (argc >= 3) {
		snprintf(parts[0].dev, sizeof(parts[0].dev), "%s", argv[1]);
		snprintf(parts[1].dev, sizeof(parts[1].dev), "%s", argv[2]);
		if (argc >= 4)
			snprintf(parts[2].dev, sizeof(parts[2].dev), "%s",
				 argv[3]);
		KLOG("using command-line partitions");
	} else if (find_modem_partitions()) {
		KLOG("refusing to open any modem partition read-write");
		return 1;
	}

	if (verify_partitions()) {
		KLOG("partition verification failed; refusing to open "
		     "anything read-write");
		return 1;
	}

	for (i = 0; i < NUM_PARTS; i++) {
		off_t size;

		if (!parts[i].dev[0])
			continue;
		parts[i].fd = open(parts[i].dev, O_RDWR | O_CLOEXEC);
		if (parts[i].fd < 0) {
			KLOG("cannot open %s: %s", parts[i].dev,
			     strerror(errno));
			continue;
		}
		size = lseek(parts[i].fd, 0, SEEK_END);
		KLOG("partition %s = %s fd=%d size=%lld", parts[i].path,
		     parts[i].dev, parts[i].fd, (long long)size);
	}

	if (parts[0].fd < 0 || parts[1].fd < 0) {
		KLOG("required modem partitions are not open");
		return 1;
	}

	fd = -1;
	for (tries = 0; tries < 20; tries++) {
		fd = open("/dev/rmt_storage", O_RDWR | O_CLOEXEC);
		if (fd >= 0)
			break;
		usleep(250000);
	}
	if (fd < 0) {
		KLOG("cannot open /dev/rmt_storage: %s", strerror(errno));
		return 1;
	}
	KLOG("started");

	for (;;) {
		memset(&ev, 0, sizeof(ev));
		if (ioctl(fd, RMT_STORAGE_WAIT_FOR_REQ, &ev) < 0) {
			if (errno == EINTR)
				continue;
			KLOG("wait event failed: %s", strerror(errno));
			usleep(1000000);
			continue;
		}
		handle_event(fd, &ev);
	}
}
