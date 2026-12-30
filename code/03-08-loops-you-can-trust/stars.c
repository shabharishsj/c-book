#include <stdio.h>

int main(void)
{
    int n = 0;

    do {
        printf("*");
        n--;
    } while (n > 0);
    printf("|\n");
    return 0;
}
