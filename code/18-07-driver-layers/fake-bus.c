#include "fake-bus.h"

static bool exchange(void *context, uint8_t address, const uint8_t *out, size_t out_size,
                     uint8_t *in, size_t in_size)
{
    struct fake_chip *chip = context;

    chip->exchanges++;
    if (address != chip->address || chip->exchanges == chip->fails_at) {
        return false;                   /* nobody acknowledges */
    }
    if (out_size > 0) {
        chip->pointer = out[0];         /* the first byte is always the register */
        for (size_t i = 1; i < out_size; i++) {
            chip->registers[chip->pointer] = out[i];
            chip->pointer++;
        }
    }
    for (size_t i = 0; i < in_size; i++) {
        in[i] = chip->registers[chip->pointer];
        chip->pointer++;
    }
    return true;
}

struct bus fake_bus(struct fake_chip *chip)
{
    return (struct bus){.exchange = exchange, .context = chip};
}
