#include <stdio.h>

int main(void)
{
    int a = 6;
    int b = a * 7;
    int unused = b * b;

    a = 100;
    for (int i = 0; i < 1000; i++) {
        unused++;
    }
    a = 5;
    printf("%d %d\n", a, b);
    return 0;
}
