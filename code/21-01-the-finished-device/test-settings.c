#include "board-fake.h"
#include "check.h"
#include "settings.h"

static void test_normal(void)
{
    fake_reset();
    CHECK_INT(UPPER_NORMAL, settings_load());       /* a new device */
    for (int upper = UPPER_MIN; upper <= UPPER_MAX; upper++) {
        CHECK_INT(true, settings_save(upper));
        CHECK_INT(upper, settings_load());
    }
}

/* After each failure: does it say the truth? */
static void test_failures(void)
{
    for (int call = 1; call <= 3; call++) {
        fake_reset();
        settings_save(60);
        settings_save(70);
        fake.memory_calls = 0;
        fake.memory_fails_at = call;
        CHECK_INT(false, settings_save(60));
        fake.memory_fails_at = 0;
        CHECK_INT(70, settings_load());
        CHECK_INT(true, settings_save(60));         /* the second attempt */
        CHECK_INT(60, settings_load());
    }
}

/* The power fails while writing: only the first bytes arrive. */
static void test_power_failure(void)
{
    for (int bytes = 1; bytes <= MEMORY_PAGE; bytes++) {
        fake_reset();
        settings_save(60);
        settings_save(70);
        fake.writes_only = bytes;
        settings_save(90);
        CHECK_INT(bytes == MEMORY_PAGE ? 90 : 70, settings_load());
    }
}

int main(void)
{
    test_normal();
    test_failures();
    test_power_failure();
    return check_result("settings");
}
