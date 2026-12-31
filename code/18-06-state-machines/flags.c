#include <stdbool.h>
#include <stdio.h>

static bool moving;
static bool up;
static bool stopped;
static bool open;

static void button(void)
{
    if (moving) {
        moving = false;
        stopped = true;
    } else if (open || !stopped) {
        up = !open;
        moving = true;
    } else {
        up = !up;
        moving = true;
    }
}

static void top_reached(void)
{
    moving = false;
    open = true;
}

static void bottom_reached(void)
{
    moving = false;
    open = false;
}

static void show(const char *what)
{
    printf("%-15s %s\n", what, !moving ? "stands still" : up ? "goes up" : "goes down");
}

int main(void)
{
    static void (*const story[])(void) = {
        button, button, button, button, button, top_reached, button, button, button,
        bottom_reached
    };

    for (size_t i = 0; i < sizeof story / sizeof story[0]; i++) {
        story[i]();
        show(story[i] == button ? "button" : story[i] == top_reached ? "top reached"
                                                                     : "bottom reached");
    }
    return 0;
}
