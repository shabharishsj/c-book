#include "pwm.h"

enum { LARGEST = 65535, FULL = 1000 };          /* compare must reach reload + 1 */

bool pwm_start(struct pwm *p, uint32_t clock, uint32_t frequency)
{
    uint32_t beats = frequency == 0 ? 0 : clock / frequency;
    uint32_t prescaler = beats / LARGEST + (beats % LARGEST != 0);

    if (beats < 2 || prescaler > LARGEST) {
        return false;
    }
    p->control = 0;
    p->compare = 0;                             /* safe: off */
    p->prescaler = prescaler - 1;
    p->reload = beats / prescaler - 1;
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
