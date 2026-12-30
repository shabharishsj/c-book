#include <stdio.h>

int half(int n)
{
    return n / 2;
}

int main(void)
{
    int n = 20;

    while (n > 3) {
        n = half(n);
        printf("%d\n", n);
    }
    return 0;
}
