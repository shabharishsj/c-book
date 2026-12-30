#include <stdio.h>

int main(void)
{
    int a = 1;
    int b = 2;
    char c = 'x';

    printf("a: %p\n", (void *)&a);
    printf("b: %p\n", (void *)&b);
    printf("c: %p\n", (void *)&c);
    return 0;
}
