#ifndef FLASH_H
#define FLASH_H

#include <stddef.h>
#include <stdint.h>

/* From the device. On the PC, fake-flash.c answers. */
void flash_select(void);                        /* CS low */
void flash_release(void);                       /* CS high */
uint8_t spi_exchange(uint8_t out);

uint32_t flash_id(void);
void flash_read(uint32_t address, void *data, size_t size);

#endif
