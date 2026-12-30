#include <stdint.h>
#include <stdio.h>

enum {
    LAMP_KITCHEN = 1 << 0,
    LAMP_HALL = 1 << 1,
    LAMP_STAIRS = 1 << 2,
    LAMP_GARDEN = 1 << 3
};

void print_lamps(uint8_t lamps)
{
    printf("0x%02X  kitchen %d, hall %d, stairs %d, garden %d\n", lamps,
           (lamps & LAMP_KITCHEN) != 0, (lamps & LAMP_HALL) != 0,
           (lamps & LAMP_STAIRS) != 0, (lamps & LAMP_GARDEN) != 0);
}

int main(void)
{
    uint8_t lamps = 0;

    lamps |= LAMP_KITCHEN | LAMP_GARDEN;
    print_lamps(lamps);

    lamps &= (uint8_t)~LAMP_KITCHEN;
    print_lamps(lamps);

    lamps ^= LAMP_STAIRS;
    print_lamps(lamps);

    lamps ^= LAMP_STAIRS;
    print_lamps(lamps);
    return 0;
}
