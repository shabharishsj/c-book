#include <stdbool.h>
#include <stdio.h>

/* ---- the driver: knows nothing about thermostats ---- */

struct button {
    bool down;
    void (*on_press)(void *context);
    void *context;
};

static void button_update(struct button *b, bool level)
{
    if (level && !b->down && b->on_press != NULL) {
        b->on_press(b->context);
    }
    b->down = level;
}

/* ---- the application: knows the driver ---- */

struct thermostat {
    int target;                                 /* in tenths */
};

static void warmer(void *context)
{
    struct thermostat *t = context;

    t->target += 5;
    printf("target %d.%d\n", t->target / 10, t->target % 10);
}

int main(void)
{
    struct thermostat kitchen = {.target = 200};
    struct button b = {.on_press = warmer, .context = &kitchen};

    for (const char *level = "0011100110"; *level != '\0'; level++) {
        button_update(&b, *level == '1');
    }
    return 0;
}
