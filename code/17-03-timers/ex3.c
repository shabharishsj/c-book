#include <stdio.h>

enum { CLOCK = 1000000, PRESCALER = 1, RELOAD = CLOCK / PRESCALER / 1000 - 1 };

int main(void)
{
    long counter = RELOAD;
    long ticks = 0;

    for (long long beat = 0; beat < 3600LL * CLOCK / PRESCALER; beat++) {
        if (counter == 0) {
            counter = RELOAD;
            ticks++;                            /* the handler */
        } else {
            counter--;
        }
    }
    printf("%ld seconds\n", ticks / 1000);
    return 0;
}
