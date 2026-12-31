#ifndef FLASH_H
#define FLASH_H

#include <stdbool.h>
#include <stdint.h>

enum { PAGES = 2, WORDS = 32 };         /* so many words of 4 bytes in a page */

/* On the chip, these are register accesses. On the PC, fake-flash.c answers. */
uint32_t flash_read(int page, int word);
void flash_write(int page, int word, uint32_t value);
void flash_erase(int page);

#endif
