#ifndef SAVER_H
#define SAVER_H

#include <stdbool.h>
#include <stdint.h>

/* Writes the settings into the slow EEPROM, whenever there is time. */

/* false: nothing has come in this time. */
bool saver_round(uint32_t wait_ms);

#endif
