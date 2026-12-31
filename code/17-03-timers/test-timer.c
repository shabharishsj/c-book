#include <assert.h>
#include <stdio.h>
#include "timer.h"

int main(void)
{
    struct timer_setting s = {0};

    assert(timer_calculate(25000000, 1000, &s));
    assert(s.prescaler == 1 && s.reload == 24999);
    assert(timer_calculate(25000000, 100, &s));
    assert(s.prescaler == 16 && s.reload == 15624);
    assert(timer_calculate(25000000, 2, &s));
    assert(s.prescaler == 256 && s.reload == 48827);
    assert(!timer_calculate(25000000, 1, &s));          /* too slow for 16 bits */
    assert(!timer_calculate(25000000, 0, &s));
    assert(!timer_calculate(1000, 5000, &s));           /* faster than the clock */
    printf("all calculations are right\n");
    return 0;
}
