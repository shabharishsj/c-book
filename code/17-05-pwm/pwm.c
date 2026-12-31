#include "pwm.h"

/* A compare value of reload + 1 must also fit into 16 bits. So at most 65535 beats. */
enum { LARGEST = 65535, FULL = 1000 };

bool pwm_start(struct pwm *p, uint32_t clock, uint32_t frequency)
{
    uint32_t beats = frequency == 0 ? 0 : clock / frequency;
    uint32_t divide = beats / LARGEST + (beats % LARGEST != 0);     /* rounded up */

    if (beats < 2 || divide > LARGEST) {
        return false;
    }
    p->control = 0;
    p->compare = 0;                             /* safe: off */
    p->prescaler = divide - 1;
    p->reload = beats / divide - 1;
    p->control = 1;
    return true;
}

void pwm_set(struct pwm *p, uint32_t thousandths)
{
    uint32_t beats = p->reload + 1;

    if (thousandths > FULL) {
        thousandths = FULL;
    }
    p->compare = (beats * thousandths + FULL / 2) / FULL;
}
