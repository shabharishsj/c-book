#include <stdio.h>

int add(int a, int b)
{
    return a + b;
}

int multiply(int a, int b)
{
    return a * b;
}

int main(void)
{
    int (*operation)(int, int) = add;

    printf("%d\n", operation(3, 4));
    operation = multiply;
    printf("%d\n", operation(3, 4));
    return 0;
}
