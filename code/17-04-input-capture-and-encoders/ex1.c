#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t captured[] = {10, 110, 210, 54, 154};     /* a timer with 8 bits */

    for (int i = 1; i < 5; i++) {
        uint8_t period = (uint8_t)(captured[i] - captured[i - 1]);

        printf("%u\n", (unsigned)period);
    }
    return 0;
}
