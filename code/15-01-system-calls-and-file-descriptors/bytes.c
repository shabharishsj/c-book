#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

enum { MOST = 65536 };

int main(int argc, char *argv[])
{
    static char buffer[MOST];
    int size = argc == 3 ? atoi(argv[1]) : 0;

    if (size < 1 || size > MOST) {
        printf("Usage: bytes SIZE FILE\n");
        return 2;
    }

    int fd = open(argv[2], O_RDONLY);
    long total = 0;
    ssize_t got = 0;

    if (fd == -1) {
        perror(argv[2]);
        return 1;
    }
    while ((got = read(fd, buffer, (size_t)size)) > 0) {
        total += got;
    }
    close(fd);
    printf("%ld bytes\n", total);
    return 0;
}
