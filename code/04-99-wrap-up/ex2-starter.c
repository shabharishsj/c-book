#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define DAYS 40000
#define VALVE_OPEN 1U << 2

double average(int total, int days)
{
    return total / days;
}

void add(int32_t total, int32_t litres)
{
    total += litres;
}

int main(void)
{
    int16_t total = 0;
    uint8_t status = 0x05;

    for (int day = 0; day < DAYS; day++) {
        add(total, day % 2 == 0 ? 2 : 3);
    }
    printf("total: %d litres\n", total);
    printf("average: %.2f litres\n", average(total, DAYS));
    printf("valve open: %d\n", status & VALVE_OPEN == VALVE_OPEN);
    return 0;
}
