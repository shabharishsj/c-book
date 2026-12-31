#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct clock {
    uint32_t (*now)(void *context);             /* in ms */
    void *context;
};

struct lamp {
    const struct clock *clock;
    bool ever;                                  /* was there any movement? */
    uint32_t last;
};

enum { ON_MS = 5000 };

static uint32_t now(const struct lamp *l)
{
    return l->clock->now(l->clock->context);
}

static void lamp_movement(struct lamp *l)
{
    l->ever = true;
    l->last = now(l);
}

static bool lamp_is_on(const struct lamp *l)
{
    return l->ever && now(l) - l->last < ON_MS;
}

static uint32_t fake_now(void *context)
{
    return *(uint32_t *)context;
}

int main(void)
{
    uint32_t time = 0u - 2000;                  /* overflows soon */
    const struct clock clock = {fake_now, &time};
    struct lamp lamp = {.clock = &clock};

    printf("%d", lamp_is_on(&lamp));
    lamp_movement(&lamp);
    for (int i = 0; i < 8; i++) {
        printf("%d", lamp_is_on(&lamp));
        time += 1000;
    }
    printf("\n");
    return 0;
}
