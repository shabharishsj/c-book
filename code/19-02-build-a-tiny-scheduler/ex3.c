#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Has the time wake been reached? */
static bool is_over(uint32_t now, uint32_t wake)
{
    return now - wake < 0x80000000u;
}

int main(void)
{
    const uint32_t start = UINT32_MAX - 3;      /* shortly before the overflow */
    const uint32_t wake = start + 6;            /* a small number again */

    for (uint32_t i = 0; i < 8; i++) {
        printf("after %u ms: %s\n", (unsigned int)i, is_over(start + i, wake) ? "awake" : "asleep");
    }
    return 0;
}
