#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define DAYS 40000
#define VALVE_OPEN (1U << 2)

double average(int32_t total, int days)
{
    return (double)total / days;
}

int32_t add(int32_t total, int32_t litres)
{
    return total + litres;
}

int main(void)
{
    int32_t total = 0;
    uint8_t status = 0x05;

    for (int day = 0; day < DAYS; day++) {
        total = add(total, day % 2 == 0 ? 2 : 3);
    }
    printf("total: %d litres\n", (int)total);
    printf("average: %.2f litres\n", average(total, DAYS));
    printf("valve open: %d\n", (status & VALVE_OPEN) != 0);
    return 0;
}
