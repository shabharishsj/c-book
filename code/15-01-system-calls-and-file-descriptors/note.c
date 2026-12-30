#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    const char *text = "Buy milk\n";
    char buffer[100];

    int fd = open("note.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
        perror("note.txt");
        return 1;
    }
    ssize_t written = write(fd, text, strlen(text));

    printf("descriptor %d, %zd bytes written\n", fd, written);
    close(fd);

    fd = open("note.txt", O_RDONLY);
    if (fd == -1) {
        perror("note.txt");
        return 1;
    }

    ssize_t got = read(fd, buffer, sizeof buffer);

    while (got > 0) {
        printf("%zd bytes: %.*s", got, (int)got, buffer);
        got = read(fd, buffer, sizeof buffer);
    }
    printf("the last read returned %zd\n", got);
    close(fd);
    return 0;
}
