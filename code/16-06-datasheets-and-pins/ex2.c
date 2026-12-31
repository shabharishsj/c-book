#include <stdio.h>
#include "pins.h"

struct button {
    int pin;
    bool active_low;            /* true: connects to ground */
};

static void button_init(struct port *p, const struct button *b)
{
    p->pull = with_pin(p->pull, b->pin, b->active_low ? PULL_UP : PULL_DOWN);
    p->mode = with_pin(p->mode, b->pin, MODE_INPUT);
}

static bool button_pressed(const struct port *p, const struct button *b, enum outside o)
{
    return read_pin(p, b->pin, o) == (b->active_low ? 0 : 1);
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
