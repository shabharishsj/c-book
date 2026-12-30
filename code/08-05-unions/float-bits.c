#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(float) == sizeof(uint32_t), "float must have 32 bits");

static uint32_t bits_with_union(float f)
{
    union { float f; uint32_t u; } both = {.f = f};

    return both.u;
}

static uint32_t bits_with_memcpy(float f)
{
    uint32_t u = 0;

    memcpy(&u, &f, sizeof u);
    return u;
}

int main(void)
{
    printf("%08x\n", bits_with_union(1.0f));
    printf("%08x\n", bits_with_memcpy(1.0f));
    printf("%08x\n", bits_with_union(-0.5f));
    return 0;
}
