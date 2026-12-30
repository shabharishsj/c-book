#include <stdio.h>

void order(int *small, int *large)
{
    if (*small > *large) {
        int temp = *small;
        *small = *large;
        *large = temp;
    }
}

int main(void)
{
    int a = 9;
    int b = 4;
    int c = 1;
    int d = 2;

    order(&a, &b);
    order(&c, &d);
    printf("%d %d\n", a, b);
    printf("%d %d\n", c, d);
    return 0;
}
