#include <stdio.h>

int main(void)
{
    int a = 8;
    int b = 3;
    int c = 5;
    int *smallest = &a;

    if (b < *smallest) {
        smallest = &b;
    }
    if (c < *smallest) {
        smallest = &c;
    }
    *smallest = 0;

    printf("%d %d %d\n", a, b, c);
    return 0;
}
