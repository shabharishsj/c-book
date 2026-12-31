#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static int compare(const void *a, const void *b)
{
    return *(const char *)a - *(const char *)b;
}

int main(int argc, char *argv[])
{
    int fd = argc == 2 ? open(argv[1], O_RDWR) : -1;
    struct stat info;

    if (fd == -1 || fstat(fd, &info) == -1) {
        perror("open");
        return 1;
    }

    size_t size = (size_t)info.st_size;
    char *text = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    if (text == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    qsort(text, size, 1, compare);
    munmap(text, size);
    close(fd);
    return 0;
}
