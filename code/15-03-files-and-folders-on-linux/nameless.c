#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void)
{
    char text[20] = "";
    struct stat info;
    int fd = open("nameless.tmp", O_RDWR | O_CREAT | O_EXCL, 0600);

    if (fd == -1) {
        perror("nameless.tmp");
        return 1;
    }
    unlink("nameless.tmp");             /* the name is gone, the file is not */
    if (write(fd, "still here", 10) != 10 || lseek(fd, 0, SEEK_SET) == -1
        || read(fd, text, sizeof text - 1) == -1 || fstat(fd, &info) == -1) {
        perror("nameless.tmp");
        return 1;
    }
    printf("%s, with %d names\n", text, (int)info.st_nlink);
    close(fd);                          /* now it is gone */
    return 0;
}
