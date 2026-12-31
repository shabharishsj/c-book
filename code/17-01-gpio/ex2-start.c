#include <stdio.h>
#include "fake.h"
#include "gpio.h"
#include "reg.h"

enum { LAMP = 7, BUTTON = 0 };

static void setup(struct gpio *port)
{
    /* TODO */
    (void)port;
}

static void lamp_set(struct gpio *port, bool on)
{
    /* TODO */
    (void)port;
    (void)on;
}

static bool button_is_pressed(struct gpio *port)
{
    /* TODO */
    (void)port;
    return false;
}

int main(void)
{
    fake_reset();
    reg_write(&fake_clock, 1);
    setup(&fake_port);
    printf("lamp %c, flashed: %s\n", fake_level(LAMP), fake_was(LAMP, 'L') ? "yes" : "no");
    printf("pressed: %d\n", button_is_pressed(&fake_port));
    fake_connect(BUTTON, LOW);
    printf("pressed: %d\n", button_is_pressed(&fake_port));
    lamp_set(&fake_port, button_is_pressed(&fake_port));
    printf("lamp %c\n", fake_level(LAMP));
    return 0;
}
