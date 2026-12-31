#ifndef FLASH_H
#define FLASH_H

#include <stdint.h>

void flash_erase_sector(uint32_t address);
void flash_write_byte(uint32_t address, uint8_t value);

#endif
