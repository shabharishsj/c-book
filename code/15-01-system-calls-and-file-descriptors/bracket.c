#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int fd;

    if ((fd = open("no-file.txt", O_RDONLY) == -1)) {
        printf("could not open it, fd = %d\n", fd);
    }
    if ((fd = open("bracket.c", O_RDONLY) == -1)) {
        printf("could not open it\n");
    }
    printf("opened, fd = %d\n", fd);
    return 0;
}
