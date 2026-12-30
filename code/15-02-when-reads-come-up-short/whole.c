#include <stdio.h>
#include <unistd.h>
#include "io.h"

int main(void)
{
    char buffer[11];
    ssize_t got = read_all(STDIN_FILENO, buffer, sizeof buffer);

    if (got == -1) {
        perror("read");
        return 1;
    }
    printf("%zd bytes: %.*s\n", got, (int)got, buffer);
    return 0;
}
