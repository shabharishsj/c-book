#include <stdio.h>

int main(void)
{
    char from[] = "cat";
    char to[4] = {'x', 'x', 'x', 'x'};

    for (int i = 0; from[i] != '\0'; i++) {
        to[i] = from[i];
    }
    printf("%c%c%c%c\n", to[0], to[1], to[2], to[3]);
    return 0;
}
