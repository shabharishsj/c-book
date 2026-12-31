#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <unistd.h>

enum { TIMED_OUT = -2 };

static ssize_t read_with_limit(int fd, void *buffer, size_t size, int ms)
{
    /* TODO */
    (void)ms;
    return size == 0 ? TIMED_OUT : read(fd, buffer, size);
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
