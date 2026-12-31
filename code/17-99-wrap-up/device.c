#include <assert.h>
#include "device.h"

/* Should the heating be on now? Between the limits, nothing changes. */
static bool decide(int room, int target, bool heating)
{
    if (room < target - HYSTERESIS) {
        return true;
    }
    if (room > target + HYSTERESIS) {
        return false;
    }
    return heating;
}

/* The temperature of the room one minute later. */
static int next_room(int room, bool heating)
{
    int next = heating ? room + WARMING : room - COOLING;

    return next < COLDEST ? COLDEST : next;
}

static bool wants_heat(const struct thermostat *t)
{
    switch (t->settings.mode) {
    case MODE_AUTO:
        return decide(t->room, t->settings.target, t->heating);
    case MODE_FROST:
        return decide(t->room, FROST_TARGET, t->heating);
    case MODE_OFF:
    case MODE_COUNT:
        return false;
    }
    return false;
}

static void report_event(struct thermostat *t, enum event_kind kind)
{
    unsigned int place = 0;

    if (ring_put(&t->events_ring, EVENTS, &place)) {
        t->events[place] = (struct event){
            .kind = kind, .minute = t->elapsed, .room = t->room
        };
    }
}

/* Decides, and counts the minutes. */
static void control(struct thermostat *t)
{
    bool wanted = wants_heat(t);

    t->elapsed++;
    if (wanted != t->heating) {
        t->heating = wanted;
        report_event(t, wanted ? EVENT_HEATING_ON : EVENT_HEATING_OFF);
    }
    if (t->heating) {
        t->minutes_on++;
    }
}

static void record(struct thermostat *t)
{
    if (t->elapsed % INTERVAL == 0) {
        history_add(&t->history, t->room);
        report_event(t, EVENT_READING);
    }
}

void thermostat_tick(struct thermostat *t)
{
    control(t);
    t->room = next_room(t->room, t->heating);
    record(t);
}

void thermostat_step(struct thermostat *t, int room)
{
    t->room = room;
    control(t);
    record(t);
}

bool thermostat_next_event(struct thermostat *t, struct event *e)
{
    unsigned int place = 0;

    if (!ring_take(&t->events_ring, EVENTS, &place)) {
        return false;
    }
    *e = t->events[place];
    return true;
}

bool settings_set_target(struct settings *s, double degrees)
{
    if (!(degrees >= TARGET_MIN / 10.0 && degrees <= TARGET_MAX / 10.0)) {
        return false;                           /* also for NaN */
    }
    s->target = (int)(degrees * 10.0 + 0.5);
    return true;
}

const char *mode_name(enum mode mode)
{
    static const char *const names[MODE_COUNT] = {
        [MODE_AUTO] = "auto",
        [MODE_FROST] = "frost",
        [MODE_OFF] = "off"
    };

    assert(mode < MODE_COUNT);
    return names[mode];
}
