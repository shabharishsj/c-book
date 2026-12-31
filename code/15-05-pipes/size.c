#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    long count = 0;

    if (pipe(ends) == -1 || fcntl(ends[1], F_SETFL, O_NONBLOCK) == -1) {
        perror("pipe");
        return 1;
    }
    while (write(ends[1], "x", 1) == 1) {
        count++;
    }
    printf("%ld bytes, then: %s\n", count, errno == EAGAIN ? "full" : "an error");
    close(ends[0]);
    close(ends[1]);
    return 0;
}
