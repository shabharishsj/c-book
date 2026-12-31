# Flash and EEPROM

In February 2021, the car maker Tesla had to call back 134,951 cars for a repair. Nothing was wrong with the brakes or the motor. The large touchscreen in the middle was failing, and with it the picture of the camera for driving backwards, and the switches for the heating of the windscreen.

The reason was a flash chip of 8 gigabytes, soldered into the computer that drives the screen. The software wrote onto it all the time, whenever the car was awake: notes about everything that happened, so that one could look for faults later. But flash memory does not last for ever. Each cell can be erased and written only a certain number of times. After some years, more and more cells were worn out, and one day, the computer could not start any more.

The cars were not old. Only this one chip was worn out, and had to be replaced. And one could have calculated this in advance, with a few multiplications, before the first car was built.

In this chapter, you learn this calculation. And you build a small store for settings that treats the flash gently, and that survives even if the power fails in the worst possible moment.

::: goals
- Say what flash and EEPROM are good for, and what they cannot do
- Calculate how long a memory lasts
- Store a changing value so that the flash lasts as long as possible
- Survive a power failure during writing
- Avoid writing altogether, where possible
:::

## Memories that do not forget [Core]

| | Flash in the chip | EEPROM | FRAM |
|---|---|---|---|
| erase | whole pages, 1 to 128 KB | not necessary, or done by itself | not necessary |
| write | 2 to 16 bytes, only 1 to 0 | single bytes | single bytes |
| lasts for (each cell) | 10,000 to 100,000 erases | 100,000 to 1,000,000 writes | practically without a limit |
| time for one write | 20 to 100 µs, erasing 1 ms to 1 s | about 5 ms | as fast as RAM |
| price | already there | a small additional chip | expensive |

(**FRAM** is a newer kind of memory, also as a separate chip. It works with tiny crystals that can be switched back and forth, and hardly wears out. But it is expensive, and small.)

You know flash from [Images and flashing](16-12-images-and-flashing.md): erased means all ones, writing only makes zeros, erasing works only by pages. **EEPROM** (*electrically erasable programmable read-only memory*) is its older relative. One can change single bytes in it. Inside, the old content of the cell is erased first, and this is why it takes so long. Many small chips have a few hundred bytes of it, and there are separate ones with I2C, as you have seen in [I2C](17-11-i2c.md).

Why do they wear out at all? Each cell stores a tiny electric charge behind a very thin wall. If the charge is there, one reads a 0, and otherwise a 1. For writing and erasing, the charge is pressed through the wall with a high voltage. Each time, the wall suffers a little. At some time, it no longer holds the charge, or too much is stuck in it. Then nobody can say any more whether the cell contains a 0 or a 1. Reading, on the other hand, costs nothing.

### The calculation

How long does a memory last? Three numbers decide:

- **cycles:** how many times one place can be erased and written again (from the data sheet)
- **places:** over how many places one spreads the writes
- **writes per day**

The result in days is `cycles x places / writes per day`. (This is for the simple case in which each write also needs an erase, because the place is already full.)

```c file=lifetime.c std=gnu17
#include <stdio.h>

static void show(const char *what, double cycles, double places, double per_day)
{
    double years = cycles * places / per_day / 365;

    printf("%-34s %9.2f years\n", what, years);
}

int main(void)
{
    show("flash, 1 place, once per minute", 10000, 1, 24 * 60);
    show("EEPROM, 1 place, once per minute", 100000, 1, 24 * 60);
    show("flash, 1 place, 5 times per day", 10000, 1, 5);
    show("flash, 100 places, once per minute", 10000, 100, 24 * 60);
    return 0;
}
```

```output for=lifetime.c
flash, 1 place, once per minute         0.02 years
EEPROM, 1 place, once per minute        0.19 years
flash, 1 place, 5 times per day         5.48 years
flash, 100 places, once per minute      1.90 years
```

The first line of the output is about a week. So suppose that a device notes its operating time each minute, always at the same place, and erases the page each time before. After a week, this page is worn out. The last line shows the way out: spread the writes over many places.

::: mental-model The visitors' book
A visitors' book lies at the entrance of a museum. If everybody wrote in the first line and rubbed out the name before with an eraser, the paper would have a hole after a few hundred visitors. So everybody writes in the next free line. Only when the page is full does one take a new sheet. If you want to know who was the last one here, look for the last line that is filled in.

**Where this breaks down:** a book has an end. In the flash, one goes back to the first page after the last one, erases it, and begins again. But one such erase now serves hundreds of names, and not only one.
:::

## A store that treats the flash gently [Core]

This is the plan. We take two pages. Each save writes a new **entry** behind the last one, and nothing is erased. Only when the page is full do we erase the *other* page, and go on there. This is called **wear levelling**: the wear is spread evenly.

An entry consists of three numbers: a **sequence number** that goes up with each save, the value, and a check number. When loading, the entry with the highest sequence number among all *valid* ones counts.

```layers alt="Page 0 with entries 1 to 4, full. Page 1 with entries 5 and 6, then two free places. The newest is entry 6."
**Page 0** | 1: 200 | 2: 205 | 3: 210 | 4: 215
**Page 1** | 5: 220 | 6: 215 (newest) | free | free
```

```c file=flash.h
#ifndef FLASH_H
#define FLASH_H

#include <stdbool.h>
#include <stdint.h>

enum { PAGES = 2, WORDS = 32 };         /* so many words of 4 bytes in a page */

/* On the chip, these are register accesses. On the PC, fake-flash.c answers. */
uint32_t flash_read(int page, int word);
void flash_write(int page, int word, uint32_t value);
void flash_erase(int page);

#endif
```

```c file=store.h
#ifndef STORE_H
#define STORE_H

#include <stdbool.h>
#include <stdint.h>

/* The value that was saved last. false: there is none yet. */
bool store_load(uint32_t *value);

/* Does nothing if this value is already there. */
void store_save(uint32_t value);

#endif
```

```c file=store.c std=gnu17 part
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
```

Go through `store_save` slowly, and ask at each line: *what if the power fails exactly now?*

- Before the check number, no matter whether during or after the first two writes: the check number is still `FFFFFFFF`. The entry is not valid, and loading finds the old one. Nothing is lost except the new value.
- *During* the writing of the check number: only some of its bits have arrived. So it is wrong, and the entry is not valid either.
- During erasing: it is the *other* page that is being erased. The newest entry is safe in the page that has just become full.
- After writing the check number: the new entry is valid. Everything is done.

So there is no moment in which both are lost. This is the most important property of this store. The rule behind it: **never destroy the old one before the new one is complete.** You know it from files, where one writes a new file first, and then renames it.

## Pulling the plug at every moment [Core]

This sounds good. But is it true? On a real device, one would have to pull the plug at the right microsecond. With a fake flash, it is easy. It counts every action (writing one word or erasing one page), and at the wished one, the "power fails": the action is only half done, and nothing works after that until the restart.

```c file=fake-flash.h
#ifndef FAKE_FLASH_H
#define FAKE_FLASH_H

#include <stdbool.h>

extern int fake_erases[2];              /* how many times for each page */

void fake_new_chip(void);
void fake_fail_after(int actions);      /* -1: never */
bool fake_power_is_off(void);
void fake_restart(void);

#endif
```

```c file=fake-flash.c std=gnu17 part
#include <string.h>
#include "fake-flash.h"
#include "flash.h"

int fake_erases[PAGES];

static uint32_t cells[PAGES][WORDS];
static int left = -1;
static bool off;

void fake_new_chip(void)
{
    memset(cells, 0xFF, sizeof cells);
    memset(fake_erases, 0, sizeof fake_erases);
    left = -1;
    off = false;
}

void fake_fail_after(int actions)
{
    left = actions;
}

bool fake_power_is_off(void)
{
    return off;
}

void fake_restart(void)
{
    left = -1;
    off = false;
}

/* true: the power fails during this action. */
static bool fails_now(void)
{
    if (left > 0) {
        left--;
    } else if (left == 0) {
        off = true;
        left = -1;
        return true;
    }
    return false;
}

uint32_t flash_read(int page, int word)
{
    return cells[page][word];
}

void flash_write(int page, int word, uint32_t value)
{
    if (off) {
        return;
    }
    if (fails_now()) {
        value |= 0x0000FFFF;                    /* only half of the bits arrive */
    }
    cells[page][word] &= value;
}

void flash_erase(int page)
{
    if (off) {
        return;
    }
    fake_erases[page]++;
    if (fails_now()) {
        memset(cells[page], 0xFF, sizeof cells[page] / 2);      /* only half of it */
        return;
    }
    memset(cells[page], 0xFF, sizeof cells[page]);
}
```

The test saves 50 values. In the first run, the power fails at the first action, in the second run at the second one, and so on, until all have been tried. After the restart, *either* the old *or* the new value must be there, and the store must go on working:

```c file=test-store.c std=gnu17 with="store.c fake-flash.c"
#include <assert.h>
#include <stdio.h>
#include "fake-flash.h"
#include "store.h"

/* false: there were fewer actions, so the power did not fail at all. */
static bool test_power_failure(int after)
{
    uint32_t value = 0;
    uint32_t i = 1;

    fake_new_chip();
    fake_fail_after(after);
    for (; i <= 50 && !fake_power_is_off(); i++) {
        store_save(i * 100);
    }
    if (!fake_power_is_off()) {
        return false;
    }
    i--;                                        /* during this one, it failed */
    fake_restart();
    if (store_load(&value)) {
        assert(value == i * 100 || value == (i - 1) * 100);
    } else {
        assert(i == 1);                         /* there was nothing before */
    }
    store_save(7777);
    assert(store_load(&value) && value == 7777);
    return true;
}

int main(void)
{
    int failures = 0;

    while (test_power_failure(failures)) {
        failures++;                             /* the next time, one action later */
    }
    printf("%d power failures survived\n", failures);

    fake_new_chip();
    for (uint32_t i = 0; i < 1000; i++) {
        store_save(i);
    }
    printf("1000 saves, erased %d and %d times\n", fake_erases[0], fake_erases[1]);
    return 0;
}
```

```output for=test-store.c
154 power failures survived
1000 saves, erased 49 and 50 times
```

50 saves are 150 words, and 4 erases come on top, so 154 actions. The power has failed once at every single one of them, and never was anything lost except the value that was just being written. And then: 1000 saves, and each page was erased only about 50 times. With one place that is erased each time, it would have been 1000 times. Here, the pages are tiny. A real page has perhaps 2048 bytes, and an entry 12. So 170 entries fit into one page, and 340 into both. With 10,000 cycles, this is enough for 340 x 10,000 = 3.4 million saves.

```quiz
Q: The power fails while `store_save` is erasing the other page. What does `store_load` find after the restart?
- [ ] nothing, both pages are damaged :: Only the other one was being erased.
- [x] the last value that was saved :: Yes. It is still in the full page.
- [ ] the new value :: It has not been written yet.
why: First make room somewhere else, then write, and never touch the old one in between.
```

## The best write is none at all [Core]

Wear levelling makes the memory last longer. But often, one can write much less in the first place:

- **Compare.** If the value is already there, do not write. `store_save` does this.
- **Wait.** Somebody turns the knob from 20 to 23 degrees, in 30 small steps. Save only when nothing has changed for 5 seconds. So one write remains out of 30.
- **Collect.** Do not write each log line by itself, but keep them in the RAM, and write 4 KB at once. The price: in a power failure, the last ones are lost.
- **Write at the last moment.** Some devices notice the power failure early enough (the voltage drops, and a large capacitor still delivers current for 20 milliseconds). Then they write once, quickly. The page must already have been erased for this, because erasing would take too long.
- **Leave it out.** Does anybody ever read this log?

::: mistake Saved a million times on the first day
**What you see:** a new device works for one day. The next morning, it has forgotten its settings, and it forgets them again after every start.

**Why:** somebody has put the saving into the main loop, "to be on the safe side". It comes by 1000 times per second. If the saved data contain something that changes all the time, such as the present time, the comparison with the old value does not help. Then 3.4 million saves are used up after 3400 seconds, so in less than an hour.

**How to avoid it:** never save because of the *time*, but because of an *event*. In the test, count the erases, as our fake does. After a simulated day, the number must be what you have calculated.
:::

::: mistake The settings of the old version
**What you see:** after a software update, the device has completely absurd settings: a target of 6,553.6 degrees.

**Why:** the new version has one more member in `struct settings`. The bytes in the flash are from the old one, and their check number is right. But the new program looks for the target at a place where something else was before. (6,553.6 are 65,536 tenths, a 1 that was moved by two bytes.)

**How to avoid it:** put a **version number** into each entry. If it is an unknown one, take the start values. If it is a known older one, convert it. And check each value for whether it makes sense, even if the check number is right.
:::

::: tip Think of the last day
Write down the expected lifetime where everybody finds it: "5 saves per day, 340 entries in 2 pages, 10,000 cycles: 1800 years." Put it as a comment beside the code that saves. If somebody wants to change this later to "every minute", they read it, and calculate anew.
:::

::: in-firmware The core stands still
If your program runs from the same flash that is being erased, the core cannot fetch any instructions in the meantime. Depending on the chip, it stands still for up to a second. No interrupt is served, and characters at the UART are lost. So one saves at a moment when nothing important is happening, or puts the function and all necessary interrupts into the RAM, as in [Attributes and placement](16-10-attributes-and-placement.md). Some chips have two *banks*: one can be erased while the program runs from the other.
:::

::: wondering
**What does an SSD or a memory card do?** The same, only much larger. In each of them, there is a small computer that spreads the writes over all cells. It tells the PC "place 5", but in truth, this is somewhere else each time. That is why such cards can also break if one pulls them out while they are being written: then this computer loses its table of what is where.

**How does one know that a cell is worn out?** One reads back after writing. If it is not what was written, one marks this page as bad, and never uses it again (*bad block management*). Large flash chips (NAND) even come out of the factory with a few bad pages.
:::

## Several values [Deeper]

For one number, `store.c` is enough. For ten different settings, there are two ways. Either one stores the whole structure each time. This is simple, and with a few dozen bytes, it is the best way. Or each entry gets a **key** in addition: "setting 3 is now 215". When loading, the last entry for each key counts.

Then there is one more task. When the page is full, the *newest entry of each key* has to be copied into the new page, before the old one is erased. This is called **compaction** or *garbage collection*. And the order is again decisive: first copy everything, then write a sign "this page is complete", and only then erase the old one. You will build the copying in exercise 5. (There, the power does not fail, so the sign is not necessary.)

There are ready-made libraries for this, and they have been tested by many people: *LittleFS* is a small file system that survives power failures. The makers of chips offer "EEPROM emulation". And Zephyr has *NVS*. After this chapter, you can read their documentation, and you know what they must be able to do.

## Exercises [Core]

They run on the PC. Save your answers in `my-work/17-14/`.

::: exercise 1 How many days?
What does this program print? Calculate it on paper. Which of the three is good enough for a device that is to last for ten years?

```c file=ex1.c std=gnu17
#include <stdio.h>

int main(void)
{
    const long cycles = 10000;

    printf("%ld days\n", cycles / (24 * 60));
    printf("%ld days\n", cycles / 24);
    printf("%ld days\n", cycles * 2 * 100 / (24 * 60));
    return 0;
}
```

The three are: once per minute in one place, once per hour in one place, and once per minute with two pages of 100 entries each.

::: hint
A day has 1440 minutes.
:::

::: solution
```output for=ex1.c
6 days
416 days
1388 days
```

Six days, a good year, and nearly four years. So none of them is enough for ten years. Once per hour with two pages of 100 entries would be 83,333 days, more than 200 years.
:::
:::

::: exercise 2 Only when it is quiet
Complete `saver_update`. It is called once per second with the present value. It must call `save` only if the value is different from the one saved last *and* it has been the same in `QUIET` calls in a row. (So with QUIET 5, at the fifth call with the same new value.) At the beginning, 200 is saved. The program should print a single line, `second 11: saved 220`.

```c file=ex2-start.c std=gnu17 starter
#include <stdio.h>

enum { QUIET = 5 };

struct saver {
    int saved;                                  /* what is in the flash */
    int seen;                                   /* the value of the last call */
    int same;                                   /* so many calls in a row */
};

static void save(struct saver *s, int second, int value)
{
    printf("second %d: saved %d\n", second, value);
    s->saved = value;
}

static void saver_update(struct saver *s, int second, int value)
{
    /* TODO */
    (void)s;
    (void)second;
    (void)value;
    (void)save;
}

int main(void)
{
    const int values[] = {200, 200, 205, 210, 215, 215, 215, 220, 220, 220, 220, 220, 220,
                          200, 220, 220, 220, 220, 220, 220};
    struct saver s = {.saved = 200, .seen = 200};

    for (int i = 0; i < 20; i++) {
        saver_update(&s, i, values[i]);
    }
    return 0;
}
```

::: hint
This is the debouncer from [Button debounce](17-02-button-debounce.md), in seconds instead of milliseconds.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdio.h>

enum { QUIET = 5 };

struct saver {
    int saved;                                  /* what is in the flash */
    int seen;                                   /* the value of the last call */
    int same;                                   /* so many calls in a row */
};

static void save(struct saver *s, int second, int value)
{
    printf("second %d: saved %d\n", second, value);
    s->saved = value;
}

static void saver_update(struct saver *s, int second, int value)
{
    if (value == s->seen) {
        s->same++;
    } else {
        s->seen = value;
        s->same = 1;
    }
    if (value != s->saved && s->same >= QUIET) {
        save(s, second, value);
    }
}

int main(void)
{
    const int values[] = {200, 200, 205, 210, 215, 215, 215, 220, 220, 220, 220, 220, 220,
                          200, 220, 220, 220, 220, 220, 220};
    struct saver s = {.saved = 200, .seen = 200};

    for (int i = 0; i < 20; i++) {
        saver_update(&s, i, values[i]);
    }
    return 0;
}
```

```output for=ex2.c
second 11: saved 220
```

Six changes, and one write. The short jump to 200 and back does not cost anything, because the value is the saved one again in the end.
:::
:::

::: exercise 3 The wrong order
This store has only one place in each of two pages, and saves alternately. But if the power fails at a bad moment, the last value is gone. Repair `save`. The program tries all four moments, and should print `survived 4 of 4`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

struct entry {
    int number;                                 /* 0: erased */
    int value;
    bool valid;
};

static struct entry pages[2];
static int steps_left;

/* false: the power has failed. */
static bool step(void)
{
    return steps_left-- > 0;
}

static int newest(void)
{
    return pages[1].valid && (!pages[0].valid || pages[1].number > pages[0].number);
}

static void save(int value)
{
    int old = newest();
    int next = !old;
    int number = pages[old].number + 1;

    if (!step()) {
        return;
    }
    pages[old].valid = false;                   /* the old one is out of date */
    if (!step()) {
        return;
    }
    pages[next] = (struct entry){0};            /* erase */
    if (!step()) {
        return;
    }
    pages[next].number = number;
    pages[next].value = value;
    if (!step()) {
        return;
    }
    pages[next].valid = true;
}

int main(void)
{
    int survived = 0;

    for (int moment = 0; moment < 4; moment++) {
        pages[0] = (struct entry){.number = 7, .value = 200, .valid = true};
        pages[1] = (struct entry){.number = 6, .value = 195, .valid = true};
        steps_left = moment;
        save(210);

        const struct entry *e = &pages[newest()];

        survived += e->valid && (e->value == 200 || e->value == 210);
    }
    printf("survived %d of 4\n", survived);
    return 0;
}
```

::: hint
Is it necessary at all to mark the old one as invalid?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

struct entry {
    int number;                                 /* 0: erased */
    int value;
    bool valid;
};

static struct entry pages[2];
static int steps_left;

/* false: the power has failed. */
static bool step(void)
{
    return steps_left-- > 0;
}

static int newest(void)
{
    return pages[1].valid && (!pages[0].valid || pages[1].number > pages[0].number);
}

static void save(int value)
{
    int old = newest();
    int next = !old;
    int number = pages[old].number + 1;

    if (!step()) {
        return;
    }
    pages[next] = (struct entry){0};            /* erase */
    if (!step()) {
        return;
    }
    pages[next].number = number;
    pages[next].value = value;
    if (!step()) {
        return;
    }
    pages[next].valid = true;                   /* the higher number wins */
}

int main(void)
{
    int survived = 0;

    for (int moment = 0; moment < 4; moment++) {
        pages[0] = (struct entry){.number = 7, .value = 200, .valid = true};
        pages[1] = (struct entry){.number = 6, .value = 195, .valid = true};
        steps_left = moment;
        save(210);

        const struct entry *e = &pages[newest()];

        survived += e->valid && (e->value == 200 || e->value == 210);
    }
    printf("survived %d of 4\n", survived);
    return 0;
}
```

```output for=ex3.c
survived 4 of 4
```

The old entry need not be touched at all. As soon as the new one is valid, its higher number makes the old one out of date. The marking was meant to be tidy, and was just what made it dangerous.
:::
:::

::: exercise 4 Will it last?
Write `ex4.c`, a planner. `./ex4 CYCLES PAGES PAGE_BYTES YEARS` gets the data of the flash (cycles for each page, number of pages that are used in turn, bytes for each page) and the wished lifetime in years. Standard input contains one line for each kind of entry: `NAME BYTES PER_DAY`, for example `target 12 5`: 12 bytes, 5 times per day. (PER_DAY may have decimals.) All entries are written one after the other into the same log.

For each line, print how many bytes it writes per day, and which part of all writing this is, in the order of the input, rounded to whole numbers. Then `lasts N.N years`, and as the last line `ok` if this is at least YEARS, or otherwise `too short`. The lifetime is `CYCLES x PAGES x PAGE_BYTES / bytes per day / 365`. If all PER_DAY are 0 (then all percentages are 0 as well), or if there is no line at all: `lasts for ever` and `ok`.

For `./ex4 10000 2 2048 10` and the lines `target 12 5` and `hours 12 24`:

```text
target: 60 bytes per day (17%)
hours: 288 bytes per day (83%)
lasts 322.5 years
ok
```


It returns 0 for `ok` and 1 for `too short`. All four arguments are whole numbers from 1 to 1,000,000,000, NAME has at most 15 characters, BYTES is from 1 to 1,000,000, PER_DAY from 0 to 100,000,000, and there are at most 50 lines. Wrong use: `Usage: ex4 CYCLES PAGES PAGE_BYTES YEARS` on stderr and 2. A wrong line, or too many: `line N: wrong` on stderr and 2.

::: hint
For the percentages, one needs the sum first. So store all lines, and print them afterwards.
:::

::: solution
```c file=ex4.c std=gnu17 args="10000 2 2048 10" input="target 12 5\nhours 12 24\nlog 40 1440\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 50, NAME = 16, NUMBERS = 4 };

struct kind {
    char name[NAME];
    double per_day;                             /* in bytes */
};

static bool parse(const char *text, double *n)
{
    char *end = NULL;
    long value = strtol(text, &end, 10);

    *n = (double)value;
    return end != text && *end == '\0' && value >= 1 && value <= 1000000000;
}

int main(int argc, char *argv[])
{
    static struct kind kinds[MOST];
    double n[NUMBERS] = {0};
    char line[100];
    int count = 0;
    double total = 0;
    bool usage_ok = argc == 1 + NUMBERS;

    for (int i = 0; usage_ok && i < NUMBERS; i++) {
        usage_ok = parse(argv[1 + i], &n[i]);
    }
    if (!usage_ok) {
        fprintf(stderr, "Usage: ex4 CYCLES PAGES PAGE_BYTES YEARS\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        long bytes = 0;
        double times = 0;
        char rest[2] = "";

        if (count == MOST
            || sscanf(line, "%15s %ld %lf %1s", kinds[count].name, &bytes, &times, rest) != 3
            || bytes < 1 || bytes > 1000000 || !(times >= 0 && times <= 1e8)) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        kinds[count].per_day = (double)bytes * times;
        total += kinds[count].per_day;
        count++;
    }
    for (int i = 0; i < count; i++) {
        printf("%s: %.0f bytes per day (%.0f%%)\n", kinds[i].name, kinds[i].per_day,
               total > 0 ? kinds[i].per_day / total * 100 : 0);
    }
    if (total <= 0) {
        printf("lasts for ever\nok\n");
        return 0;
    }

    double years = n[0] * n[1] * n[2] / total / 365;
    bool ok = years >= n[3];

    printf("lasts %.1f years\n%s\n", years, ok ? "ok" : "too short");
    return ok ? 0 : 1;
}
```

```output for=ex4.c stream=stdout
target: 60 bytes per day (0%)
hours: 288 bytes per day (0%)
log: 57600 bytes per day (99%)
lasts 1.9 years
too short
```

```output for=ex4.c stream=stdout args="10000 2 2048 10" input="target 12 5\nhours 12 24\n" exit=0
target: 60 bytes per day (17%)
hours: 288 bytes per day (83%)
lasts 322.5 years
ok
```

```output for=ex4.c args="10000 2" input="" exit=2
Usage: ex4 CYCLES PAGES PAGE_BYTES YEARS
```

The log alone causes 99 percent of the wear. Without it, the same flash lasts for centuries. This is what somebody should have calculated for the screens in the cars.
:::
:::

::: challenge 5 A store with keys
Write `ex5.c`, a store for several settings, with compaction. The simulated flash has 2 pages with SLOTS entries each. `./ex5 SLOTS` (2 to 100) reads commands from standard input:

- `set KEY VALUE` (KEY 0 to 99, VALUE 0 to 9999): if the key already has this value, nothing happens. Otherwise, a new entry is written into the active page. If it is full, a compaction comes first: the newest value of each key (in the order of the keys) is copied into the other page. From then on, this one is active, and the old one is erased. If the page is still full after that, print `full`, and the value is not stored. (So during the compaction, the old value of this key is still copied. The new one is written after it.)
- `get KEY`: prints `KEY = VALUE` or `KEY is not set`
- `stats`: prints `used N of SLOTS, erased N`: how many entries there are in the active page, and how many times a page has been erased all in all.

At the beginning, both pages are erased, and page 0 is active. A wrong line: `line N: wrong` on stderr and exit status 2. Wrong use: `Usage: ex5 SLOTS` on stderr and 2.

Then answer: what happens if the number of different keys is nearly as large as SLOTS?

::: hint
`find(page, key)` goes through the page from the back to the front. The first hit is the newest one.
:::

::: solution
```c file=ex5.c std=gnu17 args="4" input="set 1 10\nset 2 20\nset 1 11\nset 1 11\nstats\nset 1 12\nstats\nset 3 30\nstats\nget 1\nget 2\nget 9\nset 4 40\nset 5 50\nset 6 60\nstats\nget 6\nget 3\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PAGES = 2, MOST_SLOTS = 100, KEYS = 100, LARGEST = 9999 };

struct entry {
    int key;
    int value;
};

struct store {
    struct entry pages[PAGES][MOST_SLOTS];
    int used;                                   /* entries in the active page */
    int active;
    int slots;
    int erased;
};

/* The newest entry for this key, or NULL. */
static const struct entry *find(const struct store *s, int key)
{
    for (int i = s->used - 1; i >= 0; i--) {
        if (s->pages[s->active][i].key == key) {
            return &s->pages[s->active][i];
        }
    }
    return NULL;
}

static void compact(struct store *s)
{
    int other = (s->active + 1) % PAGES;
    int count = 0;

    for (int key = 0; key < KEYS; key++) {
        const struct entry *e = find(s, key);

        if (e != NULL) {
            s->pages[other][count] = *e;
            count++;
        }
    }
    /* Only now is the new page complete. The old one may go. */
    s->active = other;
    s->used = count;
    s->erased++;
}

static bool set(struct store *s, int key, int value)
{
    const struct entry *old = find(s, key);

    if (old != NULL && old->value == value) {
        return true;
    }
    if (s->used == s->slots) {
        compact(s);
    }
    if (s->used == s->slots) {
        return false;
    }
    s->pages[s->active][s->used] = (struct entry){key, value};
    s->used++;
    return true;
}

int main(int argc, char *argv[])
{
    static struct store s;
    char line[100];
    char *end = NULL;
    long slots = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int number = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || slots < 2 || slots > MOST_SLOTS) {
        fprintf(stderr, "Usage: ex5 SLOTS\n");
        return 2;
    }
    s.slots = (int)slots;
    while (fgets(line, sizeof line, stdin) != NULL) {
        int key = 0;
        int value = 0;
        char rest[2] = "";

        number++;
        if (sscanf(line, "set %d %d %1s", &key, &value, rest) == 2 && key >= 0 && key < KEYS
            && value >= 0 && value <= LARGEST) {
            if (!set(&s, key, value)) {
                printf("full\n");
            }
        } else if (sscanf(line, "get %d %1s", &key, rest) == 1 && key >= 0 && key < KEYS) {
            const struct entry *e = find(&s, key);

            if (e != NULL) {
                printf("%d = %d\n", key, e->value);
            } else {
                printf("%d is not set\n", key);
            }
        } else if (strcmp(line, "stats\n") == 0) {
            printf("used %d of %d, erased %d\n", s.used, s.slots, s.erased);
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
used 3 of 4, erased 0
used 4 of 4, erased 0
used 3 of 4, erased 1
1 = 12
2 = 20
9 is not set
full
full
used 4 of 4, erased 3
6 is not set
3 = 30
```

```output for=ex5.c args="1" input="" exit=2
Usage: ex5 SLOTS
```

If nearly every place is occupied by a different key, each compaction makes room for only one or two new entries. Then nearly every save leads to an erase, and the wear levelling is gone. So the rule is: at most half of a page should be occupied after a compaction. SSDs have the same problem. That is why they become slow, and wear out faster, when they are almost full.
:::
:::

## Quiz [Core]

```quiz
Q: A flash page lasts for 10,000 erases. You save once per hour, and erase the page each time. How long does it last?
- [ ] 10,000 days :: This would be with one save per day.
- [x] a little more than a year :: Yes. 10,000 hours are 417 days.
- [ ] for ever, reading costs nothing :: But you are writing.
why: Calculate before you build. With 100 entries for each page, it would be more than 100 years.

Q: What is the task of the check number in an entry?
- [ ] It makes the flash last longer :: It even needs more room.
- [x] It says whether the entry was written completely :: Yes. It is written last.
- [ ] It keeps the settings secret :: Everybody can read them.
why: After a power failure, there may be half an entry. It must be recognised, and ignored.

Q: In which order does one save safely?
- [ ] erase the old value, then write the new one :: If the power fails in between, both are gone.
- [ ] mark the old one as invalid, then write the new one :: This is the same mistake in another form.
- [x] write the new one completely, and only then touch the old one :: Yes. At each moment, one of them is valid.
why: The same rule applies to files and to updates of the whole program.

Q: A user turns a knob quickly from 50 to 80. When do you save?
- [ ] at each step, so that nothing is lost :: These would be 30 writes.
- [ ] once per second :: Then also when nobody touches anything.
- [x] when the value has not changed for a few seconds, and only if it is a new one :: Yes.
why: An event, and quiet after it. Like debouncing.

Q: After an update, the check number of the settings is right, but their content is nonsense. What was forgotten?
- [x] a version number for the format :: Yes. The bytes are intact, but now they mean something different.
- [ ] wear levelling :: This has nothing to do with the meaning.
- [ ] `volatile` :: The values are read correctly.
why: A check number only proves that nothing has been damaged.
```

::: summary
- Flash and EEPROM keep their content without power, but each cell wears out through writing. Reading costs nothing.
- Lifetime = cycles x places / writes. Calculate it before you build.
- Wear levelling: write new entries behind the old ones, and erase only when everything is full.
- First write the new one completely, with a check number at the end. Only then may the old one go.
- Write only for an event, only if something has changed, and wait until it is quiet.

| Situation | Solution |
|---|---|
| a few settings, rarely changed | a store with two pages, or EEPROM |
| many small values | with keys and compaction, or a ready library |
| changes every second | FRAM, or RAM with a battery (backup registers) |
| large log files | collect, write in blocks, file system for flash |
| format changed | version number |
:::

You now know the most important peripherals. There are more: for sound, for memory cards, for networks, for radio, and the one with which you plug everything into your PC. Nobody knows all of them in detail. But one should know what they can do, and what they are made of. This is the subject of [Other buses](17-15-other-buses.md).
