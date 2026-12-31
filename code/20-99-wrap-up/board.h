#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* What the program wants from the device. chip.c is for the Cortex-M3 with
   FreeRTOS, and sim.c for the PC. */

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

uint32_t board_ms(void);                /* since the start; overflows */

void board_write(char c);
void board_echo(char c);                /* shows what somebody has typed */

/* Task number i: its name, and how many words of its stack were never used.
   false: there is no such task. */
bool board_task(int i, const char **name, unsigned int *words_left);

/* The burner. */
void board_burner(bool fan, bool valve, bool spark);
bool board_flame(void);

bool board_button(enum board_button which);     /* the raw level, may bounce */

/* In tenths of a degree. false: the thermometer does not answer. */
bool board_temperature(int *tenths);

/* Survives without power. Slow. Writing: at most to the end of one page of 8. */
bool board_memory_read(unsigned int place, void *data, size_t size);
bool board_memory_write(unsigned int place, const void *data, size_t size);

/* Starts the device anew. On the PC, it returns, and main begins again. */
void board_restart(void);

#endif
