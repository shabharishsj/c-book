#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void take_apart(float f)
{
    uint32_t u = 0;

    memcpy(&u, &f, sizeof u);
    printf("%6g: sign %u, exponent %d, digits %06x\n", (double)f,
           (unsigned int)(u >> 31), (int)(u >> 23 & 0xFF) - 127,
           (unsigned int)(u & 0x7FFFFF));
}

int main(void)
{
    take_apart(1.0f);
    take_apart(-1.0f);
    take_apart(8.0f);
    take_apart(0.75f);
    return 0;
}
