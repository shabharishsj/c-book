#include <math.h>
#include <stdio.h>

enum { POINTS = 16, MIDDLE = 2048, HEIGHT = 2047 };

int main(void)
{
    for (int i = 0; i < POINTS; i++) {
        int value = MIDDLE + (int)lround(HEIGHT * sin(6.283185307179586 * i / POINTS));

        printf("%4d %*s\n", value, 1 + value / 100, "*");
    }
    return 0;
}
