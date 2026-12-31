#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* ---- the border ---- */
int tank_litres(void);
void pump_switch(bool on);

/* ---- the program ---- */
static void pump_control(bool is_wanted)
{
    pump_switch(is_wanted && tank_litres() > 5);
}

/* ---- the fake ---- */
static struct {
    int litres;
    bool is_pump_on;
    int switched;               /* how often the pump was changed */
} world;

/* One second passes in the played world. */
static void world_second(void)
{
    if (world.is_pump_on && world.litres > 0) {
        world.litres--;
    }
}

int tank_litres(void)
{
    return world.litres;
}

/* Counts only real changes: on to off, or off to on. */
void pump_switch(bool on)
{
    if (on != world.is_pump_on) {
        world.switched++;
        world.is_pump_on = on;
    }
}

int main(void)
{
    world.litres = 20;
    for (int second = 0; second < 100; second++) {
        pump_control(true);
        world_second();
    }
    assert(world.litres == 5);
    assert(!world.is_pump_on);
    assert(world.switched == 2);

    world.litres = 0;
    world.is_pump_on = true;            /* somebody holds the switch */
    world_second();
    assert(world.litres == 0);
    printf("All tests passed.\n");
    return 0;
}
