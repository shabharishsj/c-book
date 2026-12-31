#include <math.h>
#include <stdint.h>
#include <stdio.h>

/* sin(i * 90 / 16 degrees) in Q15 */
static const int16_t table[17] = {
    0, 3212, 6393, 9512, 12539, 15446, 18204, 20787, 23170,
    25329, 27245, 28898, 30273, 31356, 32137, 32609, 32767
};

/* angle: 65536 is a full circle. */
static int32_t sine(uint16_t angle)
{
    unsigned int quarter = angle >> 14;
    unsigned int rest = angle & 0x3FFF;
    unsigned int i = 0;
    int32_t between = 0;
    int32_t value = 0;

    if (quarter & 1u) {
        rest = 0x4000 - rest;                   /* 2nd and 4th: a mirror image */
    }
    i = rest >> 10;
    between = (int32_t)(rest & 0x3FF);          /* 0 to 1023 */
    value = i == 16 ? table[16]
                    : table[i] + (table[i + 1] - table[i]) * between / 1024;
    return quarter >= 2 ? -value : value;
}

int main(void)
{
    double worst = 0;

    for (unsigned int angle = 0; angle < 65536; angle++) {
        double right = sin(angle * 2 * acos(-1.0) / 65536);

        worst = fmax(worst, fabs(sine((uint16_t)angle) / 32768.0 - right));
    }
    printf("30 degrees: %d of 32768\n", (int)sine(65536 / 12));
    printf("largest error: %.4f\n", worst);
    return 0;
}
