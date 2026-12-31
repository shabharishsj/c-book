#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool is_satisfied(uint32_t bits, uint32_t wanted, bool all)
{
    uint32_t found = bits & wanted;

    return all ? found == wanted : found != 0;
}

int main(void)
{
    const uint32_t bits[] = {0x0, 0x1, 0x5, 0x7, 0xF8};

    for (int i = 0; i < 5; i++) {
        printf("%02x: all %d, one %d\n", (unsigned int)bits[i], is_satisfied(bits[i], 0x7, true),
               is_satisfied(bits[i], 0x7, false));
    }
    return 0;
}
