#include <stdbool.h>

#include "check.h"

/* Everything that reads a value looks like this. */
typedef bool read_function(void *context, int *value);

/* Tries it up to three times. */
static bool read_patiently(read_function *read, void *context, int *value)
{
    for (int i = 0; i < 3; i++) {
        if (read(context, value)) {
            return true;
        }
    }
    return false;
}

/* A sensor for the test: fails a certain number of times, and then
   delivers 215, so 21.5 degrees. */
struct fake_sensor {
    int failures_left;
    int calls;
};

static bool fake_read(void *context, int *value)
{
    struct fake_sensor *fake = context;

    fake->calls++;
    if (fake->failures_left > 0) {
        fake->failures_left--;
        return false;
    }
    *value = 215;
    return true;
}

int main(void)
{
    struct fake_sensor good = {.failures_left = 0};
    struct fake_sensor shaky = {.failures_left = 2};
    struct fake_sensor dead = {.failures_left = 99};
    int value = 0;

    CHECK(read_patiently(fake_read, &good, &value));
    CHECK_INT(1, good.calls);

    value = 0;                          /* not still from the last test */
    CHECK(read_patiently(fake_read, &shaky, &value));
    CHECK_INT(3, shaky.calls);
    CHECK_INT(215, value);

    CHECK(!read_patiently(fake_read, &dead, &value));
    CHECK_INT(3, dead.calls);
    return check_result("retry");
}
