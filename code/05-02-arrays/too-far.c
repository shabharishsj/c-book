#include <stdio.h>

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};
    int total = 0;

    for (int i = 0; i <= 5; i++) {
        total += a[i];
    }
    printf("The loop has ended.\n");
    return total > 1000000;    /* only so that total is used */
}
