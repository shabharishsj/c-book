#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t to_bcd(unsigned int n)
{
    return n / 10 << 4 | n % 10;
}

static bool encode(unsigned int hour, unsigned int minute, unsigned int second, uint32_t *reg)
{
    if (hour > 23 || minute > 59 || second > 59) {
        return false;
    }
    *reg = to_bcd(hour) << 16 | to_bcd(minute) << 8 | to_bcd(second);
    return true;
}

static void show(unsigned int hour, unsigned int minute, unsigned int second)
{
    uint32_t reg = 0;

    if (encode(hour, minute, second, &reg)) {
        printf("%06X\n", (unsigned)reg);
    } else {
        printf("wrong\n");
    }
}

int main(void)
{
    show(7, 30, 0);
    show(23, 59, 59);
    show(24, 0, 0);
    show(12, 60, 0);
    show(0, 0, 9);
    return 0;
}
