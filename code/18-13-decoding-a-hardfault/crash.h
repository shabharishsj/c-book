#ifndef CRASH_H
#define CRASH_H

#include <stdbool.h>
#include <stdint.h>

struct crash {
    uint32_t valid;                     /* a fixed number that is not there by chance */
    uint32_t count;                     /* crashes since the power was switched on */
    uint32_t reason;                    /* CFSR */
    uint32_t address;                   /* BFAR or MMFAR, or 0 */
    uint32_t pc;
    uint32_t lr;
    uint32_t handler;                   /* 0: main. Otherwise the number in the table */
};

/* Prints the report of the last crash, if there is one, and deletes it.
   Returns the number of crashes since the power was switched on. */
uint32_t crash_report(void);

#endif
