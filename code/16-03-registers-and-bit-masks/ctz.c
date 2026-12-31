#include <stdint.h>
#include <stdio.h>

#define FIELD_GET(mask, reg)    (((reg) & (mask)) >> __builtin_ctz(mask))
#define FIELD_PREP(mask, value) (((uint32_t)(value) << __builtin_ctz(mask)) & (mask))

#define DIVIDER_MASK 0x0FFF0000u
#define PARITY_MASK  0x00000030u

int main(void)
{
    /* 0x2000 after the reset, and ON */
    uint32_t control = 0x2001 | FIELD_PREP(DIVIDER_MASK, 312) | FIELD_PREP(PARITY_MASK, 2);

    printf("0x%08X\n", (unsigned)control);
    printf("%u %u\n", (unsigned)FIELD_GET(DIVIDER_MASK, control),
           (unsigned)FIELD_GET(PARITY_MASK, control));
    return 0;
}
