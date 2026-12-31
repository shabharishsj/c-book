#include <stdio.h>

int main(void)
{
    const int raw[] = {800, 800, 1600, 1600, 1600, 1600, 1600, 1600};
    int state = raw[0] * 8;                     /* times 8: keeps the fractions */

    for (int i = 0; i < 8; i++) {
        state += raw[i] - state / 8;
        printf("%d ", state / 8);
    }
    printf("\n");
    return 0;
}
