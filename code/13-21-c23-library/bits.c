#include <stdbit.h>
#include <stdio.h>

int main(void)
{
    unsigned int x = 0b0010'1000;

    printf("%u bits are 1\n", stdc_count_ones(x));
    printf("%u zeros at the right end\n", stdc_trailing_zeros(x));
    printf("%u zeros at the left end\n", stdc_leading_zeros(x));
    printf("%u bits are needed\n", stdc_bit_width(x));
    printf("%u is the power of two below, %u the one above\n",
           stdc_bit_floor(x), stdc_bit_ceil(x));
    printf("%d %d\n", stdc_has_single_bit(x), stdc_has_single_bit(64u));
    printf("%u\n", stdc_trailing_zeros(0u));
    return 0;
}
