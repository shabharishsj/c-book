#include <stdint.h>
#include <stdio.h>

static int duty(uint16_t rise, uint16_t fall, uint16_t next_rise)
{
    uint16_t high = (uint16_t)(fall - rise);
    uint16_t period = (uint16_t)(next_rise - rise);

    if (period == 0) {
        return -1;
    }
    return (int)((high * 100u + period / 2u) / period);
}

int main(void)
{
    printf("%d\n", duty(1000, 1250, 2000));
    printf("%d\n", duty(65000, 464, 1000));
    printf("%d\n", duty(65000, 65010, 60000));
    printf("%d\n", duty(5, 5, 5));
    printf("%d\n", duty(0, 1, 3));
    return 0;
}
