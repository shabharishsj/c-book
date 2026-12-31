#include <poll.h>
#include <pty.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "serial.h"

/* The device: three readings, one of them in two pieces, then silence. */
static void device_program(int fd)
{
    const char *pieces[] = {"T=19.7\n", "T=19", ".9\n", "T=20.1\n"};

    for (int i = 0; i < 4; i++) {
        usleep(50000);
        if (write(fd, pieces[i], strlen(pieces[i])) == -1) {
            return;
        }
    }
    sleep(1);
}

/* Collects a line, and waits at most ms for each piece. */
static bool read_line_for(int fd, char *line, size_t size, int ms)
{
    struct pollfd p = {.fd = fd, .events = POLLIN};
    size_t length = 0;

    while (length + 1 < size) {
        char c = 0;

        if (poll(&p, 1, ms) <= 0 || read(fd, &c, 1) != 1) {
            return false;
        }
        if (c == '\n') {
            line[length] = '\0';
            return true;
        }
        line[length] = c;
        length++;
    }
    return false;
}

int main(void)
{
    char line[50];
    double value = 0.0;
    int device = -1;
    int port = -1;

    if (openpty(&device, &port, NULL, NULL, NULL) == -1 || !serial_set_raw(port, 9600)) {
        perror("thermometer");
        return 1;
    }

    pid_t child = fork();

    if (child == 0) {
        close(port);
        device_program(device);
        _exit(0);
    }
    close(device);
    while (read_line_for(port, line, sizeof line, 300)) {
        if (sscanf(line, "T=%lf", &value) == 1) {
            printf("%.1f degrees\n", value);
        } else {
            printf("not understood: %s\n", line);
        }
    }
    printf("the device is silent\n");
    close(port);
    waitpid(child, NULL, 0);
    return 0;
}
