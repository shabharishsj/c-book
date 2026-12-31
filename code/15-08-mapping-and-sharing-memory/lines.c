#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    int fd = argc == 2 ? open(argv[1], O_RDONLY) : -1;
    struct stat info;
    long lines = 0;

    if (fd == -1 || fstat(fd, &info) == -1) {
        perror("lines");
        return 1;
    }

    size_t size = (size_t)info.st_size;

    if (size > 0) {                     /* mmap refuses the size 0 */
        const char *text = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);

        if (text == MAP_FAILED) {
            perror("mmap");
            return 1;
        }

        const char *end = text + size;

        for (const char *p = text; (p = memchr(p, '\n', (size_t)(end - p))) != NULL; p++) {
            lines++;
        }
        munmap((void *)text, size);
    }
    close(fd);
    printf("%ld lines\n", lines);
    return 0;
}
