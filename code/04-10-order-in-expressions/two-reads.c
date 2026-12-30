#include <stdio.h>

int read_number(void)
{
    int n = 0;

    if (scanf("%d", &n) != 1) {
        return 0;
    }
    return n;
}

int main(void)
{
    printf("difference: %d\n", read_number() - read_number());
    return 0;
}
