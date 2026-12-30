#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int is_plus_zero(float f)
{
    uint32_t bits = 0;

    _Static_assert(sizeof bits == sizeof f, "float must have 32 bits");
    memcpy(&bits, &f, sizeof bits);
    return bits == 0;
}

int main(void)
{
    printf("%d\n", is_plus_zero(0.0f));
    printf("%d\n", is_plus_zero(-0.0f));
    printf("%d\n", is_plus_zero(1.0f));
    return 0;
}
