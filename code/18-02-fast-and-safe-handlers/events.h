#ifndef EVENTS_H
#define EVENTS_H

#include <stdbool.h>
#include <stdint.h>

enum event_kind { EVENT_BUTTON, EVENT_CHARACTER, EVENT_MEASURED };

struct event {
    enum event_kind kind;
    uint32_t value;
};

/* May be called from any handler. false: the queue is full, the event is lost. */
bool event_put(enum event_kind kind, uint32_t value);

/* Only from main. false: there is none. */
bool event_get(struct event *e);

/* So many were lost since the start. */
uint32_t event_lost(void);

#endif
