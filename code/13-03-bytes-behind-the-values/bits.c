#include <stdint.h>
#include <string.h>

uint32_t float_to_bits(float f)
{
    uint32_t u = 0;

    _Static_assert(sizeof u == sizeof f, "float must have 32 bits");
    memcpy(&u, &f, sizeof u);
    return u;
}
