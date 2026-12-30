#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include "slow.h"

/* Fewer than size only at the end. -1 for an error. */
static ssize_t read_all(int fd, char *buffer, size_t size)
{
    size_t done = 0;

    while (done < size) {
        ssize_t got = slow_read(fd, buffer + done, size - done);

        if (got == 0) {
            break;
        }
        if (got > 0) {
            done += (size_t)got;
        } else if (errno != EINTR) {
            return -1;
        }
    }
    return (ssize_t)done;
}

int main(void)
{
    char text[5] = "";
    int sum = 0;
    ssize_t got = 0;

    while ((got = read_all(STDIN_FILENO, text, 4)) == 4) {
        printf("%s\n", text);
        sum += atoi(text);
    }
    if (got == -1) {
        perror("read");
        return 1;
    }
    if (got > 1 || (got == 1 && text[0] != '\n')) {
        printf("cut off\n");
        return 1;
    }
    printf("sum %d\n", sum);
    return 0;
}
