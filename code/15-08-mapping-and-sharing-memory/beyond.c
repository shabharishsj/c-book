#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

int main(void)
{
    int fd = open("beyond.tmp", O_RDWR | O_CREAT | O_TRUNC, 0600);

    unlink("beyond.tmp");

    int *numbers = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    if (numbers == MAP_FAILED) {
        return 1;
    }
    printf("mapped\n");
    fflush(stdout);
    numbers[0] = 42;
    printf("written\n");
    return 0;
}
