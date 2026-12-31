#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* What the program wants from the device. There are two versions of it:
   chip.c for the Cortex-M3, and sim.c for the PC. */

/* A simulated minute takes so many milliseconds. A real device: 60000. */
#ifndef MINUTE_MS
#define MINUTE_MS 100
#endif

enum { KEEP_MOST = 16 };                /* so many bytes survive a restart */

void board_start(void);

/* false: the experiment is over. On a finished device, always true. */
bool board_is_on(void);

uint32_t board_ms(void);                /* since the start; overflows */
void board_sleep(void);                 /* until something could have happened */

bool board_read(char *c);               /* never waits. false: nothing there */
void board_write(char c);

void board_heating(bool on);

/* A few bytes that survive a restart, but not switching off. */
void board_keep(const void *data, size_t size);
bool board_kept(void *data, size_t size);       /* false: nothing valid there */

/* Starts the device anew. On the chip, it does not return. */
void board_restart(void);

#endif
