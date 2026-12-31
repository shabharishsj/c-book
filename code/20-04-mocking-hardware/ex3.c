#include <stdbool.h>
#include <stdio.h>

/* the played world */
static bool is_open;
static bool is_person_there;
static int closed_count;

static void motor_close(void)
{
    is_open = false;
    closed_count++;
}

/* the program: right as it is */
static int open_ticks;

static void door_tick(void)
{
    if (!is_open || is_person_there) {
        open_ticks = 0;
        return;
    }
    open_ticks++;
    if (open_ticks == 3) {
        motor_close();
        open_ticks = 0;
    }
}

static void reset(void)
{
    is_open = true;
    is_person_there = false;
    closed_count = 0;
    open_ticks = 0;             /* the program has a memory, too */
}

static void ticks(int count)
{
    for (int i = 0; i < count; i++) {
        door_tick();
    }
}

static void report(const char *name, bool ok)
{
    printf("%s: %s\n", name, ok ? "ok" : "FAILED");
}

int main(void)
{
    reset();
    ticks(3);
    report("closes after 3", !is_open && closed_count == 1);

    reset();
    is_open = false;
    ticks(10);
    report("stays closed", closed_count == 0);

    reset();
    is_person_there = true;
    ticks(10);
    report("person in the way", is_open && closed_count == 0);
    return 0;
}
