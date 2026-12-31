#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <unistd.h>

enum { TIMED_OUT = -2 };

static ssize_t read_with_limit(int fd, void *buffer, size_t size, int ms)
{
    struct pollfd one = {.fd = fd, .events = POLLIN};
    int ready = 0;

    do {
        ready = poll(&one, 1, ms);
    } while (ready == -1 && errno == EINTR);
    if (ready == 0) {
        return TIMED_OUT;
    }
    if (ready == -1) {
        return -1;
    }
    return read(fd, buffer, size);
}

int main(void)
{
    int ends[2];
    char text[20];

    if (pipe(ends) == -1 || write(ends[1], "tea", 3) != 3) {
        return 1;
    }
    printf("%zd\n", read_with_limit(ends[0], text, sizeof text, 100));
    alarm(2);                           /* ends the program if it hangs */
    printf("%zd\n", read_with_limit(ends[0], text, sizeof text, 100));
    close(ends[1]);
    printf("%zd\n", read_with_limit(ends[0], text, sizeof text, 100));
    return 0;
}
