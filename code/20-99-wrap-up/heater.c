#include "heater.h"

enum heater_state heater_next(enum heater_state state, struct heater_input in)
{
    switch (state) {
    case HEATER_OFF:
        return in.flame    ? HEATER_LOCKED      /* a flame without gas? */
               : in.wanted ? HEATER_PURGE
                           : HEATER_OFF;
    case HEATER_PURGE:
        return in.flame       ? HEATER_LOCKED
               : !in.wanted   ? HEATER_OFF
               : in.time_over ? HEATER_IGNITION
                              : HEATER_PURGE;
    case HEATER_IGNITION:
        if (!in.wanted) {
            return HEATER_COOLDOWN;
        }
        if (in.flame) {
            return HEATER_BURNING;
        }
        if (!in.time_over) {
            return HEATER_IGNITION;
        }
        return in.last_attempt ? HEATER_LOCKED : HEATER_PURGE;
    case HEATER_BURNING:
        if (!in.wanted) {
            return HEATER_COOLDOWN;
        }
        if (in.flame) {
            return HEATER_BURNING;
        }
        return in.last_attempt ? HEATER_LOCKED : HEATER_PURGE;
    case HEATER_COOLDOWN:
        return in.time_over ? HEATER_OFF : HEATER_COOLDOWN;
    case HEATER_LOCKED:
    case HEATER_STATES:
        break;
    }
    return HEATER_LOCKED;                       /* also for a broken value */
}

struct heater_output heater_output(enum heater_state state)
{
    static const struct heater_output outputs[HEATER_STATES] = {
        [HEATER_OFF] = {.fan = false},
        [HEATER_PURGE] = {.fan = true},
        [HEATER_IGNITION] = {.fan = true, .valve = true, .spark = true},
        [HEATER_BURNING] = {.fan = true, .valve = true},
        [HEATER_COOLDOWN] = {.fan = true},
        [HEATER_LOCKED] = {.fan = false}
    };

    return outputs[state < HEATER_STATES ? state : HEATER_LOCKED];
}

const char *heater_name(enum heater_state state)
{
    static const char *const names[HEATER_STATES] = {
        "off", "purging", "ignition", "burning", "cooling down", "LOCKED"
    };

    return state < HEATER_STATES ? names[state] : "?";
}

/* The only place that changes the state. */
static void enter(struct heater *h, enum heater_state next, uint32_t now)
{
    h->state = next;
    h->since = now;
    if (next == HEATER_IGNITION) {
        h->attempts++;
    } else if (next == HEATER_OFF || next == HEATER_COOLDOWN) {
        h->attempts = 0;
    }
}

bool heater_update(struct heater *h, uint32_t now, bool wanted, bool flame)
{
    uint32_t limit = h->state < HEATER_STATES ? h->limits[h->state] : 0;
    enum heater_state next = heater_next(h->state, (struct heater_input){
        .wanted = wanted,
        .flame = flame,
        .time_over = limit != 0 && now - h->since >= limit,
        .last_attempt = h->attempts >= HEATER_ATTEMPTS
    });

    if (next == h->state) {
        return false;
    }
    enter(h, next, now);
    return true;
}

void heater_unlock(struct heater *h, uint32_t now)
{
    if (h->state == HEATER_LOCKED) {
        enter(h, HEATER_OFF, now);
    }
}
