#include <stdint.h>
#include <stdio.h>

static int16_t mix_wrapping(int16_t a, int16_t b)
{
    return (int16_t)(a + b);                    /* BROKEN - do not copy */
}

/* What does not fit becomes the nearest value that does. */
static int16_t mix_saturating(int16_t a, int16_t b)
{
    int32_t sum = (int32_t)a + b;

    return (int16_t)(sum > INT16_MAX ? INT16_MAX : sum < INT16_MIN ? INT16_MIN : sum);
}

int main(void)
{
    static const int16_t pairs[][2] = {{1000, 2000}, {20000, 20000}, {-30000, -5000}};

    for (int i = 0; i < 3; i++) {
        printf("%6d and %6d: %6d, or %6d\n", pairs[i][0], pairs[i][1],
               mix_wrapping(pairs[i][0], pairs[i][1]), mix_saturating(pairs[i][0], pairs[i][1]));
    }
    return 0;
}
