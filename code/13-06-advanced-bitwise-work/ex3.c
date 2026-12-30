#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t rotate_left(uint32_t x, unsigned int n)
{
    n &= 31;
    return x << n | x >> (-n & 31);
}

static uint32_t mix(const char *text)
{
    uint32_t sum = 1;
    unsigned int places = 0;

    for (; *text != '\0'; text++) {
        sum = rotate_left(sum, places) ^ (unsigned char)*text;
        places = (places + 7) % 40;
    }
    return sum;
}

static bool is_power_of_two(uint32_t x)
{
    return x != 0 && (x & (x - 1)) == 0;
}

int main(void)
{
    printf("%08x\n", (unsigned int)mix("Kaissa"));
    printf("%d %d %d\n", is_power_of_two(1024), is_power_of_two(1000),
           is_power_of_two(0));
    return 0;
}
