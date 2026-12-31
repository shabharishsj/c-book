#include "check.h"
#include "device.h"
#include "history.h"
#include "ring.h"

static void test_history(void)
{
    struct history h = {0};

    for (int i = 0; i < HISTORY; i++) {
        history_add(&h, 100 + i);
    }
    CHECK_INT(HISTORY, history_count(&h));
    CHECK_INT(100, history_get(&h, 0));
    history_add(&h, 500);                       /* the oldest is overwritten */
    CHECK_INT(HISTORY, history_count(&h));
    CHECK_INT(101, history_get(&h, 0));
    CHECK_INT(500, history_summary(&h).highest);
}

/* Takes out all events, and counts those of one kind. */
static int count_events(struct thermostat *t, enum event_kind kind)
{
    struct event e;
    int count = 0;

    while (thermostat_next_event(t, &e)) {
        if (e.kind == kind) {
            count++;
        }
    }
    return count;
}

static void test_device(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    int outside = 0;

    thermostat_tick(&t);
    CHECK_INT(1, count_events(&t, EVENT_HEATING_ON));
    CHECK(t.heating);
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
        if (t.room < START_ROOM || t.room > START_TARGET + HYSTERESIS + WARMING) {
            outside++;
        }
    }
    CHECK_INT(0, outside);
    t.settings.mode = MODE_OFF;
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    CHECK_INT(COLDEST, t.room);
    CHECK(!t.heating);
}

/* Must hold for every THERMOSTAT_INTERVAL, not only for 10. */
static void test_interval(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    int stored = 0;

    for (int i = 0; i < 5 * INTERVAL; i++) {
        thermostat_tick(&t);
        if (count_events(&t, EVENT_READING) == 1) {
            stored++;
            CHECK_INT(0, t.elapsed % INTERVAL);
        }
    }
    CHECK_INT(5, stored);
    CHECK_INT(5, history_count(&t.history));
}

/* ---- new after the hunt ---- */

/* A history that is not full yet. */
static void test_summary_of_two(void)
{
    struct history h = {0};

    history_add(&h, 180);
    history_add(&h, 201);

    struct summary s = history_summary(&h);

    CHECK_INT(180, s.lowest);
    CHECK_INT(201, s.highest);
    CHECK_INT(191, s.average);                  /* 190.5, rounded up */
}

/* Heating may start only below the lower limit, in every mode. */
static void test_frost_keeps_distance(void)
{
    struct thermostat t = {.settings = {.mode = MODE_FROST}, .room = START_ROOM};
    int starts = 0;
    int too_early = 0;

    for (int i = 0; i < 1000; i++) {
        int before = t.room;

        thermostat_tick(&t);
        if (count_events(&t, EVENT_HEATING_ON) == 1) {
            starts++;
            if (before >= FROST_TARGET - HYSTERESIS) {
                too_early++;
            }
        }
    }
    CHECK(starts > 0);
    CHECK_INT(0, too_early);
}

/* ---- new in version 9 ---- */

enum { SMALL = 4 };

/* The counters begin shortly before they wrap around. */
static void test_ring(void)
{
    struct ring r = {.in = 0u - 2u, .out = 0u - 2u};
    int items[SMALL] = {0};
    unsigned int place = 0;

    for (int i = 1; i <= SMALL; i++) {
        CHECK(ring_put(&r, SMALL, &place));
        items[place] = i;
    }
    CHECK_INT(SMALL, (int)ring_count(&r));
    CHECK(!ring_put(&r, SMALL, &place));                /* full */
    CHECK_INT(1, (int)r.lost);
    items[ring_put_over(&r, SMALL)] = 5;                /* the 1 is given up */
    CHECK_INT(2, items[ring_place(&r, SMALL, 0)]);
    CHECK_INT(5, items[ring_place(&r, SMALL, SMALL - 1)]);
    for (int i = 2; i <= 5; i++) {
        CHECK(ring_take(&r, SMALL, &place));
        CHECK_INT(i, items[place]);
    }
    CHECK(!ring_take(&r, SMALL, &place));               /* empty */
}

/* If nobody takes the events out, the oldest ones are kept, the others counted. */
static void test_events_are_counted(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    struct event e = {0};

    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    CHECK(t.events_ring.lost > 0);
    CHECK_INT(EVENTS, (int)ring_count(&t.events_ring));
    CHECK(thermostat_next_event(&t, &e));
    CHECK_INT(EVENT_HEATING_ON, (int)e.kind);
    CHECK_INT(1, e.minute);
    CHECK_INT(START_ROOM, e.room);
}

int main(void)
{
    test_ring();
    test_events_are_counted();
    test_history();
    test_device();
    test_interval();
    test_summary_of_two();
    test_frost_keeps_distance();
    return check_result("control");
}
