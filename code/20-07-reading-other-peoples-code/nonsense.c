#include <stdint.h>

uint16_t read_counter(volatile const uint16_t *high, volatile const uint16_t *low);

/* The counter of the chip has 8 + 8 bits in two registers. */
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
