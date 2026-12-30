#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t number = 258;

    for (int shift = 24; shift >= 0; shift -= 8) {
        printf("%02x ", (unsigned int)(number >> shift & 0xFF));
    }
    printf("\n");
    return 0;
}
