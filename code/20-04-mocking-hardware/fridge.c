#include "fridge.h"

#include "outside.h"

/* Should there be an alarm now? */
static bool is_bad(struct fridge *f, uint32_t now)
{
    int tenths = 0;

    if (!outside_read(&tenths)) {
        f->failures++;
        return f->is_alarm || f->failures >= SENSOR_FAILURES;   /* never ends an alarm */
    }
    f->failures = 0;
    if (tenths <= TOO_WARM_TENTHS) {
        f->is_warm = false;
        return false;
    }
    if (!f->is_warm) {
        f->is_warm = true;
        f->warm_since_s = now;
    }
    return now - f->warm_since_s >= ALARM_AFTER_S;
}

void fridge_tick(struct fridge *f)
{
    uint32_t now = outside_now_s();
    bool was_alarm = f->is_alarm;

    f->is_alarm = is_bad(f, now);
    if (f->is_alarm != was_alarm) {
        outside_siren(f->is_alarm);
    }
    if (f->is_alarm && !was_alarm) {        /* one message for each alarm */
        f->is_message_waiting = true;
        f->message_at_s = now;
    }
    if (f->is_message_waiting && now >= f->message_at_s) {
        if (outside_message(f->failures > 0 ? "sensor broken" : "too warm")) {
            f->is_message_waiting = false;
        } else {
            f->message_at_s = now + MESSAGE_AGAIN_S;
        }
    }
}
