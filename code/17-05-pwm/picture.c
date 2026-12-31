#include <stdio.h>

enum { RELOAD = 9 };                            /* 10 beats for each round */

int main(void)
{
    const int compare[] = {0, 1, 5, 9, 10};

    for (int i = 0; i < 5; i++) {
        printf("compare %2d: ", compare[i]);
        for (int beat = 0; beat < 3 * (RELOAD + 1); beat++) {
            int counter = beat % (RELOAD + 1);

            putchar(counter < compare[i] ? '#' : '.');
        }
        printf("  %3d %%\n", compare[i] * 100 / (RELOAD + 1));
    }
    return 0;
}
