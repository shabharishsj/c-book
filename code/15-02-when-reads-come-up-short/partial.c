#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    static char data[1500];
    int fd = open("out.dat", O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
        perror("out.dat");
        return 1;
    }
    printf("asked for %zu, written %zd\n", sizeof data, write(fd, data, sizeof data));
    close(fd);
    return 0;
}
