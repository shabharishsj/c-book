#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct timeout {
    uint32_t start;
    uint32_t duration;
};

static struct timeout timeout_begin(uint32_t now, uint32_t duration)
{
    return (struct timeout){.start = now, .duration = duration};
}

static bool timeout_over(const struct timeout *t, uint32_t now)
{
    return now - t->start >= t->duration;
}

int main(void)
{
    uint32_t ms = 0u - 3;                       /* overflows during the waiting */
    struct timeout answer = timeout_begin(ms, 5);
    int waited = 0;

    while (!timeout_over(&answer, ms)) {
        ms++;                                   /* here plays the time */
        waited++;
    }
    printf("gave up after %d ms, the clock shows %u\n", waited, (unsigned)ms);
    return 0;
}
