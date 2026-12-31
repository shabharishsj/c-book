# Decoding a HardFault

A lamp control no longer works. The customer has connected a computer to its serial port, and sends you what it has printed there:

```text
CRASH number 1
  reason  0x00008200
  address 0x706d616c
  pc      0x00000218
  lr      0x00000235
```

You do not have the device, and you do not know what the customer did. All you have is the source code, the ELF file of this version, and the numbers above. You want to find the mistake, so that it does not happen to other customers. In 15 minutes, you will know the file, the line, who had called the function, and even *what the customer had typed in*.

The hint is in the second number. You could already find it out now: look at its four bytes, and think of an [ASCII table](02-06-characters.md).

::: goals
- Say what the core saves when it crashes, and where it lies
- Write a fault handler that notes everything and restarts
- Get from an address to the line in the source code
- Read the register with the reasons
- Recognise typical patterns, such as a pointer that contains text
:::

## What happens in a crash [Core]

If the core cannot carry out an instruction, it triggers an interrupt of a special kind, a **fault**. There are four of them:

| Fault | Place in the vector table | Typical reason |
|---|---|---|
| **HardFault** | 3 | everything that the other three do not take |
| MemManage | 4 | memory protection (MPU) violated |
| BusFault | 5 | no memory or no device at this address |
| UsageFault | 6 | invalid instruction, division by 0, wrong alignment |

After a reset, the last three are switched off. Then *each* fault becomes a HardFault, also a bus error, as in our example. That is why nearly everybody meets this name first. It does not mean that something especially bad has happened. It only means: "nobody else is responsible".

Since a fault is an interrupt, the core does the same as always: it puts eight registers on the stack. You know this [frame](18-08-privilege-and-two-stacks.md):

| Place | Register | What it tells you |
|---|---|---|
| `frame[0]` to `[3]` | `r0` to `r3` | often the parameters of the function |
| `frame[4]` | `r12` | rarely useful |
| `frame[5]` | `lr` | where the function would have returned to: the **caller** (see below for an exception) |
| `frame[6]` | `pc` | **the instruction that has failed** |
| `frame[7]` | status | in the lower 9 bits, the number of the handler that was running (0: `main`) |

In addition, there are registers in the core that say what went wrong:

| Register | Address | Content |
|---|---|---|
| `CFSR` | `0xE000ED28` | the reason, one bit for each |
| `HFSR` | `0xE000ED2C` | bit 30: it was one of the three others |
| `BFAR` | `0xE000ED38` | the address of a bus fault (if bit 15 in `CFSR` is set) |
| `MMFAR` | `0xE000ED34` | the address of a protection fault (if bit 7 in `CFSR` is set) |

::: mental-model The flight recorder
After a plane crash, nobody can ask the pilots. But the recorder has kept what the instruments showed in the last moment. The investigators do not guess. They read: height, speed, position of the levers. Then they think backwards.

The frame and the reason registers are such a recorder. The core writes them by itself in each crash, also in yours. In most devices, nobody ever reads them, because the fault handler is only `for (;;) { }`.

**Where this breaks down:** a flight recorder contains the last 25 hours. Ours has only the last moment. If the real mistake happened earlier, you have to conclude it from the traces.
:::

## A handler that writes it down [Core]

Our handler does three things: it copies the numbers into a memory area that survives a reset (`.noinit`), and then it restarts the chip. The *next* start prints the report. Why not print directly? Because after a crash, nothing is certain any more. Perhaps the serial port is just what has gone wrong. Storing a few words nearly always works.

```c file=crash.h
#ifndef CRASH_H
#define CRASH_H

#include <stdbool.h>
#include <stdint.h>

struct crash {
    uint32_t valid;                     /* a fixed number that is not there by chance */
    uint32_t count;                     /* crashes since the power was switched on */
    uint32_t reason;                    /* CFSR */
    uint32_t address;                   /* BFAR or MMFAR, or 0 */
    uint32_t pc;
    uint32_t lr;
    uint32_t handler;                   /* 0: main. Otherwise the number in the table */
};

/* Prints the report of the last crash, if there is one, and deletes it.
   Returns the number of crashes since the power was switched on. */
uint32_t crash_report(void);

#endif
```

```c file=crash.c std=gnu17 part
#include "crash.h"
#include "say.h"

#define CFSR  (*(volatile uint32_t *)0xE000ED28)
#define MMFAR (*(volatile uint32_t *)0xE000ED34)
#define BFAR  (*(volatile uint32_t *)0xE000ED38)
#define AIRCR (*(volatile uint32_t *)0xE000ED0C)

/* After switching on, the RAM contains anything. If one of these two numbers is
   there, we have written the note ourselves. NEW: not yet printed. */
enum { VALID = 0xC4A54ED, NEW = 0x5EE2 };
enum { MMFAR_VALID = 1u << 7, BFAR_VALID = 1u << 15 };

/* Not touched by the startup code. */
static struct crash crash __attribute__((section(".noinit")));

__attribute__((used)) static void note(const uint32_t *frame)
{
    uint32_t reason = CFSR;

    if (crash.valid != VALID && crash.valid != NEW) {
        crash.count = 0;                        /* the first one since power on */
    }
    crash.valid = NEW;
    crash.count++;
    crash.reason = reason;
    crash.address = 0;
    if (reason & BFAR_VALID) {
        crash.address = BFAR;
    } else if (reason & MMFAR_VALID) {
        crash.address = MMFAR;
    }
    crash.pc = frame[6];
    crash.lr = frame[5];
    crash.handler = frame[7] & 0x1FF;
    __asm__ volatile ("dsb");
    AIRCR = 0x05FA0004;                         /* restart, please */
    for (;;) {
        /* it takes a few cycles */
    }
}

/* Takes the place of the fault handler in the vector table. */
__attribute__((naked)) void fault(void);
__attribute__((naked)) void fault(void)
{
    __asm__ volatile ("tst lr, #4\n\t"          /* which stack? See 18-08 */
                      "ite eq\n\t"
                      "mrseq r0, msp\n\t"
                      "mrsne r0, psp\n\t"
                      "b note");
}

uint32_t crash_report(void)
{
    if (crash.valid == NEW) {
        say_number("CRASH number", crash.count);
        say_hex("  reason ", crash.reason);
        say_hex("  address", crash.address);
        say_hex("  pc     ", crash.pc);
        say_hex("  lr     ", crash.lr);
        if (crash.handler != 0) {
            say_number("  in handler", crash.handler);
        }
        crash.valid = VALID;                    /* told, but keep the count */
    }
    return crash.valid == VALID ? crash.count : 0;
}
```

And here is the program of the lamp control:

```c file=placement.ld hidden part
/* As small.ld from chapter 16-09, plus .ramfunc and the two names for the flash. */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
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

```c file=lamp.c part
#include "crash.h"
#include "say.h"

struct lamp {
    char name[8];
    volatile uint32_t *port;            /* the register with the lamps */
    uint32_t minutes;
};

static struct lamp lamp = {"lamp", (volatile uint32_t *)0x40028000, 0};

__attribute__((noipa)) static void lamp_name(struct lamp *l, const char *text)
{
    char *to = l->name;

    while ((*to = *text) != '\0') {
        to++;
        text++;
    }
}

__attribute__((noipa)) static void lamp_on(struct lamp *l)
{
    *l->port |= 1;
    l->minutes = 60;
}

__attribute__((noipa)) static void evening(void)
{
    say("evening: lamp on\n");
    lamp_on(&lamp);
    say("done\n");
}

int main(void)
{
    if (crash_report() > 0) {
        return 0;                       /* the end of the experiment */
    }
    evening();
    lamp_name(&lamp, "kitchen lamp");   /* the customer has typed this in */
    evening();
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }; sed -i 's/^void fault(void)$/void old_fault(void)/' say.c; sed -i '/^    stack_top = /i .noinit (NOLOAD) : { *(.noinit*) } > ram' placement.ld"
$ build -g lamp.c crash.c -o lamp.elf
$ board -kernel lamp.elf
evening: lamp on
done
evening: lamp on
CRASH number 1
  reason  0x00008200
  address 0x706d616c
  pc      0x00000218
  lr      0x00000235
```

(`-g` puts the line numbers into the ELF file, but not into the flash. In `say.c`, our old `fault` has been renamed, so that the new one is used. The attribute `noipa` forbids GCC to adapt a function to its only caller. So the machine code stays close to the source here.)

It works once, and then no more. And the device tells us why, after its restart.

## From the number to the line [Core]

The ELF file knows which address belongs to which line. The tool is `addr2line`. With `-e`, one names the ELF file. With `-f`, it also prints the name of the function, and `-s` leaves out the folders:

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }; sed -i 's/^void fault(void)$/void old_fault(void)/' say.c; sed -i '/^    stack_top = /i .noinit (NOLOAD) : { *(.noinit*) } > ram' placement.ld; build -g lamp.c crash.c -o lamp.elf; board -kernel lamp.elf | tr -d '\r' > report.txt"
$ pc=$(grep pc report.txt | awk '{ print $2 }')
$ lr=$(grep lr report.txt | awk '{ print $2 }')
$ arm-none-eabi-addr2line -f -s -e lamp.elf $pc $lr
lamp_on
lamp.c:24
evening
lamp.c:33
```

(The first two lines only fetch the numbers out of the report. You can also type them in.)

The crash was in `lamp_on`, and it was called by `evening`. The line for `pc` is `*l->port |= 1;`. For `lr`, `addr2line` shows line 33, the end of the function, although the call is in line 31. `lr` is the place where it would have *gone on* after the call. There, the optimising compiler has already combined the last `say` with the return. So always look a little above the line that you get for `lr`. (`lr` is odd: bit 0 says "Thumb code", and does not belong to the address. `addr2line` ignores it.)

When is `lr` *not* the caller? If the failing function had already called another one itself, `lr` still points into itself, behind this last call. You notice this because `addr2line` then prints the same function twice. The caller is then further up on the stack. (Challenge 5 looks for it there.)

Now the reason. In binary, the 8 of `0x00008200` is bit 15, and the 2 is bit 9. This is what they mean:

| Bit in CFSR | Name | Meaning |
|---|---|---|
| 0 | IACCVIOL | instruction fetched from a forbidden area |
| 1 | DACCVIOL | data access to a forbidden area |
| 7 | MMARVALID | the address is in `MMFAR` |
| 8 | IBUSERR | no instruction at this address |
| **9** | PRECISERR | bus error, and `pc` shows exactly the instruction |
| 10 | IMPRECISERR | bus error, but `pc` is already a little further on |
| 12 | STKERR | there was no room for the frame: the stack is broken |
| **15** | BFARVALID | the address is in `BFAR` |
| 16 | UNDEFINSTR | unknown instruction |
| 17 | INVSTATE | jump to an even address, so no Thumb code |
| 18 | INVPC | the return value of a handler is damaged |
| 24 | UNALIGNED | wrong alignment |
| 25 | DIVBYZERO | division by 0 (only if switched on) |

So: a bus error at exactly this instruction, at the address `0x706d616c`. There is no memory there. So the pointer `l->port` was wrong.

And why was it wrong? Take the address apart into bytes, the lowest one first, as they lie in memory: `6c 61 6d 70`. As characters, this is `l a m p`. **The pointer contains text.** Somebody has written a text over it. In `struct lamp`, the name with 8 places lies directly in front of it. The customer has named the lamp `kitchen lamp`: `kitchen ` has filled the 8 places, and `lamp` the pointer.

The real mistake is in `lamp_name`, which has no limit. It happened long *before* the crash. The place of the crash is only the place where it was noticed. This is the most important lesson when reading crashes: **`pc` shows the victim, not always the culprit.**

```flow alt="Read the reason. Is there an address? If yes: is it a strange pointer? Look for who has overwritten it. Then find the line of pc and the caller in lr. Does the line explain it? If yes, repair it. If no, look at what lies next to the damaged variable."
Read the reason and the address -> `pc`: the line that has failed -> `lr`: the caller -> Does this line explain it? -yes-> repair it [good]
Does this line explain it? -no-> look for who has damaged the variable -> look at what lies beside it in memory
```

::: tip Keep the ELF file of every version
Without the ELF file of *exactly* this version, `0x00000218` is worth nothing. With another one, `addr2line` answers all the same, only wrongly. So store it for each version that leaves your house, and print the version number in the report. (See [Images and flashing](16-12-images-and-flashing.md).)
:::

## Typical patterns [Core]

After a few crashes, you recognise the usual ones at a glance:

| You see | Probably |
|---|---|
| address contains letters (bytes from `20` to `7e`) | a text has run over a pointer |
| address is small, `0x00000004` to `0x000000ff` | `NULL` pointer to a structure (mostly when writing, because reading usually works there, see below) |
| address `0xa5a5a5a5` or `0xc5c5c5c5` | the paint of the stack: never initialised |
| address `0xffffffff` | read from an empty flash |
| `pc` is not in the flash, or 0 | jump through a wrong function pointer, or a return address was overwritten |
| INVSTATE | function pointer to an even address, often `NULL` or data |
| STKERR | [stack overflow](18-09-memory-without-malloc.md): not even the frame had room |
| `pc` in a library function such as `memcpy` | its parameters were wrong: look at `lr` |
| handler is not 0 | it happened in an interrupt |

Two of these are different on a small chip from what you are used to on the PC.

**Reading through `NULL` is often not a crash.** At address 0, there is the vector table. So `p->value` with `p == NULL` simply reads something from there:

```c file=null.c part
#include "say.h"

struct sensor {
    uint32_t value;
};

/* BROKEN - do not copy. (volatile, so that the compiler does not see that it
   is NULL, and does not change the program because of this.) */
static struct sensor *volatile found;

int main(void)
{
    struct sensor *s = found;           /* nobody has set it: NULL */

    say_hex("the sensor says", s->value);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build null.c -o null.elf
$ board -kernel null.elf
the sensor says 0x20005000
```

`0x20005000` is the first word in the vector table, the start value of the stack pointer. No fault, no message, only a very strange measured value. In C, this is undefined behaviour, and here you see one of the possible results. With the [MPU](18-14-mpu-and-risc-v.md), one can forbid access to the first bytes.

**The compiler builds in crashes itself.** If GCC can *see* that a pointer is `NULL`, it knows that the program is wrong at this place. With optimisation, it then often inserts an invalid instruction (`udf`) in place of the access. So the reason is UNDEFINSTR, although nobody has written an unknown instruction. If you see this, look at the line: `pc` points exactly there.

::: mistake The line that is innocent
**What you see:** CFSR contains IMPRECISERR (bit 10). `pc` points to a harmless line, for example `count++`.

**Why:** a *write* goes through the write buffer (see [Barriers, DMA and cache](18-04-barriers-dma-and-cache.md)). The core already goes on while it is under way. Only a few instructions later, the bus reports that there is nobody at this address. By then, `pc` is somewhere else, and there is no address in `BFAR`.

**How to avoid it:** look at the last writes *before* this line. Or switch off the write buffer for the search: bit 1 in the register `ACTLR` (`0xE000E008`) on the Cortex-M3. The program becomes slower, but each fault is exact. (QEMU always reports exactly, so you cannot try this out there.)
:::

::: mistake The handler that only waits
**What you see:** the device stands still. Nobody knows why, and after switching it off and on, all traces are gone.

**Why:** in the startup file of many makers, the fault handler is `while (1) { }`. This is good for the desk: one stops with the debugger, and looks. In the field, it is the worst possible solution: outputs remain as they are, and nothing is recorded.

**How to avoid it:** note, restart, report, as above. And let the core also report a division by 0, with bit 4 in the register `CCR` (`0xE000ED14`). Without it, 5 / 0 is simply 0 on this core.
:::

::: fun-fact Guru Meditation
If a program crashed on the Commodore Amiga, a home computer from 1985, a black field appeared with a red, blinking frame. In it stood `Guru Meditation` and two numbers in hexadecimal.

The strange words came from the early days of the company Amiga, which developed the computer before Commodore bought it. Before that, it had sold a board for playing on which one stood with both feet, like on skis. According to the usual story, the developers had a game for it in which one had to sit quite still on it, like a meditating guru. When the unfinished computer had crashed again, they sat down on the board to calm down. So the crash got its name.

The two numbers were meant seriously. The first one said what kind of fault it was, and the second one to which program it belonged. So anybody could write them down and send them to the developers. This is just what your `crash_report` does, only without the meditation.
:::

::: in-firmware Send it home
If your device has a connection, let it send the report at the next start: version, reason, `pc`, `lr`, and the number of crashes. If a thousand devices do this, you sort by `pc`, and see the most frequent mistake at the top of the list. Many teams find out in this way about mistakes that no customer has ever reported, because the device "just restarted briefly".

For more, also store the last 32 words of the stack. In them are the return addresses of all functions that were still open. (Challenge 5 looks for them.)
:::

::: wondering
**Can the fault handler itself crash?** Yes. If something goes wrong in a HardFault handler, there is nothing more important left. The core gives up and stands still. This is called *lockup*, and only a reset helps, for example from the [watchdog](18-12-staying-alive.md). So the handler should do as little as possible.

**What if the stack was destroyed?** Then the frame is garbage. Our `note` would read from a wrong address. A careful handler first checks whether the frame lies in the RAM. If not, it stores only the reason and the address, because they are in registers and not on the stack.

**Does it also work with the debugger?** Even better. When the program is stopped in the handler, `print/x *(unsigned int (*)[8])$msp` shows the frame. (At the very beginning of the handler, and if the main stack was in use. Otherwise, take `$psp`.) And many development environments have a window for it.
:::

## Following the trail with objdump [Deeper]

Sometimes, the line alone is not enough, because several things happen in it. Then look at the machine code around `pc`:

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }; sed -i 's/^void fault(void)$/void old_fault(void)/' say.c; sed -i '/^    stack_top = /i .noinit (NOLOAD) : { *(.noinit*) } > ram' placement.ld; build -g lamp.c crash.c -o lamp.elf"
$ arm-none-eabi-objdump -d --no-show-raw-insn lamp.elf | grep -A 7 '<lamp_on.*>:'
00000216 <lamp_on>:
 216:	ldr	r2, [r0, #8]
 218:	ldr	r3, [r2, #0]
 21a:	orr.w	r3, r3, #1
 21e:	str	r3, [r2, #0]
 220:	movs	r3, #60	@ 0x3c
 222:	str	r3, [r0, #12]
 224:	bx	lr
```

`r0` is the parameter `l`. The first `ldr` fetches `l->port` from offset 8 into `r2`. This has worked. The second one reads from the address in `r2`, and there it crashed. So not `l` was wrong, but the pointer in the structure.

With the values of `r0` to `r3` from the frame, you can go through such lines like a detective. In our `struct crash`, they are not stored. If you have a few more words left, add them.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-13/`.

::: exercise 1 Which bits?
What does this program print? Then find out from the table of this chapter what the three numbers mean.

```c file=ex1.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static void bits(uint32_t value)
{
    for (int i = 0; i < 32; i++) {
        if (value >> i & 1u) {
            printf("%d ", i);
        }
    }
    printf("\n");
}

int main(void)
{
    bits(0x00008200);
    bits(0x00020000);
    bits(0x00000082);
    return 0;
}
```

::: hint
Each hexadecimal digit stands for four bits. `8` in the fourth place from the right is bit 15.
:::

::: solution
```output for=ex1.c
9 15
17
1 7
```

The first one is the crash of the lamp. The second one is INVSTATE: a jump to an even address, typically a function pointer that is `NULL`. The third one is DACCVIOL with a valid address in `MMFAR`: the memory protection has stopped an access.
:::
:::

::: exercise 2 Reading the frame
Complete `explain`. It gets the eight words of the frame, and prints `pc`, the value of `lr` without the Thumb bit as "caller", and where it happened: `main` if the lower 9 bits of the status are 0, otherwise `handler N`.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static void explain(const uint32_t frame[8])
{
    /* TODO */
    printf("%x\n", (unsigned)frame[0]);
}

int main(void)
{
    const uint32_t a[8] = {0x20000010, 1, 2, 3, 0, 0x000001EF, 0x000001BA, 0x61000000};
    const uint32_t b[8] = {0, 0, 0, 0, 0, 0xFFFFFFF9, 0x00000310, 0x2100000F};

    explain(a);
    explain(b);
    return 0;
}
```

The output should have the form `pc 1ba, caller 1ee, main`.

::: hint
`frame[6]`, `frame[5] & ~1u`, `frame[7] & 0x1FF`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static void explain(const uint32_t frame[8])
{
    unsigned int handler = frame[7] & 0x1FF;

    printf("pc %x, caller %x, ", (unsigned)frame[6], (unsigned)(frame[5] & ~1u));
    if (handler == 0) {
        printf("main\n");
    } else {
        printf("handler %u\n", handler);
    }
}

int main(void)
{
    const uint32_t a[8] = {0x20000010, 1, 2, 3, 0, 0x000001EF, 0x000001BA, 0x61000000};
    const uint32_t b[8] = {0, 0, 0, 0, 0, 0xFFFFFFF9, 0x00000310, 0x2100000F};

    explain(a);
    explain(b);
    return 0;
}
```

```output for=ex2.c
pc 1ba, caller 1ee, main
pc 310, caller fffffff8, handler 15
```

15 is SysTick. And look at the "caller" of the second one: `fffffff8` is no address, but an `EXC_RETURN` (without its lowest bit). It means that the crash was directly in the handler, and not in a function that it had called.
:::
:::

::: exercise 3 The text in the pointer
This program looks at whether an address consists of four printable characters, and if so, prints them. For `0x706D616C`, it should print `lamp`, but it prints it backwards, and `0x20005000` is also taken for text. Repair it.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static void examine(uint32_t address)
{
    char text[5] = "";
    int printable = 0;

    for (int i = 0; i < 4; i++) {
        text[i] = (char)(address >> (24 - 8 * i));
        printable = text[i] >= ' ' && text[i] <= '~';
    }
    if (printable || address == 0x20005000) {
        printf("%08x is the text \"%s\"\n", (unsigned)address, text);
    } else {
        printf("%08x is no text\n", (unsigned)address);
    }
}

int main(void)
{
    examine(0x706D616C);
    examine(0x20005000);
    examine(0x00000004);
    examine(0x2164614C);
    return 0;
}
```

::: hint
The lowest byte lies first in memory. And *all four* must be printable, not only the last one.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static void examine(uint32_t address)
{
    char text[5] = "";
    int printable = 1;

    for (int i = 0; i < 4; i++) {
        text[i] = (char)(address >> 8 * i);
        printable = printable && text[i] >= ' ' && text[i] <= '~';
    }
    if (printable) {
        printf("%08x is the text \"%s\"\n", (unsigned)address, text);
    } else {
        printf("%08x is no text\n", (unsigned)address);
    }
}

int main(void)
{
    examine(0x706D616C);
    examine(0x20005000);
    examine(0x00000004);
    examine(0x2164614C);
    return 0;
}
```

```output for=ex3.c
706d616c is the text "lamp"
20005000 is no text
00000004 is no text
2164614c is the text "Lad!"
```

Somebody had also built in a special case that made the wrong result for one address certain. Such lines appear when one tries something out and forgets to remove it. Read the code that you repair completely.
:::
:::

::: exercise 4 The decoder
Write `ex4.c`, a tool for your desk. Each line of standard input is a value of `CFSR` and an address, both hexadecimal with `0x`. Print the names of all bits from the table of this chapter that are set, from bit 0 upwards, separated by spaces. If bit 7 or 15 is set, print the address after that. Then a judgement:

```text
PRECISERR BFARVALID at 706d616c: text "lamp"
INVSTATE
DACCVIOL MMARVALID at 00000010: NULL pointer?
```

This is the output for `0x8200 0x706d616c`, `0x20000 0x0` and `0x82 0x10`. The judgement is only made if there is a valid address: `text "...."` if all four bytes are printable characters (`' '` to `'~'`), otherwise `NULL pointer?` if it is below `0x100`, otherwise nothing (and no colon either). For a value without any known bit: `unknown`. Ignore unknown bits beside known ones.

A line that does not consist of two such numbers: `line N: wrong` on stderr and exit status 2.

::: hint
A table with structures `{bit, name}` saves you 13 `if`.
:::

::: solution
```c file=ex4.c std=gnu17 input="0x8200 0x706d616c\n0x20000 0x0\n0x82 0x10\n0x02000000 0x0\n0x8200 0x60000000\n0x0 0x0\n"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { MMARVALID = 1u << 7, BFARVALID = 1u << 15 };

static const struct {
    int bit;
    const char *name;
} reasons[] = {
    {0, "IACCVIOL"}, {1, "DACCVIOL"}, {7, "MMARVALID"}, {8, "IBUSERR"}, {9, "PRECISERR"},
    {10, "IMPRECISERR"}, {12, "STKERR"}, {15, "BFARVALID"}, {16, "UNDEFINSTR"},
    {17, "INVSTATE"}, {18, "INVPC"}, {24, "UNALIGNED"}, {25, "DIVBYZERO"}
};

/* false if not all four bytes are printable. */
static bool as_text(uint32_t address, char text[5])
{
    for (int i = 0; i < 4; i++) {
        text[i] = (char)(address >> 8 * i & 0xFF);
        if (text[i] < ' ' || text[i] > '~') {
            return false;
        }
    }
    text[4] = '\0';
    return true;
}

static void decode(uint32_t cfsr, uint32_t address)
{
    char text[5] = "";
    bool any = false;

    for (size_t i = 0; i < sizeof reasons / sizeof reasons[0]; i++) {
        if (cfsr >> reasons[i].bit & 1u) {
            printf("%s%s", any ? " " : "", reasons[i].name);
            any = true;
        }
    }
    if (!any) {
        printf("unknown");
    }
    if (cfsr & (MMARVALID | BFARVALID)) {
        printf(" at %08x", (unsigned)address);
        if (as_text(address, text)) {
            printf(": text \"%s\"", text);
        } else if (address < 0x100) {
            printf(": NULL pointer?");
        }
    }
    printf("\n");
}

static bool parse(const char *word, unsigned int *value)
{
    char rest[2] = "";

    return strncmp(word, "0x", 2) == 0 && strlen(word) <= 10
           && sscanf(word + 2, "%8x%1s", value, rest) == 1;
}

int main(void)
{
    char line[100];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char first[12] = "";
        char second[12] = "";
        char rest[2] = "";
        unsigned int cfsr = 0;
        unsigned int address = 0;

        number++;
        if (sscanf(line, "%11s %11s %1s", first, second, rest) != 2 || !parse(first, &cfsr)
            || !parse(second, &address)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        decode(cfsr, address);
    }
    return 0;
}
```

```output for=ex4.c stream=stdout
PRECISERR BFARVALID at 706d616c: text "lamp"
INVSTATE
DACCVIOL MMARVALID at 00000010: NULL pointer?
DIVBYZERO
PRECISERR BFARVALID at 60000000
unknown
```

```output for=ex4.c input="0x8200\n" exit=2
0x8200
line 1: wrong
```

Keep this program. Together with `addr2line`, it is everything that you need for most crashes.
:::
:::

::: challenge 5 The whole chain of calls
Write `ex5.c`, your own small `addr2line` that also finds the callers. `./ex5 SYMBOLS` reads a file with one function per line: `ADDRESS SIZE NAME`, both numbers hexadecimal without `0x` (nearly the form in which `nm -S` prints them). Standard input contains hexadecimal numbers, one per line: first `pc`, then `lr`, and then words from the stack, as they lie there from the lowest address upwards.

Print a line for `pc` and one for `lr`: `pc lamp_on+0x2`, `lr evening+0x10`. (`+0x2` is the distance from the beginning of the function. Before that, delete bit 0 of `lr`.) If the address is in no function: `pc ?`.

After that, go through the words from the stack. A word is *perhaps* a return address if bit 0 is set, and if it lies in a function without this bit, but not at its very beginning (a return address always lies behind a call). For each of these, print `stack main+0x1e`. Ignore all others without a message.

At most 200 functions, names with at most 31 characters. If the file cannot be opened, or one of its lines is wrong, or without an argument: `Usage: ex5 SYMBOLS` on stderr and exit status 2. If standard input contains a line that is not a hexadecimal number of up to 8 digits, or fewer than two lines: `wrong input` on stderr and 2.

::: hint
A function `print(name, address)` that looks up the address is enough for all three cases. For the stack, first ask whether the word is plausible.
:::

::: solution
```text file=symbols.txt
00000000 000000c0 vectors
000000c0 00000028 reset
000001a8 0000000e lamp_name
000001b8 00000010 lamp_on
000001dc 00000020 evening
000001fc 00000030 main
```

```c file=ex5.c std=gnu17 args="symbols.txt" input="1ba\n1ef\n20000010\n21b\n1fd\n0\nd1\nffffffff\n"
#include <stdbool.h>
#include <stdio.h>

enum { MOST = 200, NAME = 32 };

struct function {
    unsigned int begin;
    unsigned int size;
    char name[NAME];
};

static struct function functions[MOST];
static int count;

static const struct function *find(unsigned int address)
{
    for (int i = 0; i < count; i++) {
        if (address >= functions[i].begin && address - functions[i].begin < functions[i].size) {
            return &functions[i];
        }
    }
    return NULL;
}

static void print(const char *what, unsigned int address)
{
    const struct function *f = find(address);

    if (f == NULL) {
        printf("%s ?\n", what);
    } else {
        printf("%s %s+0x%x\n", what, f->name, address - f->begin);
    }
}

static bool read_symbols(const char *name)
{
    FILE *file = fopen(name, "r");
    char line[200];
    bool ok = file != NULL;

    while (ok && fgets(line, sizeof line, file) != NULL) {
        struct function *f = &functions[count];
        char rest[2] = "";

        ok = count < MOST
             && sscanf(line, "%8x %8x %31s %1s", &f->begin, &f->size, f->name, rest) == 3;
        count += ok;
    }
    if (file != NULL) {
        fclose(file);
    }
    return ok;
}

int main(int argc, char *argv[])
{
    char line[100];
    int number = 0;

    if (argc != 2 || !read_symbols(argv[1])) {
        fprintf(stderr, "Usage: ex5 SYMBOLS\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char rest[2] = "";
        unsigned int word = 0;
        const struct function *f = NULL;

        number++;
        if (sscanf(line, "%8x%1s", &word, rest) != 1) {
            fprintf(stderr, "wrong input\n");
            return 2;
        }
        if (number == 1) {
            print("pc", word);
            continue;
        }
        if (number == 2) {
            print("lr", word & ~1u);
            continue;
        }
        f = find(word & ~1u);
        if (word & 1u && f != NULL && (word & ~1u) != f->begin) {
            print("stack", word & ~1u);
        }
    }
    if (number < 2) {
        fprintf(stderr, "wrong input\n");
        return 2;
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
pc lamp_on+0x2
lr evening+0x12
stack main+0x1e
stack reset+0x10
```

```output for=ex5.c args="missing.txt" input="" exit=2
Usage: ex5 SYMBOLS
```

The result reads like a story: `reset` called `main`, `main` called `evening`, and `evening` called `lamp_on`. The word `1fd` was ignored: it points to the beginning of `main`, so it is probably a function pointer. The method also finds wrong ones now and then, old return addresses that are still lying around in unused places. But the right ones are always among them.
:::
:::

## Quiz [Core]

```quiz
Q: What is in `frame[6]` after a fault?
- [ ] the address that the program wanted to access :: This is in `BFAR` or `MMFAR`.
- [x] the address of the instruction that has failed :: Yes. With `addr2line`, it becomes a line.
- [ ] the return address of the function :: This is `frame[5]`, `lr`.
why: `pc`: where. `lr`: who has called.

Q: The bad address is `0x6f6c6c65`. What do you suspect?
- [x] A text has overwritten a pointer :: Yes. In memory, it is `65 6c 6c 6f`: "ello".
- [ ] The RAM is too small :: No RAM is at this address on our chip, however large it is.
- [ ] a `NULL` pointer :: It would be close to 0.
why: Bytes between `20` and `7e` are printable characters.

Q: `int x = p->value;` with `p == NULL`. What happens on a typical Cortex-M without memory protection?
- [ ] always a HardFault :: At address 0, there is readable memory.
- [x] Usually, it reads something from the vector table :: Yes. In C, it is undefined behaviour, so nothing is guaranteed.
- [ ] `x` becomes 0 for certain :: The first word is the stack pointer.
why: No crash does not mean no mistake.

Q: CFSR says IMPRECISERR. What do you know about `pc`?
- [ ] It is exactly the wrong line :: This would be PRECISERR.
- [ ] It is meaningless :: It is close to it.
- [x] The culprit is a write a little before it :: Yes. The write buffer was still busy.
why: Look upwards from this line.

Q: What do you need in order to turn `pc` into a line?
- [ ] the source code is enough :: From it alone, nobody knows the addresses.
- [ ] any ELF file of the project :: In another version, something else is at this address.
- [x] the ELF file of exactly this version :: Yes. So keep each one.
why: `addr2line` never says that you have taken the wrong file.
```

::: summary
- A fault is an interrupt. The core puts eight registers on the stack: `frame[6]` is `pc`, `frame[5]` is `lr`.
- `CFSR` says why, `BFAR` and `MMFAR` which address (if they are marked as valid).
- The handler notes everything in `.noinit` and restarts. The next start reports it.
- `addr2line -f -e file.elf ADDRESS` finds the line. Keep the ELF file of every version.
- `pc` shows where it was noticed. The mistake can have happened much earlier.
- On small chips, reading through `NULL` often does not crash.

| First look at | Question |
|---|---|
| `CFSR` | what kind of mistake? |
| address | does it look like text, like NULL, like paint? |
| `pc` | which line? |
| `lr` | who has called? |
| neighbours in memory | who could have overwritten it? |
:::

The text ran over the pointer, and nobody noticed. Only much later was there a crash. How good it would be if the core stopped at the *first* wrong write. For this, there is a unit in the chip that knows which area may do what. It is the last building block of this part: [MPU and RISC-V](18-14-mpu-and-risc-v.md).
