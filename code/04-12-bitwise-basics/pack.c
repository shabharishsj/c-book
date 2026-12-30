#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* Puts two digits from 0 to 9 into one byte. */
uint8_t pack_digits(unsigned int tens, unsigned int ones)
{
    assert(tens <= 9);
    assert(ones <= 9);
    return (uint8_t)((tens << 4) | ones);
}

unsigned int unpack_tens(uint8_t packed)
{
    return packed >> 4;
}

unsigned int unpack_ones(uint8_t packed)
{
    return packed & 0x0FU;
}

int main(void)
{
    uint8_t minutes = pack_digits(5, 9);

    printf("packed:   0x%02X\n", minutes);
    printf("unpacked: %u%u\n", unpack_tens(minutes), unpack_ones(minutes));
    return 0;
}
