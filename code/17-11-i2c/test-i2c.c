#include <assert.h>
#include <stdio.h>
#include "fake-wires.h"
#include "i2c.h"

int main(void)
{
    uint8_t data[2] = {0};

    assert(i2c_read(0x20, data, 2));
    assert(data[0] == 0xA5 && data[1] == 0xA6);
    assert(!i2c_read(0x21, data, 2));           /* nobody lives here */

    fake_slowness = 50;                         /* patience is enough for this */
    data[0] = 0;
    assert(i2c_read(0x20, data, 2) && data[0] == 0xA5);

    fake_slowness = 100000;                     /* and not for this */
    assert(!i2c_read(0x20, data, 1));
    printf("a slow slave is awaited, a dead one is not\n");
    return 0;
}
