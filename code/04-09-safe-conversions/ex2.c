#include <assert.h>
#include <stdint.h>
#include <stdio.h>

uint8_t motor_power(int percent)
{
    if (percent < 0) {
        percent = 0;
    } else if (percent > 100) {
        percent = 100;
    }
    return (uint8_t)((percent * 255 + 50) / 100);
}

int main(void)
{
    assert(motor_power(0) == 0);
    assert(motor_power(100) == 255);
    assert(motor_power(50) == 128);
    assert(motor_power(1) == 3);
    assert(motor_power(-20) == 0);
    assert(motor_power(1000) == 255);
    printf("All tests passed.\n");
    return 0;
}
