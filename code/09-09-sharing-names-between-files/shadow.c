#include <stdio.h>

static int total = 0;

static void add(int value)
{
    int total = 0;

    total += value;
}

int main(void)
{
    add(5);
    add(7);
    printf("%d\n", total);
    return 0;
}
