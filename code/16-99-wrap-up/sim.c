#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"

/* The board on the PC. The input comes from stdin. Time stands still, until a
   line such as +30 lets 30 minutes pass. */

static char line[200];
static size_t place;
static uint32_t now;
static uint32_t waiting;                /* so many ms are still to pass */
static bool ended;

static unsigned char kept[KEEP_MOST];
static size_t kept_size;

void board_start(void)
{
}

bool board_is_on(void)
{
    return !ended;
}

uint32_t board_ms(void)
{
    return now;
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
    if (line[0] == '+') {
        waiting = (uint32_t)strtoul(line + 1, NULL, 10) * MINUTE_MS;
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

void board_keep(const void *data, size_t size)
{
    if (size <= sizeof kept) {
        memcpy(kept, data, size);
        kept_size = size;
    }
}

bool board_kept(void *data, size_t size)
{
    if (size != kept_size) {
        return false;
    }
    memcpy(data, kept, size);
    return true;
}

void board_restart(void)
{
}
