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
    enum status status = STATUS_OK;

    if (!switch_on()) {                 /* power */
        return status;
    }
    if (!switch_on()) {                 /* antenna */
        goto antenna_off;
    }
    if (!switch_on()) {                 /* channel */
        goto antenna_off;
    }

antenna_off:
    switch_off();
    switch_off();                       /* power */
    return status;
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
