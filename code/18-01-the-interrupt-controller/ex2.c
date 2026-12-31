#include <stdint.h>
#include <stdio.h>

static uint8_t priority_byte(unsigned int level, unsigned int bits)
{
    unsigned int lowest = (1u << bits) - 1;

    if (level > lowest) {
        level = lowest;
    }
    return (uint8_t)(level << (8 - bits));
}

int main(void)
{
    printf("%u\n", priority_byte(0, 4));
    printf("%u\n", priority_byte(5, 4));
    printf("%u\n", priority_byte(15, 4));
    printf("%u\n", priority_byte(16, 4));
    printf("%u\n", priority_byte(3, 3));
    printf("%u\n", priority_byte(255, 8));
    printf("%u\n", priority_byte(1000, 2));
    return 0;
}
