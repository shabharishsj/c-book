#include <stdint.h>

struct flag_bits {
    uint32_t received : 1;
    uint32_t sent : 1;
    uint32_t error : 1;
    uint32_t : 29;
};

#define FLAGS (*(volatile struct flag_bits *)0x4000500C)

void clear_received(void)
{
    FLAGS.received = 1;                 /* w1c: delete this flag */
}
