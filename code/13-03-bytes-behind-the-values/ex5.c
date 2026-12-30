#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(double) == sizeof(uint64_t), "double must have 64 bits");

static const uint64_t sign_bit = UINT64_C(1) << 63;

static uint64_t bits_of(double d)
{
    uint64_t bits = 0;

    memcpy(&bits, &d, sizeof bits);
    return bits;
}

/* Neither a nor b may be NaN. */
static uint64_t steps(double a, double b)
{
    uint64_t x = bits_of(a) & ~sign_bit;        /* steps from 0 to a */
    uint64_t y = bits_of(b) & ~sign_bit;
    bool same_sign = (bits_of(a) & sign_bit) == (bits_of(b) & sign_bit);

    if (!same_sign) {
        return x + y;                           /* the way through 0 */
    }
    return x > y ? x - y : y - x;
}

int main(void)
{
    double a = 0.0;
    double b = 0.0;

    while (scanf("%lf %lf", &a, &b) == 2) {
        if (isnan(a) || isnan(b)) {
            printf("no distance\n");
        } else {
            printf("%" PRIu64 "\n", steps(a, b));
        }
    }
    return 0;
}
