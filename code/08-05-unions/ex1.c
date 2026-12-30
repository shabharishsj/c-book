#include <stdint.h>
#include <stdio.h>

union pair {
    uint16_t whole;
    uint8_t part[2];
};

int main(void)
{
    union pair p = {.part = {1, 1}};

    printf("%zu %d\n", sizeof p, p.whole);
    p.part[0] = 0;
    p.part[1] = 0;
    printf("%d\n", p.whole);
    p.whole = 0x0907;
    printf("%d %d\n", p.part[0], p.part[1]);
    return 0;
}
