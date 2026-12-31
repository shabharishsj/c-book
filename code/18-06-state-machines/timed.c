#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum state { CLOSED, OPENING, OPEN, CLOSING, FAULT, STATES };

static const char *const names[STATES] = {"closed", "opening", "open", "closing", "fault"};

/* How long a state may last, in ms, and where it goes after that. 0: for ever. */
static const struct limit {
    uint32_t ms;
    enum state then;
} limits[STATES] = {
    [OPENING] = {20000, FAULT},
    [OPEN] = {60000, CLOSING},          /* closes by itself after a minute */
    [CLOSING] = {20000, FAULT}
};

struct door {
    enum state state;
    uint32_t since;
};

/* The only place at which the state changes. */
static void enter(struct door *d, enum state next, uint32_t now)
{
    printf("%6u ms: %s -> %s\n", (unsigned)now, names[d->state], names[next]);
    d->state = next;
    d->since = now;
}

/* Call it in each round of the main loop. */
static void update(struct door *d, uint32_t now, bool button, bool top, bool bottom)
{
    const struct limit *l = &limits[d->state];

    if (l->ms != 0 && now - d->since >= l->ms) {
        enter(d, l->then, now);
    } else if (d->state == CLOSED && button) {
        enter(d, OPENING, now);
    } else if (d->state == OPENING && top) {
        enter(d, OPEN, now);
    } else if (d->state == CLOSING && bottom) {
        enter(d, CLOSED, now);
    }
}

int main(void)
{
    struct door d = {.state = CLOSED};

    for (uint32_t now = 0; now < 120000; now += 100) {
        /* the button at 1 s, the top at 13 s, but the bottom never reports */
        update(&d, now, now == 1000, now == 13000, false);
    }
    return 0;
}
