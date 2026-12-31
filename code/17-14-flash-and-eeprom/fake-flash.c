#include <string.h>
#include "fake-flash.h"
#include "flash.h"

int fake_erases[PAGES];

static uint32_t cells[PAGES][WORDS];
static int left = -1;
static bool off;

void fake_new_chip(void)
{
    memset(cells, 0xFF, sizeof cells);
    memset(fake_erases, 0, sizeof fake_erases);
    left = -1;
    off = false;
}

void fake_fail_after(int actions)
{
    left = actions;
}

bool fake_power_is_off(void)
{
    return off;
}

void fake_restart(void)
{
    left = -1;
    off = false;
}

/* true: the power fails during this action. */
static bool fails_now(void)
{
    if (left > 0) {
        left--;
    } else if (left == 0) {
        off = true;
        left = -1;
        return true;
    }
    return false;
}

uint32_t flash_read(int page, int word)
{
    return cells[page][word];
}

void flash_write(int page, int word, uint32_t value)
{
    if (off) {
        return;
    }
    if (fails_now()) {
        value |= 0x0000FFFF;                    /* only half of the bits arrive */
    }
    cells[page][word] &= value;
}

void flash_erase(int page)
{
    if (off) {
        return;
    }
    fake_erases[page]++;
    if (fails_now()) {
        memset(cells[page], 0xFF, sizeof cells[page] / 2);      /* only half of it */
        return;
    }
    memset(cells[page], 0xFF, sizeof cells[page]);
}
