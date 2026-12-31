#include "chip-bus.h"
#include "i2c.h"

static bool exchange(void *context, uint8_t address, const uint8_t *out, size_t out_size,
                     uint8_t *in, size_t in_size)
{
    (void)context;                      /* there is only this one */
    if (in_size == 0) {
        return i2c_write(address, out, out_size);
    }
    return i2c_write_read(address, out, out_size, in, in_size);
}

const struct bus chip_bus = {.exchange = exchange, .context = NULL};

void chip_bus_start(void)
{
    i2c_recover();                      /* in case a chip still blocks the bus */
}
