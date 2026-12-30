#include <stdio.h>

int add(int a, int b)
{
    printf("adding %d and %d\n", a, b);
    return a + b;
}

void show(int value)
{
    printf("value: %d\n", value);
}

int main(void)
{
    show(add(40, 60));
    return 0;
}
