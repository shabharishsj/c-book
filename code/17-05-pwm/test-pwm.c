#include <assert.h>
#include <stdio.h>
#include "pwm.h"

int main(void)
{
    struct pwm p = {0};

    assert(pwm_start(&p, 25000000, 1000));
    assert(p.prescaler == 0 && p.reload == 24999 && p.compare == 0);
    pwm_set(&p, 500);
    assert(p.compare == 12500);
    pwm_set(&p, 1000);
    assert(p.compare == p.reload + 1);          /* always on, no gap */
    pwm_set(&p, 0);
    assert(p.compare == 0);                     /* always off, no flash */

    assert(pwm_start(&p, 25000000, 50));        /* for a servo */
    assert(p.prescaler == 7 && p.reload == 62499);
    assert(!pwm_start(&p, 25000000, 0));
    assert(!pwm_start(&p, 25000000, 20000000)); /* fewer than 2 steps */
    printf("PWM is all right\n");
    return 0;
}
