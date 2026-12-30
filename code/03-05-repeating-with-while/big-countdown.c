#include <stdio.h>

int main(void)
{
    int n = 1000;
    int lines = 0;

    while (n > 0) {
        lines++;
        n--;
    }
    printf("I would have printed %d lines.\n", lines);
    return 0;
}
