#ifndef BOARD_MOCK_H
#define BOARD_MOCK_H

#include "board.h"

/* A board that belongs to the test. It takes the place of chip.c and sim.c. */
struct board_mock {
    /* The test decides: */
    int room;                   /* tenths of a degree */
    bool is_thermometer_broken;
    bool is_gas_off;            /* the burner does not ignite */
    int memory_fails_at;        /* this access to the memory fails. 0: none */
    bool memory_stays_broken;   /* and all accesses after it, too */
    /* The test looks at: */
    bool fan;
    bool valve;
    int memory_calls;
    int memory_writes;
    int restarts;
    unsigned char memory[MEMORY_SIZE];
};

extern struct board_mock board;

/* A new board: 18 degrees, everything works, the memory is empty (0xFF). */
void board_reset(void);

/* Counts the accesses from 0 again, and lets one of them fail. */
void board_fail(int call, bool stays_broken);

#endif
