#include "critical.h"
#include "events.h"

enum { SIZE = 8 };                              /* a power of two */

static struct event ring[SIZE];
static uint32_t in;                             /* all only with locked interrupts */
static uint32_t out;
static uint32_t lost;

bool event_put(enum event_kind kind, uint32_t value)
{
    uint32_t state = critical_begin();
    bool ok = in - out < SIZE;

    if (ok) {
        ring[in % SIZE] = (struct event){.kind = kind, .value = value};
        in++;
    } else {
        lost++;
    }
    critical_end(state);
    return ok;
}

bool event_get(struct event *e)
{
    uint32_t state = critical_begin();
    bool any = in != out;

    if (any) {
        *e = ring[out % SIZE];
        out++;
    }
    critical_end(state);
    return any;
}

uint32_t event_lost(void)
{
    uint32_t state = critical_begin();
    uint32_t n = lost;

    critical_end(state);
    return n;
}
