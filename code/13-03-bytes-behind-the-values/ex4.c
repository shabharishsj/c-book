#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { BYTES = 8 };

_Static_assert(sizeof(double) == BYTES, "double must have 64 bits");

/* Returns how many bytes were read: 8, or fewer if something is wrong,
   or EOF if there was nothing at all. */
static int read_bits(uint64_t *bits)
{
    *bits = 0;
    for (int i = 0; i < BYTES; i++) {
        unsigned int byte = 0;
        int got = scanf("%x", &byte);

        if (got == EOF && i == 0) {
            return EOF;
        }
        if (got != 1 || byte > 0xFF) {
            return i;
        }
        *bits |= (uint64_t)byte << (8 * i);
    }
    return BYTES;
}

int main(void)
{
    uint64_t bits = 0;
    int number = 1;
    int count = read_bits(&bits);

    while (count == BYTES) {
        double value = 0.0;

        memcpy(&value, &bits, sizeof value);
        if (isfinite(value)) {
            printf("%.17g\n", value);
        } else {
            printf("not a measured value\n");
        }
        number++;
        count = read_bits(&bits);
    }
    if (count != EOF) {
        printf("value %d is damaged\n", number);
        return 1;
    }
    return 0;
}
