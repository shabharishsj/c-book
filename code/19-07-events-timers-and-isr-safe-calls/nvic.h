#ifndef NVIC_H
#define NVIC_H

#include <stdint.h>

/* The interrupt controller of the Cortex-M3. number: the number of the
   peripheral in the manual of the chip, from 0 on. */
#define NVIC_ISER ((volatile uint32_t *)0xE000E100)     /* permit */
#define NVIC_ICER ((volatile uint32_t *)0xE000E180)     /* forbid */
#define NVIC_ISPR ((volatile uint32_t *)0xE000E200)     /* make it wait */
#define NVIC_ICPR ((volatile uint32_t *)0xE000E280)     /* forget it */
#define NVIC_IPR  ((volatile uint8_t *)0xE000E400)      /* priorities, one byte each */

static inline void nvic_enable(unsigned int number)
{
    NVIC_ISER[number / 32] = 1u << number % 32;
}

static inline void nvic_disable(unsigned int number)
{
    NVIC_ICER[number / 32] = 1u << number % 32;
    __asm__ volatile ("dsb\n\tisb");            /* really off from here on */
}

/* As if the peripheral had reported just now. */
static inline void nvic_trigger(unsigned int number)
{
    NVIC_ISPR[number / 32] = 1u << number % 32;
    __asm__ volatile ("dsb\n\tisb");
}

static inline void nvic_forget(unsigned int number)
{
    NVIC_ICPR[number / 32] = 1u << number % 32;
}

static inline void nvic_priority(unsigned int number, uint8_t priority)
{
    NVIC_IPR[number] = priority;
}

#endif
