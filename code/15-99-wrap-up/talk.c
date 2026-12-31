#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

int main(int argc, char *argv[])
{
    int fd = argc == 3 ? tcp_connect(argv[1], (uint16_t)atoi(argv[2])) : -1;
    struct pollfd fds[2] = {
        {.fd = STDIN_FILENO, .events = POLLIN}, {.fd = fd, .events = POLLIN}
    };
    char data[1000];

    if (fd == -1) {
        fprintf(stderr, "Usage: talk ADDRESS PORT (and the server must be running)\n");
        return 2;
    }
    while (poll(fds, 2, -1) != -1) {
        if (fds[1].revents != 0) {              /* from the server to the screen */
            ssize_t got = read(fd, data, sizeof data);

            if (got <= 0 || write(STDOUT_FILENO, data, (size_t)got) != got) {
                break;
            }
        }
        if (fds[0].revents != 0) {              /* from the keyboard to the server */
            ssize_t got = read(STDIN_FILENO, data, sizeof data);

            if (got <= 0 || !send_all(fd, data, (size_t)got)) {
                break;
            }
        }
    }
    close(fd);
    return 0;
}
