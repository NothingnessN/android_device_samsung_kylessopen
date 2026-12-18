/* SPDX-License-Identifier: GPL-3.0-or-later */
/* CSR7820 speaks BCSP at power-on. Expose an H4 stream to Bluedroid. */
#define LOG_TAG "ky_bcsp"
#include <cutils/log.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include "bt_hardware.h"
#include "bt_helper.h"
#include "ubcsp.h"

#define PS_CONFIG_PATH "/system/etc/PSConfig_7820_rev26.psr"
#define PS_CMD_TIMEOUT_MS 350
#define PS_RESET_TIMEOUT_MS 400
#define PS_LOAD_BUDGET_MS 2000
/* Leave room inside Bluedroid's 8 s timer for HCI startup and recovery. */
#define SERIAL_BUDGET_MS 5500
#define LINK_TIMEOUT_MS 600
#define CSR_VARID_PS 0x7003
#define CSR_VARID_WARM_RESET 0x4002
#define CSR_STORES_PSRAM 0x0008

static char power_path[64];
static int uart = -1, pair[2] = {-1, -1};
static pthread_t worker;
static bool running, io_error;
static uint8 input[1024], output[8256];
static size_t pos, available, used;
static int64_t io_deadline;
static int64_t now_ms(void);

int bt_hardware_init(void)
{
    return bt_get_rfkill_state_path(power_path, sizeof(power_path));
}

int bt_hardware_power(bool enable)
{
    return write_value(power_path, enable ? "1" : "0", 1);
}

uint8 get_uart(uint8 *byte)
{
    if (!available) {
        ssize_t n = TEMP_FAILURE_RETRY(read(uart, input, sizeof(input)));
        if (n <= 0) {
            if (n < 0 && errno != EAGAIN) io_error = true;
            return 0;
        }
        pos = 0;
        available = n;
    }
    *byte = input[pos++];
    available--;
    return 1;
}

void put_uart(uint8 byte)
{
    if (used < sizeof(output)) output[used++] = byte;
    else io_error = true;
}

static bool send_all(int fd, const uint8 *bytes, size_t count)
{
    while (count) {
        if (io_deadline && now_ms() >= io_deadline) return false;
        ssize_t n = fd == uart ? write(fd, bytes, count) :
                send(fd, bytes, count, MSG_NOSIGNAL | MSG_DONTWAIT);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0 && errno == EAGAIN) {
            struct pollfd p = {fd, POLLOUT, 0};
            int timeout = 300;
            if (io_deadline) {
                int64_t remaining = io_deadline - now_ms();
                if (remaining <= 0) return false;
                if (remaining < timeout) timeout = (int)remaining;
            }
            if (poll(&p, 1, timeout) > 0 && (p.revents & POLLOUT)) continue;
        }
        if (n <= 0) return false;
        bytes += n;
        count -= n;
    }
    return true;
}

static uint8 rx[4098];
static struct ubcsp_packet received;
static void arm_receiver(void)
{
    received.payload = rx + 1;
    received.length = sizeof(rx) - 1;
    ubcsp_receive_packet(&received);
}

static int pump(uint8 *activity)
{
    int delay = ubcsp_poll(activity);
    if (io_error || (*activity & UBCSP_PEER_RESET)) return -1;
    if (used > 1 && output[used - 1] == SLIP_FRAME) {
        if (!send_all(uart, output, used)) return -1;
        used = 0;
    }
    return delay;
}

static int64_t now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static int64_t deadline_after(int timeout_ms)
{
    int64_t deadline = now_ms() + timeout_ms;
    if (io_deadline && deadline > io_deadline) deadline = io_deadline;
    return deadline;
}

static int configure_uart(speed_t speed, bool flow, bool even_parity)
{
    struct termios t;
    if (tcgetattr(uart, &t)) return -1;
    cfmakeraw(&t);
    t.c_cflag &= ~(CRTSCTS | CSTOPB | PARODD | CSIZE);
    t.c_cflag |= CLOCAL | CREAD | PARENB | CS8;
    if (!even_parity) t.c_cflag |= PARODD;
    if (flow) t.c_cflag |= CRTSCTS;
    if (cfsetispeed(&t, speed) || cfsetospeed(&t, speed) ||
            tcsetattr(uart, TCSANOW, &t) || tcflush(uart, TCIOFLUSH))
        return -1;
    return 0;
}

static bool link_establish(void)
{
    used = available = 0;
    io_error = false;
    ubcsp_initialize();
    arm_receiver();
    int64_t deadline = deadline_after(LINK_TIMEOUT_MS);
    while (now_ms() < deadline) {
        uint8 activity;
        int delay = pump(&activity);
        if (delay < 0) return false;
        if (activity & UBCSP_PACKET_SENT) return true;
        if (delay > 0 && !available) usleep((useconds_t)delay * 100);
    }
    return false;
}

static uint16 ps_seq;

/* CSR BCCMD over HCI vendor command 0xfc00 on BCSP HCI channel 5. */
static int bccmd_command(uint16 command, uint16 varid, const uint8 *value,
        uint16 length, bool want_reply, uint16 *status_out, int timeout_ms)
{
    uint8 cp[256];
    uint16 size = (length < 8) ? 9 : ((length + 1) / 2) + 5;
    uint16 total = (size * 2) + 4;
    if (length > 240 || total > sizeof(cp)) return -EINVAL;

    memset(cp, 0, total);
    cp[0] = 0x00;
    cp[1] = 0xfc;
    cp[2] = (uint8)(total - 3);
    cp[3] = 0xc2;
    cp[4] = command & 0xff;
    cp[5] = command >> 8;
    cp[6] = size & 0xff;
    cp[7] = size >> 8;
    uint16 sequence = ps_seq++;
    cp[8] = sequence & 0xff;
    cp[9] = sequence >> 8;
    cp[10] = varid & 0xff;
    cp[11] = varid >> 8;
    if (length) memcpy(cp + 14, value, length);

    struct ubcsp_packet packet = {
        .channel = 5,
        .reliable = 1,
        .payload = cp,
        .length = total,
    };
    ubcsp_send_packet(&packet);

    bool sent = false;
    bool replied = false;
    uint16 reply_status = 0;
    unsigned reply_count = 0;
    int64_t deadline = deadline_after(timeout_ms);
    while (now_ms() < deadline) {
        uint8 activity;
        int delay = pump(&activity);
        if (delay < 0) return -EIO;
        if (activity & UBCSP_PACKET_SENT) {
            sent = true;
            if (!want_reply) return 0;
        }
        if (activity & UBCSP_PACKET_RECEIVED) {
            uint8 *p = received.payload;
            uint16 n = received.length;
            /* Header fields only: never print PS data, addresses or names.
             * v2 timed out at its first key without showing which field
             * differed from the strict validator. Bound noise per command. */
            if (reply_count++ < 3) {
                if (n >= 13 && p[0] == 0xff && p[2] == 0xc2) {
                    ALOGI("BCCMD reply header: ch=%u n=%u plen=%u type=0x%04x words=%u seq=%u varid=0x%04x status=0x%04x; expected type=0x%04x seq=%u varid=0x%04x ack=%u",
                            received.channel, n, p[1], p[3] | (p[4] << 8),
                            p[5] | (p[6] << 8), p[7] | (p[8] << 8),
                            p[9] | (p[10] << 8), p[11] | (p[12] << 8),
                            command + 1, sequence, varid, sent);
                } else {
                    ALOGI("BCCMD other packet: ch=%u n=%u first=0x%02x",
                            received.channel, n, n ? p[0] : 0);
                }
            }
            uint16 reply_type = n >= 5 ? (uint16)(p[3] | (p[4] << 8)) : 0xffff;
            bool type_ok = reply_type == (uint16)(command + 1) ||
                    (command == 0x0002 && reply_type == 0x0001);
            if (received.channel == 5 && n >= 13 && p[0] == 0xff &&
                    p[1] == n - 2 && p[2] == 0xc2 &&
                    type_ok &&
                    (p[5] | (p[6] << 8)) * 2 == n - 3 &&
                    (p[7] | (p[8] << 8)) == sequence &&
                    (p[9] | (p[10] << 8)) == varid) {
                if (reply_type != (uint16)(command + 1))
                    ALOGW("BCCMD SET response uses CSR type=0x%04x; accepting status/sequence match",
                            reply_type);
                replied = true;
                reply_status = p[11] | (p[12] << 8);
            }
            arm_receiver();
        }
        /* A response may precede the reliable packet's acknowledgement.
         * Keep pumping until ACK too; ubcsp still owns packet/cp until then. */
        if (sent && replied) {
            if (status_out) *status_out = reply_status;
            return reply_status ? -EIO : 0;
        }
        /* Zero means poll immediately: ubcsp emits one byte per call. */
        if (delay > 0 && !available) usleep((useconds_t)delay * 100);
    }
    ALOGE("BCCMD timeout: varid=0x%04x seq=%u ack=%u matched=%u packets=%u",
            varid, sequence, sent, replied, reply_count);
    return -ETIMEDOUT;
}

/* 0 = written, 1 = intentionally skipped, negative = failed. */
static int psr_send_line(char *line, int64_t deadline)
{
    char *eq = strchr(line, '=');
    if (!eq) return -EINVAL;

    char *endp;
    unsigned long key = strtoul(line + 1, &endp, 16);
    if (endp == line + 1 || key > 0xffff) return -EINVAL;

    /* Do not provision an address or change the known-working transport.
     * The 3 Mbaud/flow path failed on this device; isolate RF PS loading. */
    if (key == 0x0001 || key == 0x01ea || key == 0x01bf) {
        ALOGI("PS load: skipping protected key 0x%04lx", key);
        return 1;
    }

    uint8 data[128];
    uint16 size = 0;
    char *s = eq + 1;
    for (;;) {
        while (*s == ' ' || *s == '\t') s++;
        if (!*s) break;
        unsigned long word = strtoul(s, &endp, 16);
        if (endp == s) break;
        if (word > 0xffff || size + 2 > (uint16)sizeof(data)) return -EINVAL;
        data[size++] = word & 0xff;
        data[size++] = (word >> 8) & 0xff;
        s = endp;
    }
    if (!size) return -EINVAL;

    uint8 value[6 + sizeof(data)];
    uint16 words = size / 2;
    value[0] = key & 0xff;
    value[1] = (key >> 8) & 0xff;
    value[2] = words & 0xff;
    value[3] = (words >> 8) & 0xff;
    value[4] = CSR_STORES_PSRAM & 0xff;
    value[5] = CSR_STORES_PSRAM >> 8;
    memcpy(value + 6, data, size);

    uint16 status = 0;
    int64_t remaining = deadline - now_ms();
    if (remaining <= 0) return -ETIMEDOUT;
    int timeout = remaining < PS_CMD_TIMEOUT_MS ? (int)remaining : PS_CMD_TIMEOUT_MS;
    int err = bccmd_command(0x0002, CSR_VARID_PS, value, size + 6, true,
            &status, timeout);
    if (err < 0) {
        ALOGE("PS load: key 0x%04lx failed: %s, status 0x%04x",
                key, strerror(-err), status);
        return err;
    }
    return 0;
}

/* Returns 0 after loading all keys, 1 if the PSR file is absent, -1 on error. */
static int load_psr(const char *path)
{
    int64_t started = now_ms();
    int64_t deadline = deadline_after(PS_LOAD_BUDGET_MS);
    static char text[16384];
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        ALOGW("PS config %s unavailable (%s); continuing with defaults",
                path, strerror(errno));
        return 1;
    }

    ssize_t total = 0;
    for (;;) {
        ssize_t n = read(fd, text + total, sizeof(text) - 1 - total);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) {
            ALOGE("PS config read failed: %s", strerror(errno));
            close(fd);
            return -1;
        }
        if (n == 0) break;
        total += n;
        if (total >= (ssize_t)sizeof(text) - 1) {
            char extra;
            if (read(fd, &extra, 1) > 0) {
                ALOGE("PS config %s is too large", path);
                close(fd);
                return -1;
            }
            break;
        }
    }
    close(fd);
    text[total] = 0;

    int count = 0;
    char *p = text;
    while (*p) {
        while (*p == '\r' || *p == '\n') p++;
        if (!*p) break;
        char *end = strpbrk(p, "\r\n");
        char *next;
        if (end) {
            *end = 0;
            next = end + 1;
        } else {
            next = p + strlen(p);
        }
        if (*p == '&') {
            int err = psr_send_line(p, deadline);
            if (err < 0) {
                ALOGE("PS load aborted after %d keys (%lld ms)", count,
                        (long long)(now_ms() - started));
                return -1;
            }
            if (!err) count++;
        }
        p = next;
    }
    if (!count) {
        ALOGE("PS config %s contains no active keys", path);
        return -1;
    }
    ALOGI("PS load: %d keys written to controller RAM in %lld ms", count,
            (long long)(now_ms() - started));
    return 0;
}

static int ps_load_and_attach(void)
{
    int err = load_psr(PS_CONFIG_PATH);
    if (err > 0) return 0;
    if (err < 0) return -1;

    uint16 status = 0;
    err = bccmd_command(0x0002, CSR_VARID_WARM_RESET, NULL, 0, false,
            &status, PS_RESET_TIMEOUT_MS);
    if (err < 0) {
        ALOGE("PS load: warm reset failed: %s", strerror(-err));
        return -1;
    }
    usleep(50000);
    if (configure_uart(B115200, false, false)) {
        ALOGE("PS load: cannot restore UART to 115200/no-flow: %s",
                strerror(errno));
        return -1;
    }
    if (!link_establish()) {
        /* BlueZ uses even parity; the existing working CM13 path used odd.
         * Try even at the same baud before discarding the RAM patches. */
        ALOGW("PS load: post-reset odd-parity link failed; trying even parity");
        if (configure_uart(B115200, false, true) || !link_establish()) {
            ALOGE("PS load: BCSP link at 115200 failed after warm reset");
            return -1;
        }
    }
    ALOGI("PS load complete; BCSP link established at 115200/no-flow");
    return 0;
}

static bool recover_default_115200(void)
{
    if (uart >= 0) close(uart);
    uart = -1;
    if (power_path[0]) {
        if (bt_hardware_power(false)) return false;
        usleep(100000);
        if (bt_hardware_power(true)) return false;
        usleep(200000);
    }
    uart = open(BT_HS_UART_DEVICE, O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (uart < 0 || configure_uart(B115200, false, false)) return false;
    return link_establish();
}

static void *bridge(void *unused)
{
    (void)unused;
    uint8 tx[4096];
    struct ubcsp_packet packet = {.payload = tx + 1};
    bool busy = false;
    size_t have = 0, need = 1;
    for (;;) {
        uint8 activity;
        int delay = pump(&activity);
        if (delay < 0) break;
        if (activity & UBCSP_PACKET_SENT) busy = false;
        if (activity & UBCSP_PACKET_RECEIVED) {
            /* Log discovery control only; inquiry-result addresses stay private. */
            if (received.channel == 5 && received.length >= 2) {
                const uint8 *p = received.payload;
                if (p[0] == 0x01 && received.length >= 3)
                    ALOGI("HCI inquiry complete: status=0x%02x", p[2]);
                else if ((p[0] == 0x02 || p[0] == 0x22 || p[0] == 0x2f) &&
                        received.length >= 3)
                    ALOGI("HCI inquiry results: event=0x%02x count=%u", p[0], p[2]);
                else if (p[0] == 0x0f && received.length >= 6 &&
                        p[4] == 0x01 && p[5] == 0x04)
                    ALOGI("HCI inquiry command status=0x%02x", p[2]);
                else if (p[0] == 0x0e && received.length >= 6 &&
                        p[3] == 0x01 && p[4] == 0x0c)
                    ALOGI("HCI set event mask status=0x%02x", p[5]);
            }
            rx[0] = received.channel == 5 ? 4 : received.channel == 6 ? 2 :
                    received.channel == 7 ? 3 : 0;
            if (rx[0] && !send_all(pair[1], rx, received.length + 1)) break;
            arm_receiver();
        }
        if (!delay || available) continue;
        struct pollfd fds[] = {{uart, POLLIN, 0}, {pair[1], busy ? 0 : POLLIN, 0}};
        if (TEMP_FAILURE_RETRY(poll(fds, 2, busy ? 2 : 20)) < 0 ||
                ((fds[0].revents | fds[1].revents) & (POLLERR | POLLHUP | POLLNVAL))) break;
        if (!(fds[1].revents & POLLIN)) continue;
        ssize_t n = TEMP_FAILURE_RETRY(read(pair[1], tx + have, need - have));
        if (n <= 0) break;
        have += n;
        if (have < need) continue;
        if (have == 1) {
            if (tx[0] < 1 || tx[0] > 3) break;
            need = tx[0] == 2 ? 5 : 4;
            continue;
        }
        need = tx[0] == 2 ? 5 + tx[3] + (tx[4] << 8) : 4 + tx[3];
        if (need > sizeof(tx)) break;
        if (have < need) continue;
        // Reject Bluedroid's Qualcomm vendor extensions. Our CSR loader uses
        // its own 0xfc00/C2 BCCMD tunnel before this HCI bridge is exposed.
        if (tx[0] == 1 && (tx[2] & 0xfc) == 0xfc) {
            const uint8 unsupported[] = {4, 0x0e, 4, 1, tx[1], tx[2], 1};
            if (!send_all(pair[1], unsupported, sizeof(unsupported))) break;
            have = 0;
            need = 1;
            continue;
        }
        packet.length = have - 1;
        packet.channel = tx[0] + 4;
        packet.reliable = tx[0] != 3;
        ubcsp_send_packet(&packet);
        busy = true;
        have = 0;
        need = 1;
    }
    shutdown(pair[1], SHUT_RDWR);
    return NULL;
}

bool bt_hardware_ready(void) { return running; }

int bt_hardware_serial(bool enable)
{
    if (!enable) {
        if (running) {
            shutdown(pair[0], SHUT_RDWR);
            pthread_join(worker, NULL);
            running = false;
        }
        if (pair[0] >= 0) close(pair[0]);
        if (pair[1] >= 0) close(pair[1]);
        if (uart >= 0) close(uart);
        pair[0] = pair[1] = uart = -1;
        io_deadline = 0;
        return 0;
    }
    if (running) return pair[0];
    int64_t started = now_ms();
    io_deadline = started + SERIAL_BUDGET_MS;
    ALOGI("CSR diagnostic v3: bounded PS loader, protected keys, 115200/no-flow");
    uart = open(BT_HS_UART_DEVICE, O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (uart < 0 || configure_uart(B115200, false, false)) goto fail;
    if (!link_establish()) goto fail;
    ALOGI("BCSP link established");
    if (ps_load_and_attach() < 0) {
        ALOGE("PS load failed; power-cycling controller and continuing with defaults at 115200");
        if (!recover_default_115200()) goto fail;
        ALOGI("BCSP link established (defaults)");
    }
    ALOGI("CSR serial ready after %lld ms", (long long)(now_ms() - started));
    io_deadline = 0;
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, pair) ||
            pthread_create(&worker, NULL, bridge, NULL)) goto fail;
    running = true;
    return pair[0];
fail:
    ALOGE("CSR UART initialization failed");
    bt_hardware_serial(false);
    return -1;
}
