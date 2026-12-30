#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

static void create(const char *name, mode_t wish)
{
    struct stat info;
    int fd = open(name, O_WRONLY | O_CREAT | O_EXCL, wish);

    if (fd == -1 || fstat(fd, &info) == -1) {
        perror(name);
        return;
    }
    printf("wish %03o, result %03o\n", (unsigned)wish, (unsigned)(info.st_mode & 0777));
    close(fd);
    unlink(name);                       /* delete it again */
}

int main(void)
{
    umask(022);
    create("mask.tmp", 0666);
    create("mask.tmp", 0600);
    umask(077);
    create("mask.tmp", 0666);
    return 0;
}
