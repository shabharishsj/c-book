#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t open_doors = 1U << 3 | 1U << 7 | 1U << 30;

    for (uint32_t rest = open_doors; rest != 0; rest &= rest - 1) {
        printf("door %d is open\n", __builtin_ctz(rest));
    }
    return 0;
}
