#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[100];
    ssize_t got = 0;

    while ((got = read(STDIN_FILENO, buffer, sizeof buffer)) > 0) {
        printf("%zd bytes\n", got);
    }
    printf("end\n");
    return 0;
}
