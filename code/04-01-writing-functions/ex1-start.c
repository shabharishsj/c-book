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
    int x = add(2, 3);
    show(x * 10);
    show(add(x, 1));
    return 0;
}
