#include <stdint.h>
#include <stdio.h>

static void bits(uint32_t value)
{
    for (int i = 0; i < 32; i++) {
        if (value >> i & 1u) {
            printf("%d ", i);
        }
    }
    printf("\n");
}

int main(void)
{
    bits(0x00008200);
    bits(0x00020000);
    bits(0x00000082);
    return 0;
}
