#include <stdio.h>

static int f(int a, int b)
{
    int r = 0;
    if (a >= 0) {
        if (a <= 100) {
            if (a >= b) {
                r = 1;
            } else {
                r = 2;
            }
        }
    }
    return r;
}

int main(void)
{
    printf("%d %d %d\n", f(70, 50), f(30, 50), f(120, 50));
    return 0;
}
