#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const uint8_t packet[5] = {7, 0x10, 0x27, 0, 0};
    int32_t value = 0;

    memcpy(&value, packet + 1, sizeof value);
    printf("sensor %d: %d\n", packet[0], (int)value);
    return 0;
}
