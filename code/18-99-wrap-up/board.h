#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* What the program wants from the device. chip.c is for the Cortex-M3, and
   sim.c for the PC. */

/* A simulated minute takes so many milliseconds. A real device: 60000. */
#ifndef MINUTE_MS
#define MINUTE_MS 1000
#endif

enum { MEMORY_SIZE = 256, MEMORY_PAGE = 8 };    /* the EEPROM */

enum board_button { BUTTON_WARMER, BUTTON_COLDER };

/* Why has the device started? */
enum board_cause { CAUSE_POWER, CAUSE_COMMAND, CAUSE_WATCHDOG, CAUSE_CRASH };

struct board_past {
    enum board_cause cause;
    unsigned int in_a_row;              /* restarts by watchdog or crash */
    uint32_t pc;                        /* after a crash: where it was */
};

/* Also starts the watchdog. */
struct board_past board_start(void);
bool board_is_on(void);                 /* false: the experiment is over */

uint32_t board_ms(void);                /* since the start; overflows */
void board_sleep(void);                 /* until something could have happened */

bool board_read(char *c);               /* never waits. false: nothing there */
void board_write(char c);

/* The burner. */
void board_burner(bool fan, bool valve, bool spark);
bool board_flame(void);

bool board_button(enum board_button which);     /* the raw level, may bounce */

/* In tenths of a degree. false: the thermometer does not answer. */
bool board_temperature(int *tenths);

/* Survives without power. Writing: at most to the end of one page of 8. */
bool board_memory_read(unsigned int place, void *data, size_t size);
bool board_memory_write(unsigned int place, const void *data, size_t size);

/* At least once per second, but only if everything is all right. */
void board_feed(void);

/* It has been running well for a while: forget the restarts in a row. */
void board_running_well(void);

/* Starts the device anew. On the chip, it does not return. */
void board_restart(void);

#endif
