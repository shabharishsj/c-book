#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { LARGEST = 65536 };

struct setting {
    uint32_t prescaler;                         /* 1 to 65536 */
    uint32_t reload;                            /* 0 to 65535 */
};

/* false if it is impossible. */
static bool calculate(uint32_t clock, uint32_t per_second, struct setting *s)
{
    if (per_second == 0) {
        return false;
    }

    uint32_t beats = clock / per_second;
    uint32_t prescaler = beats / LARGEST + (beats % LARGEST != 0);
    uint32_t count = 0;

    if (beats == 0 || prescaler > LARGEST) {
        return false;
    }
    count = (clock / prescaler + per_second / 2) / per_second;
    if (count > LARGEST) {                      /* only because of rounding */
        count = LARGEST;
    }
    s->prescaler = prescaler;
    s->reload = count - 1;
    return true;
}

static void show(uint32_t clock, uint32_t per_second)
{
    struct setting s = {0};

    if (calculate(clock, per_second, &s)) {
        printf("%u per second: prescaler %u, reload %u\n", (unsigned)per_second,
               (unsigned)s.prescaler, (unsigned)s.reload);
    } else {
        printf("%u per second: impossible\n", (unsigned)per_second);
    }
}

int main(void)
{
    show(72000000, 1000);
    show(72000000, 1);
    show(72000000, 440);
    show(72000000, 36000000);
    show(72000000, 0);
    show(100, 1000);
    return 0;
}
