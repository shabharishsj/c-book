#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t turn_around(uint32_t value)
{
    __asm__ ("bswapl %0" : "+r" (value));
    return value;
}

int main(void)
{
    printf("%08" PRIx32 "\n", turn_around(0x12345678));
    printf("%08" PRIx32 "\n", turn_around(0x000000ff));
    return 0;
}
