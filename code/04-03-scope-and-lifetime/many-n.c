#include <stdio.h>

int doubled(int n)
{
    return n * 2;
}

int main(void)
{
    int n = 5;

    for (int i = 0; i < 2; i++) {
        int n = 100 + i;
        printf("inside: %d\n", n);
    }
    printf("outside: %d\n", n);
    printf("doubled: %d\n", doubled(n));
    return 0;
}
