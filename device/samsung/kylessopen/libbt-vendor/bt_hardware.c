/* SPDX-License-Identifier: GPL-3.0-or-later */
/* CSR7820 speaks BCSP at power-on. Expose an H4 stream to Bluedroid. */
#define LOG_TAG "ky_bcsp"
#include <cutils/log.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <string.h>
#include <sys/socket.h>
#include <termios.h>
#include <unistd.h>
#include "bt_hardware.h"
#include "bt_helper.h"
#include "ubcsp.h"

static char power_path[64];
static int uart = -1, pair[2] = {-1, -1};
static pthread_t worker;
static bool running, io_error;
static uint8 input[1024], output[8256];
static size_t pos, available, used;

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
        ssize_t n = fd == uart ? write(fd, bytes, count) :
                send(fd, bytes, count, MSG_NOSIGNAL | MSG_DONTWAIT);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0 && errno == EAGAIN) {
            struct pollfd p = {fd, POLLOUT, 0};
            if (poll(&p, 1, 300) > 0 && (p.revents & POLLOUT)) continue;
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
        // CSR uses BCSP channel 2 for vendor commands. Reject Bluedroid's
        // HCI vendor extensions (including QLOG and LE capability queries).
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
        return 0;
    }
    if (running) return pair[0];
    struct termios t;
    uart = open(BT_HS_UART_DEVICE, O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (uart < 0 || tcgetattr(uart, &t)) goto fail;
    cfmakeraw(&t);
    t.c_cflag &= ~(CRTSCTS | CSTOPB);
    t.c_cflag |= CLOCAL | CREAD | PARENB | PARODD | CS8;
    if (cfsetospeed(&t, B115200) || tcsetattr(uart, TCSANOW, &t) ||
            tcflush(uart, TCIOFLUSH)) goto fail;
    io_error = false;
    used = available = 0;
    ubcsp_initialize();
    arm_receiver();
    for (int i = 0; i < 4000; ++i) {
        uint8 activity;
        int delay = pump(&activity);
        if (delay < 0) break;
        if (activity & UBCSP_PACKET_SENT) {
            ALOGI("BCSP link established");
            if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, pair) ||
                    pthread_create(&worker, NULL, bridge, NULL)) goto fail;
            running = true;
            return pair[0];
        }
        if (delay) usleep(1000);
    }
fail:
    ALOGE("CSR UART initialization failed");
    bt_hardware_serial(false);
    return -1;
}
