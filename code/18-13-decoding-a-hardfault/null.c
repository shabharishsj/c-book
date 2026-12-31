#include "say.h"

struct sensor {
    uint32_t value;
};

/* BROKEN - do not copy. (volatile, so that the compiler does not see that it
   is NULL, and does not change the program because of this.) */
static struct sensor *volatile found;

int main(void)
{
    struct sensor *s = found;           /* nobody has set it: NULL */

    say_hex("the sensor says", s->value);
    return 0;
}
