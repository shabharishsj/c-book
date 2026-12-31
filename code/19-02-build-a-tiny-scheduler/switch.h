#ifndef SWITCH_H
#define SWITCH_H

#include <stdint.h>

/* Two tasks that take turns. */
void prepare(int number, void (*function)(void), uint32_t *stack, uint32_t words);
void start(void);                       /* begins with task 0, never returns */
void change(void);                      /* now it is the turn of the other one */

#endif
