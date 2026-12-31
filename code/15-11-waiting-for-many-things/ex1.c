#include <poll.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int a[2];
    int b[2];
    char c = 0;

    if (pipe(a) == -1 || pipe(b) == -1) {
        return 1;
    }

    struct pollfd fds[2] = {
        {.fd = a[0], .events = POLLIN}, {.fd = b[0], .events = POLLIN}
    };

    printf("%d\n", poll(fds, 2, 50));
    if (write(b[1], "xy", 2) != 2) {
        return 1;
    }
    printf("%d\n", poll(fds, 2, 50));
    if (read(b[0], &c, 1) != 1) {
        return 1;
    }
    close(a[1]);
    printf("%d\n", poll(fds, 2, 50));
    fds[0].fd = -1;
    if (read(b[0], &c, 1) != 1) {
        return 1;
    }
    printf("%d\n", poll(fds, 2, 50));
    return 0;
}
