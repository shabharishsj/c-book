#ifndef STACK_H
#define STACK_H

#include <stdint.h>

/* Call it once, first of all in main. */
void stack_paint(void);

/* The bytes that were never used since then. */
uint32_t stack_never_used(void);

#endif
