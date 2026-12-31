# Polling, interrupts or DMA?

In 1996, two engineers, Jeffrey Mogul and K. K. Ramakrishnan, described a strange behaviour of network computers. These machines received packets of data at one end, and passed them on at the other. If more packets came, the machine passed on more. That is what one expects. But from a certain amount on, it passed on *fewer* the more arrived. And at some point, it did not pass on anything at all, although it was working at full speed.

What was it working on? On interrupts. It went like this:

1. Each packet that arrived reported an interrupt. The handler took the packet, and put it into a queue.
2. The program that passed the packets on ran only when no interrupt was waiting.
3. With more and more packets, the handlers needed more and more of the time. Less was left for passing on.
4. In the end, the next interrupt came before the last handler was finished. The queue was full, new packets were thrown away, and the program that would have emptied the queue never got its turn.

They called this *receive livelock*. The computer is not standing still, it is even very busy. But nothing gets done.

This program calculates it for a small machine. A handler needs 20 microseconds per packet, and passing it on 30:

```c file=livelock.c std=gnu17
#include <stdio.h>

enum { TIME = 1000, HANDLER = 20, WORK = 30 };         /* microseconds */

int main(void)
{
    for (int arriving = 10; arriving <= 50; arriving += 10) {
        int left = TIME - arriving * HANDLER;           /* handlers come first */
        int possible = left / WORK;

        printf("%d arrive per millisecond, %d passed on\n", arriving,
               possible < arriving ? possible : arriving);
    }
    return 0;
}
```

```output for=livelock.c predict
10 arrive per millisecond, 10 passed on
20 arrive per millisecond, 20 passed on
30 arrive per millisecond, 13 passed on
40 arrive per millisecond, 6 passed on
50 arrive per millisecond, 0 passed on
```

So an interrupt is not always the better choice, only because it is more modern. There are three ways to get data into a program. In this chapter, you learn how to choose, with numbers. And then we build the frame around it, in which most small devices live: one loop, and a clock.

::: goals
- Compare polling, interrupts and DMA by their cost
- Calculate how much of the core each way needs
- Write a main loop in which no job holds up the others
- Use one clock for all times, without the usual mistakes
- Say when such a loop is no longer enough
:::

## Three ways, three prices [Core]

::: mental-model Post for the office
**Polling:** you go to the letter box yourself, whenever you have a moment. This is cheap if you pass it anyway. But nobody tells you how long a letter has been lying there.

**Interrupt:** the postman rings at your door for each letter. You know about it at once. But with 500 letters a day, you do nothing except open the door.

**DMA:** the postman has a key, and puts everything onto your desk. He rings only once, when the tray is full. You have to prepare the tray for him, and for a single letter, this is not worth the trouble.

**Where this breaks down:** a letter waits for as long as you like. In a device, the letter box often has room for only one letter, and the next one destroys the one before.
:::

What does each way cost? These numbers are typical for a small chip. Yours will be a little different, but not by a factor of ten:

| Way | Cost | When it comes |
|---|---|---|
| polling | about 10 cycles per *look*, also if there is nothing | at the next look |
| interrupt | about 60 cycles per *event*: save, handler, restore | after a few microseconds |
| DMA | about 300 cycles per *block*: set up, one interrupt at the end | when the block is full |

With a clock of 25 MHz, this program calculates how much of the core is used up. For polling, it looks twice as often as events come. The events do not come at quite regular times, so looking exactly as often would sometimes miss one. A DMA block has 64 values. (With 115,200 baud, each character needs 10 bits, so 11,520 characters come per second. The display gets 10 million bits per second over SPI, so 1.25 million bytes.)

```c file=costs.c std=gnu17
#include <stdio.h>

enum { CLOCK = 25000000, LOOK = 10, INTERRUPT = 60, BLOCK_COST = 300, BLOCK = 64 };

struct source {
    const char *name;
    double per_second;
};

static double percent(double cycles_per_second)
{
    return cycles_per_second / CLOCK * 100;
}

int main(void)
{
    static const struct source sources[] = {
        {"button", 10}, {"serial port 115200", 11520}, {"sound 48 kHz", 48000},
        {"display over SPI", 1250000}
    };

    printf("%-20s %8s %10s %8s\n", "", "polling", "interrupt", "DMA");
    for (size_t i = 0; i < sizeof sources / sizeof sources[0]; i++) {
        double n = sources[i].per_second;

        printf("%-20s %7.2f%% %9.2f%% %7.2f%%\n", sources[i].name, percent(2 * n * LOOK),
               percent(n * INTERRUPT), percent(n / BLOCK * BLOCK_COST));
    }
    return 0;
}
```

```output for=costs.c
                      polling  interrupt      DMA
button                  0.00%      0.00%    0.00%
serial port 115200      0.92%      2.76%    0.22%
sound 48 kHz            3.84%     11.52%    0.90%
display over SPI      100.00%    300.00%   23.44%
```

What to notice:

- For the button, it does not matter at all. All three are nearly nothing. So take the simplest one: polling.
- With the serial port, polling looks cheapest. But this counts only if you really look 23,000 times per second, so every 43 microseconds. No main loop that also draws a display can promise that. So here, the interrupt is better: it costs 3 percent, and in return nobody has to hurry.
- With sound, 12 percent for interrupts is already painful. DMA needs less than 1.
- With the display, an interrupt for each byte needs three times as much time as there is. Only DMA is possible, or polling with a core that does nothing else in the meantime.

```flow alt="May it wait for one round of the main loop? If yes: polling. If no: do more than about 20,000 come per second? If no: interrupt. If yes: do many values come in a row? If yes: DMA. If no: let a timer or a faster chip do it."
May it wait for one round of the loop? -yes-> polling [good]
May it wait for one round of the loop? -no-> More than about 20,000 per second? -yes-> Many values in a row? -yes-> DMA [good]
More than about 20,000 per second? -no-> interrupt [good]
Many values in a row? -no-> let a timer do it
```

(The border of 20,000 is only a rough value for a clock of 25 MHz. The last box means, for example, counting edges: a timer with [input capture](17-04-input-capture-and-encoders.md) does this without the program.)

### The mixture

And the solution of the two engineers? They mixed the ways. The *first* packet reports with an interrupt. Its handler switches this interrupt off, and only says "there is something to do". The program then fetches packets by polling, in each round at most a fixed number, so that other work also gets its turn. If packets are left, it goes on in the next round, still without an interrupt. Only when none are left is the interrupt switched on again. Under low load, one has the short reaction of an interrupt. Under high load, there is no interrupt at all any more. Linux still receives network packets in this way today, under the name NAPI.

On a small chip, you can get a similar effect with DMA: the DMA collects the characters of a serial port, and a single interrupt reports the pause at the end of the message. So there is one interrupt per message, and not one per character. You know this from [DMA](17-13-dma.md).

## One loop for everything [Core]

Whatever way the data come in, somebody has to work with them. In small devices, this is a single endless loop in `main`. It is called the **super loop**:

```c
board_start();
for (;;) {
    read_commands();
    measure();
    control();
    draw_display();
    board_sleep();
}
```

`board_start` sets up the hardware, and `board_sleep` waits with `wfi` for the next interrupt. There is no operating system, and nothing runs at the same time, except for the interrupt handlers. This has a great advantage: two functions of the loop never interrupt each other. So between them, there are no races, and no locks. Millions of devices work in this way.

It works well as long as one rule is kept: **nobody waits.** Each function looks at whether it has something to do, does it quickly, and returns. A command, a button or an alarm has to wait until its function gets its turn again. In the worst case, this is one complete round, with all jobs that are due in it.

Your thermostat has been built in this way since Part 16. `app_round` asks four questions, and does one small piece of work for each.

### A table of jobs

With many jobs, the questions "is it due?" are always the same. So we write them only once, and put the jobs into a table:

```c file=jobs.h
#ifndef JOBS_H
#define JOBS_H

#include <stddef.h>
#include <stdint.h>

struct job {
    void (*run)(void);
    uint32_t period;                    /* in ms */
    uint32_t last;                      /* when it was due for the last time */
};

/* Runs every job that is due, once. Returns how many. */
int jobs_round(struct job *jobs, size_t count, uint32_t now);

#endif
```

```c file=jobs.c std=gnu17 part
#include "jobs.h"

int jobs_round(struct job *jobs, size_t count, uint32_t now)
{
    int runs = 0;

    for (size_t i = 0; i < count; i++) {
        struct job *j = &jobs[i];

        if (now - j->last < j->period) {
            continue;
        }
        j->last += j->period;
        if (now - j->last >= j->period) {
            j->last = now;              /* far behind: do not catch up */
        }
        j->run();
        runs++;
    }
    return runs;
}
```

`j->last += j->period` keeps the rhythm, even if a job is a little late. You know this from [Interrupt basics](16-13-interrupt-basics.md). New is the second `if`. Suppose that the loop was blocked for a whole second. A job with a period of 10 ms would then be overdue a hundred times, and would run a hundred times directly one after the other. For drawing a display, this is nonsense. So a job that is behind by more than one period begins anew from here. (If each run counts, for example with a clock, leave these three lines out.)

Now three jobs on the board. The display is slow: it needs 40 milliseconds. We measure how late the control job can be:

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

```c file=loop.c part
#include "jobs.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t ms;
static uint32_t latest;                         /* the largest delay of control */

void systick(void);
void systick(void)
{
    ms++;
}

static void busy(uint32_t duration)             /* plays work */
{
    uint32_t start = ms;

    while (ms - start < duration) {
        /* the core is busy */
    }
}

static void control(void)                       /* every 10 ms */
{
    static uint32_t due = 10;
    uint32_t late = ms - due;

    if (late > latest) {
        latest = late;
    }
    due = ms / 10 * 10 + 10;                    /* the next full 10 ms */
}

#ifdef IN_PIECES
static void display(void)                       /* one of 8 lines, 5 ms each */
{
    static int line;

    busy(5);
    line = (line + 1) % 8;
}
enum { DISPLAY_PERIOD = 200 / 8 };
#else
static void display(void)                       /* all 8 lines at once */
{
    busy(40);
}
enum { DISPLAY_PERIOD = 200 };
#endif

int main(void)
{
    struct job jobs[] = {{control, 10, 0}, {display, DISPLAY_PERIOD, 0}};

    systick_start(1000);
    while (ms < 2000) {
        if (jobs_round(jobs, 2, ms) == 0) {
            __asm__ volatile ("wfi");
        }
    }
    say_number("control was late by at most (ms):", latest);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build loop.c jobs.c -o loop.elf
$ board -kernel loop.elf
control was late by at most (ms): 30
$ build -DIN_PIECES loop.c jobs.c -o pieces.elf
$ board -kernel pieces.elf
control was late by at most (ms): 0
```

(`-DIN_PIECES` defines the macro `IN_PIECES`, so the second build takes the other version of `display`.)

In the first version, the display draws all 8 lines at once. At 200 ms, both jobs are due. The control runs first, and then the display begins. At 210, the control would be due again. But the display needs until 240. So it is 30 milliseconds late. In the second version, each call draws only *one* line, and remembers in a `static` variable where it has to go on. All in all, the same amount of work is done, 40 milliseconds in every 200. But now nobody has to wait for longer than 5. (That it is even 0 here is luck: each piece happens to end exactly when the control is due again.)

This is the most important technique for a super loop: **cut long work into pieces, and remember the place.** A function that remembers where it stopped is a *state machine*. The [next chapter](18-06-state-machines.md) is about how to write these properly.

::: mistake One small delay
**What you see:** a device reacts to its buttons only sometimes. This has been so since a new sensor was added.

**Why:** the driver of the sensor contains `delay_ms(750)`, because the sensor needs 750 milliseconds for a measurement. The example of the maker did it like this. During this time, the whole loop stands still.

```c
void measure(void)                      /* BROKEN - do not copy */
{
    sensor_start();
    delay_ms(750);
    temperature = sensor_read();
}
```

**How to avoid it:** start, remember the time, return. In each later round, ask whether the time is over. (`board_ms` returns the present time in milliseconds.)

```c
void measure(void)
{
    static bool running;
    static uint32_t started;

    if (!running) {
        sensor_start();
        started = board_ms();
        running = true;
    } else if (board_ms() - started >= 750) {
        temperature = sensor_read();
        running = false;
    }
}
```

`delay_ms` belongs only into the start of the device, before the loop begins.
:::

## One clock for all [Core]

Nearly every device has one variable that counts milliseconds, and SysTick increases it. This is called the **time base**. With it, you can build everything that has to do with time: periods, delays, limits. No job needs a hardware timer of its own.

The most useful tool besides the periods is the *time limit* (timeout). Whenever you ask hardware for something, there must be a moment at which you give up:

```c file=timeout.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct timeout {
    uint32_t start;
    uint32_t duration;
};

static struct timeout timeout_begin(uint32_t now, uint32_t duration)
{
    return (struct timeout){.start = now, .duration = duration};
}

static bool timeout_over(const struct timeout *t, uint32_t now)
{
    return now - t->start >= t->duration;
}

int main(void)
{
    uint32_t ms = 0u - 3;                       /* overflows during the waiting */
    struct timeout answer = timeout_begin(ms, 5);
    int waited = 0;

    while (!timeout_over(&answer, ms)) {
        ms++;                                   /* here plays the time */
        waited++;
    }
    printf("gave up after %d ms, the clock shows %u\n", waited, (unsigned)ms);
    return 0;
}
```

```output for=timeout.c
gave up after 5 ms, the clock shows 2
```

(The loop here only plays the time. In a super loop, you do not wait in a loop. You keep the `struct timeout` in a `static` variable, and ask `timeout_over` once in each round.)

The clock has overflowed during the waiting, and the result is right all the same, because only the *difference* is compared.

How often should the time base tick? 1000 times per second is usual. With a handler of 60 cycles at 25 MHz, this costs 0.24 percent. With 100,000 ticks per second, it would be a quarter of the core. So if you need microseconds, do not let the clock tick faster, but look at a running counter, as with the stopwatch in [Timers](17-03-timers.md).

::: mistake Every 100 milliseconds, with a remainder
**What you see:** a job should run every 100 ms. Sometimes it runs three times in a row, and sometimes not at all.

**Why:** the condition looks elegant, but it is wrong in two ways:

```c file=modulo.c std=gnu17
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    /* The time at which each round of the main loop begins. */
    const uint32_t rounds[] = {99, 100, 100, 100, 101, 180, 220, 299, 301};

    for (size_t i = 0; i < sizeof rounds / sizeof rounds[0]; i++) {
        if (rounds[i] % 100 == 0) {             /* BROKEN - do not copy */
            printf("runs at %u\n", (unsigned)rounds[i]);
        }
    }
    return 0;
}
```

```output for=modulo.c
runs at 100
runs at 100
runs at 100
```

If the rounds are short, the loop comes by several times within the same millisecond. If a round is long, it jumps over the exact moment: at 200 and at 300, nobody was looking.

**How to avoid it:** compare differences: `now - last >= 100`. This also works if you come late.
:::

::: tip Measure the longest round
Put these lines into every super loop, and show the number in a status command:

`round = now - before; before = now; if (round > longest) { longest = round; }`

`before` is `static`, and contains the time at which the last round began.

If it is normally 3 milliseconds, and 80 after the next change, you know at once that somebody has built in a waiting loop.
:::

## When is the loop no longer enough? [Core]

A super loop reaches its limits when two things come together: work that is *long*, and other work that is *urgent*, and the long work cannot be cut up well. Think of a library that decrypts a message, and only returns after 200 milliseconds.

There are these ways out, from the cheapest to the most expensive:

| Way | Example |
|---|---|
| cut the long work into pieces | draw one line per round |
| let hardware do it | DMA for the display, PWM for the motor |
| do the urgent work in a handler | control in the interrupt of a timer, as in [Fast and safe handlers](18-02-fast-and-safe-handlers.md) |
| let several tasks run beside each other | an RTOS, see Part 19 |

Many people reach for the last one at once. There, the functions no longer take turns, but can interrupt each other. They are then called *tasks*. With this come problems that a super loop does not have: races between tasks, a stack for each one, priorities. For a device with five simple jobs, the loop is easier to understand and easier to test.

::: in-firmware Where does the control belong?
With a motor, the control has to run exactly 10,000 times per second. No main loop can do this. So there is a division that you will find in nearly every such device: the fast and exact part runs in the handler of a timer, with a high priority, and is very short. Everything else, such as commands, display and storing, runs in the super loop. The two talk through a few variables, with the means from [Sharing data with interrupts](18-03-sharing-data-with-interrupts.md).
:::

::: wondering
**Does a super loop not waste power, because it always runs?** Not if it sleeps with `wfi` when no job was due. Then the core wakes at each tick, looks, and goes on sleeping.

**In which order should the jobs be in the table?** The most urgent one first. If several are due at once, the first one is served first. But it cannot interrupt a job that is already running.

**Is polling not bad style?** No. For slow things, it is the best choice: simple, easy to test, no races. It is bad only if you look too rarely, or wait in a loop.
:::

## Microseconds from the same clock [Deeper]

SysTick knows more than milliseconds: its register `VALUE` counts the cycles within the present one. Put together, both give a time with an accuracy of a microsecond, without any other timer. But there are two pieces that belong together, so there is a race. We read again until it fits:

```c
uint32_t micros(void)
{
    uint32_t m;
    uint32_t cycles;

    do {
        m = ms;
        cycles = SYSTICK_LOAD - SYSTICK_VALUE;
    } while (m != ms);
    return m * 1000 + cycles / 25;      /* 25 cycles per microsecond */
}
```

This works in `main`. In a handler that is more important than SysTick, or while interrupts are locked, it does not: `ms` cannot go on there, although `VALUE` has already begun again. Then the time jumps back by a millisecond. Professional libraries also look at whether SysTick is *pending* (bit 26 in `ICSR`, `0xE000ED04`), If it is, `VALUE` has begun again, but the handler has not counted yet. So they add the missing millisecond themselves.

The result overflows after 71 minutes. For differences, this does not matter, as always with unsigned numbers.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-05/`.

::: exercise 1 Who runs when?
What does this program print? The loop makes a round at each of the times in `rounds`.

```c file=ex1.c std=gnu17
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint32_t rounds[] = {0, 40, 55, 100, 170, 175, 200};
    uint32_t last = 0;

    for (size_t i = 0; i < sizeof rounds / sizeof rounds[0]; i++) {
        uint32_t now = rounds[i];

        if (now - last >= 50) {
            last += 50;
            printf("%u ", (unsigned)now);
        }
    }
    printf("\n");
    return 0;
}
```

What changes if you write `last = now` instead of `last += 50`?

::: hint
Write down `last` after each round.
:::

::: solution
```output for=ex1.c
55 100 170 200
```

The rhythm is 50, 100, 150, 200. At 170, the run for 150 is made, and at 200 the next one, only 30 later. With `last = now`, it would be 55, 170 and then nothing more: at 100, only 45 have passed since 55. The delays add up.
:::
:::

::: exercise 2 A blinking pattern without waiting
A lamp should show a pattern: 1 for 100 ms, 0 for 200 ms, 1 for 100 ms, 0 for 600 ms, and then from the beginning. Complete `blink_update`. It gets the present time, and returns the level. It must never wait. The test calls it every 50 ms.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

struct blink {
    const uint32_t *durations;                  /* 1, 0, 1, 0, ... */
    unsigned int count;
    unsigned int place;
    uint32_t since;
};

static int blink_update(struct blink *b, uint32_t now)
{
    /* TODO */
    (void)b;
    (void)now;
    return 0;
}

int main(void)
{
    static const uint32_t durations[] = {100, 200, 100, 600};
    struct blink b = {.durations = durations, .count = 4};

    for (uint32_t now = 0; now < 1300; now += 50) {
        printf("%d", blink_update(&b, now));
    }
    printf("\n");
    return 0;
}
```

::: hint
If `now - since` has reached the duration at `place`: go on by one place, and increase `since` by this duration. An even place means 1.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

struct blink {
    const uint32_t *durations;                  /* 1, 0, 1, 0, ... */
    unsigned int count;
    unsigned int place;
    uint32_t since;
};

static int blink_update(struct blink *b, uint32_t now)
{
    if (now - b->since >= b->durations[b->place]) {
        b->since += b->durations[b->place];
        b->place = (b->place + 1) % b->count;
    }
    return b->place % 2 == 0;
}

int main(void)
{
    static const uint32_t durations[] = {100, 200, 100, 600};
    struct blink b = {.durations = durations, .count = 4};

    for (uint32_t now = 0; now < 1300; now += 50) {
        printf("%d", blink_update(&b, now));
    }
    printf("\n");
    return 0;
}
```

```output for=ex2.c
11000011000000000000110000
```

With a second `struct blink`, a second lamp blinks in its own rhythm, and neither knows of the other. With `delay_ms`, this would be hardly possible.
:::
:::

::: exercise 3 Sometimes three, sometimes none
This program should print exactly one line for each full 100 ms, so 12 lines. The rounds are of different lengths. Repair the condition.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t now = 0;
    uint32_t step = 0;
    int count = 0;

    while (now < 1200) {
        step = (step * 7 + 3) % 31;             /* rounds of 0 to 30 ms */
        now += step;
        if (now % 100 == 0) {
            count++;
            printf("%d: %u\n", count, (unsigned)(now / 100));
        }
    }
    return 0;
}
```

::: hint
You need a variable `last`.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t now = 0;
    uint32_t last = 0;
    uint32_t step = 0;
    int count = 0;

    while (now < 1200) {
        step = (step * 7 + 3) % 31;             /* rounds of 0 to 30 ms */
        now += step;
        if (now - last >= 100) {
            last += 100;
            count++;
            printf("%d: %u\n", count, (unsigned)(now / 100));
        }
    }
    return 0;
}
```

```output for=ex3.c
1: 1
2: 2
3: 3
4: 4
5: 5
6: 6
7: 7
8: 8
9: 9
10: 10
11: 11
12: 12
```

`last += 100`, and not `last = now`: otherwise, a few milliseconds would be lost each time, and in the end a whole line.
:::
:::

::: exercise 4 The adviser
Write `ex4.c`, which recommends a way for each data source. `./ex4 CLOCK ROUND` gets the clock of the chip in Hz and the longest round of the main loop in milliseconds. Each line of standard input is a source: `NAME PER_SECOND ROOM`: how many events there are per second, and how many the hardware can store before one is lost.

- If not more than ROOM events come during one round: `polling`. (Calculate `PER_SECOND * ROUND / 1000` with `double`.)
- Otherwise, if interrupts with 60 cycles each need at most 10 percent of the clock: `interrupt`, with the percentage.
- Otherwise: `DMA`.

For `./ex4 25000000 20` and the lines `button 10 1`, `uart 11520 1`, `sound 48000 4`:

```text
button: polling
uart: interrupt (2.8%)
sound: DMA
```

CLOCK is from 1,000,000 to 1,000,000,000, ROUND from 1 to 10,000, PER_SECOND from 1 to 100,000,000, ROOM from 1 to 100,000. NAME has at most 15 characters. Wrong use: `Usage: ex4 CLOCK ROUND` on stderr and exit status 2. A wrong line: `line N: wrong` on stderr and 2.

::: hint
Write one function that reads a whole number within limits. You need it twice for the arguments.
:::

::: solution
```c file=ex4.c std=gnu17 args="25000000 20" input="button 10 1\nuart 11520 1\nsound 48000 4\nkeyboard 50 1\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { CYCLES = 60, LIMIT = 10 };

static bool parse(const char *text, long least, long most, long *value)
{
    char *end = NULL;

    *value = strtol(text, &end, 10);
    return end != text && *end == '\0' && *value >= least && *value <= most;
}

int main(int argc, char *argv[])
{
    char line[100];
    long clock = 0;
    long round = 0;
    int number = 0;

    if (argc != 3 || !parse(argv[1], 1000000, 1000000000, &clock)
        || !parse(argv[2], 1, 10000, &round)) {
        fprintf(stderr, "Usage: ex4 CLOCK ROUND\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[16] = "";
        char rest[2] = "";
        long per_second = 0;
        long room = 0;

        number++;
        if (sscanf(line, "%15s %ld %ld %1s", name, &per_second, &room, rest) != 3
            || per_second < 1 || per_second > 100000000 || room < 1 || room > 100000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        double in_a_round = (double)per_second * (double)round / 1000;
        double percent = (double)per_second * CYCLES / (double)clock * 100;

        if (in_a_round <= (double)room) {
            printf("%s: polling\n", name);
        } else if (percent <= LIMIT) {
            printf("%s: interrupt (%.1f%%)\n", name, percent);
        } else {
            printf("%s: DMA\n", name);
        }
    }
    return 0;
}
```

```output for=ex4.c stream=stdout
button: polling
uart: interrupt (2.8%)
sound: DMA
keyboard: polling
```

```output for=ex4.c stream=stdout args="200000000 1" input="sound 48000 4\nuart 11520 16\n" exit=0
sound: interrupt (1.4%)
uart: polling
```

```output for=ex4.c args="25000000" input="" exit=2
Usage: ex4 CLOCK ROUND
```

```output for=ex4.c args="25000000 20" input="x 0 1\n" exit=2
x 0 1
line 1: wrong
```

The second test shows how much the answer depends on the chip. With a faster clock, interrupts are enough for the sound. And if the serial port has room for 16 characters, polling every millisecond suffices.
:::
:::

::: challenge 5 The machine that does nothing
Simulate the network computer from the beginning of this chapter, and the cure. `./ex5 HANDLER WORK QUEUE` gets the time for the handler and for passing on one packet, in microseconds, and the size of the queue. Each line of standard input is a millisecond, with the number of packets that arrive in it (0 to 1000).

*With interrupts*, each millisecond goes like this:

1. For each arriving packet, a handler runs. At most `1000 / HANDLER` fit into the millisecond. The others are lost.
2. The packets from the handlers are put into the queue. If it is full, they are lost.
3. In the time that is left, packets from the queue are passed on, WORK microseconds each. Only complete ones count.

*With polling*, there are no handlers. The arriving packets go directly into the queue (the hardware puts them there), and if it is full, they are lost at no cost. Then up to `1000 / WORK` are passed on.

Both begin with an empty queue. For each millisecond, print `ms 1: 50 arrive, interrupts 0, polling 33`: how many were passed on in each case. At the end, the totals. For `./ex5 20 30 40` and the single line `50`, all in all:

```text
ms 1: 50 arrive, interrupts 0, polling 33
interrupts: 0 passed on, 10 lost, 40 waiting
polling: 33 passed on, 10 lost, 7 waiting
```

HANDLER and WORK are from 1 to 1000, QUEUE from 1 to 1000. Wrong use: `Usage: ex5 HANDLER WORK QUEUE` on stderr and exit status 2. A wrong line: `line N: wrong` on stderr and 2.

::: hint
One structure for each of the two machines: waiting, done, lost. And one function `smaller(a, b)`, which you need everywhere.
:::

::: solution
```c file=ex5.c std=gnu17 args="20 30 40" input="10\n20\n30\n50\n50\n50\n0\n0\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { TIME = 1000 };

struct machine {
    int waiting;
    int done;
    int lost;
};

static int smaller(int a, int b)
{
    return a < b ? a : b;
}

static void put(struct machine *m, int packets, int queue)
{
    int fit = smaller(packets, queue - m->waiting);

    m->waiting += fit;
    m->lost += packets - fit;
}

static int pass_on(struct machine *m, int time, int work)
{
    int done = smaller(m->waiting, time / work);

    m->waiting -= done;
    m->done += done;
    return done;
}

static bool parse(const char *text, int least, int *value)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    *value = (int)n;
    return end != text && (*end == '\0' || *end == '\n') && n >= least && n <= 1000;
}

static void report(const char *name, const struct machine *m)
{
    printf("%s: %d passed on, %d lost, %d waiting\n", name, m->done, m->lost, m->waiting);
}

int main(int argc, char *argv[])
{
    struct machine interrupts = {0};
    struct machine polling = {0};
    char line[100];
    int handler = 0;
    int work = 0;
    int queue = 0;
    int ms = 0;

    if (argc != 4 || !parse(argv[1], 1, &handler) || !parse(argv[2], 1, &work)
        || !parse(argv[3], 1, &queue)) {
        fprintf(stderr, "Usage: ex5 HANDLER WORK QUEUE\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        int arriving = 0;
        int handled = 0;
        int a = 0;
        int b = 0;

        ms++;
        if (!parse(line, 0, &arriving)) {
            fprintf(stderr, "line %d: wrong\n", ms);
            return 2;
        }
        handled = smaller(arriving, TIME / handler);
        interrupts.lost += arriving - handled;
        put(&interrupts, handled, queue);
        a = pass_on(&interrupts, TIME - handled * handler, work);

        put(&polling, arriving, queue);
        b = pass_on(&polling, TIME, work);
        printf("ms %d: %d arrive, interrupts %d, polling %d\n", ms, arriving, a, b);
    }
    report("interrupts", &interrupts);
    report("polling", &polling);
    return 0;
}
```

```output for=ex5.c stream=stdout
ms 1: 10 arrive, interrupts 10, polling 10
ms 2: 20 arrive, interrupts 20, polling 20
ms 3: 30 arrive, interrupts 13, polling 30
ms 4: 50 arrive, interrupts 0, polling 33
ms 5: 50 arrive, interrupts 0, polling 33
ms 6: 50 arrive, interrupts 0, polling 33
ms 7: 0 arrive, interrupts 33, polling 7
ms 8: 0 arrive, interrupts 7, polling 0
interrupts: 83 passed on, 127 lost, 0 waiting
polling: 166 passed on, 44 lost, 0 waiting
```

```output for=ex5.c stream=stdout args="20 30 10" input="50\n" exit=0
ms 1: 50 arrive, interrupts 0, polling 10
interrupts: 0 passed on, 40 lost, 10 waiting
polling: 10 passed on, 40 lost, 0 waiting
```

```output for=ex5.c args="20 30" input="" exit=2
Usage: ex5 HANDLER WORK QUEUE
```

```output for=ex5.c args="20 30 40" input="10\n1001\n" exit=2
10
ms 1: 10 arrive, interrupts 10, polling 10
1001
line 2: wrong
```

Look at milliseconds 4 to 6 in the first test. The machine with interrupts works at full speed, and achieves nothing. With polling, it reaches its best value just then. It also loses packets, because more come than it can do. But it throws them away *before* it has put any work into them. This is the real lesson of the story: if you have to refuse something, refuse it early.
:::
:::

## Quiz [Core]

```quiz
Q: A door contact should be checked. Within half a second is enough. The main loop needs at most 20 ms per round. What do you take?
- [ ] an interrupt, because it is faster :: Nobody needs it, and it brings bouncing and races with it.
- [x] polling in the main loop :: Yes. 20 ms is far below half a second.
- [ ] DMA :: For a single bit, there is nothing to transfer.
why: Take the simplest one that is fast enough.

Q: 50,000 values per second come from an ADC. One interrupt costs 60 cycles, the clock is 25 MHz. How much of the core do the interrupts need?
- [ ] 0.12 percent :: Off by a factor of 100.
- [x] 12 percent :: Yes. 3 million of 25 million cycles.
- [ ] 60 percent :: These are the cycles per interrupt.
why: Events per second x cycles per event / clock.

Q: What is the most important rule in a super loop?
- [x] No function waits :: Yes. Each one looks, does a piece, and returns.
- [ ] The display comes last :: The order is much less important.
- [ ] Every job has the same period :: Different ones are normal.
why: The longest round is the delay of everything else.

Q: `if (ms % 1000 == 0) blink();` in the main loop. What is wrong with it?
- [ ] `%` is too slow for a chip :: A few cycles do not matter here.
- [ ] nothing, if `ms` is `volatile` :: It would still be hit several times, or not at all.
- [x] The loop can come by several times in this millisecond, or never :: Yes. Take `now - last >= 1000`.
why: Compare differences, not exact moments.

Q: Why did the network computer pass on less when more packets arrived?
- [ ] The cable was too slow :: The packets did arrive.
- [x] The handlers used up the time in which the packets should have been passed on :: Yes. In the end, only handlers were running.
- [ ] The packets became larger :: Their number is what counts here.
why: An interrupt always comes first, whether it is useful or not.
```

::: summary
- Polling costs per look, an interrupt per event, DMA per block.
- Slow and patient: polling. Rare and urgent: interrupt. Many in a row: DMA.
- Too many interrupts can use up the whole core. A mixture helps: interrupt for the first one, then polling.
- Super loop: no function waits. Cut long work into pieces, and remember the place.
- One time base with milliseconds for all periods and limits. Compare `now - last`, never `ms % n == 0`.
- Measure the longest round.

| Question | Calculation |
|---|---|
| how much of the core? | events per second x cycles / clock |
| does polling lose anything? | events per round > room in the hardware |
| how late can a job be? | the longest round |
:::

The display remembers in a `static` variable which line comes next, and the sensor whether a measurement is running. With each such memory, `if` upon `if` creeps into the code. There is a form in which even complicated procedures stay readable. It has a famous history, which begins with a pilot's button: [State machines](18-06-state-machines.md).
