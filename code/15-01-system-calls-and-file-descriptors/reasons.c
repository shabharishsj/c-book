#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void try_open(const char *name, int flags)
{
    int fd = open(name, flags);

    if (fd == -1) {
        int reason = errno;             /* save it at once */

        printf("%-12s %d: %s\n", name, reason, strerror(reason));
        return;
    }
    printf("%-12s ok\n", name);
    close(fd);
}

int main(void)
{
    char c = 0;

    try_open("no-file.txt", O_RDONLY);
    try_open("/", O_WRONLY);
    try_open("/dev/null", O_WRONLY);
    if (read(-1, &c, 1) == -1) {
        perror("read");
    }
    return 0;
}
