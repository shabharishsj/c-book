#include <stdint.h>
#include <stdio.h>

int main(void)
{
    int reading = 70000;
    int16_t stored = (int16_t)reading;

    if (stored > 32767) {
        printf("too large\n");
    } else {
        printf("fine: %d\n", stored);
    }
    return 0;
}
