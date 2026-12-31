#ifndef BOARD_FAKE_H
#define BOARD_FAKE_H

#include "board.h"

/* The played device. The tests may change and look at everything. */
struct fake {
    uint32_t ms;
    int tenths;
    bool is_thermometer_broken;
    const char *typed;                  /* what is still to be read */
    char printed[2000];                 /* what the program has written */
    bool siren;
    bool lamp;
    unsigned char memory[MEMORY_SIZE];
    int memory_calls;
    int memory_fails_at;                /* 0: never */
    int writes_only;                    /* a power failure: so many bytes arrive. 0: all */
};

extern struct fake fake;

/* 5 degrees, an empty memory, and nobody types. */
void fake_reset(void);

#endif
