#include <poll.h>
#include <pty.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>
#include "serial.h"

enum { BEGIN = 0x7E, MOST = 8 };

enum state { WAIT_BEGIN, WAIT_LENGTH, COLLECT, WAIT_SUM };

struct receiver {
    enum state state;
    uint8_t content[MOST];
    uint8_t length;
    uint8_t count;
    uint8_t sum;
};

static void print_frame(const struct receiver *r)
{
    printf("ok:");
    for (int i = 0; i < r->length; i++) {
        printf(" %d", r->content[i]);
    }
    printf("\n");
}

static void receive(struct receiver *r, uint8_t c)
{
    switch (r->state) {
    case WAIT_BEGIN:
        if (c == BEGIN) {
            r->state = WAIT_LENGTH;
        }
        break;
    case WAIT_LENGTH:
        if (c >= 1 && c <= MOST) {
            r->length = c;
            r->count = 0;
            r->sum = c;
            r->state = COLLECT;
        } else if (c != BEGIN) {        /* a second BEGIN: wait on */
            r->state = WAIT_BEGIN;
        }
        break;
    case COLLECT:
        r->content[r->count] = c;
        r->count++;
        r->sum = (uint8_t)(r->sum + c);
        if (r->count == r->length) {
            r->state = WAIT_SUM;
        }
        break;
    case WAIT_SUM:
        if (c == r->sum) {
            print_frame(r);
        } else {
            printf("damaged\n");
        }
        r->state = WAIT_BEGIN;
        break;
    }
}

int main(void)
{
    const uint8_t sent[] = {
        0x01, 0x02, 0x7E, 0x02, 0x0A, 0x14, 0x20, 0xFF, 0x7E, 0x01, 0x7E, 0x7F, 0x7E,
        0x03, 0x01, 0x02, 0x03, 0x04, 0x7E, 0x7E, 0x01, 0x05, 0x06, 0x7E, 0x00, 0x09
    };
    struct receiver r = {.state = WAIT_BEGIN};
    int device = -1;
    int port = -1;

    if (openpty(&device, &port, NULL, NULL, NULL) == -1 || !serial_set_raw(port, 115200)) {
        perror("ex5");
        return 1;
    }

    pid_t child = fork();

    if (child == 0) {
        close(port);
        for (size_t i = 0; i < sizeof sent; i++) {      /* byte by byte, slowly */
            if (write(device, &sent[i], 1) != 1) {
                _exit(1);
            }
            usleep(1000);
        }
        sleep(1);
        _exit(0);
    }
    close(device);

    struct pollfd p = {.fd = port, .events = POLLIN};
    uint8_t c = 0;

    while (poll(&p, 1, 200) > 0 && read(port, &c, 1) == 1) {
        receive(&r, c);
    }
    printf("end\n");
    close(port);
    waitpid(child, NULL, 0);
    return 0;
}
