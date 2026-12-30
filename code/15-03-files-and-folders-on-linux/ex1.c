#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

static void show(mode_t mask, mode_t wish)
{
    struct stat info;

    umask(mask);

    int fd = open("ex1.tmp", O_WRONLY | O_CREAT | O_EXCL, wish);

    if (fd == -1 || fstat(fd, &info) == -1) {
        perror("ex1.tmp");
        return;
    }
    printf("%03o\n", (unsigned)(info.st_mode & 0777));
    close(fd);
    unlink("ex1.tmp");
}

int main(void)
{
    show(022, 0777);
    show(027, 0666);
    show(002, 0644);
    return 0;
}
