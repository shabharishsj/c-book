#include <stdint.h>
#include <stdio.h>

static uint32_t chip[16];

#define BASE ((uintptr_t)chip)

/* Deviation D1: the only place where a number becomes a pointer. */
static volatile uint32_t *reg(uintptr_t offset)
{
    return (volatile uint32_t *)(BASE + offset);
}

static void reg_write(uintptr_t offset, uint32_t value)
{
    /* TODO */
    (void)reg;
    (void)offset;
    (void)value;
}

static uint32_t reg_read(uintptr_t offset)
{
    /* TODO */
    (void)offset;
    return 0U;
}

int main(void)
{
    reg_write(0x08U, 25U);
    reg_write(0x0CU, reg_read(0x08U) + 1U);
    printf("%u %u\n", (unsigned int)chip[2], (unsigned int)reg_read(0x0CU));
    return 0;
}
