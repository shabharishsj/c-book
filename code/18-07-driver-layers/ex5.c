#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "bus.h"

enum { ADDRESS = 0x50, SIZE = 256, PAGE = 8 };

/* ---- the driver ---- */

static bool eeprom_write(const struct bus *bus, unsigned int place, const uint8_t *data,
                         size_t size)
{
    if (place > SIZE || size > SIZE - place) {
        return false;
    }
    while (size > 0) {
        uint8_t message[1 + PAGE] = {(uint8_t)place};
        size_t part = PAGE - place % PAGE;

        if (part > size) {
            part = size;
        }
        memcpy(message + 1, data, part);
        if (!bus->exchange(bus->context, ADDRESS, message, 1 + part, NULL, 0)) {
            return false;
        }
        place += (unsigned int)part;
        data += part;
        size -= part;
    }
    return true;
}

static bool eeprom_read(const struct bus *bus, unsigned int place, uint8_t *data, size_t size)
{
    const uint8_t from = (uint8_t)place;

    if (place > SIZE || size > SIZE - place) {
        return false;
    }
    return bus->exchange(bus->context, ADDRESS, &from, 1, data, size);
}

/* ---- the fake chip ---- */

struct fake_eeprom {
    uint8_t memory[SIZE];
    uint8_t place;
    int transfers;
};

static bool exchange(void *context, uint8_t address, const uint8_t *out, size_t out_size,
                     uint8_t *in, size_t in_size)
{
    struct fake_eeprom *e = context;

    e->transfers++;
    if (address != ADDRESS) {
        return false;
    }
    if (out_size > 0) {
        e->place = out[0];
    }
    for (size_t i = 1; i < out_size; i++) {
        e->memory[e->place] = out[i];
        /* the habit: only the place within the page goes on */
        e->place = (uint8_t)(e->place / PAGE * PAGE + (e->place + 1) % PAGE);
    }
    for (size_t i = 0; i < in_size; i++) {
        in[i] = e->memory[e->place];
        e->place++;
    }
    return true;
}

/* ---- the commands ---- */

int main(void)
{
    struct fake_eeprom chip = {0};
    const struct bus bus = {exchange, &chip};
    char line[100];
    int number = 0;

    memset(chip.memory, 0xFF, sizeof chip.memory);
    while (fgets(line, sizeof line, stdin) != NULL) {
        char text[42] = "";
        char rest[2] = "";
        uint8_t data[SIZE] = {0};
        unsigned int place = 0;
        unsigned int count = 0;

        number++;
        if (sscanf(line, "write %u %41s %1s", &place, text, rest) == 2 && place <= 1000
            && strlen(text) <= 40) {
            int before = chip.transfers;

            if (eeprom_write(&bus, place, (const uint8_t *)text, strlen(text))) {
                printf("ok, %d transfers\n", chip.transfers - before);
            } else {
                printf("failed\n");
            }
        } else if (sscanf(line, "read %u %u %1s", &place, &count, rest) == 2 && place <= 1000
                   && count >= 1 && count <= SIZE) {
            if (!eeprom_read(&bus, place, data, count)) {
                printf("failed\n");
                continue;
            }
            for (unsigned int i = 0; i < count; i++) {
                putchar(isprint(data[i]) ? data[i] : '.');
            }
            putchar('\n');
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    return 0;
}
