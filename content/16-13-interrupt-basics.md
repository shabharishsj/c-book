# Interrupt basics

A heating control has a button for "one degree warmer". The main loop is simple: read the sensor, calculate, draw the display, look at the button, and then all over again. Drawing the display is slow. One round takes 300 milliseconds. Somebody presses the button ten times, each time for 80 milliseconds, as people do. How many degrees warmer does it get?

This program imitates it on the PC. A press begins every 370 milliseconds:

```c file=missed.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { ROUND = 300, EVERY = 370, LASTS = 80, PRESSES = 10 };

/* Is the button down at this time? */
static bool is_pressed(int ms)
{
    return ms / EVERY < PRESSES && ms % EVERY < LASTS;
}

int main(void)
{
    int seen = 0;

    for (int ms = 0; ms < EVERY * PRESSES; ms += ROUND) {
        if (is_pressed(ms)) {                   /* once in each round */
            seen++;
        }
    }
    printf("pressed %d times, seen %d times\n", PRESSES, seen);
    return 0;
}
```

```output for=missed.c predict
pressed 10 times, seen 3 times
```

Seven of the ten presses are lost. They begin after one look, and are over before the next one. So it gets only three degrees warmer. No line of the program is wrong. It just looks at the wrong moments. One could make the display faster, or look at the button in ten different places. But all of this only shifts the problem. The button should not have to wait until somebody asks. *It* should be able to call.

::: goals
- Say when asking is enough, and when you need an interrupt
- Switch on your first interrupt, and write the function for it
- Describe what the core does when an interrupt comes
- Pass a flag or a number safely from the interrupt to the main program
- Keep interrupt functions short, and know why
:::

## Asking, or being called [Core]

Until now, our programs have asked: is the sender free? Is the time over? This is called **polling**. It is simple, and often completely sufficient. But it has two weak points. You miss what happens between two questions. And while you are only waiting, the core works at full speed for nothing.

With an **interrupt**, it is the other way: the hardware reports by itself. A timer, a pin or a serial port tells the core that something has happened. The core stops the running program in the middle, and calls a function that belongs to this event. After that, the program goes on exactly where it was stopped. The function is called an **interrupt handler**, or **ISR** (*interrupt service routine*).

::: mental-model The doorbell
You are waiting for a parcel. Without a doorbell, you would have to go to the door every few minutes and look. If you go too rarely, the messenger has already left. If you go too often, you never get to cook. With a doorbell, you cook. When it rings, you turn down the heat, open the door, *put the parcel into the hall*, and go back to the stove. You unpack it later, when the food is ready.

Two things in this picture are important. You must be able to go on cooking exactly where you stopped. And you do not unpack the parcel at the door, because meanwhile, everything would burn.

**Where this breaks down:** you hear the bell, and decide when you go. The core does not think about it. If interrupts are permitted, it goes at once, even in the middle of `x = x + 1`, which consists of several instructions.
:::

::: fun-fact A computer that one could interrupt
In 1954, the American Bureau of Standards finished a computer with the name DYSEAC. It could travel: it was built into a truck. Its engineers had also given it an ability that was new at that time. An outside device could interrupt its calculation, exchange data with its memory, and then let it go on calculating. They tried it with their older computer, SEAC. It could cut in and pass on its data, and the work that was running on DYSEAC then went on without any damage.

The advantage: until then, a computer did one thing after the other, and whoever wanted something from it had to wait until the program asked. Today, a phone is interrupted thousands of times per second.
:::

## Your first interrupt [Core]

Inside the core of each Cortex-M3, there is a small timer, **SysTick**. You have met it briefly in [Register hazards](16-04-register-hazards.md). It counts down with the clock of the core, 25 million times per second on our board. When it reaches 0, it reports an interrupt, and begins again at the number that you have given it. It has three registers that we need:

| Register | Address | Meaning |
|---|---|---|
| CONTROL | `0xE000E010` | bit 0: on. Bit 1: with interrupt. Bit 2: with the clock of the core |
| LOAD | `0xE000E014` | where it begins to count down, at most 24 bits |
| VALUE | `0xE000E018` | the present count. Writing anything sets it to 0 |

We want one interrupt per millisecond. 25,000,000 clock cycles per second divided by 1000 makes 25,000 cycles. The timer counts the 0 as well, so LOAD gets 24,999. (LOAD has only 24 bits, so 16,777,215 is the largest number. One interrupt per second would not be possible in this way.)

```c file=systick.h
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

```c file=startup.c part hidden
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

typedef void (*handler)(void);

__attribute__((section(".vectors"), used))
static const union {
    const void *stack;
    handler function;
} vectors[16] = {
    [0] = {.stack = &stack_top},
    [1] = {.function = reset},
    [2] = {.function = nmi},
    [3] = {.function = fault},                  /* HardFault */
    [4] = {.function = fault},                  /* memory protection */
    [5] = {.function = fault},                  /* bus */
    [6] = {.function = fault},                  /* invalid instruction */
    [11] = {.function = svc},
    [14] = {.function = pendsv},
    [15] = {.function = systick}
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

And here is the program:

```c file=tick.c part
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;         /* milliseconds since the start */

/* The interrupt handler. Only the hardware calls it. */
void systick(void);
void systick(void)
{
    ticks++;
}

int main(void)
{
    systick_start(1000);
    for (uint32_t second = 1; second <= 3; second++) {
        while (ticks < second * 1000) {
            /* wait */
        }
        say_number("seconds:", second);
    }
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -T placement.ld startup.c say.c tick.c -o tick.elf
$ board -icount shift=5 -kernel tick.elf
seconds: 1
seconds: 2
seconds: 3
```

(With `-icount shift=5`, QEMU counts the instructions, and derives the time from this. So the result is the same at each run. A second of this time may be shorter or longer than a real one.)

(The line `void systick(void);` above the function is its prototype. The function is called from another file, so some compilers warn if there is none.)

Look for the place at which `systick` is called. There is none. In `main`, `ticks` never changes, and yet the loop ends. The function is entered in the vector table, in place 15. This is done by the startup file from [Startup code](16-08-startup-code.md): there, `systick` was a weak name for `unexpected`. Now we have a strong function with this name, and it takes the place.

So three things must come together:

1. **The handler** has exactly the name that is in the vector table.
2. **The source** (here SysTick) is set up, and its interrupt is permitted. This is bit 1 in CONTROL.
3. **The core** permits interrupts. After a reset, it does, until somebody writes `cpsid i`.

With the peripherals outside of the core (serial port, pins, all other timers), there is one more switch in between, the interrupt controller NVIC. It comes in Part 18.

## What the core does [Core]

How can the main program go on afterwards as if nothing had happened? Its intermediate results are in the registers of the core, and the handler also uses these registers.

When an interrupt comes, the Cortex-M3 does this by itself:

1. It finishes the present instruction. (Some long ones, it breaks off, and does them again later.)
2. It puts eight registers on the stack: `r0` to `r3`, `r12`, `lr` (where the present function has to return to), the address at which the program has to go on, and the status register. (This contains the result of the last comparison, for example.)
3. It fetches the address of the handler from the vector table, and jumps there. This takes about 12 clock cycles, so about half a microsecond at 25 MHz.
4. When the handler returns, it takes the eight registers from the stack again, and goes on. (How it notices this is explained in the section for experts.)

```timeline alt="The main program runs. After 4 units, an interrupt comes. The core saves the registers, the handler runs, the core restores the registers, and the main program goes on at the same place."
unit: steps
main | 0-4 calculates, 9-14 goes on
core | 4-5 saves, 8-9 restores
handler | 5-8 ticks++
```

And the other registers, `r4` to `r11`? There is a rule for all C functions on Arm: a function may overwrite `r0` to `r3`, `r12` and `lr` as it likes. But if it uses `r4` to `r11`, it must save them first, and restore them at the end. The compiler always takes care of this. So what a normal function may destroy is saved by the core, and the rest is saved by the function. That is why you do not need the attribute `interrupt` on this core.

From this, two things follow. An interrupt needs room on the stack, at least 32 bytes, plus what the handler itself needs. Take this into account when you decide how much room the stack gets, for example in the `ASSERT` line of the [linker script](16-09-linker-scripts.md). And a handler has no parameters and no return value. Who should pass something to it, and who would get the result? So it talks to the rest of the program only through **global variables**. This is where the difficulties begin.

## A flag for main [Core]

The most frequent pattern: the handler notes that something has happened, and `main` does the work. The note is called a **flag**:

```c file=flag.c part
#include <stdbool.h>
#include "say.h"
#include "systick.h"

static volatile bool time_to_measure;

void systick(void);
void systick(void)
{
    time_to_measure = true;
}

int main(void)
{
    int measured = 0;

    systick_start(10);                  /* ten times per second */
    while (measured < 5) {
        if (time_to_measure) {
            time_to_measure = false;    /* first back to false ... */
            measured++;                 /* ... then work */
            say_number("measuring:", (uint32_t)measured);
        }
        /* here, there is time for the display and everything else */
    }
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -T placement.ld startup.c say.c flag.c -o flag.elf
$ board -icount shift=5 -kernel flag.elf
measuring: 1
measuring: 2
measuring: 3
measuring: 4
measuring: 5
```

Setting it back to `false` is called *deleting* the flag. Two details matter here.

**`volatile`.** You know the reason from [Volatile](13-07-volatile.md). The compiler finds no call of `systick` anywhere in `main`. So for it, nobody can change the flag during the loop. Without `volatile`, it may read it once, and then never again. We try it with `tick.c` from above, because its waiting loop is the simplest one. (`sed` removes the word. `timeout 1` ends QEMU after one second. If this was necessary, `echo` prints the message.)

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ sed 's/static volatile/static/' tick.c > broken.c
$ build -T placement.ld startup.c say.c broken.c -o broken.elf
$ timeout 1 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -kernel broken.elf 2>/dev/null || echo "still waiting after one second"
still waiting after one second
```

The handler runs a thousand times per second, and counts. But `main` compares an old copy in a register again and again.

**Delete first, then work.** Suppose that `main` works first, and then deletes the flag. If the next interrupt comes *during* the work, it sets the flag again, and `main` deletes it directly afterwards. This event is lost. In the right order, the flag remains set, and `main` sees it in the next round.

### One flag, two events

And if `main` is busy for so long that *two* interrupts come? A flag can only say "yes". It cannot say "twice". If you must not lose any event, let the handler count, and let `main` keep a count of its own of what is already done:

```c
static volatile uint32_t happened;      /* only the handler changes this */
static uint32_t done;                   /* only main changes this */

void systick(void)
{
    happened++;
}

/* in the main loop: */
while (done != happened) {
    done++;
    do_the_work();
}
```

Each variable has only *one* writer. This is the important trick here. If both sides wrote `happened`, for example with `happened--` in `main`, an interrupt could come between reading and writing back, as in [Register hazards](16-04-register-hazards.md).

```quiz
Q: The handler executes `events++`, and `main` executes `events--` after each piece of work. `events` is `volatile`. Now and then, an event is lost. Why?
- [ ] `volatile` is missing at the handler :: It belongs to the variable, and it is there.
- [x] `events--` consists of three steps, and the interrupt can come in between :: Yes. Then `main` writes back an old number, and the `++` is gone.
- [ ] The stack is too small :: Then more than one number would be wrong.
why: `volatile` makes sure that every access happens. It does not make three steps into one.
```

## Two numbers that belong together [Core]

A single `uint32_t` is read by the Cortex-M3 in one step. An interrupt comes either before or after it. But what about two variables that belong together? Here, the handler counts tenths of a second and full seconds. (In the experiment, the timer runs much too fast, so that we do not have to wait for an hour. So these are not real seconds, but the principle is the same.) `main` reads both, and checks one single thing: that time never goes *backwards*.

```c file=torn.c part
#include "say.h"
#include "systick.h"

static volatile uint32_t seconds;
static volatile uint32_t tenths;

void systick(void);
void systick(void)
{
    tenths++;
    if (tenths == 10) {
        tenths = 0;
        seconds++;
    }
}

int main(void)
{
    uint32_t before = 0;
    uint32_t backwards = 0;

    systick_start(25000);               /* much too fast on purpose */
    while (seconds < 5000) {
        uint32_t s = seconds;
        uint32_t t = tenths;            /* BROKEN - do not copy */
        uint32_t now = s * 10 + t;

        if (now < before) {
            backwards++;
        }
        before = now;
    }
    SYSTICK_CONTROL = 0;
    say_number("time went backwards:", backwards);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -T placement.ld startup.c say.c torn.c -o torn.elf
$ board -icount shift=5 -kernel torn.elf
time went backwards: 455
```

What has happened? Let us take one case:

| Step | What happens | `seconds`, `tenths` | `main` has read |
|---|---|---|---|
| 1 | `main` reads `seconds` | 7, 9 | 7 |
| 2 | interrupt: full second | 8, 0 | 7 |
| 3 | `main` reads `tenths` | 8, 0 | 7 and 0 |

`main` believes that it is 7.0. But it was already 7.9 before. This time never existed. One half is old, and the other half is new.

The way out is the **critical section** from [Register hazards](16-04-register-hazards.md): lock the interrupts, copy both, unlock again.

```c file=whole.c part
#include "say.h"
#include "systick.h"

static volatile uint32_t seconds;
static volatile uint32_t tenths;

void systick(void);
void systick(void)
{
    tenths++;
    if (tenths == 10) {
        tenths = 0;
        seconds++;
    }
}

/* Both from the same moment. */
static uint32_t time_in_tenths(void)
{
    uint32_t locked = 0;

    __asm__ volatile ("mrs %0, primask\n\tcpsid i" : "=r" (locked) : : "memory");

    uint32_t s = seconds;
    uint32_t t = tenths;

    __asm__ volatile ("msr primask, %0" : : "r" (locked) : "memory");
    return s * 10 + t;
}

int main(void)
{
    uint32_t before = 0;
    uint32_t backwards = 0;

    systick_start(25000);
    while (seconds < 5000) {
        uint32_t now = time_in_tenths();

        if (now < before) {
            backwards++;
        }
        before = now;
    }
    SYSTICK_CONTROL = 0;
    say_number("time went backwards:", backwards);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -T placement.ld startup.c say.c whole.c -o whole.elf
$ board -icount shift=5 -kernel whole.elf
time went backwards: 0
```

If an interrupt comes while interrupts are locked, it is not lost. The core remembers it, and calls the handler as soon as they are permitted again. But it remembers only *one* for each source. So lock for a few instructions, and never for a whole calculation.

The same danger exists with a single `uint64_t`, because the core reads it in two steps.

For our clock, there is an even simpler way without any locking: the handler counts only milliseconds, in *one* `uint32_t`. `main` reads this number once, and calculates seconds and tenths from it.

## Keep it short [Core]

While a handler is running, the main program stands still. And most other interrupts have to wait, too. (Some may be more important. This is set with priorities, in Part 18.) So the rule for handlers is: **note it, and go**.

::: mistake The handler that does everything
**What you see:** a device measures in the timer handler, calculates, and prints the result. On the desk, everything is all right. In operation, characters are missing on the serial port, and the clock goes slow.

**Why:** printing a line of 40 characters takes 3.5 milliseconds. The timer comes every millisecond. So while the handler is still printing, three more ticks come. The core can remember only one of them. The other two are lost, and the clock goes slow. And the receiver of the serial port has room for only one character here. If three arrive during this time, and nobody fetches them, two of them are lost as well.

**How to avoid it:** in the handler, only fetch the data, store it, and set a flag. No `printf`, no waiting loops, no `malloc`. Everything else is done in `main`.
:::

With the milliseconds from the handler, `main` can also do several things at different times, without ever standing still. This is the basic form of many firmware programs. Each job remembers when it was last due:

```c file=jobs.c part
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

int main(void)
{
    uint32_t last_measure = 0;
    uint32_t last_display = 0;

    systick_start(1000);
    while (ticks < 1000) {
        uint32_t now = ticks;           /* one value for the whole round */

        if (now - last_measure >= 300) {
            last_measure += 300;
            say_number("measure at", now);
        }
        if (now - last_display >= 450) {
            last_display += 450;
            say_number("display at", now);
        }
    }
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -T placement.ld startup.c say.c jobs.c -o jobs.elf
$ board -icount shift=5 -kernel jobs.elf
measure at 300
display at 450
measure at 600
measure at 900
display at 900
```

Why `last_measure += 300`, and not `last_measure = now`? If `main` is late once and measures at 303, the next time is still 600, and not 603. So small delays do not add up.

::: mistake The clock that jumps after 49 days
**What you see:** a device works for seven weeks. Then it stops measuring, or measures without a pause.

**Why:** a `uint32_t` with milliseconds overflows after 4,294,967,296 ms, so after 49.7 days. Somebody has written `if (now >= next)`, with `next = last + 300`. Shortly before the overflow, `next` has already become a small number, and `now` is still large. So the condition is true all the time. In other cases, `now` has jumped to a small number first, and `next` is still large. Then nothing happens for 49 days.

**How to avoid it:** always compare the *difference*: `now - last >= 300`. With unsigned numbers, it is right even across the overflow. For example, `last = 4294967290` and `now = 4`: `now - last` is 10.
:::

::: tip Test the overflow today
Nobody waits for 49 days. Let the counter begin shortly before the overflow: `static volatile uint32_t ticks = 0u - 5000;`. Then it comes after five seconds. (For this, everything that remembers a time must begin with the present one: `uint32_t last_measure = ticks;` and not 0.) The Linux kernel does this as well: its counter starts five minutes before the overflow, so that such mistakes show up early.
:::

## Sleeping until something happens [Core]

If `main` has nothing to do, it runs in a circle and asks. With one instruction, it can sleep instead: **`wfi`** (*wait for interrupt*). The core executes no more instructions, and needs much less current. The peripherals and SysTick go on running. The next interrupt wakes the core. We count how many rounds the waiting loop makes until 50 ticks are over:

```c file=sleep.c part
#include <stdbool.h>
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

static uint32_t rounds_for_50_ticks(bool sleep)
{
    uint32_t rounds = 0;
    uint32_t start = ticks;

    while (ticks - start < 50) {
        rounds++;
        if (sleep) {
            __asm__ volatile ("wfi");
        }
    }
    return rounds;
}

int main(void)
{
    systick_start(1000);
    if (rounds_for_50_ticks(false) > 10000) {
        say("without sleeping: more than 10000 rounds\n");
    }
    say_number("with wfi:", rounds_for_50_ticks(true));
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -T placement.ld startup.c say.c sleep.c -o sleep.elf
$ board -icount shift=5 -kernel sleep.elf
without sleeping: more than 10000 rounds
with wfi: 50
```

One round for each interrupt, and in between, the core sleeps. This is how a device with a small battery runs for years. More about this comes in Part 19.

::: in-firmware Asking is not forbidden
Interrupts are not always better. A temperature that changes slowly can be read every ten seconds, without any handler. And every interrupt adds a place at which your program can be cut in two. A good question is: "What happens if I notice it only 100 milliseconds later?" If the answer is "nothing", ask.
:::

::: wondering
**Can a handler itself be interrupted?** Yes, but only by an interrupt that has been declared more important. It is never interrupted by itself. How one sets such *priorities* follows in Part 18.

**What if I write a normal call `systick();` in `main`?** It works, and counts one tick too many. For tests, one does this on purpose: on the PC, you call the handler by hand, and so play the hardware. The exercises do this.
:::

## Falling asleep at the wrong moment [Deeper]

This piece looks right:

```c
if (!work_to_do) {
    __asm__ volatile ("wfi");
}
```

But what if the interrupt comes *between* the question and `wfi`? The flag is set now, but `main` does not look any more, and goes to sleep. It wakes only at the next interrupt. With a timer, this is a small delay. With a button, it can be hours.

The solution uses a special property of `wfi`: it wakes up *also when interrupts are locked*. The handler then runs only after unlocking:

```c
__asm__ volatile ("cpsid i");           /* lock */
if (!work_to_do) {
    __asm__ volatile ("wfi");           /* a waiting interrupt ends it at once */
}
__asm__ volatile ("cpsie i");           /* now the handler runs */
```

If the interrupt comes after the question, it is remembered, and `wfi` does not even begin to sleep. This is the usual form in real firmware.

## How the core knows the way back [Expert]

- **`EXC_RETURN`:** at the beginning of a handler, `lr` does not contain an address, but a special number such as `0xFFFFFFF9`. If the handler jumps there with `bx lr`, the core recognises it, and takes the eight registers from the stack. So a completely ordinary C function can end an interrupt.
- **`IPSR`:** in this register, there is the number of the present event: 15 in SysTick, 0 in `main`. With `mrs`, a function can find out whether it was called from a handler. Some libraries use this to refuse calls that would wait.
- **Tail-chaining:** if the next interrupt is already waiting at the end of a handler, the core does not restore the registers and save them again. It goes directly to the next one.
- **`COUNTFLAG`**, bit 16 in CONTROL, says whether the timer has reached 0 since the last reading. With it, one can use SysTick by polling. Reading deletes it.
- **Jitter** (small variations in time)**:** the time from the event to the handler is not always the same. It depends on which instruction is running, and on whether interrupts are locked. If something must happen at an *exact* moment, let a timer do it in hardware (Part 17).

## Exercises [Core]

The exercises run on the PC. There, you call the handler by hand. Save your answers in `my-work/16-13/`.

::: exercise 1 How many are left?
Each `T` in the text is an interrupt, and each `M` is a round of the main program. What does the program print? Write it down first.

```c file=ex1.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

static volatile bool flag;
static volatile unsigned int happened;

static void handler(void)
{
    flag = true;
    happened++;
}

int main(void)
{
    const char *story = "TMTTMMTTTM";
    unsigned int with_flag = 0;
    unsigned int done = 0;

    for (; *story != '\0'; story++) {
        if (*story == 'T') {
            handler();
            continue;
        }
        if (flag) {
            flag = false;
            with_flag++;
        }
        while (done != happened) {
            done++;
        }
    }
    printf("happened %u, with flag %u, with counter %u\n", happened, with_flag, done);
    return 0;
}
```

::: hint
Go through the ten letters one by one. After each `M`, the flag is false.
:::

::: solution
```output for=ex1.c
happened 6, with flag 3, with counter 6
```

Six interrupts came. The flag saw only three "at least one". The counter has caught up with all of them. For "it is time to draw the display", the flag is right: nobody wants to draw three times in a row. For coins in a machine, you need the counter.
:::
:::

::: exercise 2 Across the overflow
Complete `is_over`. It says whether at least `duration` milliseconds have passed since `start`. It must also be right if the counter has overflowed in between.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool is_over(uint32_t now, uint32_t start, uint32_t duration)
{
    /* TODO */
    (void)now;
    (void)start;
    (void)duration;
    return false;
}

int main(void)
{
    printf("%d\n", is_over(1299, 1000, 300));
    printf("%d\n", is_over(1300, 1000, 300));
    printf("%d\n", is_over(4294967295u, 4294967290u, 10));
    printf("%d\n", is_over(4, 4294967290u, 10));
    printf("%d\n", is_over(500, 4294967290u, 10));
    return 0;
}
```

::: hint
No `if` is necessary, and no larger type.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool is_over(uint32_t now, uint32_t start, uint32_t duration)
{
    return now - start >= duration;
}

int main(void)
{
    printf("%d\n", is_over(1299, 1000, 300));
    printf("%d\n", is_over(1300, 1000, 300));
    printf("%d\n", is_over(4294967295u, 4294967290u, 10));
    printf("%d\n", is_over(4, 4294967290u, 10));
    printf("%d\n", is_over(500, 4294967290u, 10));
    return 0;
}
```

```output for=ex2.c
0
1
0
1
1
```

In the fourth line, `4 - 4294967290` is 10 as a `uint32_t`: 6 steps up to the overflow, and 4 after it. If you had written `now >= start + duration`, the third line would be wrong: `start + duration` overflows to 4, and 4294967295 is larger than that.
:::
:::

::: exercise 3 The event that disappears
In this program, a second interrupt comes *during* the work of `main`. To imitate this, `work` calls the handler itself, the first time. The program should print `work 1`, `work 2`, but the second event is lost. Repair `main_round`, without changing `work` and `main`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

static volatile bool flag;
static int works;

static void handler(void)
{
    flag = true;
}

static void work(void)
{
    works++;
    if (works == 1) {
        handler();                      /* an interrupt, just now */
    }
    printf("work %d\n", works);
}

static void main_round(void)
{
    if (flag) {
        work();
        flag = false;
    }
}

int main(void)
{
    handler();
    main_round();
    main_round();
    main_round();
    return 0;
}
```

::: hint
Who deletes the note of the second interrupt?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

static volatile bool flag;
static int works;

static void handler(void)
{
    flag = true;
}

static void work(void)
{
    works++;
    if (works == 1) {
        handler();                      /* an interrupt, just now */
    }
    printf("work %d\n", works);
}

static void main_round(void)
{
    if (flag) {
        flag = false;                   /* first delete, then work */
        work();
    }
}

int main(void)
{
    handler();
    main_round();
    main_round();
    main_round();
    return 0;
}
```

```output for=ex3.c
work 1
work 2
```

It is only the order of two lines. In a real device, this mistake shows up perhaps once in a day, because the interrupt must hit exactly the time of the work.
:::
:::

::: exercise 4 The reaction time
How well does a main loop react? Write `ex4.c`. `./ex4 ROUND` gets the length of one round of the main loop in milliseconds. In standard input, there is one line for each press of a button: `TIME LENGTH`, both in milliseconds, in rising order. The main loop looks at the button at 0, ROUND, 2 x ROUND, and so on.

For each press, print what happens *by asking* and *with an interrupt*:

- By asking, the press is seen at the first look at which the button is down: `TIME <= look < TIME + LENGTH`. If there is none, it is missed.
- With an interrupt, the handler notes it at once, and the main loop sees the note at the first look at or after TIME. So it is never missed.

The times are counted from the beginning of the press. At the end, it prints how many presses are missed by asking. For example, `./ex4 300` with the lines `100 80` and `740 200` prints:

```text
at 100: asking missed, interrupt after 200 ms
at 740: asking after 160 ms, interrupt after 160 ms
missed 1 of 2
```

Two presses never overlap, and each one counts by itself.

ROUND from 1 to 10000, TIME from 0 to 1,000,000, LENGTH from 1 to 10000. Wrong use: `Usage: ex4 ROUND` on stderr and exit status 2. A line that is not exactly two numbers in these limits: `line N: wrong` on stderr and 2. (You need not check the order of the lines.)

::: hint
The first look at or after TIME is TIME rounded up to a multiple of ROUND. This is the calculation from exercise 1 of [Linker scripts](16-09-linker-scripts.md): `(TIME + ROUND - 1) / ROUND * ROUND`.
:::

::: solution
```c file=ex4.c std=gnu17 args="300" input="100 80\n370 80\n740 200\n900 50\n"
#include <stdio.h>
#include <stdlib.h>

/* A whole number from least to most, or -1. */
static long parse(const char *text, long least, long most)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= least && n <= most ? n : -1;
}

int main(int argc, char *argv[])
{
    long round = argc == 2 ? parse(argv[1], 1, 10000) : -1;
    char line[100];
    int number = 0;
    int missed = 0;

    if (round == -1) {
        fprintf(stderr, "Usage: ex4 ROUND\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        long time = 0;
        long length = 0;
        char rest[2] = "";

        number++;
        if (sscanf(line, "%ld %ld %1s", &time, &length, rest) != 2 || time < 0
            || time > 1000000 || length < 1 || length > 10000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        long look = (time + round - 1) / round * round;

        printf("at %ld: asking ", time);
        if (look < time + length) {
            printf("after %ld ms", look - time);
        } else {
            printf("missed");
            missed++;
        }
        printf(", interrupt after %ld ms\n", look - time);
    }
    printf("missed %d of %d\n", missed, number);
    return 0;
}
```

```output for=ex4.c stream=stdout
at 100: asking missed, interrupt after 200 ms
at 370: asking missed, interrupt after 230 ms
at 740: asking after 160 ms, interrupt after 160 ms
at 900: asking after 0 ms, interrupt after 0 ms
missed 2 of 4
```

```output for=ex4.c stream=stdout args="50" input="100 80\n370 80\n" exit=0
at 100: asking after 0 ms, interrupt after 0 ms
at 370: asking after 30 ms, interrupt after 30 ms
missed 0 of 2
```

```output for=ex4.c args="300" input="100\n" exit=2
100
line 1: wrong
```

```output for=ex4.c args="0" input="" exit=2
Usage: ex4 ROUND
```

The interrupt does not make the main loop faster. The reaction still takes up to one round. But nothing is lost. If the *reaction* must be fast as well, the round has to become shorter, or the handler has to do the most urgent part itself.
:::
:::

::: challenge 5 Several jobs, one loop
Write `ex5.c`, a simulation of the main loop from `jobs.c`. `./ex5 END` gets the length of the simulation in milliseconds. In standard input, there is one job per line: `NAME PERIOD DURATION`, at most 10 jobs, names up to 15 characters.

The rules:

- The time begins at 0. Each job is due for the first time at its PERIOD.
- The loop goes through all jobs in the order of the input. If a job is due (`now - last >= PERIOD`), it runs. While it runs, the time goes on by DURATION. Unlike in `jobs.c`, `now` is read again for each job, because a job can take long. After starting, `last` is increased by PERIOD.
- If no job was due in a whole round, the time goes on by 1 millisecond (the core sleeps until the next tick).
- It ends as soon as the time has reached END at the beginning of a round.

For each start: `300 measure`, or `620 measure late 20` if it starts later than `last + PERIOD`. At the end, for each job `measure: 3 runs, latest 20 ms`. This is its largest delay, and 0 if there was none. Then, and as the last line `busy N%`: the time spent in jobs, rounded down, relative to the final time.

END and PERIOD from 1 to 1,000,000, DURATION from 0 to 1,000,000. Wrong use: `Usage: ex5 END` on stderr and exit status 2. A wrong line, or too many: `line N: wrong` on stderr and 2.

Then find out: which jobs suffer if one of them takes very long?

::: hint
How late a job is: `now - last - PERIOD`, before you increase `last`.
:::

::: solution
```c file=ex5.c std=gnu17 args="1000" input="measure 300 5\ndisplay 450 180\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 10, NAME = 16, LARGEST = 1000000 };

struct job {
    char name[NAME];
    long period;
    long duration;
    long last;
    long latest;
    int runs;
};

static bool parse_job(const char *line, struct job *j)
{
    char rest[2] = "";

    *j = (struct job){0};
    return sscanf(line, "%15s %ld %ld %1s", j->name, &j->period, &j->duration, rest) == 3
           && j->period >= 1 && j->period <= LARGEST
           && j->duration >= 0 && j->duration <= LARGEST;
}

/* Runs the job if it is due. Returns how long it took, or -1. */
static long run_if_due(struct job *j, long now)
{
    long late = now - j->last - j->period;

    if (late < 0) {
        return -1;
    }
    printf("%ld %s", now, j->name);
    if (late > 0) {
        printf(" late %ld", late);
    }
    printf("\n");
    j->last += j->period;
    j->runs++;
    if (late > j->latest) {
        j->latest = late;
    }
    return j->duration;
}

int main(int argc, char *argv[])
{
    struct job jobs[MOST];
    char line[100];
    char *end = NULL;
    long limit = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    long now = 0;
    long busy = 0;
    int count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || limit < 1 || limit > LARGEST) {
        fprintf(stderr, "Usage: ex5 END\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse_job(line, &jobs[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    while (now < limit) {
        bool any = false;

        for (int i = 0; i < count; i++) {
            long took = run_if_due(&jobs[i], now);

            if (took >= 0) {
                any = true;
                now += took;
                busy += took;
            }
        }
        if (!any) {
            now++;
        }
    }
    for (int i = 0; i < count; i++) {
        printf("%s: %d runs, latest %ld ms\n", jobs[i].name, jobs[i].runs, jobs[i].latest);
    }
    printf("busy %ld%%\n", busy * 100 / now);
    return 0;
}
```

```output for=ex5.c stream=stdout
300 measure
450 display
630 measure late 30
900 measure
905 display late 5
measure: 3 runs, latest 30 ms
display: 2 runs, latest 5 ms
busy 34%
```

```output for=ex5.c stream=stdout args="100" input="a 40 0\n" exit=0
40 a
80 a
a: 2 runs, latest 0 ms
busy 0%
```

```output for=ex5.c args="100" input="a 40\n" exit=2
a 40
line 1: wrong
```

The display takes 180 milliseconds, and *all others* have to wait for it. This is the limit of this simple form. One can cut long jobs into small pieces, or let several tasks interrupt each other. This second way is an RTOS, and it comes in Part 19.
:::
:::

## Quiz [Core]

```quiz
Q: Who calls the function `systick` in our program?
- [ ] `main` :: There is no call in it.
- [ ] the C library :: We have not even linked one.
- [x] the core, through the vector table :: Yes. The timer reports the event, and the core fetches the address from place 15.
why: That is why the name must be exactly right. The compiler does not notice a mistake.

Q: A flag that a handler sets is not `volatile`. When does the program fail?
- [ ] always :: At `-O0`, it usually works.
- [x] possibly only with optimisation (such as `-Os`), because `main` then reads the flag only once :: Yes. That is what makes this mistake so nasty.
- [ ] never, if it is a `bool` :: The type does not matter.
why: For the compiler, nobody in `main` changes the flag.

Q: Why does `main` delete the flag *before* the work?
- [x] An interrupt during the work can set it again, and this is not lost :: Yes. `main` sees it in the next round.
- [ ] Otherwise the handler cannot set it :: It can at any time.
- [ ] so that the interrupt comes sooner :: The hardware does not look at the flag.
why: Deleting afterwards would also delete the note of the second event.

Q: A handler counts minutes and hours in two variables. `main` reads both. What is needed?
- [ ] nothing, both are `volatile` :: Each single access is right, but the interrupt can come between them.
- [ ] a larger stack :: This has nothing to do with it.
- [x] lock the interrupts for the two reads :: Yes. Then both are from the same moment.
why: 7:59 may otherwise become 7:00.

Q: What belongs into an interrupt handler?
- [ ] everything that has to do with this event :: Then the rest of the program stands still.
- [ ] `printf`, to see that it works :: It waits for the serial port, and shares its buffer with `main`.
- [ ] a waiting loop until the device is ready :: Nobody should wait in a handler.
- [x] fetching the data, storing it, setting a flag :: Yes. `main` does the rest.
why: Note it, and go.
```

::: summary
- Polling asks, and can miss something. With an interrupt, the hardware calls a function.
- Needed: a handler with the name from the vector table, a source with its interrupt permitted, and a core that permits interrupts.
- The core saves eight registers on the stack, and restores them afterwards. On a Cortex-M, handlers are normal C functions.
- Handler and `main` talk through `volatile` variables, best with only one writer each. Delete a flag first, then work.
- Values that belong together: lock, copy, unlock.
- Keep handlers short. Measure time with `now - last >= period`. `wfi` sleeps until the next interrupt.

| Pattern | Good for |
|---|---|
| flag | "at least once", such as drawing the display |
| counter with two variables | no event may be lost |
| copy with locked interrupts | several values from one moment |
| `now - last >= period` | regular jobs in the main loop |
| ring buffer | many data, such as received characters (Part 18) |
:::

Now you have everything for a first real program without an operating system: registers, startup code, a linker script, `printf` in a small form, and a clock that ticks by itself. In the [wrap-up of this part](16-99-wrap-up.md), your thermostat moves onto the chip.
