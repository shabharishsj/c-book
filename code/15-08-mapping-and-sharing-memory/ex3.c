#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

enum { COUNT = 10 };

int main(void)
{
    size_t size = COUNT * sizeof(int);
    int fd = open("ex3.tmp", O_RDWR | O_CREAT | O_TRUNC, 0600);

    if (fd == -1 || ftruncate(fd, (off_t)size) == -1) {
        perror("ex3.tmp");
        return 1;
    }

    int *squares = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    close(fd);
    if (squares == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    for (int i = 0; i < COUNT; i++) {
        squares[i] = i * i;
    }
    munmap(squares, size);

    FILE *file = fopen("ex3.tmp", "rb");
    int number = 0;

    while (file != NULL && fread(&number, sizeof number, 1, file) == 1) {
        printf("%d ", number);
    }
    printf("\n");
    if (file != NULL) {
        fclose(file);
    }
    unlink("ex3.tmp");
    return 0;
}
