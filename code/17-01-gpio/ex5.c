#include <stdio.h>
#include <string.h>
#include "fake.h"
#include "gpio.h"
#include "reg.h"

enum { ROWS = 4, COLUMNS = 3, ROW0 = 0, COLUMN0 = 4 };

static const char keys[ROWS][COLUMNS] = {
    {'1', '2', '3'}, {'4', '5', '6'}, {'7', '8', '9'}, {'*', '0', '#'}
};

static char pressed[20];

/* Connects the columns as the pressed keys would do it. */
static void play_keypad(void)
{
    for (unsigned int c = 0; c < COLUMNS; c++) {
        fake_connect(COLUMN0 + c, OPEN);
        for (unsigned int r = 0; r < ROWS; r++) {
            if (strchr(pressed, keys[r][c]) != NULL && fake_level(ROW0 + r) == 'L') {
                fake_connect(COLUMN0 + c, LOW);
            }
        }
    }
}

static void setup(void)
{
    fake_reset();
    reg_write(&fake_clock, 1);
    for (unsigned int r = 0; r < ROWS; r++) {
        gpio_output(&fake_port, ROW0 + r, true);
    }
    for (unsigned int c = 0; c < COLUMNS; c++) {
        gpio_input(&fake_port, COLUMN0 + c, PULL_UP);
    }
}

/* The pressed key, '\0' for none, '?' for several. */
static char scan(void)
{
    char found = '\0';

    for (unsigned int r = 0; r < ROWS; r++) {
        gpio_write(&fake_port, ROW0 + r, false);
        play_keypad();
        for (unsigned int c = 0; c < COLUMNS; c++) {
            if (!gpio_read(&fake_port, COLUMN0 + c)) {
                found = found == '\0' ? keys[r][c] : '?';
            }
        }
        gpio_write(&fake_port, ROW0 + r, true);
    }
    return found;
}

int main(void)
{
    setup();
    while (fgets(pressed, sizeof pressed, stdin) != NULL) {
        pressed[strcspn(pressed, "\n")] = '\0';

        char key = scan();

        if (key == '\0') {
            printf("none\n");
        } else if (key == '?') {
            printf("several\n");
        } else {
            printf("key %c\n", key);
        }
    }
    return 0;
}
