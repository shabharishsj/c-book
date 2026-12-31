#include <stdbool.h>
#include <stdio.h>

#define TRIES 3

struct garden {
    int sand;               /* so many tries fail (only for this example) */
    bool valve_open;
    bool pump_on;
};

static bool valve_close(struct garden *g)
{
    if (g->sand > 0) {
        g->sand--;          /* each try moves a little sand away */
        return false;
    }
    g->valve_open = false;
    return true;
}

/* Afterwards, no water flows, whatever happens. */
static void stop_water(struct garden *g)
{
    for (int i = 1; i <= TRIES; i++) {
        if (valve_close(g)) {
            printf("  closed at try %d\n", i);
            return;
        }
    }
    g->pump_on = false;
    printf("  valve stuck: pump off, red light on\n");
}

int main(void)
{
    const int sand[] = {0, 2, 9};

    for (int i = 0; i < 3; i++) {
        struct garden g = {.sand = sand[i], .valve_open = true, .pump_on = true};

        printf("sand %d\n", sand[i]);
        stop_water(&g);
        printf("  water flows: %s\n", g.valve_open && g.pump_on ? "yes" : "no");
    }
    return 0;
}
