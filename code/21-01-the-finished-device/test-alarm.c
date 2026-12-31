#include "alarm.h"
#include "check.h"

#define O ALARM_OK
#define W ALARM_WAITING
#define L ALARM_LOUD
#define Q ALARM_QUIET
#define P ALARM_PAST

/* All 5 states with all 8 inputs. The columns count in binary:
   bad, time_over, acknowledged = 000, 001, 010 ... 111 */
static const enum alarm_state table[ALARM_STATES][8] = {
    /*                 good                | bad              */
    /*             -    ack  time both     | -  ack time both */
    [ALARM_OK]      = {O, O, O, O,           W, W, W, W},
    [ALARM_WAITING] = {O, O, O, O,           W, W, L, L},
    [ALARM_LOUD]    = {P, O, P, O,           L, Q, L, Q},
    [ALARM_QUIET]   = {O, O, O, O,           Q, Q, Q, Q},
    [ALARM_PAST]    = {P, O, P, O,           L, Q, L, Q},
};

static void test_table(void)
{
    for (int state = 0; state < ALARM_STATES; state++) {
        for (int i = 0; i < 8; i++) {
            struct alarm_input in = {
                .bad = (i & 4) != 0, .time_over = (i & 2) != 0, .acknowledged = (i & 1) != 0
            };

            CHECK_INT(table[state][i], alarm_next((enum alarm_state)state, in));
        }
    }
}

static void test_a_bad_night(void)
{
    struct alarm a = {.delay_ms = 600000, .since_ms = 5000};
    uint32_t t = 5000;

    CHECK_INT(true, alarm_update(&a, t, true, false));
    t += 599999;
    CHECK_INT(false, alarm_update(&a, t, true, false));
    CHECK_INT(false, alarm_siren(a.state));
    t += 1;
    CHECK_INT(true, alarm_update(&a, t, true, false));
    CHECK_INT(true, alarm_siren(a.state) && alarm_lamp(a.state));
    t += 1000;
    CHECK_INT(true, alarm_update(&a, t, true, true));       /* "ack" */
    CHECK_INT(true, !alarm_siren(a.state) && alarm_lamp(a.state));
    CHECK_INT(true, alarm_update(&a, t, false, false));
    CHECK_INT(false, alarm_lamp(a.state));
}

/* The clock in ms begins again at 0 after 49 days. */
static void test_overflow(void)
{
    struct alarm a = {.delay_ms = 1000};

    alarm_update(&a, UINT32_MAX - 499, true, false);
    CHECK_INT(false, alarm_update(&a, 499, true, false));
    CHECK_INT(true, alarm_update(&a, 500, true, false));
}

int main(void)
{
    test_table();
    test_a_bad_night();
    test_overflow();
    return check_result("alarm");
}
