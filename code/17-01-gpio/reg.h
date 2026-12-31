#ifndef REG_H
#define REG_H

#include <stdint.h>

#ifdef __arm__                          /* on the chip: directly */
static inline void reg_write(volatile uint32_t *reg, uint32_t value)
{
    *reg = value;
}

static inline uint32_t reg_read(volatile uint32_t *reg)
{
    return *reg;
}
#else                                   /* on the PC: see fake.c */
void reg_write(volatile uint32_t *reg, uint32_t value);
uint32_t reg_read(volatile uint32_t *reg);
#endif

#endif
