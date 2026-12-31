#include "say.h"

/* A project may write its own on_error. */
__attribute__((weak)) void on_error(void)
{
    say("default: nothing happens\n");
}

void test_sensor(void)
{
    on_error();
}
