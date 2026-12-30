#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[16] = "................";

    while (read(STDIN_FILENO, buffer, sizeof buffer) > 0) {
        if (write(STDOUT_FILENO, buffer, sizeof buffer) == 0) {
            return 1;
        }
    }
    return 0;
}
