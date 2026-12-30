#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "device.h"
#include "history.h"

static void test_history(void)
{
    struct history h = {0};

    for (int i = 0; i < HISTORY; i++) {
        history_add(&h, 100 + i);
    }
    assert(history_count(&h) == HISTORY && history_get(&h, 0) == 100);
    history_add(&h, 500);                       /* the oldest is overwritten */
    assert(history_count(&h) == HISTORY && history_get(&h, 0) == 101);
    assert(history_summary(&h).highest == 500);
}

static void test_device(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};

    assert(thermostat_tick(&t) == EVENT_SWITCHED && t.heating);
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
        assert(t.room >= START_ROOM && t.room <= START_TARGET + HYSTERESIS + WARMING);
    }
    t.settings.mode = MODE_OFF;
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    assert(t.room == COLDEST && !t.heating);
}

/* Must hold for every THERMOSTAT_INTERVAL, not only for 10. */
static void test_interval(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    int stored = 0;

    for (int i = 0; i < 5 * INTERVAL; i++) {
        if (thermostat_tick(&t) & EVENT_STORED) {
            stored++;
            assert(t.elapsed % INTERVAL == 0);
        }
    }
    assert(stored == 5 && history_count(&t.history) == 5);
}

int main(void)
{
    test_history();
    test_device();
    test_interval();
    printf("control: all tests passed\n");
    return 0;
}
