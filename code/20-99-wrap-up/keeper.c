#include <stdint.h>
#include "board.h"
#include "crc16.h"
#include "keeper.h"

/* An entry fills exactly one page of the EEPROM:
   0, 1  number, goes up with each save    2, 3  target
   4     mode                              5     version of this format
   6, 7  check number, over the other six: a CRC-16 since version 2 */
enum { ENTRY = MEMORY_PAGE, ENTRIES = MEMORY_SIZE / ENTRY, VERSION = 2 };

struct entry {
    uint16_t number;
    struct settings settings;
};

static unsigned int le16(const uint8_t *b)
{
    return b[0] | (unsigned)b[1] << 8;
}

static void put16(uint8_t *b, unsigned int value)
{
    b[0] = (uint8_t)value;
    b[1] = (uint8_t)(value >> 8);
}

static unsigned int check_of(const uint8_t *bytes)
{
    if (bytes[5] != 1) {
        return crc16(CRC16_START, bytes, 6);
    }

    /* An entry of thermostat 12. We still read it, but never write it. */
    unsigned int check = 0x7E57;

    for (int i = 0; i < 6; i++) {
        check = check * 31 + bytes[i];
    }
    return check & 0xFFFF;
}

/* "Nothing there" and "I cannot see it" are different answers. */
enum look { LOOK_FOUND, LOOK_EMPTY, LOOK_UNREADABLE };

static enum look read_entry(unsigned int i, struct entry *e)
{
    uint8_t b[ENTRY];

    if (!board_memory_read(i * ENTRY, b, sizeof b)) {
        return LOOK_UNREADABLE;
    }
    if (le16(b + 6) != check_of(b) || b[5] < 1 || b[5] > VERSION || b[4] >= MODE_COUNT
        || le16(b + 2) < TARGET_MIN || le16(b + 2) > TARGET_MAX) {
        return LOOK_EMPTY;
    }
    e->number = (uint16_t)le16(b);
    e->settings.target = (int)le16(b + 2);
    e->settings.mode = (enum mode)b[4];
    return LOOK_FOUND;
}

/* The place of the newest entry, or -1. *complete becomes false if a place could
   not be read: then there may be a newer one. The numbers may overflow: a is newer
   than b if the way from b to a is the shorter one. */
static int find_newest(struct entry *newest, bool *complete)
{
    int place = -1;

    *complete = true;

    for (unsigned int i = 0; i < ENTRIES; i++) {
        struct entry e = {0};

        enum look look = read_entry(i, &e);

        if (look == LOOK_UNREADABLE) {
            *complete = false;
        }
        if (look == LOOK_FOUND
            && (place == -1 || (int16_t)(uint16_t)(e.number - newest->number) > 0)) {
            *newest = e;
            place = (int)i;
        }
    }
    return place;
}

bool keeper_load(struct settings *s)
{
    struct entry newest = {0};
    bool complete = false;

    /* An older entry is still better than none, so complete does not matter. */
    if (find_newest(&newest, &complete) == -1) {
        return false;
    }
    *s = newest.settings;
    return true;
}

bool keeper_save(const struct settings *s)
{
    struct entry newest = {0};
    uint8_t b[ENTRY];
    bool complete = false;
    int place = find_newest(&newest, &complete);

    if (!complete) {
        return false;                           /* we could overlook the newest one */
    }
    if (place != -1 && newest.settings.target == s->target
        && newest.settings.mode == s->mode) {
        return true;                            /* the best write is none at all */
    }
    put16(b, newest.number + 1u);
    put16(b + 2, (unsigned)s->target);
    b[4] = (uint8_t)s->mode;
    b[5] = VERSION;
    put16(b + 6, check_of(b));
    return board_memory_write((unsigned)(place + 1) % ENTRIES * ENTRY, b, sizeof b);
}
