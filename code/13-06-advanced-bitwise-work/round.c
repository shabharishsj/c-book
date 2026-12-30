#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool is_power_of_two(uint32_t x)
{
    return x != 0 && (x & (x - 1)) == 0;
}

static uint32_t round_up(uint32_t x, uint32_t n)
{
    assert(is_power_of_two(n));
    return (x + n - 1) & ~(n - 1);
}

int main(void)
{
    printf("%u %u %u\n", round_up(1, 16), round_up(16, 16), round_up(17, 16));
    printf("%d %d %d\n", is_power_of_two(64), is_power_of_two(65), is_power_of_two(0));
    return 0;
}
