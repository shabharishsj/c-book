#include "i2c.h"
#include "say.h"

enum { EEPROM = 0x50, PLACE = 0x10 };

/* After a write, the chip is busy for up to 5 ms, and answers with NACK. */
static bool wait_until_ready(void)
{
    for (int i = 0; i < 1000; i++) {
        if (i2c_write(EEPROM, 0, 0)) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    const uint8_t message[] = {PLACE, 0x12, 0x34, 0x56};
    const uint8_t place = PLACE + 1;
    uint8_t back[2] = {0};

    if (!i2c_write(EEPROM, message, sizeof message) || !wait_until_ready()
        || !i2c_write_read(EEPROM, &place, 1, back, 2)) {
        say("error\n");
        return 1;
    }
    say_hex("read back", (uint32_t)back[0] << 8 | back[1]);
    return 0;
}
