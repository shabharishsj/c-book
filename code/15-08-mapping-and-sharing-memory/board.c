#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

enum { SIZE = 4096 };

static const char *const name = "/c-book-board";

int main(int argc, char *argv[])
{
    if (argc == 2 && strcmp(argv[1], "remove") == 0) {
        return shm_unlink(name) == 0 ? 0 : 1;
    }

    int fd = shm_open(name, O_RDWR | O_CREAT, 0600);

    if (fd == -1 || ftruncate(fd, SIZE) == -1) {
        perror(name);
        return 1;
    }

    char *board = mmap(NULL, SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    close(fd);
    if (board == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    if (argc == 2) {
        snprintf(board, SIZE, "%s", argv[1]);
    } else {
        printf("on the board: %s\n", board);
    }
    munmap(board, SIZE);
    return 0;
}
