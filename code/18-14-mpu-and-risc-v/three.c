#include "say.h"

struct sensor {
    uint32_t value;
};

static struct sensor *volatile found;                   /* NULL */
static uint32_t limits[8] __attribute__((aligned(32))) = {10, 20, 30};
static uint16_t message[2] = {0x4770, 0x4770};          /* "bx lr": return at once */

int main(void)
{
    struct sensor *s = found;
    void (*volatile jump)(void) = (void (*)(void))((uint32_t)message | 1);

    say_hex("read through NULL:", s->value);            /* BROKEN - do not copy */
    limits[0] = 99;
    say_number("the limit is now", limits[0]);
    jump();
    say("the received data have been executed\n");
    return 0;
}
