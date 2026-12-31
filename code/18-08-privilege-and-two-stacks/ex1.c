#include <stdbool.h>
#include <stdio.h>

static bool handler_mode;
static bool unprivileged;                       /* bit 0 of CONTROL */

static bool may(void)
{
    return handler_mode || !unprivileged;
}

static void set_control(bool bit)
{
    if (may()) {
        unprivileged = bit;
    }
}

static void core_register(const char *who)
{
    printf("%s: %s\n", who, may() ? "ok" : "fault");
}

int main(void)
{
    core_register("start");
    set_control(true);
    core_register("guest");
    set_control(false);
    core_register("guest again");
    handler_mode = true;
    core_register("handler");
    set_control(false);
    handler_mode = false;
    core_register("after the handler");
    return 0;
}
