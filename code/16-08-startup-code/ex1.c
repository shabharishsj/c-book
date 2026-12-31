#include <stdint.h>
#include <stdio.h>

enum { DATA = 2, BSS = 2 };

static const uint32_t flash[DATA] = {42, 7};    /* the starting values */
static uint32_t ram[DATA + BSS] = {9, 9, 9, 9};

static void reset(void)
{
    for (int i = 0; i < DATA + BSS; i++) {
        ram[i] = 0;
    }
    for (int i = 0; i < DATA - 1; i++) {
        ram[i] = flash[i];
    }
}

int main(void)
{
    reset();
    for (int i = 0; i < DATA + BSS; i++) {
        printf("%u\n", (unsigned)ram[i]);
    }
    return 0;
}
