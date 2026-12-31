#include <string.h>

#include "check.h"
#include "fridge.h"
#include "outside-fake.h"

/* Lets some minutes pass. */
static void minutes(struct fridge *f, int count)
{
    for (int i = 0; i < count; i++) {
        outside.now_s += 60;
        fridge_tick(f);
    }
}

static void test_exactly_ten_minutes(void)
{
    struct fridge f = {0};

    outside_reset();
    outside.tenths = 81;
    minutes(&f, 10);                        /* 9 minutes since the first one */
    CHECK_INT(false, outside.siren);
    minutes(&f, 1);
    CHECK_INT(true, outside.siren);
    CHECK_INT(1, outside.messages);
    minutes(&f, 500);
    CHECK_INT(1, outside.messages);         /* not one every minute */
    outside.tenths = 50;
    minutes(&f, 1);
    CHECK_INT(false, outside.siren);
}

static void test_no_network(void)
{
    struct fridge f = {0};

    outside_reset();
    outside.tenths = 120;
    outside.is_network_down = true;
    minutes(&f, 30);
    CHECK_INT(true, outside.siren);         /* the siren does not wait for it */
    CHECK_INT(0, outside.messages);
    outside.is_network_down = false;
    minutes(&f, 30);
    CHECK_INT(1, outside.messages);
}

static void test_broken_sensor(void)
{
    struct fridge f = {0};

    outside_reset();
    outside.is_sensor_broken = true;
    minutes(&f, 2);
    CHECK_INT(false, outside.siren);        /* this can happen */
    minutes(&f, 1);
    CHECK_INT(true, outside.siren);
    CHECK_INT(0, strcmp(outside.last_message, "sensor broken"));
}

int main(void)
{
    test_exactly_ten_minutes();
    test_no_network();
    test_broken_sensor();
    return check_result("fridge");
}
