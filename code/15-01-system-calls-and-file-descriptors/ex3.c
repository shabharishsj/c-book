#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[16];
    ssize_t got = 0;

    while ((got = read(STDIN_FILENO, buffer, sizeof buffer)) > 0) {
        if (write(STDOUT_FILENO, buffer, (size_t)got) != got) {
            fprintf(stderr, "could not write everything\n");
            return 1;
        }
    }
    if (got == -1) {
        perror("read");
        return 1;
    }
    return 0;
}
