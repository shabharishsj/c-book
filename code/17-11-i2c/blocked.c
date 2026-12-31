#include <stdio.h>
#include "fake-wires.h"
#include "i2c.h"

int main(void)
{
    uint8_t data = 0;

    fake_stuck_bits = 6;                        /* in the middle of a byte */
    printf("read: %s\n", i2c_read(0x20, &data, 1) ? "ok" : "failed");
    fake_stuck_bits = 6;
    printf("recover: %s\n", i2c_recover() ? "ok" : "failed");
    if (i2c_read(0x20, &data, 1)) {
        printf("read: ok, %02X\n", (unsigned)data);
    }
    return 0;
}
