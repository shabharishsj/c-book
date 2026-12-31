#include "flash.h"
#include "store.h"

/* An entry: three words, one behind the other. ENTRY is 3, their number. */
enum { SEQUENCE, VALUE, CHECK, ENTRY };

enum { ENTRIES = WORDS / ENTRY };

#define ERASED 0xFFFFFFFFu
#define EXTRA 0x5A5A1234u               /* so that all zeros are not valid */

struct place {
    int page;
    int entry;
    uint32_t sequence;
    uint32_t value;
};

static uint32_t check_of(uint32_t sequence, uint32_t value)
{
    return (sequence * 31 + value) * 31 ^ EXTRA;
}

/* Looks for the newest valid entry in all pages. */
static bool find_newest(struct place *newest)
{
    bool found = false;

    for (int page = 0; page < PAGES; page++) {
        for (int entry = 0; entry < ENTRIES; entry++) {
            uint32_t sequence = flash_read(page, entry * ENTRY + SEQUENCE);
            uint32_t value = flash_read(page, entry * ENTRY + VALUE);

            if (flash_read(page, entry * ENTRY + CHECK) == check_of(sequence, value)
                && (!found || sequence > newest->sequence)) {
                *newest = (struct place){page, entry, sequence, value};
                found = true;
            }
        }
    }
    return found;
}

static bool is_free(int page, int entry)
{
    for (int i = 0; i < ENTRY; i++) {
        if (flash_read(page, entry * ENTRY + i) != ERASED) {
            return false;
        }
    }
    return true;
}

bool store_load(uint32_t *value)
{
    struct place newest = {0};

    if (!find_newest(&newest)) {
        return false;
    }
    *value = newest.value;
    return true;
}

void store_save(uint32_t value)
{
    struct place newest = {.page = 0, .entry = -1};
    bool found = find_newest(&newest);
    int page = newest.page;
    int entry = newest.entry + 1;

    if (found && newest.value == value) {
        return;                                 /* the best write is none at all */
    }
    while (entry < ENTRIES && !is_free(page, entry)) {
        entry++;                                /* damaged by a power failure */
    }
    if (entry == ENTRIES) {
        page = (page + 1) % PAGES;
        flash_erase(page);
        entry = 0;
    }
    flash_write(page, entry * ENTRY + SEQUENCE, newest.sequence + 1);
    flash_write(page, entry * ENTRY + VALUE, value);
    flash_write(page, entry * ENTRY + CHECK, check_of(newest.sequence + 1, value));
}
