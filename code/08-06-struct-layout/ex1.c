#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct a {
    uint8_t x;
    uint8_t extra;
    uint16_t y;
    uint32_t z;
};

struct b {
    uint8_t x;
    uint32_t z;
    uint16_t y;
};

int main(void)
{
    printf("%zu %zu\n", sizeof(struct a), offsetof(struct a, z));
    printf("%zu %zu\n", sizeof(struct b), offsetof(struct b, y));
    return 0;
}
