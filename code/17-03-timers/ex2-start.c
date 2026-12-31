#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct setting {
    uint32_t prescaler;                         /* 1 to 65536 */
    uint32_t reload;                            /* 0 to 65535 */
};

/* false if it is impossible. */
static bool calculate(uint32_t clock, uint32_t per_second, struct setting *s)
{
    /* TODO */
    (void)clock;
    (void)per_second;
    (void)s;
    return false;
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
