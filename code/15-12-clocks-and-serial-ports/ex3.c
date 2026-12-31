#include <poll.h>
#include <pty.h>
#include <stdio.h>
#include <unistd.h>
#include "serial.h"

int main(void)
{
    const unsigned char sent[] = {21, 13, 3, 17, 10};
    unsigned char c = 0;
    int device = -1;
    int port = -1;

    if (openpty(&device, &port, NULL, NULL, NULL) == -1 || !serial_set_raw(port, 9600)) {
        return 1;
    }
    if (write(device, sent, sizeof sent) != sizeof sent) {
        return 1;
    }

    struct pollfd p = {.fd = port, .events = POLLIN};

    while (poll(&p, 1, 200) > 0 && read(port, &c, 1) == 1) {
        printf("%d ", c);
    }
    printf("\n");
    close(port);
    close(device);
    return 0;
}
