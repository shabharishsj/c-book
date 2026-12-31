#include <stdio.h>
#include "q16.h"

/* Prints with three digits, without any floating point. */
static void show(const char *name, q16 a)
{
    int64_t thousandths = ((int64_t)a * 1000 + (a >= 0 ? 32768 : -32768)) / Q16_ONE;
    int64_t positive = thousandths < 0 ? -thousandths : thousandths;

    printf("%s %s%d.%03d\n", name, thousandths < 0 ? "-" : "", (int)(positive / 1000),
           (int)(positive % 1000));
}

int main(void)
{
    const q16 celsius = Q16(-12.4);
    const q16 fahrenheit = q16_mul(celsius, Q16(1.8)) + q16_from_int(32);

    show("fahrenheit:", fahrenheit);
    show("a third:   ", q16_div(q16_from_int(1), q16_from_int(3)));
    show("very small:", q16_mul(Q16(0.01), Q16(0.01)));
    printf("rounded: %d and %d\n", q16_to_int(Q16(2.5)), q16_to_int(Q16(-2.5)));
    return 0;
}
