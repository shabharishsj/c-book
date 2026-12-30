#include <stdio.h>

int a;
int b = 3;

void step(void)
{
    static int c;
    static int d = 0;

    a++;
    b++;
    c++;
    d++;
    printf("%d %d %d %d\n", a, b, c, d);
}

int main(void)
{
    step();
    step();
    return 0;
}
