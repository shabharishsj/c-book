#include "i2c.h"
#include "say.h"

int main(void)
{
    for (uint8_t address = 0x08; address < 0x78; address++) {
        if (i2c_write(address, 0, 0)) {
            say_hex("found", address);
        }
    }
    return 0;
}
