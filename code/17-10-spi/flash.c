#include "flash.h"

enum { READ_ID = 0x9F, READ = 0x03, DUMMY = 0xFF };

uint32_t flash_id(void)
{
    uint32_t id = 0;

    flash_select();
    spi_exchange(READ_ID);                      /* what comes back is worthless */
    for (int i = 0; i < 3; i++) {
        id = id << 8 | spi_exchange(DUMMY);
    }
    flash_release();
    return id;
}

void flash_read(uint32_t address, void *data, size_t size)
{
    uint8_t *bytes = data;

    flash_select();
    spi_exchange(READ);
    spi_exchange((uint8_t)(address >> 16));     /* the largest byte first */
    spi_exchange((uint8_t)(address >> 8));
    spi_exchange((uint8_t)address);
    for (size_t i = 0; i < size; i++) {
        bytes[i] = spi_exchange(DUMMY);
    }
    flash_release();
}
