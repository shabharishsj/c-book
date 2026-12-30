#include <stdio.h>

void step(void)
{
    int a = 10;
    static int b = 10;

    a++;
    b++;
    printf("%d %d\n", a, b);
}

int main(void)
{
    step();
    step();
    step();
    return 0;
}
