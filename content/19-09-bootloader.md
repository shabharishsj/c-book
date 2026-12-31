# Bootloader

Here are two programs. They were built separately, and neither of them contains the other one. Together, they are in the flash of one chip:

```text
boot: starting version 3
  app: running, started is 42
  app: 100 ticks have come
  app: an update, please
boot: the application has asked me to stay
```

The first one runs directly after the reset. It looks at the second one, finds that it is complete, and starts it. The second one does its work, with its own variables, its own stack and its own interrupts. When it wants a new version of itself, it leaves a note and restarts the chip. Then the first one runs again, finds the note, and does not start the second one.

The first program is a **bootloader**. The second one is the **application**, the real program of the device. You need this division as soon as a device is to get a new version without a debug probe. A program cannot replace itself while it is running: it would erase the instructions that it is just executing. Somebody else must do it, somebody who is always there and is never erased.

In this chapter, you build this pair. The next one adds the update itself.

::: goals
- Divide the flash between a bootloader and an application
- Put a header with a size and a checksum in front of a program
- Check a program before it is started
- Jump into another program, with its stack and its vector table
- Let the application talk to the bootloader over a restart
:::

## Who lies where? [Core]

After a reset, the core always reads the first two words of the flash, as you know from [Startup code](16-08-startup-code.md). So the bootloader must lie at the beginning. The application comes behind it. Between them, we put a small header that describes the application. We plan for a chip with 64 KB of flash, in sectors of 4 KB. The bootloader gets 16 KB, and 48 KB remain for the header and the application:

```layers alt="The flash from low to high addresses: the bootloader from 0 on with 16 KB, the header from 0x4000 on with 256 bytes, the application from 0x4100 on. Behind it, the rest of the 48 KB is free."
0x0000 | bootloader | 16 KB, never erased
0x4000 | header | 256 bytes: magic number, version, size, CRC
0x4100 | application | begins with its own vector table
behind it | free | up to 0x10000
```

(Here, low addresses are at the top.) Why these numbers?

- **16 KB for the bootloader.** Ours has only about 1 KB. But flash can only be erased in whole sectors, and a bootloader with encryption and a serial port quickly grows. Its size can never be changed later, because the application is linked for a fixed address. So it is better to reserve too much than too little.
- **0x4000 is the beginning of a sector.** Otherwise, erasing the application would also erase a part of the bootloader.
- **256 bytes for the header**, although it needs only 16. The core demands that a vector table lies at an address that is divisible by a power of two at least as large as the table (and at least by 128). Ours has 48 entries of 4 bytes, so 192 bytes. The next power of two is 256, and 0x4100 is divisible by 256.

Each of the two programs has its own linker script. They differ in two numbers only:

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

```c file=systick.h hidden
#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

#define SYSTICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD    (*(volatile uint32_t *)0xE000E014)
#define SYSTICK_VALUE   (*(volatile uint32_t *)0xE000E018)

enum { CLOCK = 25000000 };              /* cycles per second on our board */

/* From now on, systick() is called so many times per second. At least 2. */
static inline void systick_start(uint32_t per_second)
{
    SYSTICK_LOAD = CLOCK / per_second - 1;
    SYSTICK_VALUE = 0;                  /* begin with a full round */
    SYSTICK_CONTROL = 7;                /* on, interrupt, clock of the core */
}

#endif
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

```c file=app.ld hidden part
/* The application: behind the bootloader and the header. */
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

```console
$ grep '(rx)' boot.ld app.ld
boot.ld:    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 16K
app.ld:    flash (rx)  : ORIGIN = 0x00004100, LENGTH = 48K - 256
$ grep '(rwx)' boot.ld app.ld
boot.ld:    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K - 16
app.ld:    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K - 16
```

Both use the same RAM. This is no problem, because they never run at the same time. The last 16 bytes belong to neither of them. They are for the note, which comes later.

::: mental-model The night porter
In a hotel, the night porter is always the first one in the house. Every morning, the porter looks at whether the day team is complete and has valid papers. If so, the porter hands over the keys and leaves the house completely: the desk is empty, the phone is switched over to the day team. If somebody is missing, the porter stays, and the hotel remains closed. But the porter can still make a phone call and ask for a new team. (Our bootloader only prints a message at this point. In the next chapter, you will see what a real one does.)

**Where this breaks down:** a porter can come back at any time. A bootloader has given away everything, even the stack. It comes back only with a restart.
:::

## The header [Core]

How does the bootloader know that there is a complete program at 0x4100? It cannot see this from the bytes alone. Therefore, there is a structure in front of it, on which both sides agree:

```c file=image.h
#ifndef IMAGE_H
#define IMAGE_H

#include <stddef.h>
#include <stdint.h>

/* The memory of our device. Both programs and the tool on the PC use this. */
enum {
    IMAGE_PLACE = 0x4000,                       /* the header begins here */
    HEADER_SIZE = 0x100,                        /* behind it, the program */
    IMAGE_MOST = 0xC000                         /* largest header + program: 48 KB */
};

#define IMAGE_MAGIC 0x31474D49u                 /* "IMG1" */

struct header {
    uint32_t magic;
    uint32_t version;
    uint32_t size;                              /* of the program, without header */
    uint32_t crc;                               /* CRC-32 of the program */
};

enum image_state { IMAGE_GOOD, IMAGE_NONE, IMAGE_SIZE, IMAGE_DAMAGED };

uint32_t crc32(const void *data, size_t size);

/* image: the header, with the program HEADER_SIZE bytes behind it. */
enum image_state image_check(const void *image);

#endif
```

This header file is used three times: in the bootloader, in the application, and in a tool on your PC. So the layout exists in only one place.

Each member answers one question:

| Member | Question |
|---|---|
| `magic` | is there anything at all? Erased flash contains `0xFFFFFFFF` |
| `version` | which one is it? |
| `size` | how far must the check go? |
| `crc` | is each byte right? |

And this is the check:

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

enum image_state image_check(const void *image)
{
    const struct header *h = image;

    if (h->magic != IMAGE_MAGIC) {
        return IMAGE_NONE;
    }
    if (h->size < 8 || h->size > IMAGE_MOST - HEADER_SIZE) {
        return IMAGE_SIZE;                      /* check this before the CRC */
    }
    if (crc32((const unsigned char *)image + HEADER_SIZE, h->size) != h->crc) {
        return IMAGE_DAMAGED;
    }
    return IMAGE_GOOD;
}
```

You know the CRC-32 from [CRC](18-11-crc.md). Pay attention to the order. A program must have at least 8 bytes, for the two words with the stack address and the start address. And the size comes *before* the CRC. If the header is damaged, `size` may contain 4 billion. Then the calculation of the CRC would read far beyond the end of the flash, and the bootloader itself would crash. So: never use a number from outside before it has been checked.

### A tool for the PC

The linker does not know our header. So a small program on the PC reads the finished application, calculates the CRC, and writes the header and the program into one file:

```c file=pack.c part
/* On the PC: puts a header in front of a program. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "image.h"

int main(int argc, char *argv[])
{
    static unsigned char image[IMAGE_MOST + 1];
    struct header h = {.magic = IMAGE_MAGIC};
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
    if (total > IMAGE_MOST) {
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
    printf("%s: version %u, %u bytes, crc %08x\n", argv[2], (unsigned int)h.version,
           (unsigned int)h.size, (unsigned int)h.crc);
    return 0;
}
```

`image.c` is compiled here for the PC, and later for the chip. So both calculate exactly the same. The result is called an **image**: the bytes as they are to lie in the flash.

## The jump [Core]

This is the bootloader:

```c file=boot.c part
#include "image.h"
#include "restart.h"
#include "say.h"

#define VTOR (*(volatile uint32_t *)0xE000ED08)

/* Our own tick. The bootloader does not use it. See the text. */
void systick(void);
void systick(void)
{
    say("boot: a tick that is not for me\n");
    stop();
}

/* Starts the program with this vector table, as the core does after a reset. */
__attribute__((noreturn)) static void start(const uint32_t *table)
{
    if (SET_VTOR) {
        VTOR = (uint32_t)table;
    }
    __asm__ volatile ("dsb\n\t"
                      "isb\n\t"
                      "msr msp, %0\n\t"         /* its own stack */
                      "bx %1"                   /* and off to its reset */
                      : : "r" (table[0]), "r" (table[1]));
    __builtin_unreachable();
}

int main(void)
{
    const struct header *h = (const struct header *)IMAGE_PLACE;
    static const char *const problems[] = {
        [IMAGE_GOOD] = "", [IMAGE_NONE] = "boot: there is no program\n",
        [IMAGE_SIZE] = "boot: impossible size\n",
        [IMAGE_DAMAGED] = "boot: the program is damaged\n"
    };
    enum image_state state = image_check(h);

    if (NOTE == NOTE_STAY) {
        NOTE = 0;
        say("boot: the application has asked me to stay\n");
        stop();                                 /* here, an update would begin */
    }
    if (state != IMAGE_GOOD) {
        say(problems[state]);
        stop();
    }
    say_number("boot: starting version", h->version);
    start((const uint32_t *)(IMAGE_PLACE + HEADER_SIZE));
}
```

(`restart.h` with `NOTE` is explained further below, in "A note over the restart". For now, you can skip these lines. `SET_VTOR` is a macro from the command line. We will switch it off once, to see what happens. In a real bootloader, there is no `if`.)

The function `start` does by hand what the core does after a reset. There are only three steps:

1. **`VTOR`** gets the address of the new vector table. From now on, all interrupts go to the handlers of the application.
2. **The stack pointer** `msp` gets the first word of this table.
3. **The jump** goes to the second word, the address of `reset` in the application.

In the assembly block, `msr msp, %0` copies the first value into the stack pointer, and `bx %1` jumps to the address in the second one.

From there on, the startup code of the application does its normal work: copy `.data`, clear `.bss`, call `main`. It does not know that somebody was there before.

`start` never returns. There would be nobody to return to, because the stack now belongs to somebody else. Therefore, the attribute `noreturn` is right here, and the last two steps are in *one* assembly block. If the compiler could put something in between, it might look for a local variable on the old stack, with the new stack pointer.

### The application

```c file=app.c part
#include "restart.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;
static uint32_t started = 42;                   /* needs a correct startup code */

void systick(void);
void systick(void)
{
    ticks++;
}

int main(void)
{
    say_number("  app: running, started is", started);
    systick_start(1000);
    while (ticks < 100) {
        /* let some ticks come */
    }
    say("  app: 100 ticks have come\n");
    say("  app: an update, please\n");
    NOTE = NOTE_STAY;
    restart();
}
```

There is nothing special in it, except for the last two lines. `started` shows that `.data` was copied from the right place, and `ticks` shows that the interrupts arrive.

### All together

```console needs="qemu-system-arm" setup="arm() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }; image() { echo -device loader,file=$1,addr=0x4000,force-raw=on; }"
$ gcc -std=c17 -Wall -Wextra -Wpedantic pack.c image.c -o pack
$ arm -T boot.ld boot.c image.c -DSET_VTOR=1 -o boot.elf
$ arm -T app.ld app.c -o app.elf
$ arm-none-eabi-objcopy -O binary app.elf app.bin
$ ./pack app.bin app.img 3
app.img: version 3, 764 bytes, crc 39fee035
$ od -A d -t x1 -N 16 app.img
0000000 49 4d 47 31 03 00 00 00 fc 02 00 00 35 e0 fe 39
0000016
$ od -A d -t x1 -j 256 -N 8 app.img
0000256 f0 4f 00 20 c3 41 00 00
0000264
```

(`arm` stands for the long command with `arm-none-eabi-gcc`, as `build` does otherwise.)

In the first 16 bytes of the image, you see the four members of the header, each with the smallest byte first: `49 4d 47 31` is "IMG1", then follow the version 3, the size and the CRC. At 256, the application begins, with its vector table. The first word is `0x20004ff0`, the end of the RAM minus the 16 bytes. The second word is the address of `reset` plus 1 (the bit for Thumb). It is a little larger than 0x4100, as it should be.

Now we put both into the emulator. `-device loader` puts a file to an address in the memory, as a flash tool would do. `image app.img` stands for this option:

```console continue
$ board -kernel boot.elf $(image app.img)
boot: starting version 3
  app: running, started is 42
  app: 100 ticks have come
  app: an update, please
boot: the application has asked me to stay
```

And this is what happens if there is no application, or if a single byte in it is wrong. (`dd` replaces exactly one byte in the copy here, the one at position 400, by `0x55`.)

```console continue
$ board -kernel boot.elf
boot: there is no program
$ cp app.img damaged.img
$ printf '\x55' | dd of=damaged.img bs=1 seek=400 conv=notrunc status=none
$ board -kernel boot.elf $(image damaged.img)
boot: the program is damaged
```

A damaged program is not started. This is the most valuable property of a bootloader. Without the check, the device would run into the wrong byte at some time, and nobody would know why. With it, the device knows that something is wrong, and can wait for help.

## What the bootloader leaves behind [Core]

::: mistake The interrupts go to the wrong program
Here is the same bootloader, but without the line with `VTOR`:

```console continue
$ arm -T boot.ld boot.c image.c -DSET_VTOR=0 -o wrong.elf
$ board -kernel wrong.elf $(image app.img)
boot: starting version 3
  app: running, started is 42
boot: a tick that is not for me
```

**What you see:** the application begins normally. It prints, and its variables are right. At the first tick, the *bootloader* is suddenly there again.

**Why:** the core still uses the vector table at address 0. In it, `systick` is the function of the bootloader. If it had none of its own, the default handler would be called, and the device would stand still.

**How to avoid it:** set `VTOR` before the jump. Some startup codes of the chip makers do it at the beginning of the application as well. Make sure that they do not set it back to the beginning of the flash.
:::

A program that starts after a reset may rely on something: everything is as in the manual. All peripherals are off, and no interrupt is waiting. After a bootloader, this is only true if the bootloader has tidied up. Ours has used only the serial port. A real one has perhaps set the clock, started SysTick, and permitted an interrupt for the serial port. Then the following must be done before the jump:

| What | How |
|---|---|
| lock all interrupts for the time of tidying up | `cpsid i` at the beginning, and `cpsie i` just before the jump, when no interrupt is permitted any more. After a reset, they are not locked, and the application relies on this |
| stop SysTick | `SYSTICK_CONTROL = 0` |
| forbid and forget all interrupts in the NVIC | write `0xFFFFFFFF` to all `ICER` and `ICPR` |
| switch off the used peripherals | reset them, see the manual of the chip |
| clock | back to the state after the reset, or the application must be prepared for it |

There is a simpler way, which many bootloaders use: *do not tidy up at all, but restart*. It works like this. The bootloader has finished its work, for example an update. Then it writes a note "start the application" into the RAM, and triggers a reset. After it, all peripherals are really as in the manual. Now the bootloader runs for a second time. The first thing in its `main` is to look for the note. It finds it, deletes it, and jumps into the application at once, with the three steps from above, before it has touched any peripheral. Ours does not need this, because it uses hardly anything.

::: mistake A character at the wrong moment
**What you see:** on the desk, bootloader and application work. At the customer's, the application sometimes stands still a few seconds after the start.

**Why:** the bootloader has received something over the serial port, with an interrupt, and has not switched off this interrupt before the jump. In the application, a character comes in. If its vector table has no handler for the serial port, the default handler is called, and it never returns. On the desk, nobody has ever sent a character at the wrong moment.

**How to avoid it:** the state that you leave behind belongs to your interface, like a return value. Whoever comes after you has to live with it. Tidy up everything in the table above, or start the application after a restart.
:::

## A note over the restart [Core]

How does the application say "an update, please"? It could jump into the bootloader. But then the *application* would have to tidy up everything before the jump, and it has used far more. The clean way is again a restart. Only a small note has to survive it:

```c file=restart.h
#ifndef RESTART_H
#define RESTART_H

#include <stdint.h>

/* A note that survives a restart. It lies above the end of the RAM that the
   linker scripts give to the programs, so nobody clears it. */
#define NOTE (*(volatile uint32_t *)0x20004FF0)
#define NOTE_STAY 0x59415453u                   /* "STAY" */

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

After a restart, the RAM keeps its contents, as long as the power does not fail. But the startup code clears `.bss` and fills `.data`. So the note must lie where neither of the two programs touches anything. For this, both linker scripts have left the last 16 bytes of the RAM free. In [Staying alive](18-12-staying-alive.md), it was the section `.noinit`. Here, *two* programs must know the place, so a fixed address is simpler.

`AIRCR` is the register for a restart by the program. The upper half contains a key, `0x05FA`. Without it, the core ignores the write. So a program that has gone wild does not restart the chip by accident.

After switching on, the RAM contains nonsense. Therefore, the note is not a 1, but a number that hardly appears by chance. And the bootloader deletes it as soon as it has read it. Otherwise, it would stay forever.

```flow alt="The decision of the bootloader: is there a note? Then stay and wait for an update. Is the image good? If not, stay as well. Otherwise start the application."
Is there a note? -yes-> Delete it, wait for an update
Is there a note? -no-> Is the image good?
Is the image good? -no-> Wait for an update
Is the image good? -yes-> Set VTOR and stack, jump [good]
```

::: fun-fact Pulling oneself up by one's own bootstraps
The word *boot* comes from *bootstrap*, the loop at the back of a boot with which one pulls it on. To pull oneself up by one's own bootstraps is an old saying for something impossible.

The first computers had exactly this problem. To load a program from a paper tape, one needs a program that reads the tape. But how does this one get into the memory? With many machines of the 1960s and 70s, a person had to enter it by hand, over a row of switches at the front: set the switches for one word, press a button, next word. On the PDP-8, it was some dozen words, and operators knew them by heart. This tiny program was just good enough to read a larger loader from the tape, and that one read the real program.

Today, the first program is fixed in the chip. But it is still the same chain: a small one starts a larger one.
:::

## Common mistakes [Core]

The first one, `VTOR`, was above. More, in one line each:

- The application is linked for address 0, but lies at 0x4100. It crashes at the first jump. Each application must be linked for its place.
- The header at 0x4000 has only 16 bytes, and the vector table lies directly behind it, at 0x4010. `VTOR` ignores the lowest bits of the address, so the core looks for the handlers at 0x4000 and finds the header.
- The bootloader is changed later, and becomes larger than 16 KB. It overwrites the header. Let the linker check this: the `LENGTH` in `boot.ld` is there for exactly this.
- Bootloader and application use the watchdog. The bootloader starts it, and the application does not know about it, and is restarted again and again. A watchdog cannot be switched off on many chips.
- The bootloader can be erased by the application, because of a wrong address. Many chips can lock single sectors against writing. Use this for the bootloader.

::: tip Keep it as small as possible
A mistake in the application can be corrected with an update. A mistake in the bootloader cannot, because it is the one that makes updates. So put into it only what is absolutely necessary: check, start, receive in an emergency. No display, no RTOS, no comfortable menu. And test it more than everything else.
:::

::: in-firmware You need not always write one
For many chips, there are finished bootloaders. **MCUboot** is free software and is used by Zephyr and others. It has the same idea of a header in front of an image, and does all that the next two chapters are about. In addition, most chips contain a fixed one from the maker, for a serial port or USB. It is good for the factory. But it does not check your program, and somebody has to pull a pin to a certain level.

Write your own if the finished ones are too large or do not fit your way of transfer. But first, read the source of one of them.
:::

::: wondering
**Does the bootloader need much time?** The CRC over 48 KB takes about 50,000 × 8 rounds of the inner loop, so perhaps some 100 milliseconds at 25 MHz. With a table (see [CRC](18-11-crc.md)), it is about eight times faster, and many chips have a unit that does it in hardware.

**Can the application call functions of the bootloader?** Yes, over a table of function pointers at a fixed address. Sometimes, this is done to save flash. But then both are tied to each other: the bootloader can never be changed, and the application must check whether its version fits.

**What if the power fails while the bootloader is running?** Nothing. It only reads. It becomes dangerous only when it begins to erase. This is the subject of the next chapter.
:::

## Two applications, or a chain [Deeper]

Nothing limits this to two steps. Large systems have a chain. A Linux board, for example, starts like this: a fixed program in the ROM of the chip loads a small first loader from the memory card into the internal RAM. This one switches on the large external RAM, and loads a second loader (often U-Boot). The second one knows file systems and networks, and loads the kernel of Linux. The kernel starts the first process.

Each step is there because the one before has too little memory or knows too little. And each one could check the next one before it starts it. If all of them do so, one has a chain of trust. This is the idea of *secure boot* in [Trusted firmware](19-11-trusted-firmware.md).

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/19-09/`.

::: exercise 1 Where may the table lie?
A vector table with 16 + N entries of 4 bytes each must lie at an address that is divisible by a power of two at least as large as the table, and at least by 128. What does this program print?

```c file=ex1.c std=gnu17
#include <stdio.h>

int main(void)
{
    const unsigned int interrupts[] = {8, 16, 32, 48, 60, 112};

    for (int i = 0; i < 6; i++) {
        unsigned int size = (16 + interrupts[i]) * 4;
        unsigned int align = 128;

        while (align < size) {
            align *= 2;
        }
        printf("%u interrupts: %u bytes, divisible by 0x%x, 0x4100 %s\n", interrupts[i], size,
               align, 0x4100 % align == 0 ? "fits" : "does not fit");
    }
    return 0;
}
```

::: hint
Go through the powers of two: 128, 256, 512. `0x4100` is 0x4000 + 256.
:::

::: solution
```output for=ex1.c
8 interrupts: 96 bytes, divisible by 0x80, 0x4100 fits
16 interrupts: 128 bytes, divisible by 0x80, 0x4100 fits
32 interrupts: 192 bytes, divisible by 0x100, 0x4100 fits
48 interrupts: 256 bytes, divisible by 0x100, 0x4100 fits
60 interrupts: 304 bytes, divisible by 0x200, 0x4100 does not fit
112 interrupts: 512 bytes, divisible by 0x200, 0x4100 does not fit
```

A chip with 60 interrupts needs a header of 512 bytes, or a different place for it. 0x4000 itself fits in all cases. So some systems put the header *behind* the application.
:::
:::

::: exercise 2 Check the image
Complete `image_check`. Check in this order: the magic number, the size (from 8 to `MOST`), and the checksum. To keep it simple, the checksum here is the sum of the first `size` bytes of the program. The program lies directly behind the header.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

enum { MOST = 16 };

#define MAGIC 0x31474D49u

struct image {
    uint32_t magic;
    uint32_t size;
    uint32_t sum;
    uint8_t program[MOST];
};

static const char *image_check(const struct image *image)
{
    /* TODO: "no program", "impossible size", "damaged" or "good" */
    (void)image;
    return "good";
}

int main(void)
{
    const struct image images[] = {
        {.magic = MAGIC, .size = 8, .sum = 36, .program = {1, 2, 3, 4, 5, 6, 7, 8}},
        {.magic = 0xFFFFFFFF, .size = 0xFFFFFFFF, .sum = 0xFFFFFFFF},
        {.magic = MAGIC, .size = 4000000000, .sum = 36},
        {.magic = MAGIC, .size = 8, .sum = 36, .program = {1, 2, 3, 4, 5, 6, 7, 9}},
        {.magic = MAGIC, .size = 4, .sum = 10, .program = {1, 2, 3, 4}}
    };

    for (int i = 0; i < 5; i++) {
        printf("%s\n", image_check(&images[i]));
    }
    return 0;
}
```

::: hint
Three times `if (...) { return "..."; }`, and at the end `return "good";`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

enum { MOST = 16 };

#define MAGIC 0x31474D49u

struct image {
    uint32_t magic;
    uint32_t size;
    uint32_t sum;
    uint8_t program[MOST];
};

static const char *image_check(const struct image *image)
{
    uint32_t sum = 0;

    if (image->magic != MAGIC) {
        return "no program";
    }
    if (image->size < 8 || image->size > MOST) {
        return "impossible size";
    }
    for (uint32_t i = 0; i < image->size; i++) {
        sum += image->program[i];
    }
    return sum == image->sum ? "good" : "damaged";
}

int main(void)
{
    const struct image images[] = {
        {.magic = MAGIC, .size = 8, .sum = 36, .program = {1, 2, 3, 4, 5, 6, 7, 8}},
        {.magic = 0xFFFFFFFF, .size = 0xFFFFFFFF, .sum = 0xFFFFFFFF},
        {.magic = MAGIC, .size = 4000000000, .sum = 36},
        {.magic = MAGIC, .size = 8, .sum = 36, .program = {1, 2, 3, 4, 5, 6, 7, 9}},
        {.magic = MAGIC, .size = 4, .sum = 10, .program = {1, 2, 3, 4}}
    };

    for (int i = 0; i < 5; i++) {
        printf("%s\n", image_check(&images[i]));
    }
    return 0;
}
```

```output for=ex2.c
good
no program
impossible size
damaged
impossible size
```

Why at least 8? A program without a stack address and a start address cannot be started.
:::
:::

::: exercise 3 The note that never goes away
This program plays several restarts. After the application has asked once for an update, the bootloader stays forever, at every further restart. The output should be `application`, `update`, `application`, `application`. Correct `boot`.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

#define NOTE_STAY 0x59415453u

static uint32_t note = 0x7F3A9910;              /* nonsense after switching on */

static void boot(void)
{
    if (note == NOTE_STAY) {
        printf("update\n");
        return;
    }
    printf("application\n");
}

int main(void)
{
    boot();
    note = NOTE_STAY;                           /* the application asks */
    boot();
    boot();
    boot();
    return 0;
}
```

::: hint
Whoever reads the note deletes it.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

#define NOTE_STAY 0x59415453u

static uint32_t note = 0x7F3A9910;              /* nonsense after switching on */

static void boot(void)
{
    if (note == NOTE_STAY) {
        note = 0;
        printf("update\n");
        return;
    }
    printf("application\n");
}

int main(void)
{
    boot();
    note = NOTE_STAY;                           /* the application asks */
    boot();
    boot();
    boot();
    return 0;
}
```

```output for=ex3.c
application
update
application
application
```

The note is deleted *before* the update begins. If the update crashes the bootloader, the next start is a normal one again.
:::
:::

::: exercise 4 Divide the flash
Write `ex4.c`. `./ex4 FLASH SECTOR` gets the size of the flash and of a sector in KB, and reads the parts in the order in which they are to lie in the flash, one per line: `NAME BYTES`. Each part begins at the beginning of a sector. For `./ex4 128 4` and

```text
boot 9000
header+app 61440
settings 100
```

it prints

```text
0x00000 boot: 3 sectors, 3288 bytes unused
0x03000 header+app: 15 sectors, 0 bytes unused
0x12000 settings: 1 sectors, 3996 bytes unused
free: 13 sectors
```

If a part does not fit any more, print `NAME does not fit` in place of its line, and end with exit status 1, without the last line. FLASH is from 1 to 1024, SECTOR from 1 to FLASH, and FLASH must be divisible by SECTOR. NAME has at most 15 characters, BYTES is from 1 to 10,000,000. A wrong line: `line N: wrong` on stderr and exit status 2. Wrong use: `Usage: ex4 FLASH SECTOR` on stderr and 2. (1 KB is 1024 bytes. An empty line or one with something extra is wrong, too.)

::: hint
The number of sectors is a division that is rounded up. Print the address with `0x%05lx`.
:::

::: solution
```c file=ex4.c std=gnu17 args="128 4" input="boot 9000\nheader+app 61440\nsettings 100\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool parse(const char *text, long most, long *value)
{
    char *end = NULL;

    *value = strtol(text, &end, 10);
    return end != text && *end == '\0' && *value >= 1 && *value <= most;
}

int main(int argc, char *argv[])
{
    char line[100];
    long flash = 0;
    long sector = 0;
    long used = 0;                              /* sectors */

    if (argc != 3 || !parse(argv[1], 1024, &flash) || !parse(argv[2], flash, &sector)
        || flash % sector != 0) {
        fprintf(stderr, "Usage: ex4 FLASH SECTOR\n");
        return 2;
    }

    long all = flash / sector;

    sector *= 1024;                             /* from here on in bytes */
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        char name[17] = "";
        char rest[2] = "";
        long bytes = 0;

        if (sscanf(line, "%16s %ld %1s", name, &bytes, rest) != 2 || strlen(name) > 15 || bytes < 1
            || bytes > 10000000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        long count = (bytes + sector - 1) / sector;

        if (count > all - used) {
            printf("%s does not fit\n", name);
            return 1;
        }
        printf("0x%05lx %s: %ld sectors, %ld bytes unused\n", (unsigned long)(used * sector), name,
               count, count * sector - bytes);
        used += count;
    }
    printf("free: %ld sectors\n", all - used);
    return 0;
}
```

```output for=ex4.c stream=stdout
0x00000 boot: 3 sectors, 3288 bytes unused
0x03000 header+app: 15 sectors, 0 bytes unused
0x12000 settings: 1 sectors, 3996 bytes unused
free: 13 sectors
```

```output for=ex4.c stream=stdout args="16 4" input="boot 4096\napp 12289\n" exit=1
0x00000 boot: 1 sectors, 0 bytes unused
app does not fit
```

```output for=ex4.c stream=stdout args="16 16" input="" exit=0
free: 1 sectors
```

```output for=ex4.c args="16 4" input="boot 0\n" exit=2
boot 0
line 1: wrong
```

```output for=ex4.c args="10 4" input="" exit=2
Usage: ex4 FLASH SECTOR
```

Settings get a sector of their own, although they need only 100 bytes. If they were in the same sector as the application, each update would erase them.
:::
:::

::: challenge 5 The image under the microscope
Write `ex5.c`. It checks an image, as the bootloader does, but it says everything it finds. Standard input contains the bytes as hexadecimal numbers with two digits, separated by blanks or new lines: first the header with 16 bytes (magic number, version, size, CRC-32, each with the smallest byte first), and directly behind it the program. (Here, there is no gap up to 256.) For

```text
49 4d 47 31 03 00 00 00 0c 00 00 00 d9 7a 03 8b
f0 4f 00 20 09 41 00 00 78 56 34 12
```

it prints

```text
version 3
size 12
crc 8b037ad9 ok
stack 0x20004ff0 ok
reset 0x00004109 ok
```

- If the magic number is not `0x31474d49`, print only `no image`.
- If fewer or more bytes follow the header than `size` says, print `crc: size is wrong, N bytes found` in place of the line with the CRC, and nothing more.
- Behind the CRC, there is `ok`, or `WRONG, calculated XXXXXXXX`. The last two lines are printed in both cases.
- `stack` is the first word of the program. It is `ok` if it is larger than 0x20000000, at most 0x20005000, and divisible by 8. Otherwise `WRONG`.
- `reset` is the second word. It is `ok` if it is odd, and lies from 0x4100 up to less than 0x4100 + size. Otherwise `WRONG`.

If the program has fewer than 8 bytes, but the size is right, print `too small` in place of the last two lines. The exit status is 0 if everything is ok, otherwise 1. There are at most 4096 bytes altogether. Something that is not a byte, too many, or fewer than 16: `wrong input` on stderr and exit status 2.

::: hint
Read all bytes into an array first: `scanf("%2s", text)` and `strtoul(text, &end, 16)`. But take care: this must not divide `123` into two bytes. Read with `%3s`, and check that there are exactly two characters.
:::

::: hint
Write a function `read_u32(const unsigned char *p)` that puts four bytes together to a number, the smallest one first. The CRC-32 is in this chapter.
:::

::: solution
```c file=ex5.c std=gnu17 input="49 4d 47 31 03 00 00 00 0c 00 00 00 d9 7a 03 8b\nf0 4f 00 20 09 41 00 00 78 56 34 12\n"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 4096, HEADER = 16, PLACE = 0x4100 };

static uint32_t read_u32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static uint32_t crc32(const unsigned char *p, size_t size)
{
    uint32_t crc = 0xFFFFFFFF;

    for (size_t i = 0; i < size; i++) {
        crc ^= p[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320 : 0);
        }
    }
    return ~crc;
}

/* All bytes of the input. false: something is wrong. */
static bool read_bytes(unsigned char bytes[], size_t *count)
{
    char text[4] = "";

    while (scanf("%3s", text) == 1) {
        char *end = NULL;
        unsigned long value = strtoul(text, &end, 16);

        if (strlen(text) != 2 || end != text + 2 || *count == MOST) {
            return false;
        }
        bytes[*count] = (unsigned char)value;
        (*count)++;
    }
    return *count >= HEADER;
}

/* The two first words. Returns whether both are right. */
static bool check_start(const unsigned char *program, uint32_t size)
{
    if (size < 8) {
        printf("too small\n");
        return false;
    }

    uint32_t stack = read_u32(program);
    uint32_t reset = read_u32(program + 4);
    bool stack_ok = stack > 0x20000000 && stack <= 0x20005000 && stack % 8 == 0;
    bool reset_ok = reset % 2 == 1 && reset >= PLACE && reset - PLACE < size;

    printf("stack 0x%08x %s\n", (unsigned int)stack, stack_ok ? "ok" : "WRONG");
    printf("reset 0x%08x %s\n", (unsigned int)reset, reset_ok ? "ok" : "WRONG");
    return stack_ok && reset_ok;
}

int main(void)
{
    static unsigned char bytes[MOST];
    size_t count = 0;

    if (!read_bytes(bytes, &count)) {
        fprintf(stderr, "wrong input\n");
        return 2;
    }
    if (read_u32(bytes) != 0x31474D49) {
        printf("no image\n");
        return 1;
    }

    uint32_t size = read_u32(bytes + 8);
    uint32_t wanted = read_u32(bytes + 12);

    printf("version %u\nsize %u\n", (unsigned int)read_u32(bytes + 4), (unsigned int)size);
    if (size != count - HEADER) {
        printf("crc: size is wrong, %zu bytes found\n", count - HEADER);
        return 1;
    }

    uint32_t crc = crc32(bytes + HEADER, size);
    bool ok = crc == wanted;

    if (ok) {
        printf("crc %08x ok\n", (unsigned int)crc);
    } else {
        printf("crc %08x WRONG, calculated %08x\n", (unsigned int)wanted, (unsigned int)crc);
    }
    ok = check_start(bytes + HEADER, size) && ok;
    return ok ? 0 : 1;
}
```

```output for=ex5.c stream=stdout
version 3
size 12
crc 8b037ad9 ok
stack 0x20004ff0 ok
reset 0x00004109 ok
```

```output for=ex5.c stream=stdout input="49 4d 47 31 03 00 00 00 0c 00 00 00 d9 7a 03 8b\nf1 4f 00 20 09 41 00 00 78 56 34 12\n" exit=1
version 3
size 12
crc 8b037ad9 WRONG, calculated 10a636b6
stack 0x20004ff1 WRONG
reset 0x00004109 ok
```

```output for=ex5.c stream=stdout input="49 4d 47 31 03 00 00 00 0c 00 00 00 d9 7a 03 8b\nf0 4f\n" exit=1
version 3
size 12
crc: size is wrong, 2 bytes found
```

```output for=ex5.c stream=stdout input="ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff" exit=1
no image
```

```output for=ex5.c stream=stderr input="49 4d 4" exit=2
wrong input
```

In the second example, one bit is different, and two checks notice it. The check of the two addresses seems to be unnecessary if the CRC is right. But it finds a different mistake: an application that was linked for the wrong place. Its CRC is perfect.
:::
:::

## Quiz [Core]

```quiz
Q: Why can the application not simply replace itself?
- [ ] because flash can only be written with a debug probe :: Programs on the chip can write to it, too.
- [x] because it would erase the instructions that it is just executing :: Yes. So somebody else must do it.
- [ ] because the application does not know its own address :: The linker has fixed it.
why: The bootloader is never erased, and so it is always there.

Q: What must be set before the jump into the application?
- [x] `VTOR` and the main stack pointer :: Yes, both from its vector table.
- [ ] only the program counter :: Then interrupts would go to the bootloader, and the stack would be the wrong one.
- [ ] all variables of the application :: Its own startup code does this.
why: The bootloader does what the core does after a reset.

Q: The header says size = 4,000,000,000. What should the bootloader do?
- [ ] calculate the CRC, it will be wrong anyway :: While doing so, it would read beyond the memory, and crash.
- [x] refuse the image before calculating the CRC :: Yes. Check each number before using it.
- [ ] take the largest possible size in its place :: A damaged header should not be repaired by guessing.
why: The checker itself must survive every input.

Q: How does the application tell the bootloader that it wants an update?
- [ ] with a global variable in `.bss` :: The startup code of the bootloader deletes it.
- [x] with a note in a part of the RAM that nobody clears, and a restart :: Yes. After the restart, everything else is clean.
- [ ] by calling `main` of the bootloader :: Then the stack, the interrupts and the variables would be mixed up.
why: A restart is the cleanest border between two programs.

Q: Why should a bootloader be small?
- [ ] so that it starts faster :: This is pleasant, but not the reason.
- [ ] because the flash behind it cannot be used otherwise :: The size is fixed anyway.
- [x] because its mistakes cannot be corrected with an update :: Yes. Each line in it must be right.
why: It is the only part that is never replaced.
```

::: summary
- Bootloader at the beginning of the flash, header and application behind it, each with its own linker script.
- Header: magic number, version, size, CRC. Check in this order, and check the size before using it.
- Jump: `VTOR`, stack pointer, then the address of `reset` from the table. No way back.
- Leave the chip as after a reset: no interrupts, no SysTick. Or restart, with a note.
- A note over the restart: a rare number in RAM that nobody clears. Delete it after reading.
- The bootloader stays small, and its sectors are locked.

| You see | Think of |
|---|---|
| the application runs until its first interrupt | `VTOR` |
| crash at the very beginning | linked for the wrong address |
| runs only without a bootloader | an interrupt or a clock that was left behind |
| never leaves the bootloader | the note was not deleted |
:::

The bootloader now recognises a damaged program. But then it stands there, and the device no longer works. It would be better if the old program were still there. In August 2017, a company sent a wrong firmware to about 500 electronic door locks. They had no way back, and could no longer be opened with their code. How to build a device that has a way back is in the next chapter.
