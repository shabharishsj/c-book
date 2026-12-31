#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The border. Everything that the program wants from the device.
   chip.c is the real one, and board-fake.c the one for the tests. */

enum { MEMORY_SIZE = 256, MEMORY_PAGE = 8 };

/** Starts the hardware. @return true if the watchdog has restarted us. */
bool board_start(void);

/** Milliseconds since the start. Begins again at 0 after 49 days. */
uint32_t board_ms(void);

/** Sleeps until something could have happened, at most 1 ms. */
void board_sleep(void);

/** Everything is all right. Must come at least once per second. */
void board_feed(void);

/** In tenths of a degree. @return false if the thermometer does not answer. */
bool board_temperature(int *tenths);

void board_outputs(bool siren, bool lamp);

/** Never waits. @return false if nobody has typed anything. */
bool board_read(char *c);
void board_write(char c);

/** The EEPROM. Writing: not over the border of a page. @return false: no answer. */
bool board_memory_read(unsigned int place, void *data, size_t size);
bool board_memory_write(unsigned int place, const void *data, size_t size);

#endif
