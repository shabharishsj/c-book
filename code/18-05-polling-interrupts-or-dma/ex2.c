#include <stdint.h>
#include <stdio.h>

struct blink {
    const uint32_t *durations;                  /* 1, 0, 1, 0, ... */
    unsigned int count;
    unsigned int place;
    uint32_t since;
};

static int blink_update(struct blink *b, uint32_t now)
{
    if (now - b->since >= b->durations[b->place]) {
        b->since += b->durations[b->place];
        b->place = (b->place + 1) % b->count;
    }
    return b->place % 2 == 0;
}

int main(void)
{
    static const uint32_t durations[] = {100, 200, 100, 600};
    struct blink b = {.durations = durations, .count = 4};

    for (uint32_t now = 0; now < 1300; now += 50) {
        printf("%d", blink_update(&b, now));
    }
    printf("\n");
    return 0;
}
