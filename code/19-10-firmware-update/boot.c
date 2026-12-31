#include "choose.h"
#include "notes.h"
#include "say.h"

#define VTOR (*(volatile uint32_t *)0xE000ED08)

static const uint32_t places[PLACES] = {0x4000, 0x10000};

__attribute__((noreturn)) static void start(const uint32_t *table)
{
    VTOR = (uint32_t)table;
    __asm__ volatile ("dsb\n\t"
                      "isb\n\t"
                      "msr msp, %0\n\t"
                      "bx %1"
                      : : "r" (table[0]), "r" (table[1]));
    __builtin_unreachable();
}

/* If there are no notes yet: erase the sector, and write the magic number. */
static void prepare_notes(int place)
{
    volatile uint32_t *word = &NOTES(place)->magic;

    if (NOTES(place)->magic != NOTES_MAGIC) {
        for (uint32_t i = 0; i < 0x1000 / 4; i++) {
            word[i] = 0xFFFFFFFF;               /* plays the erasing */
        }
        flash_write(&NOTES(place)->magic, NOTES_MAGIC);
    }
}

int main(void)
{
    struct candidate c[PLACES];
    int place = 0;

    for (int i = 0; i < PLACES; i++) {
        const struct header *h = (const struct header *)places[i];

        prepare_notes(i);
        c[i].good = image_is_good(h);
        c[i].version = h->version;
        c[i].tries = tries_of(i);
        c[i].confirmed = NOTES(i)->confirmed == 0;
    }
    place = choose(c);
    if (place < 0) {
        say("boot: nothing to start\n");
        stop();                                 /* here, one would wait for an update */
    }
    if (!c[place].confirmed) {
        flash_write(&NOTES(place)->tries, 0xFFFFFFFE << c[place].tries);
        say_number("boot: a try, number", c[place].tries + 1);
    }
    say(place == 0 ? "boot: A" : "boot: B");
    say_number(", version", c[place].version);
    start((const uint32_t *)(places[place] + HEADER_SIZE));
}
