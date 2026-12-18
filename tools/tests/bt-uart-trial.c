/* Host fault-injection test; never opens a device or writes a real UART.
 * BT_UART_TRIAL_SOURCE names the privately patched bt_hardware.c.
 */
#include <assert.h>
#include <stdio.h>
#define tcgetattr trial_tcgetattr
#define tcsetattr trial_tcsetattr
#define tcflush trial_tcflush
#define usleep trial_usleep
#include BT_UART_TRIAL_SOURCE
#undef tcgetattr
#undef tcsetattr
#undef tcflush
#undef usleep

enum failure { NORMAL, BAD_STATUS, RESET_NO_ACK, LINK_SILENT, TERMIOS_ERROR };
static enum failure failure;
static struct ubcsp_packet *pending;
static unsigned polls, ps_commands, reset_commands, host_changes;
static bool linking, initial_even;

int trial_tcgetattr(int fd, struct termios *t)
{
    (void)fd;
    memset(t, 0, sizeof(*t));
    t->c_cflag = CS8 | PARENB | (initial_even ? 0 : PARODD);
    return 0;
}

int trial_tcsetattr(int fd, int action, const struct termios *t)
{
    (void)fd;
    assert(action == TCSANOW);
    assert(cfgetispeed(t) == B921600 && cfgetospeed(t) == B921600);
    assert(!(t->c_cflag & CRTSCTS));
    assert(!!(t->c_cflag & PARODD) == !initial_even);
    host_changes++;
    return failure == TERMIOS_ERROR ? -1 : 0;
}

int trial_tcflush(int fd, int queue) { (void)fd; assert(queue == TCIOFLUSH); return 0; }
int trial_usleep(useconds_t usec) { (void)usec; return 0; }
int bt_get_rfkill_state_path(char *p, size_t n) { (void)p; (void)n; abort(); }
int write_value(const char *p, const char *v, size_t n)
{ (void)p; (void)v; (void)n; abort(); }

void ubcsp_initialize(void) { pending = NULL; linking = true; }
void ubcsp_receive_packet(struct ubcsp_packet *p) { (void)p; }
void ubcsp_send_packet(struct ubcsp_packet *p)
{
    assert(!pending && p->channel == 5 && p->reliable);
    assert(p->payload[0] == 0 && p->payload[1] == 0xfc);
    unsigned varid = p->payload[10] | (p->payload[11] << 8);
    assert((p->payload[4] | p->payload[5] << 8) == 2);
    if (varid == CSR_VARID_PS) {
        const uint8 expected[] = {0xea, 1, 2, 0, 8, 0, 0x0e, 0, 0, 0x10};
        assert(p->length == 24);
        assert(!memcmp(p->payload + 14, expected, sizeof(expected)));
        ps_commands++;
    } else {
        assert(varid == CSR_VARID_WARM_RESET);
        reset_commands++;
    }
    pending = p;
    polls = 0;
}

uint8 ubcsp_poll(uint8 *activity)
{
    *activity = 0;
    if (!pending) {
        if (linking && failure != LINK_SILENT) {
            linking = false;
            *activity = UBCSP_PACKET_SENT;
        }
        return 1;
    }
    unsigned varid = pending->payload[10] | (pending->payload[11] << 8);
    if (failure == RESET_NO_ACK && varid == CSR_VARID_WARM_RESET) return 1;
    if (++polls == 1 && varid == CSR_VARID_PS) {
        uint8 *p = received.payload;
        memset(p, 0, 21);
        p[0] = 0xff; p[1] = 19; p[2] = 0xc2; p[3] = 1; p[5] = 9;
        memcpy(p + 7, pending->payload + 8, 4);
        if (failure == BAD_STATUS) p[11] = 5;
        received.channel = 5;
        received.length = 21;
        *activity = UBCSP_PACKET_RECEIVED;
        return 0;
    }
    /* Read the stack-backed packet until the ACK, including error status. */
    assert(pending->payload[3] == 0xc2);
    pending = NULL;
    *activity = UBCSP_PACKET_SENT;
    return 0;
}

static void reset(enum failure f, bool even)
{
    failure = f;
    initial_even = even;
    pending = NULL;
    linking = false;
    used = available = 0;
    io_error = false;
    io_deadline = 0;
    ps_commands = reset_commands = host_changes = 0;
    arm_receiver();
}

int main(void)
{
    for (unsigned even = 0; even <= 1; even++) {
        reset(NORMAL, even);
        assert(uart_trial_921600() == 0);
        assert(ps_commands == 1 && reset_commands == 1 && host_changes == 1);
    }
    reset(BAD_STATUS, false);
    assert(uart_trial_921600() < 0);
    assert(ps_commands == 1 && reset_commands == 0 && host_changes == 0);
    for (enum failure f = RESET_NO_ACK; f <= TERMIOS_ERROR; f++) {
        reset(f, false);
        int64_t started = now_ms();
        assert(uart_trial_921600() < 0);
        assert(now_ms() - started < PS_RESET_TIMEOUT_MS + LINK_TIMEOUT_MS + 200);
    }
    reset(RESET_NO_ACK, false);
    io_deadline = now_ms() + 20;
    int64_t started = now_ms();
    assert(uart_trial_921600() < 0 && now_ms() - started < 150);
    assert(host_changes == 0);
    puts("RAM-only bitrate bytes, response-before-ACK, both parities, status rejection,");
    puts("reset/link/termios failures and shared startup deadline passed.");
    return 0;
}
