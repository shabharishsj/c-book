#ifndef PARTS_H
#define PARTS_H

#include <stdbool.h>
#include <stdio.h>

/* What the garden needs from outside. */
int *part_memory(size_t count);             /* NULL if it fails */
void part_free(int *memory);
FILE *part_log_open(void);                  /* NULL if it fails */
void part_log_close(FILE *log);
bool part_pump_on(void);
void part_pump_off(void);

/* Only for tests: */
extern int part_fail_at;                    /* this call fails. 0: none */
extern int part_calls;                      /* so many calls until now */
extern int part_open;                       /* taken, and not given back */

#endif
