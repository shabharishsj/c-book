#include "settings.h"

#include <assert.h>
#include <stdint.h>

#include "board.h"
#include "crc16.h"

/* There are two places, each one page of the EEPROM. We always write into the one
   that is not in use. A power failure can only destroy the new entry.
   0, 1 number of the entry   2, 3 value   4, 5 not used   6, 7 CRC over the first six */
enum { PLACES = 2, CRC_PLACE = 6 };

enum look { LOOK_FOUND, LOOK_EMPTY, LOOK_UNREADABLE };

struct entry {
    uint16_t number;
    int upper;
};

static unsigned int get16(const uint8_t *b)
{
    return b[0] | (unsigned int)b[1] << 8;
}

static void put16(uint8_t *b, unsigned int value)
{
    b[0] = (uint8_t)value;
    b[1] = (uint8_t)(value >> 8);
}

static enum look look_at(unsigned int place, struct entry *e)
{
    uint8_t b[MEMORY_PAGE];

    if (!board_memory_read(place * MEMORY_PAGE, b, sizeof b)) {
        return LOOK_UNREADABLE;
    }
    e->number = (uint16_t)get16(b);
    e->upper = (int)get16(b + 2);
    if (get16(b + CRC_PLACE) != crc16(CRC16_START, b, CRC_PLACE) || e->upper < UPPER_MIN
        || e->upper > UPPER_MAX) {
        return LOOK_EMPTY;
    }
    return LOOK_FOUND;
}

/* The place in use, or -1. */
static int find(struct entry *newest, bool *complete)
{
    int place = -1;

    *complete = true;
    for (unsigned int i = 0; i < PLACES; i++) {
        struct entry e = {0};
        enum look look = look_at(i, &e);

        if (look == LOOK_UNREADABLE) {
            *complete = false;
        } else if (look == LOOK_FOUND
                   && (place == -1 || (int16_t)(uint16_t)(e.number - newest->number) > 0)) {
            *newest = e;
            place = (int)i;
        }
    }
    return place;
}

int settings_load(void)
{
    struct entry e = {0};
    bool complete = false;

    return find(&e, &complete) == -1 ? UPPER_NORMAL : e.upper;
}

bool settings_save(int upper)
{
    struct entry old = {0};
    bool complete = false;
    int place = find(&old, &complete);
    uint8_t b[MEMORY_PAGE] = {0};

    assert(upper >= UPPER_MIN && upper <= UPPER_MAX);
    if (!complete) {
        return false;                           /* we do not know which one is in use */
    }
    if (place != -1 && old.upper == upper) {
        return true;
    }
    put16(b, old.number + 1u);
    put16(b + 2, (unsigned int)upper);
    put16(b + CRC_PLACE, crc16(CRC16_START, b, CRC_PLACE));
    return board_memory_write((unsigned int)(place + 1) % PLACES * MEMORY_PAGE, b, sizeof b);
}
