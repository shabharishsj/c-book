#include <stdio.h>
#include "pins.h"

struct button {
    int pin;
    bool active_low;            /* true: connects to ground */
};

static void button_init(struct port *p, const struct button *b)
{
    /* TODO */
    (void)p;
    (void)b;
}

static bool button_pressed(const struct port *p, const struct button *b, enum outside o)
{
    /* TODO */
    return read_pin(p, b->pin, o);
}

int main(void)
{
    struct port p = {.mode = 0x5555, .pull = 0xAAAA};       /* some old settings */
    const struct button left = {2, true};
    const struct button right = {5, false};

    button_init(&p, &left);
    button_init(&p, &right);
    printf("%d %d\n", button_pressed(&p, &left, NOTHING),
           button_pressed(&p, &left, TO_GROUND));
    printf("%d %d\n", button_pressed(&p, &right, NOTHING),
           button_pressed(&p, &right, TO_SUPPLY));
    printf("0x%04X 0x%04X\n", (unsigned)p.mode, (unsigned)p.pull);
    return 0;
}
