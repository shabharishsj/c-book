#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[4096];
    ssize_t got = 0;
    long lines = 0;

    while ((got = read(STDIN_FILENO, buffer, sizeof buffer)) > 0) {
        for (ssize_t i = 0; i < got; i++) {
            if (buffer[i] == '\n') {
                lines++;
            }
        }
    }
    if (got == -1) {
        perror("read");
        return 1;
    }
    printf("%ld lines\n", lines);
    return 0;
}
