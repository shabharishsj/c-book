#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { PAGE = 8, TARGET = 4 };

static uint8_t page[PAGE] = {0x12, 0x34, 0x56, 0x78, 21, 0xFF, 0xFF, 0xFF};

static void erase_page(void)
{
    memset(page, 0xFF, sizeof page);
}

static void program_byte(int place, uint8_t value)
{
    page[place] &= value;
}

static void save_target(uint8_t target)
{
    uint8_t copy[PAGE];

    memcpy(copy, page, sizeof copy);
    if (copy[TARGET] == target) {
        return;                                 /* nothing to do: saves an erase */
    }
    copy[TARGET] = target;
    erase_page();
    for (int i = 0; i < PAGE; i++) {
        program_byte(i, copy[i]);
    }
}

int main(void)
{
    save_target(24);
    for (int i = 0; i < PAGE; i++) {
        printf("%02X ", (unsigned)page[i]);
    }
    printf("\n");
    return 0;
}
