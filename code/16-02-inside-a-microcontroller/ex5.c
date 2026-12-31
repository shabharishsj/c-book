#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { START = 0x40000000, CONTROL = 0x40000004, VALUE = 0x40000008, STATE = 0x4000000C,
       CLOCK = 0x40021018 };

static struct {
    uint32_t clock;
    uint32_t start;
    uint32_t control;
    uint32_t value;
    uint32_t state;
} chip;

static void bus_fault(void)
{
    printf("bus fault\n");
    exit(1);
}

static void chip_write(uint32_t address, uint32_t value)
{
    if (address == CLOCK) {
        chip.clock = value & 1u;
        return;
    }
    if (address < START || address > STATE || address % 4 != 0) {
        bus_fault();
    }
    if (chip.clock == 0) {
        return;                                 /* asleep */
    }
    if (address == START) {
        chip.start = value;
        chip.value = value;
    } else if (address == CONTROL) {
        chip.control = value & 1u;
    } else if (address == STATE) {
        chip.state &= ~value;                   /* a 1 deletes */
    }
}

static uint32_t chip_read(uint32_t address)
{
    if (address == CLOCK) {
        return chip.clock;
    }
    if (address < START || address > STATE || address % 4 != 0) {
        bus_fault();
    }
    if (chip.clock == 0) {
        return 0;
    }
    switch (address) {
    case START:
        return chip.start;
    case CONTROL:
        return chip.control;
    case VALUE:
        return chip.value;
    default:
        return chip.state;
    }
}

static void beat(void)
{
    if (chip.clock == 0 || chip.control == 0 || chip.start == 0) {
        return;
    }
    if (chip.value == 0) {
        chip.value = chip.start;
        return;
    }
    chip.value--;
    if (chip.value == 0) {
        chip.state = 1;
    }
}

static uint32_t number(const char *text)
{
    return text == NULL ? 0 : (uint32_t)strtoul(text, NULL, 0);
}

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "w") == 0 && i + 2 < argc) {
            chip_write(number(argv[i + 1]), number(argv[i + 2]));
            i += 2;
        } else if (strcmp(argv[i], "r") == 0 && i + 1 < argc) {
            printf("%u\n", (unsigned)chip_read(number(argv[i + 1])));
            i++;
        } else if (strcmp(argv[i], "b") == 0 && i + 1 < argc) {
            for (uint32_t n = number(argv[i + 1]); n > 0; n--) {
                beat();
            }
            i++;
        } else {
            fprintf(stderr, "Usage: ex5 [w ADDRESS VALUE] [r ADDRESS] [b N] ...\n");
            return 2;
        }
    }
    return 0;
}
