#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

static void show(const char *who, int fd)
{
    char text[4] = "";

    if (read(fd, text, 3) == 3) {
        printf("%s reads %s\n", who, text);
    }
}

int main(void)
{
    int fd = open("letters.txt", O_RDWR | O_CREAT | O_TRUNC, 0644);

    if (fd == -1 || write(fd, "abcdefghi", 9) != 9) {
        perror("letters.txt");
        return 1;
    }
    lseek(fd, 0, SEEK_SET);             /* back to the beginning */

    int other = open("letters.txt", O_RDONLY);      /* opened once more */
    int copy = dup(fd);                             /* a second number for fd */

    show("fd   ", fd);
    show("other", other);
    show("copy ", copy);
    show("other", other);
    close(copy);
    close(other);
    close(fd);
    unlink("letters.txt");              /* deletes the file */
    return 0;
}
