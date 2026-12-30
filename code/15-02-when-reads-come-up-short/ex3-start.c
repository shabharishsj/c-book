#include <stdio.h>
#include <stdlib.h>
#include "slow.h"

int main(void)
{
    char text[5] = "";
    int sum = 0;

    while (slow_read(STDIN_FILENO, text, 4) == 4) {
        printf("%s\n", text);
        sum += atoi(text);
    }
    printf("sum %d\n", sum);
    return 0;
}
