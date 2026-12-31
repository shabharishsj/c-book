#include <stdint.h>
#include <stdio.h>

static unsigned int tries_of(uint32_t tries)
{
    unsigned int n = 0;

    while (n < 32 && (tries >> n & 1) == 0) {
        n++;
    }
    return n;
}

static void note_try(uint32_t *tries)
{
    *tries &= *tries << 1;
}

int main(void)
{
    uint32_t tries = 0xFFFFFFFF;

    for (int i = 0; i < 4; i++) {
        printf("%08x: %u\n", (unsigned int)tries, tries_of(tries));
        note_try(&tries);
    }
    for (int i = 0; i < 40; i++) {
        note_try(&tries);
    }
    printf("%08x: %u\n", (unsigned int)tries, tries_of(tries));
    return 0;
}
