#ifndef TIMER_H
#define TIMER_H

#include <stdbool.h>
#include <stdint.h>

/* The numbers for a timer with 16 bits. */
struct timer_setting {
    uint32_t prescaler;                 /* 1, 16 or 256 */
    uint32_t reload;                    /* 0 to 65535 */
};

/* The best setting for so many rounds per second. false: impossible. */
bool timer_calculate(uint32_t clock, uint32_t per_second, struct timer_setting *s);

/* From now on, dualtimer() is called so many times per second.
   The handler must call timer_done(). */
bool timer_start(uint32_t per_second);
void timer_done(void);

#endif
