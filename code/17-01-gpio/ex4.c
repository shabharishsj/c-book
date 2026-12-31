#include <stdio.h>
#include <stdlib.h>
#include "fake.h"
#include "gpio.h"
#include "reg.h"

enum { LAMPS = 8 };

static void show(void)
{
    for (unsigned int pin = 0; pin < LAMPS; pin++) {
        putchar(fake_level(pin) == 'H' ? '*' : '.');
    }
    putchar('\n');
}

int main(int argc, char *argv[])
{
    char *end = NULL;
    long steps = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int place = 0;
    int direction = 1;

    if (argc != 2 || end == argv[1] || *end != '\0' || steps < 1 || steps > 100) {
        fprintf(stderr, "Usage: ex4 STEPS\n");
        return 2;
    }
    fake_reset();
    reg_write(&fake_clock, 1);
    for (unsigned int pin = 0; pin < LAMPS; pin++) {
        gpio_output(&fake_port, pin, pin == 0);
    }
    for (long i = 0; i < steps; i++) {
        show();
        gpio_write(&fake_port, (unsigned int)place, false);
        if (place + direction < 0 || place + direction == LAMPS) {
            direction = -direction;
        }
        place += direction;
        gpio_write(&fake_port, (unsigned int)place, true);
    }
    return 0;
}
