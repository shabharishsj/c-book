#include <stdbool.h>
#include "flash.h"

static const char memory[] = "0123456789 This is in the flash.";

static bool selected;
static int count;                               /* bytes since CS fell */
static uint8_t command;
static uint32_t address;

void flash_select(void)
{
    selected = true;
    count = 0;
}

void flash_release(void)
{
    selected = false;
}

uint8_t spi_exchange(uint8_t out)
{
    static const uint8_t id[3] = {0xEF, 0x40, 0x18};
    uint8_t back = 0xFF;

    if (!selected) {
        return back;                            /* nobody drives the wire */
    }
    if (count == 0) {
        command = out;
        address = 0;
    } else if (command == 0x9F && count <= 3) {
        back = id[count - 1];
    } else if (command == 0x03 && count <= 3) {
        address = address << 8 | out;
    } else if (command == 0x03) {
        back = address < sizeof memory ? (uint8_t)memory[address] : 0xFF;
        address++;
    }
    count++;
    return back;
}
