#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"
#include "sim.h"

/* The board on the PC. The input comes from stdin. Time stands still, except
   for lines that begin with a special character:
   +30      30 minutes pass
   =21.5    the thermometer shows 21.5 degrees from now on
   =broken  it does not answer any more
   =noflame the burner does not ignite any more (=flame: it does)
   !warmer  somebody presses this button briefly (or !colder)
   The program itself never sees these lines. */

enum { PRESS_MS = 150, BOUNCE_MS = 5, FLAME_MS = 20 };

static char line[200];
static size_t place;
static uint32_t now;
static uint32_t waiting;                /* so many ms are still to pass */
static bool ended;
static bool restarted;

static int tenths = 180;
static bool thermometer_ok = true;
static bool gas;                        /* the valve is open */
static bool burns;
static bool flame_ok = true;
static uint32_t gas_since;

static int pressed = -1;                /* the button, or -1 */
static uint32_t pressed_at;

static unsigned char memory[MEMORY_SIZE];

struct board_past board_start(void)
{
    static bool before;                 /* it was already running */

    if (!before) {
        memset(memory, 0xFF, sizeof memory);
        before = true;
        return (struct board_past){.cause = CAUSE_POWER};
    }
    restarted = false;
    return (struct board_past){.cause = CAUSE_COMMAND};
}

bool sim_is_on(void)
{
    return !ended;
}

bool sim_has_restarted(void)
{
    return restarted;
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
        if (strcmp(line, "=flame\n") == 0 || strcmp(line, "=noflame\n") == 0) {
            flame_ok = line[1] == 'f';
            return true;
        }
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

void sim_sleep(void)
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

bool sim_read(char *c)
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

void board_burner(bool fan, bool valve, bool spark)
{
    (void)fan;                          /* the messages are enough here */
    if (valve && !gas) {
        gas_since = now;
    }
    gas = valve;
    burns = burns && valve;
    burns = burns || (spark && flame_ok);
}

/* It takes a moment until the sensor sees the flame. */
bool board_flame(void)
{
    burns = burns && flame_ok;
    return burns && gas && now - gas_since >= FLAME_MS;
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

void board_echo(char c)
{
    (void)c;                            /* the terminal does it */
}

bool board_task(int i, const char **name, unsigned int *words_left)
{
    (void)i;
    (void)name;
    (void)words_left;
    return false;
}

void board_restart(void)
{
    restarted = true;
}
