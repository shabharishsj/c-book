#ifndef READING_H
#define READING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { READING_SIZE = 8, READING_VERSION = 1 };

struct reading {
    uint8_t sensor;
    uint32_t number;            /* counts up with each message */
    int16_t room;               /* tenths of a degree */
};

void reading_pack(const struct reading *r, uint8_t bytes[READING_SIZE]);

/* false if the message has the wrong size or version. */
bool reading_unpack(struct reading *r, const uint8_t *bytes, size_t size);

#endif
