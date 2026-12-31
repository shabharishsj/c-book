#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    char buffer[100];

    if (pipe(ends) == -1) {
        perror("pipe");
        return 1;
    }
    printf("reading end %d, writing end %d\n", ends[0], ends[1]);
    if (write(ends[1], "one", 3) != 3 || write(ends[1], "two", 3) != 3) {
        perror("write");
        return 1;
    }

    ssize_t got = read(ends[0], buffer, sizeof buffer);

    printf("%zd bytes: %.*s\n", got, (int)got, buffer);
    close(ends[1]);
    got = read(ends[0], buffer, sizeof buffer);
    printf("after closing the writing end: %zd\n", got);
    close(ends[0]);
    return 0;
}
