#include <stdint.h>

uint16_t read_counter(volatile const uint16_t *high, volatile const uint16_t *low);

/* The counter of the chip has 16 bits, in two registers: the upper 8 and the lower 8. */
uint16_t read_counter(volatile const uint16_t *high, volatile const uint16_t *low)
{
    uint16_t h = *high;
    uint16_t l = *low;

    if (*high != h) {           /* what is this good for? */
        h = *high;
        l = *low;
    }
    return (uint16_t)(h << 8 | l);
}
