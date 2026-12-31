#include <assert.h>
#include <stdio.h>
#include "can.h"

int main(void)
{
    const struct speed out = {.centi_kmh = 8345, .brake = true, .counter = 9};
    struct can_frame f = speed_pack(&out);
    struct speed in = {0};

    printf("%03X#", (unsigned)f.id);
    for (int i = 0; i < f.length; i++) {
        printf("%02X", (unsigned)f.data[i]);
    }
    printf("\n");
    assert(speed_unpack(&f, &in));
    printf("%u.%02u km/h, brake %d, counter %u\n", in.centi_kmh / 100, in.centi_kmh % 100,
           in.brake, in.counter);
    f.length = 2;
    assert(!speed_unpack(&f, &in));
    return 0;
}
