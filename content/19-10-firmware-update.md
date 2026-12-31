# Firmware update

In August 2017, about 500 front doors in the United States could no longer be opened with their code.

The doors had electronic locks from the company LockState. The owner sets a code over the internet, and guests type it in. Many people who rented out a flat used such a lock, because they did not have to hand over a key. The locks were connected to the network, and the company could send them a new firmware without anybody noticing.

One day, it sent a new version to the wrong devices. The firmware was made for the model 7000i, but it went to locks of the older model 6000i. The locks accepted it and installed it. The new program did not fit the hardware. Not only did the keypad stop working. The locks could no longer reach the network either, and so it was impossible to send them a corrected version. The owners had to take their locks off the door and send them in, or wait for a new one. (There was also a normal key, for those who had it with them.)

Let us look at what was missing:

| Question that nobody asked | Who could have asked it? |
|---|---|
| Is this firmware for me? | the lock, before installing |
| Does the new program work at all? | the lock, after the first start |
| If not: is the old one still there? | the lock |
| Do we really send it to all devices at once? | the company |

In this chapter, you build a device that asks the first three questions. It has room for two programs, tries out a new one, and goes back to the old one by itself if the new one fails.

::: goals
- Explain why an update must never overwrite the running program
- Test an update against a power failure at every moment
- Build a bootloader for two places, A and B
- Let a new program prove itself, and go back by itself if it fails
- Transfer a program in pieces, and notice which ones are missing
:::

## The most dangerous minute [Core]

An update writes some 100 kilobytes into the flash. This takes seconds, perhaps minutes. During this time, anything can happen: somebody pulls the plug, the battery is empty, the network goes down.

How dangerous is this? It can be tried out. This program for the PC plays an update that needs 35 writes. It switches the power off after 0 writes, then after 1, after 2, and so on. After each one, it looks whether there is still a program that can be started. It does this once for a device with a single place for the program, which is overwritten, and once for a device with two places:

```c file=cut.c std=gnu17
/* On the PC: switches the power off at every possible moment of an update.
   (To keep it short, bytes can be written here without erasing.) */
#include <stdio.h>
#include <string.h>

enum { SIZE = 32 };                             /* bytes of a program */

struct place {
    unsigned char program[SIZE];
    unsigned char sum;                          /* plays the CRC */
    unsigned char valid;                        /* plays the magic number: 1 */
};

static int power;                               /* so many writes are still possible */

static void write_byte(unsigned char *place, unsigned char value)
{
    if (power > 0) {
        *place = value;
        power--;
    }
}

static unsigned char sum_of(const struct place *p)
{
    unsigned char sum = 0;

    for (int i = 0; i < SIZE; i++) {
        sum = (unsigned char)(sum + p->program[i]);
    }
    return sum;
}

static int is_good(const struct place *p)
{
    return p->valid == 1 && p->sum == sum_of(p);
}

static void update(struct place *to, const struct place *new_one)
{
    write_byte(&to->valid, 0xFF);               /* first: no longer valid */
    for (int i = 0; i < SIZE; i++) {
        write_byte(&to->program[i], new_one->program[i]);
    }
    write_byte(&to->sum, new_one->sum);
    write_byte(&to->valid, 1);                  /* last of all: valid */
}

/* Tries all moments. Returns how many times the device was left without a program. */
static int broken_devices(int places)
{
    int broken = 0;

    for (int moment = 0; moment <= SIZE + 3; moment++) {
        struct place old = {.program = "the old program, it works", .valid = 1};
        struct place new_one = {.program = "the new program, much better", .valid = 1};
        struct place flash[2] = {0};

        old.sum = sum_of(&old);
        new_one.sum = sum_of(&new_one);
        flash[0] = old;
        power = moment;
        update(&flash[places - 1], &new_one);   /* with one place: over itself */
        broken += !is_good(&flash[0]) && !is_good(&flash[1]);
    }
    return broken;
}

int main(void)
{
    printf("one place:  %d of %d devices are broken\n", broken_devices(1), SIZE + 4);
    printf("two places: %d of %d devices are broken\n", broken_devices(2), SIZE + 4);
    return 0;
}
```

```output for=cut.c
one place:  34 of 36 devices are broken
two places: 0 of 36 devices are broken
```

`power` counts how many more writes are possible. When it is 0, `write_byte` does nothing any more, as in a device without power.

With *one* place, nearly every moment is deadly. Only two are not: the one before the first write, and the one after the last. With *two* places, there is no dangerous moment at all, because the old program is never touched.

This is the first law of updates: **never write over what is still needed.**

Look also at the order in `update`. First, the place is marked as invalid, then the program is written, and the mark "valid" comes last. So a half-written program can never look like a complete one. The checksum would notice it as well, but two safety nets are better than one.

::: mental-model The bridge beside the bridge
A town has only one bridge over the river, and it is old. Nobody would tear it down first and then begin to build a new one. One builds the new bridge beside the old one. When it is finished, the first lorries drive over it, slowly, and somebody watches. Only when it has proved itself does the traffic change over. If it shakes, everybody drives over the old one again.

**Where this breaks down:** one tears down the old bridge in the end. In a device, it stays, and becomes the building site for the *next* update.
:::

## Two places: A and B [Core]

So the flash is divided like this:

```layers alt="The flash: bootloader from 0 on, place A from 0x4000 on with 48 KB, place B from 0x10000 on with 48 KB, and two sectors for notes from 0x1C000 on."
0x00000 | bootloader | 16 KB
0x04000 | place A | header + program, 48 KB
0x10000 | place B | header + program, 48 KB
0x1C000 | notes for A | has this program proved itself?
0x1D000 | notes for B | the same, in a sector of its own
```

If the program in A is running, an update is written to B, and the other way round. While it is being written, the device goes on working, perhaps with short pauses. Only at the end does it restart.

The *running application* does this work, because it knows the network. It goes through these steps:

1. Erase the notes of the free place.
2. Erase the free place itself.
3. Receive the image piece by piece, and write it. But leave out the first word of the header, the magic number.
4. Check the CRC over everything that is now in the flash.
5. Only if it is right: write the magic number. This is the mark "valid". It comes last.
6. Restart.

If the power fails before step 5, the bootloader finds no magic number there, and starts the old program. (We do not write this receiver here. In our experiments, the emulator puts the finished image into the free place.)

There are other ways, and each one has its price:

| Way | Flash needed | Advantage | Disadvantage |
|---|---|---|---|
| one place, the bootloader receives | 1 × | little flash | the device stands still, and without a complete update, it has nothing |
| A and B | 2 × | simple, quick, and the old version stays | each program must be built *twice*, for both addresses |
| always run from A, B is only a store. The bootloader exchanges them | 2 × and a little more | built once | exchanging takes long, and must itself survive a power failure |
| store on an external flash chip | 1 ×, plus a chip | cheap memory | one more part |

Why must it be built twice? In a program, there are many fixed addresses, for example those of the functions in the vector table. A program that was linked for 0x4100 does not run at 0x10100. This is the reason for the way in the third row, "always run from A", which MCUboot uses normally. We take A and B, because it is the easiest to understand.

### The header knows the device

```c file=startup.c hidden part
#include <stdint.h>

/* Places from the linker script. Only their addresses are interesting. */
extern uint32_t stack_top;
extern uint32_t data_source;                    /* in the flash */
extern uint32_t data_begin;
extern uint32_t data_end;
extern uint32_t bss_begin;
extern uint32_t bss_end;

int main(void);
void stop(void);

/* The first function of all. */
void reset(void)
{
    const uint32_t *from = &data_source;

    for (uint32_t *to = &data_begin; to < &data_end; to++) {
        *to = *from;
        from++;
    }
    for (uint32_t *to = &bss_begin; to < &bss_end; to++) {
        *to = 0;
    }
    main();
    stop();                                     /* only for our experiments */
    for (;;) {
        /* main must not return. If it does, stay here. */
    }
}

/* For everything for which the program has no function of its own. */
void unexpected(void)
{
    for (;;) {
        /* stay here, so that the debugger can find us */
    }
}

/* weak: if the program defines a function with this name, it wins. */
__attribute__((weak, alias("unexpected"))) void nmi(void);
__attribute__((weak, alias("unexpected"))) void fault(void);
__attribute__((weak, alias("unexpected"))) void svc(void);
__attribute__((weak, alias("unexpected"))) void pendsv(void);
__attribute__((weak, alias("unexpected"))) void systick(void);

/* The peripherals of our board, in the order of its manual. */
__attribute__((weak, alias("unexpected"))) void uart0_receive(void);
__attribute__((weak, alias("unexpected"))) void uart0_send(void);
__attribute__((weak, alias("unexpected"))) void timer0(void);
__attribute__((weak, alias("unexpected"))) void timer1(void);
__attribute__((weak, alias("unexpected"))) void dualtimer(void);

typedef void (*handler)(void);

__attribute__((section(".vectors"), used))
static const union {
    const void *stack;
    handler function;
} vectors[16 + 32] = {
    [0] = {.stack = &stack_top},
    [1] = {.function = reset},
    [2] = {.function = nmi},
    [3] = {.function = fault},                  /* HardFault */
    [4] = {.function = fault},                  /* memory protection */
    [5] = {.function = fault},                  /* bus */
    [6] = {.function = fault},                  /* invalid instruction */
    [11] = {.function = svc},
    [14] = {.function = pendsv},
    [15] = {.function = systick},
    [16 + 0] = {.function = uart0_receive},
    [16 + 1] = {.function = uart0_send},
    [16 + 8] = {.function = timer0},
    [16 + 9] = {.function = timer1},
    [16 + 10] = {.function = dualtimer}
};
```

```c file=say.h hidden
#ifndef SAY_H
#define SAY_H

#include <stdint.h>

void say(const char *text);
void say_hex(const char *name, uint32_t value);         /* name 0x0000002a */
void say_number(const char *name, uint32_t value);      /* name 42 */

/* Ends the program, and QEMU with it. Only for trying things out. */
void stop(void);

#endif
```

```c file=say.c hidden part
#include "say.h"

#define UART_DATA (*(volatile uint32_t *)0x40004000)
#define UART_STATE (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL (*(volatile uint32_t *)0x40004008)
#define UART_DIVIDER (*(volatile uint32_t *)0x40004010)

enum { SENDER_FULL = 1u << 0, SENDER_ON = 1u << 0 };

void say(const char *text)
{
    UART_DIVIDER = 217;                 /* 25 MHz / 115200 */
    UART_CONTROL = SENDER_ON;
    for (; *text != '\0'; text++) {
        while (UART_STATE & SENDER_FULL) {
            /* wait until there is room */
        }
        UART_DATA = (unsigned char)*text;
    }
}

void say_hex(const char *name, uint32_t value)
{
    char text[] = " 0x00000000\n";

    for (int i = 0; i < 8; i++) {
        text[10 - i] = "0123456789abcdef"[value & 15];
        value >>= 4;
    }
    say(name);
    say(text);
}

void say_number(const char *name, uint32_t value)
{
    char text[13];
    int place = 11;

    text[11] = '\n';
    text[12] = '\0';
    do {
        place--;
        text[place] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0);
    say(name);
    say(" ");
    say(text + place);
}

/* Semihosting: asks the debugger, here QEMU, to end the program. */
void stop(void)
{
    register int operation __asm__("r0") = 0x18;
    register int reason __asm__("r1") = 0x20026;

    __asm__ volatile ("bkpt 0xAB" : "+r" (operation) : "r" (reason) : "memory");
    for (;;) {
        /* without a debugger, we stay here */
    }
}

/* The core comes here after a fault. See startup.c. */
void fault(void)
{
    uint32_t reason = *(volatile uint32_t *)0xE000ED28;

    say("fault");
    if (reason & 1u << 15) {
        say_hex(" at", *(volatile uint32_t *)0xE000ED38);
    } else {
        say_hex(", reason", reason);
    }
    stop();
}
```

```c file=boot.ld hidden part
/* The bootloader: the first 16 KB of the flash. */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 16K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K - 16
}
ENTRY(reset)
flash_begin = ORIGIN(flash);
flash_end = ORIGIN(flash) + LENGTH(flash);
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash
    .data :
    {
        data_begin = .;
        *(.data*)
        . = ALIGN(4);
        *(.ramfunc*)
        . = ALIGN(4);
        data_end = .;
    } > ram AT > flash
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
}
```

```c file=a.ld hidden part
/* The application in place A. */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00004100, LENGTH = 48K - 256
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K - 16
}
ENTRY(reset)
flash_begin = ORIGIN(flash);
flash_end = ORIGIN(flash) + LENGTH(flash);
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash
    .data :
    {
        data_begin = .;
        *(.data*)
        . = ALIGN(4);
        *(.ramfunc*)
        . = ALIGN(4);
        data_end = .;
    } > ram AT > flash
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
}
```

```c file=b.ld hidden part
/* The application in place B. */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00010100, LENGTH = 48K - 256
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K - 16
}
ENTRY(reset)
flash_begin = ORIGIN(flash);
flash_end = ORIGIN(flash) + LENGTH(flash);
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash
    .data :
    {
        data_begin = .;
        *(.data*)
        . = ALIGN(4);
        *(.ramfunc*)
        . = ALIGN(4);
        data_end = .;
    } > ram AT > flash
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
}
```

```c file=restart.h hidden
#ifndef RESTART_H
#define RESTART_H

#include <stdint.h>

#define AIRCR (*(volatile uint32_t *)0xE000ED0C)

static inline void restart(void)
{
    __asm__ volatile ("dsb");
    AIRCR = 0x05FA0004;                         /* key, and the bit SYSRESETREQ */
    for (;;) {
        /* the reset comes in a moment */
    }
}

#endif
```

```c file=image.h
#ifndef IMAGE_H
#define IMAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    PLACES = 2,                                 /* A and B */
    PLACE_SIZE = 0xC000,                        /* 48 KB each, with the header */
    HEADER_SIZE = 0x100,
    PRODUCT = 6000                              /* our device. Other devices, other number */
};

#define IMAGE_MAGIC 0x31474D49u                 /* "IMG1" */

struct header {
    uint32_t magic;
    uint32_t product;                           /* for which device is it? */
    uint32_t version;
    uint32_t size;                              /* of the program, without header */
    uint32_t crc;                               /* CRC-32 of the program */
};

uint32_t crc32(const void *data, size_t size);
bool image_is_good(const void *image);

#endif
```

Compared with the [last chapter](19-09-bootloader.md), there is one new member: `product`. This is the number of the model. And `image_is_good` checks it, together with everything else:

```c file=image.c part
#include "image.h"

uint32_t crc32(const void *data, size_t size)
{
    const unsigned char *p = data;
    uint32_t crc = 0xFFFFFFFF;

    for (size_t i = 0; i < size; i++) {
        crc ^= p[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320 : 0);
        }
    }
    return ~crc;
}

bool image_is_good(const void *image)
{
    const struct header *h = image;

    return h->magic == IMAGE_MAGIC && h->product == PRODUCT && h->size >= 8
           && h->size <= PLACE_SIZE - HEADER_SIZE
           && crc32((const unsigned char *)image + HEADER_SIZE, h->size) == h->crc;
}
```

This one comparison, `h->product == PRODUCT`, would have saved the 500 locks.

### Which one is started?

This is the most important decision, so it gets a file of its own, without any access to the hardware. It can be tested on the PC:

```c file=choose.h
#ifndef CHOOSE_H
#define CHOOSE_H

#include <stdbool.h>
#include <stdint.h>

#include "image.h"

enum { MOST_TRIES = 3 };

/* What the bootloader knows about one place. */
struct candidate {
    bool good;                                  /* header and CRC are right */
    uint32_t version;
    uint32_t tries;                             /* started so many times without success */
    bool confirmed;                             /* the program has said: I work */
};

/* The place that should be started, or -1 if there is none. */
int choose(const struct candidate c[PLACES]);

#endif
```

```c file=choose.c part
#include "choose.h"

int choose(const struct candidate c[PLACES])
{
    int best = -1;

    for (int i = 0; i < PLACES; i++) {
        bool possible = c[i].good && (c[i].confirmed || c[i].tries < MOST_TRIES);

        if (possible && (best < 0 || c[i].version > c[best].version)) {
            best = i;
        }
    }
    return best;
}
```

In words: among all programs that are complete, take the newest one. But if it was already started three times and has never reported success, leave it out.

This one rule contains the whole way back, the **rollback**. There is no code that says "now go back to the old version". The new one simply drops out, and the next best is the old one.

### Notes that need no erasing

The bootloader must remember how many times it has tried a program. It cannot keep this in the RAM, because after a power failure, it would be gone. So it goes into the flash. But flash can only be erased in whole sectors, and what if the power fails between erasing and writing?

There is a nice trick. Erased flash contains only ones, and one can change single bits from 1 to 0 without erasing. So the sector is erased only once, when a *new* image comes into this place. (This is step 1 above. And this is why each place has its own sector: the notes for the other program must not be lost.) After that, each try deletes one bit:

| `tries` | Meaning |
|---|---|
| `...11111111` | never tried |
| `...11111110` | tried once |
| `...11111100` | tried twice |
| `...11111000` | three times: enough |

```c file=notes.h
#ifndef NOTES_H
#define NOTES_H

#include <stdint.h>

#include "image.h"

/* Each place has a sector of its own for notes. Without erasing, a bit can only
   change from 1 to 0. */
struct notes {
    uint32_t magic;
    uint32_t tries;                             /* each try deletes one bit */
    uint32_t confirmed;                         /* 0: yes. Erased: no */
};

/* 0x1C000 for A, 0x1D000 for B */
#define NOTES(place) ((volatile struct notes *)(0x1C000 + 0x1000 * (uint32_t)(place)))
#define NOTES_MAGIC 0x45544F4Eu

/* On a real chip, this goes over the flash controller. */
static inline void flash_write(volatile uint32_t *place, uint32_t value)
{
    *place &= value;                            /* only from 1 to 0 */
}

static inline uint32_t tries_of(int place)
{
    uint32_t n = 0;

    while (n < 32 && (NOTES(place)->tries >> n & 1) == 0) {
        n++;
    }
    return n;
}

#endif
```

(On some chips, each word can be written only once after erasing, because the flash keeps a checksum for it. Then one uses a word of its own for each try.)

A power failure in the middle does no great harm. Either the bit is already 0, or it is still 1. Then one try has perhaps not been counted. (It is not quite so simple in reality. More about this at the end of the chapter.)

## The bootloader for two [Core]

```c file=boot.c part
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
```

`0xFFFFFFFE << tries` gives a number in which the next bit is 0 as well. After two tries, for example, it is `...11111000`, and with `&=`, the third bit is deleted.

The order is important here, too. The try is noted *before* the program starts. If it crashes, nobody could note it afterwards.

And this is the application. We build it several times from the same source, with different values for `PLACE`, `VERSION` and `WORKS`:

```c file=app.c part
#include "notes.h"
#include "restart.h"
#include "say.h"

/* PLACE, VERSION and WORKS come from the command line. */

int main(void)
{
    say_number("  app: I am version", VERSION);
    if (NOTES(PLACE)->confirmed == 0) {
        say("  app: running as always\n");
        stop();
    }
    if (!WORKS) {
        say("  app: I hang, and the watchdog restarts\n");
        restart();                              /* plays the watchdog */
    }
    say("  app: sensor, network and memory work, confirmed\n");
    flash_write(&NOTES(PLACE)->confirmed, 0);
    restart();                                  /* only to show the next start */
}
```

A new program must prove itself. Only when it is sure that everything important works does it write its **confirmation**. What does "important" mean? Above all: *it must be able to receive the next update*. This is exactly what the locks could no longer do. So a good program confirms itself only when it has reached the network and has spoken with the server.

If it does not come to this, somebody must restart the device, and this is the [watchdog](18-12-staying-alive.md). It is part of every safe update. The best is if the bootloader switches it on before the jump. To keep our program short, we have left this out, and the application restarts itself to play the watchdog.

`pack.c` is nearly the same as in the last chapter. In addition, it writes the number of the product:

```c file=pack.c hidden part
/* On the PC: puts a header in front of a program. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "image.h"

int main(int argc, char *argv[])
{
    static unsigned char image[PLACE_SIZE + 1];
    struct header h = {.magic = IMAGE_MAGIC, .product = PRODUCT};
    FILE *file = NULL;
    size_t total = 0;

    if (argc != 4) {
        fprintf(stderr, "Usage: pack PROGRAM.bin IMAGE VERSION\n");
        return 2;
    }
    file = fopen(argv[1], "rb");
    if (file == NULL) {
        perror(argv[1]);
        return 1;
    }
    memset(image, 0xFF, HEADER_SIZE);                   /* like erased flash */
    h.size = (uint32_t)fread(image + HEADER_SIZE, 1, sizeof image - HEADER_SIZE, file);
    fclose(file);
    total = HEADER_SIZE + h.size;
    if (total > PLACE_SIZE) {
        fprintf(stderr, "%s is too large\n", argv[1]);
        return 1;
    }
    h.version = (uint32_t)strtoul(argv[3], NULL, 10);
    h.crc = crc32(image + HEADER_SIZE, h.size);
    memcpy(image, &h, sizeof h);                        /* PC and chip: both little-endian */
    file = fopen(argv[2], "wb");
    if (file == NULL || fwrite(image, 1, total, file) != total || fclose(file) != 0) {
        perror(argv[2]);
        return 1;
    }
    printf("%s: version %u, %u bytes\n", argv[2], (unsigned int)h.version,
           (unsigned int)h.size);
    return 0;
}
```

```console needs="qemu-system-arm" setup="arm() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }; in_a() { echo -device loader,file=$1,addr=0x4000,force-raw=on; }; in_b() { echo -device loader,file=$1,addr=0x10000,force-raw=on; }"
$ gcc -std=c17 -Wall -Wextra -Wpedantic pack.c image.c -o pack
$ arm -T boot.ld boot.c choose.c image.c -o boot.elf
$ arm -T a.ld app.c -DPLACE=0 -DVERSION=3 -DWORKS=1 -o old.elf
$ arm -T b.ld app.c -DPLACE=1 -DVERSION=4 -DWORKS=1 -o new.elf
$ arm -T b.ld app.c -DPLACE=1 -DVERSION=4 -DWORKS=0 -o bad.elf
$ for i in old new bad; do arm-none-eabi-objcopy -O binary $i.elf $i.bin; done
$ ./pack old.bin old.img 3
old.img: version 3, 740 bytes
$ ./pack new.bin new.img 4
new.img: version 4, 740 bytes
$ ./pack bad.bin bad.img 4
bad.img: version 4, 724 bytes
```

(The loop with `for` in the shell makes a BIN file from each of the three ELF files. `in_a` and `in_b` stand for the option of the emulator that puts an image into place A or B.)

Each time the emulator is started, its memory is empty except for the files that we give it. So each of the following experiments begins with a new device, without any notes. During the *restarts* in an experiment, the notes stay.

First, a device with only the old version, as it comes from the factory:

```console continue
$ board -kernel boot.elf $(in_a old.img)
boot: a try, number 1
boot: A, version 3
  app: I am version 3
  app: sensor, network and memory work, confirmed
boot: A, version 3
  app: I am version 3
  app: running as always
```

The first start is a try. The program confirms itself, and from then on, it is started without a count. Now the update. Version 4 lies in place B:

```console continue
$ board -kernel boot.elf $(in_a old.img) $(in_b new.img)
boot: a try, number 1
boot: B, version 4
  app: I am version 4
  app: sensor, network and memory work, confirmed
boot: B, version 4
  app: I am version 4
  app: running as always
```

And now the same with a version 4 that hangs:

```console continue
$ board -kernel boot.elf $(in_a old.img) $(in_b bad.img)
boot: a try, number 1
boot: B, version 4
  app: I am version 4
  app: I hang, and the watchdog restarts
boot: a try, number 2
boot: B, version 4
  app: I am version 4
  app: I hang, and the watchdog restarts
boot: a try, number 3
boot: B, version 4
  app: I am version 4
  app: I hang, and the watchdog restarts
boot: a try, number 1
boot: A, version 3
  app: I am version 3
  app: sensor, network and memory work, confirmed
boot: A, version 3
  app: I am version 3
  app: running as always
```

Three tries, and then the old version is back. (It has to prove itself here as well, only because this device is new. In a real one, it would have been confirmed long ago.) Nobody has pressed a button, and no server had to help. The device goes on working with version 3, and it could report to its maker: "version 4 has failed".

```flow alt="The life of an update: receive into the free place, check, restart, try. Does it confirm itself? If yes, it stays. If not after three tries, the old program is started again."
Receive into the free place -> Is the image good?
Is the image good? -no-> Forget it, nothing has happened [good]
Is the image good? -yes-> Restart, count the try
Restart, count the try -> Does it confirm itself?
Does it confirm itself? -yes-> It stays [good]
Does it confirm itself? -no-> After 3 tries: the old one [good]
```

## How do the bytes get into the device? [Core]

The way depends on the device: serial port, USB, Bluetooth, mobile network. But the pattern is nearly always the same. The program is divided into **pieces** (*chunks*), for example with 256 bytes each. Each piece contains three things in addition to the data:

- its **place** in the image (the *offset*). So a piece that arrives twice does no harm, and one can go on after an interruption.
- its **length**
- a **checksum**. If it is wrong, the piece is requested again.

The device answers each piece: "received up to 5120, please go on". So after a lost connection, one does not have to begin again from 0. With a mobile connection and 200 kilobytes, this is worth a lot.

At the end, the CRC over the *whole* image is checked. The small checksums find errors on the way. The large one finds everything else: a forgotten piece, a mistake while writing to the flash, a wrong file.

A device should also be able to refuse. A good moment for an update of a heating is not the coldest night, and a lock should not restart when somebody is standing at the door. So the *application* decides when it restarts, not the server.

::: tip Not all at once
A company that has 10,000 devices does not send an update to 10,000 devices. First, it sends it to ten of its own. After a day, to one percent of the customers, then to ten. If the number of devices that report themselves becomes smaller, it stops. This costs a few days. But if one percent of the 500 locks had got the firmware first, only five would have been out of order.
:::

## Common mistakes [Core]

::: mistake Confirmed too early
**What you see:** a new version is installed on all devices. An hour later, all of them are silent.

**Why:** the application has written its confirmation in the first line of `main`: "I am running, so I work". In fact, it came to `main`. But the network driver crashed after a minute, the watchdog restarted, and the bootloader said: "confirmed, so start it". Again and again.

**How to avoid it:** confirm only when the device has done its real work once, *and* has reached the server from which updates come. This may take minutes. And if the network happens to be down? Then the program simply goes on trying. It must not restart because of this alone, or it would use up its tries although nothing is wrong with it.
:::

::: mistake The new version changes the settings
**What you see:** the way back works, version 3 is running again. But it has forgotten its target temperature, or crashes when it reads the settings.

**Why:** version 4 has stored the settings in a new format. Version 3 does not know it.

**How to avoid it:** write the version of the *format* into the settings, as in [Saving data that travels](09-19-saving-data-that-travels.md). New versions may read old formats. But they store in the new format only after they are confirmed, or in a different place.
:::

More mistakes, in one line each:

- The version is compared as a text. Then "10" comes before "9".
- An image for place A is written to place B. Its addresses are wrong, but its CRC is right. Write the place into the header, too, or check the address of `reset`, as in exercise 5 of the last chapter.
- The watchdog is not running while the new program starts. If it hangs before it has switched the watchdog on, the device hangs forever.
- Nobody has thought of the pauses. While a sector is being erased, many chips cannot read any code from the same flash, and everything stands still for some milliseconds, also interrupts. See [Flash and EEPROM](17-14-flash-and-eeprom.md).
- The old version has a known security hole, and somebody installs it on purpose. This is the subject of the next chapter.

::: in-firmware What if there is only room for one?
On a chip with 64 KB of flash and a program of 40, two places are impossible. Then the usual solution is a very small second program for emergencies, a *recovery* image of 10 to 20 KB. It can do only one thing: receive an update. The device runs without its normal functions during this time, but it can always be saved. Many phones and routers work in this way.

Another way is a **delta update**: only the differences to the old version are transferred. This saves time on slow networks. But it needs the old version for putting the new one together, and so it needs even more care.
:::

::: wondering
**Why exactly three tries, and not one?** A start can also fail because of something else: the user has pulled the plug, or the network was down just then. With one try, a good version would be thrown away because of this. With ten, a device with a bad version would be out of order for a long time.

**What if both programs are bad?** Then the bootloader says "nothing to start", and waits for an update over the simplest way that it knows, such as a serial port. This is why it needs its own small receiver.

**May the bootloader itself be updated?** It is technically possible, and it is the one step without a net: if the power fails at this moment, only a debug probe helps. If it is really necessary, some systems have a tiny first loader that can never be changed, and which chooses between two bootloaders.
:::

## Writing in the order of importance [Deeper]

`cut.c` has tested *all* moments. This is a method that can be used for everything that must survive a power failure: settings, journals, databases. You need a simulated memory that counts the writes, and a check that is always true ("there is a program that can be started").

But the simulation is kinder than reality in one point. In it, a write has either happened or not. Above, we said that a bit is either 0 or 1. But in a real flash, the power may fail *during* a write. Then a cell is neither clearly 1 nor clearly 0. It may read as 0 today and as 1 tomorrow, when it is warmer. So serious bootloaders do not trust a mark that they have found after a restart. If there is a doubt, they write it once more, or use two marks that must fit together. And for the same reason, one checks the CRC at *every* start, and not only once after the update.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/19-10/`.

::: exercise 1 Which one starts?
This program contains `choose` from this chapter. What does it print?

```c file=ex1.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { PLACES = 2, MOST_TRIES = 3 };

struct candidate {
    bool good;
    int version;
    int tries;
    bool confirmed;
};

static int choose(const struct candidate c[PLACES])
{
    int best = -1;

    for (int i = 0; i < PLACES; i++) {
        bool possible = c[i].good && (c[i].confirmed || c[i].tries < MOST_TRIES);

        if (possible && (best < 0 || c[i].version > c[best].version)) {
            best = i;
        }
    }
    return best;
}

int main(void)
{
    const struct candidate cases[][PLACES] = {
        {{true, 3, 1, true}, {true, 4, 0, false}},
        {{true, 3, 1, true}, {true, 4, 3, false}},
        {{true, 3, 1, true}, {true, 4, 3, true}},
        {{true, 5, 1, true}, {true, 4, 1, true}},
        {{false, 5, 1, true}, {true, 4, 1, true}},
        {{false, 5, 1, true}, {true, 4, 3, false}}
    };

    for (int i = 0; i < 6; i++) {
        int k = choose(cases[i]);

        printf("%s\n", k < 0 ? "none" : k == 0 ? "A" : "B");
    }
    return 0;
}
```

::: hint
Go through both places for each line: is it good? Then: is it confirmed, or are there fewer than 3 tries?
:::

::: solution
```output for=ex1.c
B
A
B
A
B
none
```

In the third case, three tries were needed, but the last one was successful. A confirmed program is not counted any more. In the last case, A is damaged, and B has used up its tries. Now somebody must help.
:::
:::

::: exercise 2 Counting without erasing
Complete `tries_of` and `note_try`. In `tries`, each try deletes one bit, beginning with the lowest. `note_try` may only change bits from 1 to 0, so it must use `&=`. After 32 tries, nothing more changes.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static unsigned int tries_of(uint32_t tries)
{
    /* TODO */
    (void)tries;
    return 0;
}

static void note_try(uint32_t *tries)
{
    /* TODO */
    (void)tries;
}

int main(void)
{
    uint32_t tries = 0xFFFFFFFF;

    for (int i = 0; i < 4; i++) {
        printf("%08x: %u\n", (unsigned int)tries, tries_of(tries));
        note_try(&tries);
    }
    for (int i = 0; i < 40; i++) {
        note_try(&tries);
    }
    printf("%08x: %u\n", (unsigned int)tries, tries_of(tries));
    return 0;
}
```

::: hint
Moving to the left puts a 0 at the lowest place: `tries << 1`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static unsigned int tries_of(uint32_t tries)
{
    unsigned int n = 0;

    while (n < 32 && (tries >> n & 1) == 0) {
        n++;
    }
    return n;
}

static void note_try(uint32_t *tries)
{
    *tries &= *tries << 1;
}

int main(void)
{
    uint32_t tries = 0xFFFFFFFF;

    for (int i = 0; i < 4; i++) {
        printf("%08x: %u\n", (unsigned int)tries, tries_of(tries));
        note_try(&tries);
    }
    for (int i = 0; i < 40; i++) {
        note_try(&tries);
    }
    printf("%08x: %u\n", (unsigned int)tries, tries_of(tries));
    return 0;
}
```

```output for=ex2.c
ffffffff: 0
fffffffe: 1
fffffffc: 2
fffffff8: 3
00000000: 32
```

Why is `n < 32` checked first? Moving a 32-bit number by 32 places is undefined behaviour.
:::
:::

::: exercise 3 The version that is no number
This program looks for the newest version among several. The versions consist of three numbers, such as `1.10.0`. It should print `newest: 1.10.0`, but it prints `1.9.3`. Correct `is_newer`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Is version a newer than version b? */
static bool is_newer(const char *a, const char *b)
{
    return strcmp(a, b) > 0;
}

int main(void)
{
    const char *const versions[] = {"1.2.11", "1.9.3", "1.10.0", "0.99.99", "1.9.12"};
    const char *newest = versions[0];

    for (int i = 1; i < 5; i++) {
        if (is_newer(versions[i], newest)) {
            newest = versions[i];
        }
    }
    printf("newest: %s\n", newest);
    return 0;
}
```

::: hint
Read the three numbers with `sscanf(a, "%d.%d.%d", ...)`. Compare the first ones. Only if they are equal does the second one count.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

/* Is version a newer than version b? */
static bool is_newer(const char *a, const char *b)
{
    int x[3] = {0};
    int y[3] = {0};

    if (sscanf(a, "%d.%d.%d", &x[0], &x[1], &x[2]) != 3
        || sscanf(b, "%d.%d.%d", &y[0], &y[1], &y[2]) != 3) {
        return false;                           /* not a version: never install it */
    }
    for (int i = 0; i < 3; i++) {
        if (x[i] != y[i]) {
            return x[i] > y[i];
        }
    }
    return false;                               /* equal */
}

int main(void)
{
    const char *const versions[] = {"1.2.11", "1.9.3", "1.10.0", "0.99.99", "1.9.12"};
    const char *newest = versions[0];

    for (int i = 1; i < 5; i++) {
        if (is_newer(versions[i], newest)) {
            newest = versions[i];
        }
    }
    printf("newest: %s\n", newest);
    return 0;
}
```

```output for=ex3.c
newest: 1.10.0
```

In a header, one stores the version as a number from the beginning, for example `major * 0x1000000 + minor * 0x10000 + patch`. Then a simple `>` is right.
:::
:::

::: exercise 4 Which pieces are missing?
Write `ex4.c`. `./ex4 SIZE` receives the pieces of an image of SIZE bytes. Each line from standard input contains `OFFSET LENGTH`. The pieces may come in any order, twice, or overlap. At the end, the program prints which ranges are missing, and how many bytes were sent too much. For `./ex4 1000` and

```text
0 256
512 256
256 128
512 256
```

it prints

```text
missing 384 to 511
missing 768 to 999
received 640 of 1000 bytes, 256 too many
```

"Received" counts each byte only once. "Too many" is the sum of all lengths minus this. If nothing is missing, there is only the last line. The exit status is 0 if the image is complete, otherwise 1. SIZE is from 1 to 1,000,000. A piece must have at least 1 byte, and must lie completely in the image. Otherwise: `line N: wrong` on stderr and exit status 2. A wrong SIZE: `Usage: ex4 SIZE` on stderr and 2.

::: hint
An array with one `bool` per byte is enough for this size.
:::

::: hint
Check `offset < size` first, and then `length <= size - offset`. With `offset + length <= size`, a very large number could overflow.
:::

::: solution
```c file=ex4.c std=gnu17 args="1000" input="0 256\n512 256\n256 128\n512 256\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 1000000 };

static bool received[MOST];

int main(int argc, char *argv[])
{
    char line[100];
    char *end = NULL;
    long size = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    long long sum = 0;
    long count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || size < 1 || size > MOST) {
        fprintf(stderr, "Usage: ex4 SIZE\n");
        return 2;
    }
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        char rest[2] = "";
        long offset = 0;
        long length = 0;

        if (sscanf(line, "%ld %ld %1s", &offset, &length, rest) != 2 || offset < 0 || offset >= size
            || length < 1 || length > size - offset) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        sum += length;
        for (long i = offset; i < offset + length; i++) {
            count += !received[i];
            received[i] = true;
        }
    }
    for (long i = 0; i < size; i++) {
        long begin = i;

        while (i < size && !received[i]) {
            i++;
        }
        if (i > begin) {
            printf("missing %ld to %ld\n", begin, i - 1);
        }
    }
    printf("received %ld of %ld bytes, %lld too many\n", count, size, sum - count);
    return count == size ? 0 : 1;
}
```

```output for=ex4.c stream=stdout
missing 384 to 511
missing 768 to 999
received 640 of 1000 bytes, 256 too many
```

```output for=ex4.c stream=stdout args="10" input="5 5\n0 6\n" exit=0
received 10 of 10 bytes, 1 too many
```

```output for=ex4.c stream=stdout args="10" input="" exit=1
missing 0 to 9
received 0 of 10 bytes, 0 too many
```

```output for=ex4.c args="10" input="5 6\n" exit=2
5 6
line 1: wrong
```

```output for=ex4.c args="0" input="" exit=2
Usage: ex4 SIZE
```

On a chip, nobody has a megabyte of RAM for this. There, one uses one *bit* per piece: 200 KB in pieces of 256 bytes are 800 pieces, so 100 bytes.
:::
:::

::: challenge 5 The life of a device
Write `ex5.c`. It plays a device with two places, A and B, and the rules of this chapter. In the factory, version 1 was put into A, and it is confirmed. B is empty. Commands from standard input, one per line:

- `update VERSION good`, `update VERSION bad` or `update VERSION damaged`: the running program receives an image and writes it to the *other* place. If the image is `damaged`, print `damaged`, and the other place is empty afterwards. Otherwise, the new program is there, not confirmed, with 0 tries. In both cases, the device then restarts.
- `restart`: somebody switches the device off and on.

But first, the version is checked. If it is not larger than that of the running program, print `refused`. Then nothing is touched, and the device does not restart.

At each restart, the bootloader chooses as in this chapter. A `bad` program hangs and is restarted by the watchdog, until it has used up its 3 tries. A `good` one confirms itself in the first try. For

```text
update 2 good
update 3 bad
restart
update 3 damaged
update 2 good
```

it prints

```text
A: version 1
B: version 2, confirmed
A: version 3, failed 3 times
B: version 2
B: version 2
damaged
B: version 2
refused
```

For each restart, there is one line for the program that stays running at the end, and before it one line for a program that has used up its tries: `PLACE: version N`, behind it `, confirmed` if it has just confirmed itself, or `, failed 3 times` if it was bad. The first line is the start in the factory. VERSION is from 1 to 1,000,000. A wrong line: `line N: wrong` on stderr and exit status 2. Otherwise, the exit status is 0.

::: hint
One structure per place: is there a program, its version, does it work, is it confirmed, how many tries. A function `start()` runs in a loop until a program keeps running.
:::

::: hint
Note in a variable which place is running. An update goes to `1 - running`.
:::

::: solution
```c file=ex5.c std=gnu17 input="update 2 good\nupdate 3 bad\nrestart\nupdate 3 damaged\nupdate 2 good\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { PLACES = 2, MOST_TRIES = 3 };

struct place {
    bool present;
    int version;
    bool works;
    bool confirmed;
    int tries;
};

static struct place places[PLACES] = {{.present = true, .version = 1, .works = true, .confirmed = true}};
static int running;

static int choose(void)
{
    int best = -1;

    for (int i = 0; i < PLACES; i++) {
        const struct place *p = &places[i];
        bool possible = p->present && (p->confirmed || p->tries < MOST_TRIES);

        if (possible && (best < 0 || p->version > places[best].version)) {
            best = i;
        }
    }
    return best;
}

/* The device starts, perhaps several times, until a program keeps running. */
static void start(void)
{
    for (;;) {
        struct place *p = NULL;

        running = choose();                     /* one confirmed program is always there */
        p = &places[running];
        if (p->confirmed) {
            printf("%c: version %d\n", 'A' + running, p->version);
            return;
        }
        p->tries++;
        if (p->works) {
            p->confirmed = true;
            printf("%c: version %d, confirmed\n", 'A' + running, p->version);
            return;
        }
        if (p->tries == MOST_TRIES) {
            printf("%c: version %d, failed %d times\n", 'A' + running, p->version, MOST_TRIES);
        }
    }
}

static void update(int version, const char *kind)
{
    struct place *other = &places[1 - running];

    if (version <= places[running].version) {
        printf("refused\n");
        return;
    }
    *other = (struct place){0};
    if (strcmp(kind, "damaged") == 0) {
        printf("damaged\n");
    } else {
        other->present = true;
        other->version = version;
        other->works = strcmp(kind, "good") == 0;
    }
    start();
}

int main(void)
{
    char line[100];

    start();
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        char kind[9] = "";
        char rest[2] = "";
        int version = 0;

        if (sscanf(line, "update %d %8s %1s", &version, kind, rest) == 2 && version >= 1
            && version <= 1000000
            && (strcmp(kind, "good") == 0 || strcmp(kind, "bad") == 0
                || strcmp(kind, "damaged") == 0)) {
            update(version, kind);
        } else if (strcmp(line, "restart\n") == 0 || strcmp(line, "restart") == 0) {
            start();
        } else {
            fflush(stdout);
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
A: version 1
B: version 2, confirmed
A: version 3, failed 3 times
B: version 2
B: version 2
damaged
B: version 2
refused
```

```output for=ex5.c stream=stdout input="update 1 good\nupdate 5 damaged\nupdate 5 good\nupdate 6 good\nrestart\n" exit=0
A: version 1
refused
damaged
A: version 1
B: version 5, confirmed
A: version 6, confirmed
A: version 6
```

```output for=ex5.c stream=stdout input="" exit=0
A: version 1
```

```output for=ex5.c stream=stderr input="update 2 perfect\n" exit=2
line 1: wrong
```

Try to break it. Is there any order of commands after which no program can be started? The running program is always confirmed, and an update always goes to the other place. So the answer is no, and this is the proof.
:::
:::

## Quiz [Core]

```quiz
Q: Why does an update go to the second place, and not over the running program?
- [ ] because it is faster :: It takes the same time.
- [x] because then the device can be started at every moment, also if the power fails :: Yes. The old program is not touched.
- [ ] because flash cannot be written while a program is running :: With some care, this is possible.
why: Never write over what is still needed.

Q: When should a new program write its confirmation?
- [ ] in the first line of `main` :: Then it only proves that it has come to `main`.
- [ ] as soon as the CRC is right :: This says that it has arrived, not that it works.
- [x] when it has done its work once, and has reached the source of updates :: Yes. So one can always correct it later.
why: A device that can no longer be updated is lost.

Q: What happens if a new program hangs directly after the start?
- [x] The watchdog restarts, and after three tries, the bootloader takes the old one. :: Yes, if the watchdog is already running.
- [ ] The bootloader notices this and stops it. :: The bootloader is no longer running at this time.
- [ ] The device stays silent until a technician comes. :: This is what the two places are to prevent.
why: Watchdog, counter and confirmation belong together.

Q: The locks got a correct program for a different model. Which check would have helped?
- [ ] the CRC :: It was right, the program had arrived without a mistake.
- [ ] the version :: It was probably newer.
- [x] the number of the product in the header :: Yes. "Is this for me?" is a question of its own.
why: Right bytes at the wrong place are still wrong.

Q: Why does each try delete one bit in the flash, in place of storing a number?
- [ ] because numbers need more room :: Both need one word.
- [x] because bits can be changed from 1 to 0 without erasing the sector :: Yes. So there is no moment at which the count is lost.
- [ ] because the bootloader cannot count :: It counts the bits.
why: Erasing and writing again has a dangerous gap in between.
```

::: summary
- Never write over what is still needed. Two places, and the old program stays.
- Order: invalid, write, check, valid. The most important mark comes last.
- Header: magic number, product, version, size, CRC.
- Try, confirm, or go back: the newest good program that is confirmed or has tries left.
- Confirm only when the device can receive the next update.
- Pieces with offset, length and checksum. At the end, the CRC over everything.
- Send an update to a few devices first.

| You see | Think of |
|---|---|
| dead after a power failure | the only program was overwritten |
| starts the bad version again and again | confirmed too early |
| goes back, but the settings are lost | the format was changed before the confirmation |
| right CRC, but crashes at once | linked for the other place, or made for another device |
:::

The device now refuses damaged programs and programs for other models. But it would accept anything that has the right header. Everybody who has read this chapter can write such a header, with their own program behind it. How does a device know that an update really comes from its maker? For this, one needs a kind of checksum that only one person in the world can calculate.
