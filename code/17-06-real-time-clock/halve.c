#include <stdio.h>

int main(void)
{
    int hz = 32768;
    int steps = 0;

    while (hz > 1) {
        hz /= 2;
        steps++;
    }
    printf("%d steps\n", steps);
    return 0;
}
