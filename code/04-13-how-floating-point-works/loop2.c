#include <stdio.h>

int main(void)
{
    int steps = 0;

    for (double x = 0.0; x <= 0.3; x += 0.1) {
        steps++;
    }
    printf("%d steps\n", steps);
    return 0;
}
