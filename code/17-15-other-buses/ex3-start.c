#include <stdint.h>
#include <stdio.h>

static unsigned int low_first(const uint8_t *b)
{
    return b[0] | (unsigned)b[1] << 8;
}

static unsigned int high_first(const uint8_t *b)
{
    return (unsigned)b[0] << 8 | b[1];
}

int main(void)
{
    const uint8_t from_usb[2] = {0x84, 0x04};
    const uint8_t from_network[2] = {0x04, 0x84};

    printf("%u\n", low_first(from_usb));
    printf("%u\n", low_first(from_network));
    (void)high_first;
    return 0;
}
