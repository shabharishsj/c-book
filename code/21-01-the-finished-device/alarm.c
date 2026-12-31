#include "alarm.h"

enum alarm_state alarm_next(enum alarm_state state, struct alarm_input in)
{
    switch (state) {
    case ALARM_OK:
        return in.bad ? ALARM_WAITING : ALARM_OK;
    case ALARM_WAITING:
        return !in.bad        ? ALARM_OK
               : in.time_over ? ALARM_LOUD
                              : ALARM_WAITING;
    case ALARM_LOUD:
        return in.acknowledged ? (in.bad ? ALARM_QUIET : ALARM_OK)
               : in.bad        ? ALARM_LOUD
                               : ALARM_PAST;
    case ALARM_QUIET:
        return in.bad ? ALARM_QUIET : ALARM_OK;
    case ALARM_PAST:
        return in.acknowledged ? (in.bad ? ALARM_QUIET : ALARM_OK)
               : in.bad        ? ALARM_LOUD         /* it happens again: no waiting */
                               : ALARM_PAST;
    case ALARM_STATES:
        break;
    }
    return ALARM_LOUD;                              /* a broken value: make noise */
}

bool alarm_update(struct alarm *a, uint32_t now_ms, bool bad, bool acknowledged)
{
    enum alarm_state next = alarm_next(a->state, (struct alarm_input){
        .bad = bad,
        .time_over = now_ms - a->since_ms >= a->delay_ms,
        .acknowledged = acknowledged
    });

    if (next == a->state) {
        return false;
    }
    a->state = next;
    a->since_ms = now_ms;
    return true;
}

bool alarm_siren(enum alarm_state state)
{
    return state == ALARM_LOUD;
}

bool alarm_lamp(enum alarm_state state)
{
    return state == ALARM_LOUD || state == ALARM_QUIET || state == ALARM_PAST;
}

const char *alarm_name(enum alarm_state state)
{
    static const char *const names[ALARM_STATES] = {
        "ok", "waiting", "ALARM", "quiet", "it was wrong"
    };

    return state < ALARM_STATES ? names[state] : "?";
}
