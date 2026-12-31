#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool encode(unsigned int hour, unsigned int minute, unsigned int second, uint32_t *reg)
{
    /* TODO */
    (void)hour;
    (void)minute;
    (void)second;
    (void)reg;
    return false;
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
