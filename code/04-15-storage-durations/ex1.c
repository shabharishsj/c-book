#include <stdio.h>

void step(void)
{
    static int a = 10;
    int b = 10;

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
