#include <assert.h>
#include <stdio.h>
#include "heater.h"

/* All 6 x 16 combinations of state and input. */
static void test_all_transitions(void)
{
    for (enum heater_state s = HEATER_OFF; s < HEATER_STATES; s++) {
        for (unsigned int bits = 0; bits < 16; bits++) {
            struct heater_input in = {
                .wanted = bits & 1u, .flame = bits & 2u,
                .time_over = bits & 4u, .last_attempt = bits & 8u
            };
            enum heater_state next = heater_next(s, in);
            struct heater_output out = heater_output(next);

            assert(next < HEATER_STATES);
            /* 1. No heat wanted: no gas. */
            assert(in.wanted || !out.valve);
            /* 2. Gas and spark only after purging. */
            assert(next != HEATER_IGNITION || s == HEATER_IGNITION
                   || (s == HEATER_PURGE && in.time_over));
            /* 3. Without a flame, gas flows only during an ignition. */
            assert(in.flame || !out.valve || next == HEATER_IGNITION);
            /* 4. A flame that should not be there locks. */
            assert(!in.flame || (s != HEATER_OFF && s != HEATER_PURGE)
                   || next == HEATER_LOCKED);
            /* 5. Only a person unlocks. */
            assert(s != HEATER_LOCKED || next == HEATER_LOCKED);
            /* 6. Gas never without the fan. */
            assert(!out.valve || out.fan);
        }
    }
}

static struct heater new_heater(void)
{
    return (struct heater){
        .limits = {[HEATER_PURGE] = 50, [HEATER_IGNITION] = 40, [HEATER_COOLDOWN] = 200}
    };
}

/* How long does gas flow if it never ignites? */
static void test_no_flame(void)
{
    struct heater h = new_heater();
    int gas = 0;

    for (uint32_t now = 0; now < 10000; now++) {
        heater_update(&h, now, true, false);
        gas += heater_output(h.state).valve;
    }
    assert(h.state == HEATER_LOCKED);
    assert(gas == 3 * 40);
    heater_unlock(&h, 10000);
    assert(h.state == HEATER_OFF && h.attempts == 0);
}

static void test_normal_day(void)
{
    struct heater h = new_heater();
    uint32_t now = 0u - 60;                     /* overflows during purging */

    assert(heater_update(&h, now, true, false) && h.state == HEATER_PURGE);
    assert(!heater_update(&h, now + 49, true, false));
    assert(heater_update(&h, now + 50, true, false) && h.state == HEATER_IGNITION);
    assert(heater_update(&h, now + 60, true, true) && h.state == HEATER_BURNING);
    assert(!heater_update(&h, now + 100000, true, true));       /* no limit here */
    assert(heater_update(&h, now + 100001, false, true) && h.state == HEATER_COOLDOWN);
    assert(!heater_update(&h, now + 100002, true, false));      /* first cool down */
    assert(heater_update(&h, now + 100201, true, false) && h.state == HEATER_OFF);
}

int main(void)
{
    test_all_transitions();
    test_no_flame();
    test_normal_day();
    printf("the burner is safe\n");
    return 0;
}
