#include <stdio.h>
#include <sys/select.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    fd_set readable;
    struct timeval limit = {.tv_usec = 50000};

    if (pipe(ends) == -1 || write(ends[1], "x", 1) != 1) {
        return 1;
    }
    FD_ZERO(&readable);
    FD_SET(ends[0], &readable);
    /* the first argument is the largest number + 1 */
    if (select(ends[0] + 1, &readable, NULL, NULL, &limit) > 0
        && FD_ISSET(ends[0], &readable)) {
        printf("the pipe is ready\n");
    }
    close(ends[0]);
    close(ends[1]);
    return 0;
}
