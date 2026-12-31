#ifndef SERVICES_H
#define SERVICES_H

#include <stdint.h>

/* What unprivileged code may ask for. */

static inline uint32_t service_ticks(void)
{
    register uint32_t result __asm__("r0");

    __asm__ volatile ("svc 1" : "=r" (result) : : "memory");
    return result;
}

/* Lets the lamps shine. false if there is no such pattern. */
static inline uint32_t service_leds(uint32_t pattern)
{
    register uint32_t value __asm__("r0") = pattern;

    __asm__ volatile ("svc 2" : "+r" (value) : : "memory");
    return value;
}

#endif
