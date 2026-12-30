#include <stdio.h>

#define SHOW(x) printf(#x ": %d\n", x)
#define SHOW_VALUE(x) SHOW(x)
#define MAKE(a, b) a ## b
#define TWO 2

int main(void)
{
    int value1 = 10;
    int value2 = 20;

    SHOW(value1 + 1);
    SHOW(MAKE(value, 2));
    SHOW_VALUE(TWO);
    return 0;
}
