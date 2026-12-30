#include <stdio.h>

int main(void)
{
    int a = 42;
    int b = 17;

    if (a > b) {
        int saved = a;
        a = b;
        b = saved;
    }

    printf("%d %d\n", a, b);
    return 0;
}
