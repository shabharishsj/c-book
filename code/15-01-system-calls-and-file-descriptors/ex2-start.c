#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[4096];
    ssize_t got = 0;
    long lines = 0;

    /* TODO: read until the end, and count each '\n' */

    if (got == -1) {
        perror("read");
        return 1;
    }
    printf("%ld lines\n", lines);
    return 0;
}
