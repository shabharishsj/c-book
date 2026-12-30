#include <stdbit.h>
#include <stdint.h>
#include <stdio.h>

static void report(uint8_t lamps)
{
    unsigned int on = stdc_count_ones(lamps);
    unsigned int off = stdc_count_zeros(lamps);
    unsigned int first = stdc_trailing_zeros(lamps);
    bool alone = stdc_has_single_bit(lamps);

    printf("%u on, %u off", on, off);
    if (on > 0) {
        printf(", first %u", first);
    }
    printf("%s\n", alone ? ", alone" : "");
}

int main(void)
{
    report(0b0110'0100);
    report(0b0001'0000);
    report(0);
    return 0;
}
