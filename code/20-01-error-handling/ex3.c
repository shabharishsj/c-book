#include <stdbool.h>
#include <stdio.h>

enum status { STATUS_OK, STATUS_HARDWARE };

static int calls;
static int fail_at;
static int on;

static bool switch_on(void)
{
    calls++;
    if (calls == fail_at) {
        return false;
    }
    on++;
    return true;
}

static void switch_off(void)
{
    on--;
}

static enum status radio_start(void)
{
    if (!switch_on()) {                 /* power */
        return STATUS_HARDWARE;
    }
    if (!switch_on()) {                 /* antenna */
        goto power_off;
    }
    if (!switch_on()) {                 /* channel */
        goto antenna_off;
    }
    return STATUS_OK;

antenna_off:
    switch_off();
power_off:
    switch_off();
    return STATUS_HARDWARE;
}

int main(void)
{
    for (fail_at = 1; fail_at <= 4; fail_at++) {
        calls = 0;
        on = 0;

        enum status status = radio_start();

        printf("fail %d: %s, on: %d\n", fail_at,
               status == STATUS_OK ? "ok" : "the hardware does not answer", on);
    }
    return 0;
}
