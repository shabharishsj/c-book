#ifndef PWM_H
#define PWM_H

#include <stdbool.h>
#include <stdint.h>

struct pwm {
    volatile uint32_t control;          /* bit 0: on */
    volatile uint32_t prescaler;        /* divides by this number + 1, 16 bits */
    volatile uint32_t reload;           /* 16 bits */
    volatile uint32_t compare;          /* on while the counter is smaller */
};

/* false if the frequency is impossible. Begins with 0 percent. */
bool pwm_start(struct pwm *p, uint32_t clock, uint32_t frequency);

/* 0 to 1000 thousandths. More counts as 1000. */
void pwm_set(struct pwm *p, uint32_t thousandths);

#endif
