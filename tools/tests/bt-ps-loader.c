/* Host protocol/timing regression tests; no device operations.
 * Compile with -D_GNU_SOURCE -Itools/tests/stubs and the vendor include dirs.
 * This mocks controller replies, not RF/UART behavior or physical discovery.
 */
#include <assert.h>
#include <stdio.h>
#include "../../device/samsung/kylessopen/libbt-vendor/bt_hardware.c"

enum fault { NORMAL, BAD_SEQUENCE, BAD_VARID, BAD_CHANNEL, BAD_LENGTH, BAD_STATUS, SILENT };
static enum fault fault;
static struct ubcsp_packet *pending;
static unsigned calls, commands, immediate_polls;
static bool sending;

void ubcsp_initialize(void) { pending = NULL; }
void ubcsp_receive_packet(struct ubcsp_packet *p) { (void)p; }
void ubcsp_send_packet(struct ubcsp_packet *p)
{
    assert(!pending);
    assert(p->channel == 5 && p->reliable);
    assert(p->payload[0] == 0 && p->payload[1] == 0xfc);
    pending = p;
    sending = true;
    calls = 0;
    commands++;
    if (p->length > 22 &&
            (p->payload[10] | (p->payload[11] << 8)) == CSR_VARID_PS) {
        unsigned key = p->payload[14] | (p->payload[15] << 8);
        assert(key != 1 && key != 0x01ea && key != 0x01bf);
        assert(p->payload[18] == 8 && p->payload[19] == 0);
    }
}

uint8 ubcsp_poll(uint8 *activity)
{
    *activity = 0;
    if (!pending) return 1;
    calls++;
    if (fault == SILENT) return 1;
    if (calls == 1) {
        /* Deliver the response BEFORE the command's reliable ACK. */
        uint8 *p = received.payload;
        memset(p, 0, 21);
        p[0] = 0xff; p[1] = 19; p[2] = 0xc2; p[3] = 3;
        p[5] = 9;
        memcpy(p + 7, pending->payload + 8, 4);
        if (fault == BAD_SEQUENCE) p[7] ^= 1;
        if (fault == BAD_VARID) p[9] ^= 1;
        if (fault == BAD_LENGTH) p[1]--;
        if (fault == BAD_STATUS) p[11] = 5;
        received.channel = fault == BAD_CHANNEL ? 2 : 5;
        received.length = 21;
        *activity = UBCSP_PACKET_RECEIVED;
        return 0;
    }
    if (sending && calls < 130) {
        immediate_polls++;
        return 0;
    }
    if (sending) {
        /* Read still-owned stack-backed packet before ACK; ASan checks it. */
        assert(pending->payload[3] == 0xc2);
        sending = false;
        *activity = UBCSP_PACKET_SENT;
        if (fault == NORMAL || fault == BAD_STATUS) pending = NULL;
    }
    return 1;
}

int bt_get_rfkill_state_path(char *p, size_t n) { (void)p; (void)n; abort(); }
int write_value(const char *p, const char *v, size_t n)
{ (void)p; (void)v; (void)n; abort(); }

static void reset(enum fault f)
{
    fault = f;
    io_error = false;
    used = available = 0;
    pending = NULL;
    io_deadline = 0;
    arm_receiver();
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    reset(NORMAL);
    int64_t start = now_ms();
    assert(load_psr(argv[1]) == 0);
    assert(commands == 74 && immediate_polls > 9000);
    assert(now_ms() - start < PS_LOAD_BUDGET_MS);
    printf("74 RAM writes, protected-key filtering and immediate polling passed\n");

    for (int f = BAD_SEQUENCE; f <= SILENT; ++f) {
        reset((enum fault)f);
        uint16 status = 0;
        int err = bccmd_command(2, CSR_VARID_PS, NULL, 0, true, &status, 25);
        assert(err == (f == BAD_STATUS ? -EIO : -ETIMEDOUT));
        if (f == BAD_STATUS) assert(status == 5);
    }
    puts("Reply sequence/varid/channel/length/status checks and timeout passed");

    reset(SILENT);
    io_deadline = now_ms() + 20;
    start = now_ms();
    assert(bccmd_command(2, CSR_VARID_PS, NULL, 0, true, NULL, 350) == -ETIMEDOUT);
    assert(now_ms() - start < 150);
    reset(SILENT);
    start = now_ms();
    assert(!link_establish());
    assert(now_ms() - start >= LINK_TIMEOUT_MS);
    assert(now_ms() - start < LINK_TIMEOUT_MS + 300);
    puts("Shared startup deadline and silent-link timeout passed");

    reset(NORMAL);
    char empty[] = "&0017 =";
    assert(psr_send_line(empty, now_ms() + 25) == -EINVAL);
    puts("Empty PS value rejected");

    int sockets[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK, 0, sockets) == 0);
    uart = sockets[0];
    uint8 bytes[4096] = {0};
    while (write(uart, bytes, sizeof(bytes)) > 0) {}
    assert(errno == EAGAIN);
    io_deadline = now_ms() + 20;
    start = now_ms();
    assert(!send_all(uart, bytes, sizeof(bytes)));
    assert(now_ms() - start < 150);
    close(sockets[0]);
    close(sockets[1]);
    puts("Blocked UART output respects the shared deadline");
    return 0;
}
