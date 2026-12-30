#include "check.h"
#include "device.h"
#include "history.h"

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

static void test_device(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    int outside = 0;

    CHECK_INT(EVENT_SWITCHED, thermostat_tick(&t));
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
        if (thermostat_tick(&t) & EVENT_STORED) {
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

        if ((thermostat_tick(&t) & EVENT_SWITCHED) && t.heating) {
            starts++;
            if (before >= FROST_TARGET - HYSTERESIS) {
                too_early++;
            }
        }
    }
    CHECK(starts > 0);
    CHECK_INT(0, too_early);
}

int main(void)
{
    test_history();
    test_device();
    test_interval();
    test_summary_of_two();
    test_frost_keeps_distance();
    return check_result("control");
}
