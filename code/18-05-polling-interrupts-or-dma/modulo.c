#include <stdint.h>
#include <stdio.h>

int main(void)
{
    /* The time at which each round of the main loop begins. */
    const uint32_t rounds[] = {99, 100, 100, 100, 101, 180, 220, 299, 301};

    for (size_t i = 0; i < sizeof rounds / sizeof rounds[0]; i++) {
        if (rounds[i] % 100 == 0) {             /* BROKEN - do not copy */
            printf("runs at %u\n", (unsigned)rounds[i]);
        }
    }
    return 0;
}
