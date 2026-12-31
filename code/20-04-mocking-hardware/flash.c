#include "flash.h"

#include "spi.h"

static void allow_writing(void)
{
    spi_select();
    spi_send(0x06);
    spi_release();
}

static void send_address(uint32_t address)
{
    spi_send((uint8_t)(address >> 16));         /* the highest byte first */
    spi_send((uint8_t)(address >> 8));
    spi_send((uint8_t)address);
}

void flash_erase_sector(uint32_t address)
{
    allow_writing();
    spi_select();
    spi_send(0x20);
    send_address(address);
    spi_release();
}

void flash_write_byte(uint32_t address, uint8_t value)
{
    spi_select();
    spi_send(0x02);
    send_address(address);
    spi_send(value);
    spi_release();
}
