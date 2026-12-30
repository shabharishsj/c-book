#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t b[4] = {232, 3, 0, 0};
    unsigned int first = b[0] + b[1] * 256u;
    unsigned int second = b[0] * 256u + b[1];
    unsigned int third = b[2] + b[3] * 256u;

    printf("%u %u %u\n", first, second, third);
    return 0;
}
