# Fast and safe handlers

A machine cuts labels from a paper belt. There is a black mark between every two labels. A sensor sees the mark and reports an interrupt, and the handler lets a knife fall. The belt runs at 2 metres per second. So it moves by 2 millimetres in a millisecond.

The handler does not run at once. It always takes a little time from the mark to the cut. Two devices are compared, with five cuts each. The numbers are the delays in microseconds:

```c file=knife.c std=gnu17
#include <stdio.h>

enum { CUTS = 5 };

/* The belt moves 2 micrometres in one microsecond. */
static void show(const char *name, const int delay_us[])
{
    int least = delay_us[0];
    int most = delay_us[0];

    printf("%s", name);
    for (int i = 0; i < CUTS; i++) {
        printf(" %.2f", delay_us[i] * 2 / 1000.0);
        least = delay_us[i] < least ? delay_us[i] : least;
        most = delay_us[i] > most ? delay_us[i] : most;
    }
    printf(" mm behind the mark, spread %.2f mm\n", (most - least) * 2 / 1000.0);
}

int main(void)
{
    const int a[CUTS] = {500, 501, 500, 502, 501};
    const int b[CUTS] = {5, 6, 210, 5, 90};

    show("A:", a);
    show("B:", b);
    return 0;
}
```

```output for=knife.c
A: 1.00 1.00 1.00 1.00 1.00 mm behind the mark, spread 0.00 mm
B: 0.01 0.01 0.42 0.01 0.18 mm behind the mark, spread 0.41 mm
```

Which device would you buy? Device A is a hundred times slower most of the time. But it always cuts one millimetre behind the mark. This can be corrected: somebody loosens a screw, moves the knife by one millimetre, once, and from then on, every label is perfect. Device B is usually nearly exact. But now and then, a cut is 0.4 millimetres off, and nobody can say when. Moving the knife does not help against this, because the error is different each time.

So there are two different questions: how long does it take, and how much does this *vary*? This chapter is about both. And about how a handler must be written so that others do not have to wait for it.

::: goals
- Tell latency from jitter, and say where both come from
- Calculate how long an interrupt has to wait in the worst case
- Measure the latency on the chip
- Check a handler with a list of rules
- Move long work out of a handler, in three ways
:::

## Latency and jitter [Core]

The time from the event to the first line of the handler is called **latency**. How much it varies is called **jitter**: the largest latency minus the smallest one.

::: mental-model Lunch in two restaurants
In the first restaurant, your food always comes after exactly 20 minutes. In the second one, usually after 5, but sometimes after 45. If you have a break of 30 minutes, you go to the first one, although it is slower on average. You can plan with it.

For a program that controls something, it is the same. The *average* is not interesting. What counts is the longest time that can occur.

**Where this breaks down:** in a restaurant, you can leave if it takes too long. A character on a serial port that nobody fetches in time is overwritten.
:::

```timeline alt="The event comes at 2. Until 7, main has locked the interrupts. Then a more important handler runs until 10. Then the core saves registers, and at 11 our handler begins. The latency is from 2 to 11."
unit: us
event | 2-3 now
main | 0-7 has locked the interrupts
other handler | 7-10 more important
our handler | 10-11 start, 11-13 runs
```

In this picture, the event comes at 2, and our handler begins at 11. So the latency is 9 microseconds, and nearly nothing of it is the fault of our handler.

Where does the time go? From the event to the handler, the following can come in between:

| Cause | Typical size | Always the same? |
|---|---|---|
| the core saves registers and fetches the address | 12 cycles | nearly |
| somebody has locked the interrupts | from 5 to thousands of cycles | **no** |
| a more important handler is running | as long as it takes | **no** |
| a handler of the same priority is running | as long as it takes | **no** |
| the flash is slower than the core, which has to wait for it | a few cycles | nearly |

The first and the last line belong to the chip. You cannot do much about them. The other three were written by somebody: by you, or by the author of a library. In practice, they are nearly everything.

### The worst case, calculated

Take the longest time for which interrupts are locked anywhere in the program. Add the running times of all handlers that are at least as important. And add the 12 cycles. This is a cautious calculation: it assumes that everything bad happens at the same moment, and each of the other handlers comes once.

An example for a serial port with priority 64, on a chip with 25 MHz, so 25 cycles per microsecond:

| What | Cycles |
|---|---|
| start of a handler | 12 |
| longest locked piece in the program | 400 |
| handler for the motor, priority 0 | 250 |
| handler for the timer, priority 64 | 900 |
| handler for the button, priority 128 | does not count, it is interrupted |
| **together** | **1562, so about 62 microseconds** |

At 115,200 baud, a new character comes every 87 microseconds. A character must be fetched before the next one is complete. So it is enough, but not by much. If somebody makes the timer handler twice as long, the serial port begins to lose characters. The mistake is then visible in a part of the program that nobody has changed.

This is the reason for all the rules in this chapter: **your handler is part of the latency of all others.**

## Measuring it [Core]

SysTick is a good watch for this. It counts down from `LOAD`, and at 0 it reports and begins again at `LOAD`. So if the handler reads `VALUE` in its first line, `LOAD - VALUE` is the number of cycles since the event. (This is right as long as the handler comes within one round, here one millisecond.)

We let `main` lock the interrupts now and then for a certain time, and look at what the handler sees:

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

```c file=critical.h hidden
#ifndef CRITICAL_H
#define CRITICAL_H

#include <stdint.h>

/* Locks interrupts, and returns how it was before. */
static inline uint32_t critical_begin(void)
{
    uint32_t before;                    /* PRIMASK: 1 if they are locked */

    __asm__ volatile ("mrs %0, primask\n\tcpsid i" : "=r" (before) : : "memory");
    return before;
}

/* Restores the state that critical_begin has returned. */
static inline void critical_end(uint32_t before)
{
    __asm__ volatile ("msr primask, %0" : : "r" (before) : "memory");
}

#endif
```

```c file=latency.c part
#include "critical.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;
static volatile uint32_t longest;               /* in cycles */

void systick(void);
void systick(void)
{
    uint32_t late = SYSTICK_LOAD - SYSTICK_VALUE;       /* first of all */

    ticks++;
    if (late > longest) {
        longest = late;
    }
}

/* Waits so many cycles, by looking at SysTick. It counts down, and after 0
   it begins again at LOAD. In this case, now is larger than before. */
static void work(uint32_t cycles)
{
    uint32_t before = SYSTICK_VALUE;
    uint32_t done = 0;

    while (done < cycles) {
        uint32_t now = SYSTICK_VALUE;

        done += before >= now ? before - now : before + SYSTICK_LOAD + 1 - now;
        before = now;
    }
}

static uint32_t longest_in_us(uint32_t locked_us)
{
    uint32_t start = ticks;

    longest = 0;
    while (ticks - start < 100) {
        uint32_t state = critical_begin();

        work(locked_us * 25);                   /* 25 cycles per microsecond */
        critical_end(state);
        work(700);                              /* not locked */
    }
    return longest / 25;
}

int main(void)
{
    const uint32_t locked[] = {1, 50, 200};

    systick_start(1000);
    for (unsigned int i = 0; i < 3; i++) {
        uint32_t us = longest_in_us(locked[i]);

        say_number("locked for so many microseconds:", locked[i]);
        say(us + 10 >= locked[i] && us < locked[i] + 10 ? "  longest latency: about the same\n"
                                                        : "  longest latency: different\n");
    }
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build latency.c -o latency.elf
$ board -kernel latency.elf
locked for so many microseconds: 1
  longest latency: about the same
locked for so many microseconds: 50
  longest latency: about the same
locked for so many microseconds: 200
  longest latency: about the same
```

("About the same" means here: at most 10 microseconds away. QEMU does not count real cycles, so exact numbers would have no meaning.)

Why "about the same"? Sometimes, SysTick reports just after `main` has locked. Then the handler has to wait for nearly the whole lock. In 100 rounds, this happens at least once. `longest` remembers this case.

The handler has not changed at all. Its latency depends only on what *others* do. If there is one place in the whole program where interrupts are locked for 200 microseconds, the worst case is at least 200 microseconds for everybody. It does not matter how rarely this place is reached. Sooner or later, the event comes at just this moment.

::: tip A pin tells you everything
On a real board, there is an even simpler tool: set a free pin to 1 in the first line of the handler, and to 0 in the last one. With a cheap logic analyser, or an oscilloscope (a device that draws a voltage over time), on the pin and on the signal of the event, you see the latency, the jitter and the running time of the handler, and all of this while the device works normally. Two writes to a register cost nearly nothing.

If the chip has a Cortex-M3 or larger, there is also the cycle counter `DWT->CYCCNT`. It counts every cycle of the core. You read it before and after, and subtract, as with a timer. (QEMU does not imitate it.)
:::

::: fun-fact A television that waits for nobody
The Atari 2600 from 1977 was one of the first successful game consoles, and it had 128 bytes of RAM. This was far too little for a picture. So the program had to tell the picture chip what to draw *while* the television was drawing it, line by line. For one line, there was time for 76 cycles of the processor, and then the next one began.

A program whose timing varied by only a few cycles drew a shaky picture. The solution was in the hardware. There was a register with the name WSYNC. If the program wrote to it, the processor was stopped until the next line began. So all small differences were wiped out at the beginning of each line.

This is still the best remedy against jitter today: do not try to be punctual with the program. Be ready a little too early, and let a piece of hardware set the exact moment. On a microcontroller, this is a timer, as with [PWM](17-05-pwm.md).
:::

Our knife should also be controlled in this way. [Input capture](17-04-input-capture-and-encoders.md) notes the exact time of the mark, without any jitter. The handler may come 5 or 200 microseconds later. It calculates "time of the mark plus 500 microseconds", writes this into a compare register, and the timer lets the knife fall. The jitter of the handler no longer matters, as long as it is always faster than 500 microseconds.

## Rules for handlers [Core]

You know the short form, "note it, and go". Here is the complete list:

| Rule | Why |
|---|---|
| Delete the flag first | otherwise the handler may run twice |
| Fetch the data, store them, done | everybody else is waiting |
| Never wait for anything | what you wait for may need a handler itself, and it cannot run as long as yours is running |
| No loop without an upper limit | the worst case must be known |
| No `printf`, no `malloc` | slow, and not made for being called twice at once |
| Variables shared with `main`: `volatile`, and one writer | see the [next chapter](18-03-sharing-data-with-interrupts.md) |
| Only functions that may be interrupted by themselves | see below |
| Little on the stack: no large arrays | it comes on top of the deepest place of `main` |

The second to last rule needs an explanation.

### Interrupted by itself

This function turns a number into text. It uses a `static` array, so that it can return its address:

```c file=twice.c part
#include "say.h"

#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)
#define NVIC_ISPR (*(volatile uint32_t *)0xE000E200)

/* BROKEN - do not copy: main and the handler share the array. */
static const char *text_of(uint32_t n)
{
    static char text[6] = "00000";

    for (int i = 4; i >= 0; i--) {
        text[i] = (char)('0' + n % 10);
        n /= 10;
    }
    return text;
}

void timer0(void);
void timer0(void)
{
    const char *text = text_of(77777);

    say("handler: ");
    say(text);
    say("\n");
}

int main(void)
{
    const char *text = 0;

    NVIC_ISER = 1u << 8;
    text = text_of(12345);
    NVIC_ISPR = 1u << 8;                /* just now, an interrupt comes */
    say("main:    ");
    say(text);
    say("\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build twice.c -o twice.elf
$ board -kernel twice.elf
handler: 77777
main:    77777
```

`main` has asked for the text of 12345, and prints 77777. The function was called a second time before the first caller had finished with the result. There is only one array, and the second call has overwritten it.

A function that survives this is called **reentrant**: a second call may begin while the first one is not finished. It is enough to keep to one rule. The function works only with its parameters, its local variables, and what the caller hands over. Each call has its own copies of these on the stack. The cure for `text_of` is the usual one: the caller brings the array along, as with `snprintf`.

You know the same idea from [threads](13-11-threads.md). But "safe for threads" is not enough here. Such a function may contain a mutex. If the handler interrupts `main` while it holds the mutex, the handler waits for `main`, and `main` cannot go on because the handler is running. Both wait forever.

From the standard library, `memcpy`, `strlen` and other functions that only work on their arguments are reentrant in practice. (The C standard does not promise it for any function of the library.) In the map file from [Linker scripts](16-09-linker-scripts.md), you can see which functions of the library are in your program. Not reentrant are `strtok`, `rand`, `printf`, `malloc`, and all functions that return the address of an internal array, such as `asctime`.

::: mistake The device that freezes once a week
**What you see:** a device runs for days, and then it stands still. The debugger shows that it is inside `malloc`, in a loop that never ends.

**Why:** a handler builds a small message with `sprintf`, and this version of the library uses `malloc` inside. Once a week, the interrupt comes just when `main` is itself in `malloc`, and has half changed the list of the free blocks. The handler works with the half changed list. After that, it points in a circle.

**How to avoid it:** in handlers, call only functions of your own that are reentrant, and those that you have checked. In the map file, you can see which library functions are in the program at all. If `malloc` is not there, nobody can call it by mistake. More about this in [Memory without malloc](18-09-memory-without-malloc.md).
:::

## Where does the work go? [Core]

The work itself does not disappear. If it does not happen in the handler, it has to happen somewhere else. This is called **deferring** it. There are three usual places.

### 1. A flag, and main does it

You know this from [Interrupt basics](16-13-interrupt-basics.md). Enough if "it has happened at least once" is all that `main` has to know.

### 2. A queue of events

If there are several sources and the order matters, the handlers put small messages into a ring, and `main` takes them out. Each message says what has happened, and carries one number:

```c file=events.h
#ifndef EVENTS_H
#define EVENTS_H

#include <stdbool.h>
#include <stdint.h>

enum event_kind { EVENT_BUTTON, EVENT_CHARACTER, EVENT_MEASURED };

struct event {
    enum event_kind kind;
    uint32_t value;
};

/* May be called from any handler. false: the queue is full, the event is lost. */
bool event_put(enum event_kind kind, uint32_t value);

/* Only from main. false: there is none. */
bool event_get(struct event *e);

/* So many were lost since the start. */
uint32_t event_lost(void);

#endif
```

```c file=events.c part
#include "critical.h"
#include "events.h"

enum { SIZE = 8 };                              /* a power of two */

static struct event ring[SIZE];
static uint32_t in;                             /* all only with locked interrupts */
static uint32_t out;
static uint32_t lost;

bool event_put(enum event_kind kind, uint32_t value)
{
    uint32_t state = critical_begin();
    bool ok = in - out < SIZE;

    if (ok) {
        ring[in % SIZE] = (struct event){.kind = kind, .value = value};
        in++;
    } else {
        lost++;
    }
    critical_end(state);
    return ok;
}

bool event_get(struct event *e)
{
    uint32_t state = critical_begin();
    bool any = in != out;

    if (any) {
        *e = ring[out % SIZE];
        out++;
    }
    critical_end(state);
    return any;
}

uint32_t event_lost(void)
{
    uint32_t state = critical_begin();
    uint32_t n = lost;

    critical_end(state);
    return n;
}
```

Why is there a lock in `event_put`? `main` cannot interrupt a handler, after all. But handlers can interrupt each other: a more important handler can interrupt a less important one, right in the middle of `event_put`. The ring from [UART with interrupts](17-09-uart-with-interrupts.md) had only one writer. Here, there are several. The lock lasts a few instructions, and this is short enough.

`main` becomes very simple with this. It takes an event, and decides with a `switch`:

```c file=queue.c part
#include "events.h"
#include "say.h"

#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)
#define NVIC_ISPR (*(volatile uint32_t *)0xE000E200)

void timer0(void);
void timer0(void)                               /* plays the button */
{
    event_put(EVENT_BUTTON, 2);
}

void timer1(void);
void timer1(void)                               /* plays the serial port */
{
    event_put(EVENT_CHARACTER, 'x');
}

int main(void)
{
    struct event e = {0};

    NVIC_ISER = 3u << 8;                        /* 8 and 9 */
    NVIC_ISPR = 1u << 9;                        /* a character ... */
    NVIC_ISPR = 1u << 8;                        /* ... then a button */
    NVIC_ISPR = 1u << 9;                        /* ... another character */
    while (event_get(&e)) {
        switch (e.kind) {
        case EVENT_BUTTON:
            say_number("button", e.value);
            break;
        case EVENT_CHARACTER:
            say_number("character", e.value);
            break;
        case EVENT_MEASURED:
            say_number("measured", e.value);
            break;
        }
    }
    say_number("lost", event_lost());
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build queue.c events.c -o queue.elf
$ board -kernel queue.elf
character 120
button 2
character 120
lost 0
```

The order has been kept, and nothing has been lost. (120 is the number of `x`.) `event_lost` is important: if a queue is full, somebody must be able to find out. If your device has a command such as `status`, print the number there, and look at it from time to time. If it is not 0, the queue is too small, or `main` is too slow.

### 3. A second, less important handler

And if `main` is just drawing a display for 200 milliseconds, but the calculation has to be done within 5? Then `main` is too slow, and the first handler must not take so long. The way out: the first handler fetches the data, and *triggers a second interrupt* with a lower priority. In its handler, the long calculation runs. It interrupts `main`, but every other handler may interrupt it:

```c file=halves.c part
#include "say.h"

#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)
#define NVIC_ISPR (*(volatile uint32_t *)0xE000E200)
#define NVIC_IPR ((volatile uint8_t *)0xE000E400)

enum { SENSOR = 8, CALCULATE = 9 };             /* 9 is triggered only by us */

static volatile uint32_t sample;

/* The upper half: short, important. */
void timer0(void);
void timer0(void)
{
    static uint32_t next = 100;

    sample = next;
    next += 100;
    say("sensor: stored\n");
    NVIC_ISPR = 1u << CALCULATE;
}

/* The lower half: long, may be interrupted by all others. */
void timer1(void);
void timer1(void)
{
    say("  calculation begins\n");
    if (sample == 100) {
        NVIC_ISPR = 1u << SENSOR;               /* the next value comes already */
    }
    say("  calculation ends\n");
}

int main(void)
{
    NVIC_IPR[SENSOR] = 64;
    NVIC_IPR[CALCULATE] = 224;
    NVIC_ISER = 1u << SENSOR | 1u << CALCULATE;
    say("main draws ...\n");
    NVIC_ISPR = 1u << SENSOR;
    say("... and goes on drawing\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build halves.c -o halves.elf
$ board -kernel halves.elf
main draws ...
sensor: stored
  calculation begins
sensor: stored
  calculation ends
  calculation begins
  calculation ends
... and goes on drawing
```

The sensor could report in the middle of the calculation, and it was served at once. The second calculation followed directly after the first one. `main` noticed nothing of all this.

Operating systems do it in the same way. In Linux, the two parts are called *top half* and *bottom half*. For the second interrupt, one takes a number that no peripheral uses in your chip, or **PendSV**, which the core has for exactly this purpose. You will meet it in [Privilege and two stacks](18-08-privilege-and-two-stacks.md).

One thing is easily overlooked: if the calculation takes longer than the time between two samples, `sample` is overwritten. In this case, you need a queue again, between the two halves.

| Where | Good if | The price |
|---|---|---|
| flag and `main` | it may wait for one round of `main` | how long this is depends on everything else |
| queue and `main` | several sources, no event may be lost | memory, and somebody must check for "full" |
| second handler | it is urgent *and* long | one more handler that shares data and needs stack |

::: in-firmware How long is "short"?
There is no law. A useful rule for a chip with 25 to 100 MHz: a handler should need a few microseconds, and never more than a tenth of the time between two of its events. A bad example: a timer comes every 100 microseconds, and its handler needs 50. Then half of the processor is gone, and all others wait up to 50 microseconds. Write the limit into the table of interrupts from the [previous chapter](18-01-the-interrupt-controller.md), and measure whether it is kept.
:::

::: wondering
**Is a function call allowed in a handler?** Of course, if the function is short and reentrant. It is a normal C function.

**Why not simply give every handler the highest priority?** Then they are all equal again, and each one has to wait for each other one.

**My handler has to send ten bytes over SPI. Isn't this waiting?** Yes. At 10 MHz, it is 8 microseconds, and perhaps you can live with it. Otherwise, start a [DMA](17-13-dma.md) transfer, and let its interrupt report the end.
:::

## A floating-point unit costs time, too [Deeper]

A Cortex-M4 with a floating-point unit has 32 more registers for numbers of type `float`. If a handler uses them, 18 more words have to be saved on the stack: 16 of these registers, a status word, and one empty word so that the stack stays aligned. (The other 16 registers are saved by the handler itself if it uses them, as with `r4` to `r11`.) This would make every interrupt about twice as expensive.

The core is clever here. It only *reserves* the room on the stack, and saves the registers at the moment when the handler really uses the first `float`. This is called *lazy stacking*. So as long as your handler calculates with integers, you pay nearly nothing. With the first `float`, you pay everything. And the stack needs 72 bytes more per level in any case. This is one more reason to leave the calculation to `main`.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-02/`.

::: exercise 1 How long must it wait?
What does this program print? Calculate it first by hand.

```c file=ex1.c std=gnu17
#include <stdio.h>

struct handler {
    const char *name;
    int priority;
    int cycles;
};

enum { START = 12, LONGEST_LOCK = 100, COUNT = 4 };

static const struct handler handlers[COUNT] = {
    {"motor", 0, 50}, {"serial", 64, 40}, {"timer", 64, 300}, {"button", 128, 80}
};

int main(void)
{
    for (int i = 0; i < COUNT; i++) {
        int wait = START + LONGEST_LOCK;

        for (int k = 0; k < COUNT; k++) {
            if (k != i && handlers[k].priority <= handlers[i].priority) {
                wait += handlers[k].cycles;
            }
        }
        printf("%s %d\n", handlers[i].name, wait);
    }
    return 0;
}
```

Then change one single number so that `serial` waits at most 200 cycles.

::: hint
For `motor`, nobody else is at least as important. So only the start and the lock count.
:::

::: solution
```output for=ex1.c
motor 112
serial 462
timer 202
button 502
```

Two possible answers: make `timer` less important than `serial`, for example 96. Then `serial` waits for 162 cycles. Or make `serial` more important than `timer`, for example 32. It would also be possible to make the timer handler shorter: at most 38 cycles.
:::
:::

::: exercise 2 The queue
Complete `event_put` and `event_get`. (On the PC, nobody interrupts, so no lock is needed.) If the queue is full, the new event is lost and is counted.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

enum { SIZE = 4 };

static int ring[SIZE];
static unsigned int in;
static unsigned int out;
static unsigned int lost;

static bool event_put(int value)
{
    /* TODO */
    (void)value;
    return false;
}

static bool event_get(int *value)
{
    /* TODO */
    (void)value;
    return false;
}

int main(void)
{
    int value = 0;

    for (int i = 1; i <= 6; i++) {
        event_put(i * 10);
    }
    if (event_get(&value)) {
        printf("%d\n", value);
    }
    event_put(70);
    while (event_get(&value)) {
        printf("%d\n", value);
    }
    printf("lost %u, %u %u\n", lost, in, out);
    (void)ring;
    return 0;
}
```

::: hint
`in - out` is the number of events in the ring. The place is `in % SIZE`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { SIZE = 4 };

static int ring[SIZE];
static unsigned int in;
static unsigned int out;
static unsigned int lost;

static bool event_put(int value)
{
    if (in - out == SIZE) {
        lost++;
        return false;
    }
    ring[in % SIZE] = value;
    in++;
    return true;
}

static bool event_get(int *value)
{
    if (in == out) {
        return false;
    }
    *value = ring[out % SIZE];
    out++;
    return true;
}

int main(void)
{
    int value = 0;

    for (int i = 1; i <= 6; i++) {
        event_put(i * 10);
    }
    if (event_get(&value)) {
        printf("%d\n", value);
    }
    event_put(70);
    while (event_get(&value)) {
        printf("%d\n", value);
    }
    printf("lost %u, %u %u\n", lost, in, out);
    return 0;
}
```

```output for=ex2.c
10
20
30
40
70
lost 2, 5 5
```

50 and 60 are lost, because there were only four places. After one event had been taken out, there was room for 70 again.
:::
:::

::: exercise 3 Repair the text
In this program, the function `interrupt` plays the hardware: it calls the handler in the middle of `main`. The output should be `main: 21.5` and `handler: 99.0`, but `main` prints the wrong text. Make `text_of` reentrant. You may change its parameters, and the calls.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>

/* 215 becomes "21.5". */
static const char *text_of(int tenths)
{
    static char text[16];

    snprintf(text, sizeof text, "%d.%d", tenths / 10, tenths % 10);
    return text;
}

static char last_from_handler[16];

static void handler(void)
{
    snprintf(last_from_handler, sizeof last_from_handler, "%s", text_of(990));
}

static void interrupt(void)
{
    handler();
}

int main(void)
{
    const char *text = text_of(215);

    interrupt();
    printf("main: %s\n", text);
    printf("handler: %s\n", last_from_handler);
    return 0;
}
```

::: hint
The caller brings along the array and its size, as with `snprintf`.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>

/* 215 becomes "21.5". */
static void text_of(int tenths, char *text, size_t size)
{
    snprintf(text, size, "%d.%d", tenths / 10, tenths % 10);
}

static char last_from_handler[16];

static void handler(void)
{
    text_of(990, last_from_handler, sizeof last_from_handler);
}

static void interrupt(void)
{
    handler();
}

int main(void)
{
    char text[16];

    text_of(215, text, sizeof text);
    interrupt();
    printf("main: %s\n", text);
    printf("handler: %s\n", last_from_handler);
    return 0;
}
```

```output for=ex3.c
main: 21.5
handler: 99.0
```

(On a chip, `snprintf` in a handler would still be wrong, because it is slow, and not every version of it is reentrant. Here, it was only about the array.)
:::
:::

::: exercise 4 Is the device punctual?
A logic analyser has noted the latency of many interrupts, in microseconds. Write `ex4.c`. `./ex4 LIMIT` reads one whole number per line from standard input (0 to 1,000,000), and prints a report. For `./ex4 87` and the lines `5`, `6`, `90`, `5`:

```text
4 interrupts
latency 5 to 90 us, average 26.5 us
jitter 85 us
too late 1
```

"Too late" is a latency *above* LIMIT. LIMIT is from 0 to 1,000,000. The average has one digit after the point. Without any line, print only `0 interrupts`. The exit status is 0 if nothing is too late, otherwise 1. Wrong use: `Usage: ex4 LIMIT` on stderr and exit status 2. A wrong line: `line N: wrong` on stderr and 2.

::: hint
You need no array: the count, the sum, the smallest, the largest, and the number of late ones are enough.
:::

::: solution
```c file=ex4.c std=gnu17 args="87" input="5\n6\n90\n5\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* A whole number from 0 to 1,000,000, perhaps with a new line behind it. */
static bool parse(const char *text, long *value)
{
    char *end = NULL;

    *value = strtol(text, &end, 10);
    return end != text && (*end == '\0' || *end == '\n') && *value >= 0 && *value <= 1000000;
}

int main(int argc, char *argv[])
{
    char line[100];
    long limit = 0;
    long least = 0;
    long most = 0;
    long total = 0;
    long count = 0;
    long late = 0;

    if (argc != 2 || !parse(argv[1], &limit)) {
        fprintf(stderr, "Usage: ex4 LIMIT\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        long value = 0;

        if (!parse(line, &value)) {
            fprintf(stderr, "line %ld: wrong\n", count + 1);
            return 2;
        }
        least = count == 0 || value < least ? value : least;
        most = value > most ? value : most;
        total += value;
        late += value > limit;
        count++;
    }
    printf("%ld interrupts\n", count);
    if (count == 0) {
        return 0;
    }
    printf("latency %ld to %ld us, average %.1f us\n", least, most, (double)total / (double)count);
    printf("jitter %ld us\n", most - least);
    printf("too late %ld\n", late);
    return late > 0;
}
```

```output for=ex4.c stream=stdout
4 interrupts
latency 5 to 90 us, average 26.5 us
jitter 85 us
too late 1
```

```output for=ex4.c stream=stdout args="10" input="7\n7\n10\n" exit=0
3 interrupts
latency 7 to 10 us, average 8.0 us
jitter 3 us
too late 0
```

```output for=ex4.c stream=stdout args="10" input="" exit=0
0 interrupts
```

```output for=ex4.c args="10" input="7\nabc\n" exit=2
7
abc
line 2: wrong
```

```output for=ex4.c args="" input="" exit=2
Usage: ex4 LIMIT
```

The average of 26.5 looks harmless, and it hides the only number that matters. In such reports, always look at the largest value first.
:::
:::

::: challenge 5 The knife, calculated in advance
Write `ex5.c`. It checks a list of interrupts *before* the device is built. Standard input contains lines of two kinds:

- `lock CYCLES`: somewhere in the program, interrupts are locked for so long. There can be several. Only the longest one counts.
- `NAME PRIORITY CYCLES EVERY LIMIT`: an interrupt, its priority (0 to 255), how long its handler runs, how much time is at least between two of its events, and after how much time the handler must have *begun*. All times are in cycles.

For each interrupt, in the order of the input, print its worst latency with the formula of this chapter (12 + longest lock + all others that are at least as important), and whether this is all right (at most LIMIT):

```text
motor: 112 of 200 ok
serial: 462 of 400 TOO LATE
load 35%
```

(These are the first two interrupts of a longer list, so you cannot calculate all of these numbers from what you see here.) The last line says how much of the core's time all handlers together need: the sum of CYCLES / EVERY, in percent, rounded to the nearest whole number. The exit status is 0 if everything is all right and the load is at most 100 percent (after rounding), otherwise 1.

NAME has at most 15 characters and is not `lock`. CYCLES from 1 to 1,000,000, EVERY and LIMIT from 1 to 1,000,000,000. At most 30 interrupts. A wrong line, or too many: `line N: wrong` on stderr and exit status 2. Without any interrupt: `load 0%`.

::: hint
First read everything, and then calculate. The longest lock may be in the last line.
:::

::: solution
```c file=ex5.c std=gnu17 input="motor 0 50 25000 200\nlock 40\nserial 64 100 2200 400\ntimer 64 300 1000 5000\nlock 100\nbutton 128 80 250000 1000\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 30, NAME = 16, START = 12 };

struct interrupt {
    char name[NAME];
    int priority;
    long cycles;
    long every;
    long limit;
};

static bool in_range(long n, long most)
{
    return n >= 1 && n <= most;
}

static bool parse_interrupt(const char *line, struct interrupt *n)
{
    char rest[2] = "";

    return sscanf(line, "%15s %d %ld %ld %ld %1s", n->name, &n->priority, &n->cycles, &n->every,
                  &n->limit, rest) == 5
           && strcmp(n->name, "lock") != 0 && n->priority >= 0 && n->priority <= 255
           && in_range(n->cycles, 1000000) && in_range(n->every, 1000000000)
           && in_range(n->limit, 1000000000);
}

static long latency_of(const struct interrupt *all, int count, int i, long lock)
{
    long wait = START + lock;

    for (int k = 0; k < count; k++) {
        if (k != i && all[k].priority <= all[i].priority) {
            wait += all[k].cycles;
        }
    }
    return wait;
}

int main(void)
{
    struct interrupt all[MOST];
    char line[200];
    int count = 0;
    int number = 0;
    long lock = 0;
    double load = 0;
    bool ok = true;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char rest[2] = "";
        long cycles = 0;

        number++;
        if (sscanf(line, "lock %ld %1s", &cycles, rest) == 1 && in_range(cycles, 1000000)) {
            lock = cycles > lock ? cycles : lock;
        } else if (count < MOST && parse_interrupt(line, &all[count])) {
            count++;
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    for (int i = 0; i < count; i++) {
        long wait = latency_of(all, count, i, lock);

        printf("%s: %ld of %ld %s\n", all[i].name, wait, all[i].limit,
               wait <= all[i].limit ? "ok" : "TOO LATE");
        ok = ok && wait <= all[i].limit;
        load += (double)all[i].cycles / (double)all[i].every;
    }

    int percent = (int)(load * 100 + 0.5);

    printf("load %d%%\n", percent);
    return ok && percent <= 100 ? 0 : 1;
}
```

```output for=ex5.c stream=stdout
motor: 112 of 200 ok
serial: 462 of 400 TOO LATE
timer: 262 of 5000 ok
button: 562 of 1000 ok
load 35%
```

```output for=ex5.c stream=stdout input="motor 0 50 25000 200\n" exit=0
motor: 12 of 200 ok
load 0%
```

```output for=ex5.c input="lock 0\n" exit=2
lock 0
line 1: wrong
```

Change the priority of the timer to 96, and the serial port is in time. No line of any handler has become faster. This is what priorities can do. But if the load is above 100 percent, no priority helps: there is more work than time.

The formula assumes that each of the others comes only *once* while the serial port waits. With a handler that comes very often, this is not cautious enough. How to do it exactly is explained in Part 19.
:::
:::

## Quiz [Core]

```quiz
Q: The latency of an interrupt is between 40 and 45 microseconds. How large is the jitter?
- [ ] 45 microseconds :: This is the worst latency.
- [ ] 42.5 microseconds :: This would be about the average.
- [x] 5 microseconds :: Yes. The largest minus the smallest.
why: A constant delay can be compensated, jitter cannot.

Q: The handler of the serial port is short and correct. Since the last version, characters are missing. Where do you look?
- [ ] only in the handler of the serial port :: It has not changed.
- [x] for new locks, and for longer handlers with the same or a higher importance :: Yes. They are part of its latency.
- [ ] in the interrupts with lower importance :: They are interrupted, so they do not matter here.
why: Whoever locks or runs for a long time makes all others late.

Q: When is a function reentrant?
- [x] if it works only with parameters, local variables and what the caller hands over :: Yes. Each call has its own.
- [ ] if it contains a mutex :: In a handler, this can stop everything forever.
- [ ] if its variables are `volatile` :: They are still there only once.
why: `static` variables exist once for all calls.

Q: A calculation takes 3 ms and must be ready 5 ms after the interrupt. One round of `main` takes 50 ms. Where does it belong?
- [ ] into the handler of the interrupt :: Then all others wait for 3 ms.
- [ ] into `main`, with a flag :: This can take 50 ms.
- [x] into a second handler with low priority, triggered by the first :: Yes. It interrupts `main`, and others may interrupt it.
why: Urgent and long belongs between the two.

Q: How do you cut a label with a jitter below one microsecond, if the latency varies by 200?
- [ ] with the highest priority for the handler :: A lock can still hold it up.
- [x] capture the time in hardware, and let a timer trigger the knife :: Yes. The program only has to be ready in time.
- [ ] with a waiting loop in the handler :: It begins at a different time each time.
why: Hardware is punctual, programs are ready in time.
```

::: summary
- Latency: from the event to the handler. Jitter: how much it varies. The worst case counts, not the average.
- Worst case, cautiously: start + longest lock + all handlers that are at least as important.
- Your handler and your locks are part of the latency of all others.
- In a handler: no waiting, no loop without a limit, no `printf`, no `malloc`, only reentrant functions.
- Defer the work: flag, queue of events, or a second handler with low priority.
- Exact moments are made by hardware: capture and compare.

| You see | Think of |
|---|---|
| characters are missing | somebody else's lock or handler |
| wrong text now and then | `static` array, used twice |
| stands still inside `malloc` or a mutex | called from a handler |
| events are missing | queue full: count the lost ones |
:::

In this chapter, two sides have shared data several times, and there was a lock around it. When is it really needed? And how does one find a place where it is missing, if the mistake shows up only once a week? This is what [Sharing data with interrupts](18-03-sharing-data-with-interrupts.md) is about.
