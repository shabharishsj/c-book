#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"

/* The board on the PC. The input comes from stdin. Time stands still, except
   for lines that begin with a special character:
   +30      30 minutes pass
   =21.5    the thermometer shows 21.5 degrees from now on
   =broken  it does not answer any more
   !warmer  somebody presses this button briefly (or !colder)
   The program itself never sees these lines. */

enum { PRESS_MS = 150, BOUNCE_MS = 5 };

static char line[200];
static size_t place;
static uint32_t now;
static uint32_t waiting;                /* so many ms are still to pass */
static bool ended;

static int tenths = 180;
static bool thermometer_ok = true;
static int pressed = -1;                /* the button, or -1 */
static uint32_t pressed_at;

static unsigned char memory[MEMORY_SIZE];

void board_start(void)
{
    memset(memory, 0xFF, sizeof memory);
}

bool board_is_on(void)
{
    return !ended;
}

uint32_t board_ms(void)
{
    return now;
}

/* true: the line was for the board, and not for the program. */
static bool special_line(void)
{
    switch (line[0]) {
    case '+':
        waiting = (uint32_t)strtoul(line + 1, NULL, 10) * MINUTE_MS;
        return true;
    case '=':
        thermometer_ok = strncmp(line, "=broken", 7) != 0;
        if (thermometer_ok) {
            tenths = (int)(strtod(line + 1, NULL) * 10 + 0.5);
        }
        return true;
    case '!':
        pressed = line[1] == 'w' ? BUTTON_WARMER : BUTTON_COLDER;
        pressed_at = now;
        waiting = 2 * PRESS_MS;
        return true;
    default:
        return false;
    }
}

void board_sleep(void)
{
    if (waiting > 0) {
        waiting--;
        now++;
        return;
    }
    if (fgets(line, sizeof line, stdin) == NULL) {
        ended = true;
        return;
    }
    place = 0;
    if (special_line()) {
        line[0] = '\0';
    }
}

bool board_read(char *c)
{
    if (waiting > 0 || line[place] == '\0') {
        return false;
    }
    *c = line[place];
    place++;
    return true;
}

void board_write(char c)
{
    putchar(c);
}

void board_heating(bool on)
{
    (void)on;                           /* the messages are enough here */
}

/* Bounces at the beginning, as a real one does. */
bool board_button(enum board_button which)
{
    uint32_t since = now - pressed_at;

    if (pressed != (int)which || since >= PRESS_MS) {
        return false;
    }
    return since >= BOUNCE_MS || since % 2 == 1;
}

bool board_temperature(int *t)
{
    if (thermometer_ok) {
        *t = tenths;
    }
    return thermometer_ok;
}

bool board_memory_read(unsigned int from, void *data, size_t size)
{
    if (from + size > sizeof memory) {
        return false;
    }
    memcpy(data, memory + from, size);
    return true;
}

bool board_memory_write(unsigned int to, const void *data, size_t size)
{
    if (to + size > sizeof memory || to % MEMORY_PAGE + size > MEMORY_PAGE) {
        return false;
    }
    memcpy(memory + to, data, size);
    return true;
}

void board_restart(void)
{
}
