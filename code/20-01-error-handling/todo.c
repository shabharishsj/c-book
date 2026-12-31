/* BROKEN - do not copy */
#include <stdbool.h>
#include <stdio.h>

static bool valve_is_open = true;

/* Returns false if the valve does not move. */
static bool valve_close(void)
{
    return false;                       /* today, there is sand in it */
}

int main(void)
{
    int litres = 0;

    if (!valve_close()) {
        printf("log: the valve does not close\n");      /* TODO */
    }
    printf("20:00 watering finished\n");

    for (int hour = 20; hour < 30; hour++) {            /* until 6:00 */
        if (valve_is_open) {
            litres += 600;
        }
    }
    printf("06:00 used during the night: %d litres\n", litres);
    return 0;
}
