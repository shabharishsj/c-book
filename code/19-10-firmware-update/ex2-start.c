#include <stdint.h>
#include <stdio.h>

static unsigned int tries_of(uint32_t tries)
{
    /* TODO */
    (void)tries;
    return 0;
}

static void note_try(uint32_t *tries)
{
    /* TODO */
    (void)tries;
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
