#include <stdio.h>
#include <unistd.h>
#include "io.h"

int main(void)
{
    unsigned char length = 0;
    char text[255];

    while (read_all(STDIN_FILENO, &length, 1) == 1) {
        if (read_all(STDIN_FILENO, text, length) != length) {
            printf("cut off in the middle\n");
            return 1;
        }
        printf("%d: %.*s\n", length, (int)length, text);
    }
    return 0;
}
