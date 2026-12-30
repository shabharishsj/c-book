#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[5];
    ssize_t got = 0;

    do {
        got = read(STDIN_FILENO, buffer, sizeof buffer);
        printf("%zd\n", got);
    } while (got > 0);
    return 0;
}
