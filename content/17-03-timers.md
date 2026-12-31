# Timers

In 1981, the clock of the first IBM PC ticked 18.2 times per second. Not 10 times, not 100 times, but 18.2. Programs that wanted to wait for a second waited for 18 ticks, and this was a little too short each time. Did anybody want such a strange clock? No. The number is the result of a calculation with three steps, and each step alone was sensible:

1. The computer contained a crystal with 14.31818 MHz, because colour televisions in America needed a signal derived from it, and one could buy such crystals cheaply.
2. This was too fast for the timer chip. So a divider passed on only every twelfth beat: 1,193,182 per second.
3. The timer had 16 bits, so it could count at most 65,536 beats before it began again. It was set to count as far as possible, because every tick interrupted the processor and cost a little time.

1,193,182 divided by 65,536 is 18.2.

Every timer in every chip works in this way until today: a clock, a divider, and a counter with a limit. After this chapter, you can do this calculation in both directions. And you know how to choose the numbers so that 100 comes out, and not 18.2.

::: goals
- Name the parts of a timer: clock, prescaler, counter, reload value, flag
- Calculate the numbers for a wished frequency, and know how large the error is
- Permit an interrupt in the interrupt controller (NVIC)
- Write a driver for a timer, and test its calculation on the PC
- Measure how long something takes
:::

## A counter that runs by itself [Core]

A **timer** is a counter that is driven by the clock, and not by the program. While the core does something else, it goes on counting. You know a simple one, SysTick. It is part of the core. The timers outside of it are peripherals, and most chips have several, often more than ten.

```layers alt="Clock 25 MHz goes into the prescaler, which divides by 256. Then 97656 beats per second reach the counter, which counts from the reload value down to 0. At 0, the flag is set and the counter begins again."
**Clock** | 25,000,000 beats per second
**Prescaler** | lets only every 256th beat through | 97,656 per second
**Counter** | goes from the reload value down to 0, and begins again
**Flag** | is set at each new beginning, and can report an interrupt
```

- The **prescaler** divides the clock *before* the counter. Without it, a 16-bit counter would run over 381 times per second at 25 MHz.
- The **reload value** says where the counter begins again. (Many timers count upwards instead: from 0 to the reload value. For our calculations, it makes no difference.)
- The **flag** notes that a round is over. It remains set until the program deletes it.

::: mental-model The water wheel with a bucket
A stream (the clock) drives a wheel. The prescaler is a gear: the wheel turns 256 times until the small bucket moves on by one notch. After so many notches as you have set (the reload value), the bucket tips over, a bell rings (the flag), and everything begins again. You need not stand beside it. You only have to choose the gear and the number of notches.

**Where this breaks down:** a stream flows sometimes faster, sometimes slower. The clock from a crystal is right to a few millionths. All errors that you see come from your calculation, and not from the wheel.
:::

### The calculation

A **round** is the way from the reload value down to 0. The time for one round, in seconds, is:

`time = prescaler x (reload + 1) / clock`

And the other way round, how many rounds there are per second:

`rounds per second = clock / prescaler / (reload + 1)`

Why `+ 1`? The counter shows the reload value itself, and also the 0. With 4, it goes through 4, 3, 2, 1, 0. These are five beats.

An example: 100 interrupts per second at 25 MHz. One round is 25,000,000 / 100 = 250,000 beats of the clock. This does not fit into 16 bits (at most 65,536). So take a prescaler of 16: 250,000 / 16 = 15,625. This fits, and there is no remainder. So `reload = 15,624`.

With a prescaler of 256, it would be 976.56. So one must round to 977, and gets 99.96 interrupts per second. This means: **take the smallest prescaler with which the number still fits.** The larger the number in the counter, the smaller the error from rounding.

```c file=choose.c std=gnu17
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint32_t clock = 25000000;
    const uint32_t wished = 100;                /* rounds per second */

    for (uint32_t prescaler = 1; prescaler <= 256; prescaler *= 16) {
        uint32_t beats = (clock / prescaler + wished / 2) / wished;     /* rounded */
        double real = (double)clock / prescaler / beats;

        printf("prescaler %3u: count %6u%s, really %.3f per second\n", (unsigned)prescaler,
               (unsigned)beats, beats > 65536 ? " (too large)" : "", real);
    }
    return 0;
}
```

```output for=choose.c
prescaler   1: count 250000 (too large), really 100.000 per second
prescaler  16: count  15625, really 100.000 per second
prescaler 256: count    977, really 99.955 per second
```

## A timer on our board [Core]

Our board has, among others, a *dual timer*: two counters in one peripheral. We use the first one. These are its registers, from address `0x40002000` on:

| Register | Offset | Meaning |
|---|---|---|
| `LOAD` | `0x00` | reload value. Writing it also starts the round anew |
| `VALUE` | `0x04` | the present count (read only) |
| `CONTROL` | `0x08` | see below |
| `CLEAR` | `0x0C` | writing anything deletes the flag |
| `RAW` | `0x10` | bit 0: the flag (read only) |

And the bits in `CONTROL`:

| Bits | Meaning |
|---|---|
| 1 | 0: counts to 65,535 (16 bits). 1: 32 bits |
| 3, 2 | prescaler: 0 divides by 1, 1 by 16, 2 by 256 (3 is not allowed) |
| 5 | with interrupt |
| 6 | 1: begin again from `LOAD` each time |
| 7 | on |

### One more switch: the NVIC

With SysTick, one bit was enough to permit the interrupt. It belongs to the core. All other peripherals report to the **NVIC**, the interrupt controller of the Cortex-M, and it only passes on what you have permitted there. Each peripheral has a number, which is in the manual of the chip. The dual timer is number 10. In its register `ISER` (*interrupt set enable*, `0xE000E100`), there is one bit for each number from 0 to 31. Writing a 1 permits this interrupt, and a 0 changes nothing.

The place in the vector table is this number plus 16, because the first 16 places belong to the core. So our function `dualtimer` is in place 26. (For this chapter, I have made the table in `startup.c` longer, with the names for the timers and the first serial port. If you use your own file, add `[16 + 10] = {.function = dualtimer}`, and a weak name for it, as with `systick`.) How the NVIC decides between several interrupts follows in Part 18.

So for an interrupt to arrive, it must be permitted at *two* places: in the peripheral (bit 5), and in the NVIC.

### The driver

```c file=timer.h
#ifndef TIMER_H
#define TIMER_H

#include <stdbool.h>
#include <stdint.h>

/* The numbers for a timer with 16 bits. */
struct timer_setting {
    uint32_t prescaler;                 /* 1, 16 or 256 */
    uint32_t reload;                    /* 0 to 65535 */
};

/* The best setting for so many rounds per second. false: impossible. */
bool timer_calculate(uint32_t clock, uint32_t per_second, struct timer_setting *s);

/* From now on, dualtimer() is called so many times per second.
   The handler must call timer_done(). */
bool timer_start(uint32_t per_second);
void timer_done(void);

#endif
```

The calculation is in a file of its own. It needs no register, so it can be tested on the PC:

```c file=calculate.c std=gnu17 part
#include "timer.h"

enum { LARGEST = 65536 };

bool timer_calculate(uint32_t clock, uint32_t per_second, struct timer_setting *s)
{
    if (per_second == 0) {
        return false;
    }
    for (uint32_t prescaler = 1; prescaler <= 256; prescaler *= 16) {
        uint32_t beats = (clock / prescaler + per_second / 2) / per_second;

        if (beats >= 1 && beats <= LARGEST) {
            s->prescaler = prescaler;
            s->reload = beats - 1;
            return true;
        }
    }
    return false;
}
```

```c file=test-timer.c std=gnu17 with="calculate.c"
#include <assert.h>
#include <stdio.h>
#include "timer.h"

int main(void)
{
    struct timer_setting s = {0};

    assert(timer_calculate(25000000, 1000, &s));
    assert(s.prescaler == 1 && s.reload == 24999);
    assert(timer_calculate(25000000, 100, &s));
    assert(s.prescaler == 16 && s.reload == 15624);
    assert(timer_calculate(25000000, 2, &s));
    assert(s.prescaler == 256 && s.reload == 48827);
    assert(!timer_calculate(25000000, 1, &s));          /* too slow for 16 bits */
    assert(!timer_calculate(25000000, 0, &s));
    assert(!timer_calculate(1000, 5000, &s));           /* faster than the clock */
    printf("all calculations are right\n");
    return 0;
}
```

```output for=test-timer.c
all calculations are right
```

And the part for the chip:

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

```c file=timer.c std=gnu17 part
#include "timer.h"

struct dualtimer {
    volatile uint32_t load;
    const volatile uint32_t value;
    volatile uint32_t control;
    volatile uint32_t clear;            /* write only */
};

#define DUALTIMER ((struct dualtimer *)0x40002000)
#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)

enum { CLOCK = 25000000, DUALTIMER_NUMBER = 10 };
enum { INTERRUPT = 1u << 5, PERIODIC = 1u << 6, ON = 1u << 7 };

bool timer_start(uint32_t per_second)
{
    struct timer_setting s = {0};

    if (!timer_calculate(CLOCK, per_second, &s)) {
        return false;
    }

    uint32_t divide = s.prescaler == 1 ? 0u : s.prescaler == 16 ? 1u : 2u;

    DUALTIMER->control = 0;                     /* off while we change it */
    DUALTIMER->load = s.reload;
    DUALTIMER->clear = 1;                       /* an old flag */
    NVIC_ISER = 1u << DUALTIMER_NUMBER;
    DUALTIMER->control = divide << 2 | INTERRUPT | PERIODIC | ON;
    return true;
}

void timer_done(void)
{
    DUALTIMER->clear = 1;
}
```

Now we compare it with SysTick, which counts milliseconds. We let the timer run at three speeds, and count how many times it comes within one second of SysTick:

```c file=compare.c part
#include "say.h"
#include "systick.h"
#include "timer.h"

static volatile uint32_t ms;
static volatile uint32_t rounds;

void systick(void);
void systick(void)
{
    ms++;
}

void dualtimer(void);
void dualtimer(void)
{
    timer_done();                               /* first delete the flag */
    rounds++;
}

int main(void)
{
    const uint32_t wishes[] = {100, 50, 1000};

    systick_start(1000);
    for (unsigned int i = 0; i < 3; i++) {
        uint32_t start = 0;
        uint32_t before = 0;

        if (!timer_start(wishes[i])) {
            say("not possible\n");
            continue;
        }
        start = ms;
        before = rounds;
        while (ms - start <= 1000) {
            /* wait for a second */
        }
        say_number("wished", wishes[i]);
        say_number("counted", rounds - before);
    }
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build compare.c timer.c calculate.c -o compare.elf
$ board -kernel compare.elf
wished 100
counted 100
wished 50
counted 50
wished 1000
counted 1000
```

(`<= 1000` waits for one more tick, because the first one can come at once. So the measured time is a little over a second, and with a fast timer, the count could be wrong by one in such a comparison.)

::: mistake The flag that nobody deletes
**What you see:** after the first interrupt, the main program stands still. The debugger shows that the handler is called again and again without a pause.

**Why:** the flag in the timer is still set. As long as it is, the timer says "interrupt, please". So the handler ends, and is called again at once. SysTick was an exception: there, nothing has to be deleted.

**How to avoid it:** in every handler of a peripheral, the *first* line deletes the flag. Why not the last one? The write needs a few clock cycles until it arrives at the timer. If the handler is over before that, the core still sees the old request, and calls it a second time.
:::

::: mistake Everything set, but nothing comes
**What you see:** the timer runs, `VALUE` changes, but the handler is never called.

**Why:** one of the switches is missing. Go through them in this order: is bit 0 in `RAW` set (then the timer itself works)? Is the interrupt permitted in the timer? In the NVIC, with the right number? Does the function have exactly the name from the vector table? Has somebody locked all interrupts with `cpsid i`?

**How to avoid it:** put all switches into *one* function, as in `timer_start`.
:::

## A stopwatch [Core]

A timer can also run without any interrupt, only so that one can look at it. This is how you find out how long a piece of code takes. The board has another, simpler timer at `0x40000000`. It has 32 bits and no prescaler. `RELOAD` is where it begins again, `VALUE` is the present count, which one may also write, and bit 0 in `CONTROL` switches it on:

```c file=stopwatch.c part
#include "say.h"

#define TIMER0_CONTROL (*(volatile uint32_t *)0x40000000)
#define TIMER0_VALUE   (*(volatile uint32_t *)0x40000004)
#define TIMER0_RELOAD  (*(volatile uint32_t *)0x40000008)

static void stopwatch_start(void)
{
    TIMER0_RELOAD = 0xFFFFFFFF;                 /* as far as possible */
    TIMER0_VALUE = 0xFFFFFFFF;
    TIMER0_CONTROL = 1;                         /* on, no interrupt */
}

static uint32_t now(void)
{
    return 0u - TIMER0_VALUE;                   /* it counts down: turn it round */
}

static uint32_t sum(uint32_t n)
{
    volatile uint32_t total = 0;

    for (uint32_t i = 0; i < n; i++) {
        total += i;
    }
    return total;
}

int main(void)
{
    uint32_t start = 0;
    uint32_t small = 0;
    uint32_t large = 0;

    stopwatch_start();
    start = now();
    sum(100);
    small = now() - start;
    start = now();
    sum(1000);
    large = now() - start;
    say(large > 9 * small && large < 11 * small ? "ten times the work, ten times the time\n"
                                                : "strange\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build stopwatch.c -o stopwatch.elf
$ board -kernel stopwatch.elf
ten times the work, ten times the time
```

(We print only the comparison. QEMU does not imitate how many cycles a real Cortex-M3 needs for each instruction. So a number from it would tell you nothing about a real chip.)

`now() - start` is right even if the counter has run over in between, as with the milliseconds in [Interrupt basics](16-13-interrupt-basics.md). At 25 MHz, this happens every 172 seconds. For microseconds, divide the difference by 25, because so many beats pass in one microsecond.

::: tip Which timer for what?
Use SysTick for the general beat of the program, and count milliseconds in it. Take a peripheral timer if you need something exact, fast or special: sampling a signal 8000 times per second, creating a pulse, or measuring a time between two edges. Write a list in your project of who uses which timer. Two modules that both change timer 2 are a mistake that one searches for a long time.
:::

::: in-firmware The clock is not always the clock
Timers often do not get the full clock of the core, but a divided one, depending on the settings of the clock tree. If all your times are wrong by exactly a factor of 2 or 4, this is the reason. And if somebody lowers the clock later to save power, all timers run slower, too. So never write `25000000` in ten places. Have *one* function that says how fast the timer clock really is.
:::

::: wondering
**Why do timers have a prescaler, if one could simply count further?** Each additional bit in the counter costs transistors and current. In a chip with 14 timers, 16 bits each are much cheaper than 32. And a slower counter also needs less current.

**What happens if I change the reload value while the timer is running?** With many timers, a new value counts only from the next round on (*preload*). With others, it counts at once. Take a timer that counts *up* to the reload value, and is at 800 when you change it from 1000 to 500. It has already passed 500, so it runs once through its complete range. Look into the manual, or switch the timer off first.
:::

## Long times and exact times [Deeper]

**Longer than a round can be.** At 25 MHz with a prescaler of 256, a 16-bit timer reaches at most 0.67 seconds. For one minute, let it come twice per second, and count to 120 in the handler. Or, if the chip can do it, *chain* two timers: the second one counts how many times the first one has run over.

**When the numbers do not fit,** one can spread the error. For 3 rounds per 10 beats, one takes 3, 3, 4, and begins again. On average, it is right exactly. For this, the handler writes a new reload value for each round, with preload, so that it takes effect at the beginning of the next one. This is the calculation:

```c file=spread.c std=gnu17
#include <stdio.h>

int main(void)
{
    const int clock = 10;                       /* beats */
    const int wished = 3;                       /* rounds in this time */
    int rest = 0;
    int total = 0;

    for (int round = 0; round < 6; round++) {
        int beats = (clock + rest) / wished;    /* the next reload + 1 */

        rest = (clock + rest) % wished;
        total += beats;
        printf("%d ", beats);
    }
    printf("= %d beats for 6 rounds\n", total);
    return 0;
}
```

```output for=spread.c
3 3 4 3 3 4 = 20 beats for 6 rounds
```

The remainder is not thrown away, but taken along into the next round. You will meet this idea again with [UART](17-08-uart.md), where the speed rarely fits exactly.

## Exercises [Core]

They run on the PC. Save your answers in `my-work/17-03/`.

::: exercise 1 Calculate first
Which numbers does this program print? Calculate them by hand first.

```c file=ex1.c std=gnu17
#include <stdio.h>

static long rounds_per_second(long clock, long prescaler, long reload)
{
    return clock / prescaler / (reload + 1);
}

int main(void)
{
    printf("%ld\n", rounds_per_second(16000000, 16, 999));
    printf("%ld\n", rounds_per_second(8000000, 8, 9999));
    printf("%ld\n", rounds_per_second(1000000, 1, 0));
    return 0;
}
```

Then: which reload value do you need for 200 rounds per second at 16 MHz with a prescaler of 16? Try it in the program.

::: hint
In the third line, the counter only goes through the 0.
:::

::: solution
```output for=ex1.c
1000
100
1000000
```

16,000,000 / 16 = 1,000,000 beats, and 1000 of them for each round. For 200 rounds per second, a round has 5000 beats, so the reload value is 4999. Whoever writes 5000 gets 199.96, and wonders years later why the clock goes slow.
:::
:::

::: exercise 2 Any prescaler
With many chips, the prescaler can be *any* number from 1 to 65,536. Complete `calculate`: the smallest prescaler with which the reload value fits into 16 bits, and the reload value rounded to the nearest number.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct setting {
    uint32_t prescaler;                         /* 1 to 65536 */
    uint32_t reload;                            /* 0 to 65535 */
};

/* false if it is impossible. */
static bool calculate(uint32_t clock, uint32_t per_second, struct setting *s)
{
    /* TODO */
    (void)clock;
    (void)per_second;
    (void)s;
    return false;
}

static void show(uint32_t clock, uint32_t per_second)
{
    struct setting s = {0};

    if (calculate(clock, per_second, &s)) {
        printf("%u per second: prescaler %u, reload %u\n", (unsigned)per_second,
               (unsigned)s.prescaler, (unsigned)s.reload);
    } else {
        printf("%u per second: impossible\n", (unsigned)per_second);
    }
}

int main(void)
{
    show(72000000, 1000);
    show(72000000, 1);
    show(72000000, 440);
    show(72000000, 36000000);
    show(72000000, 0);
    show(100, 1000);
    return 0;
}
```

::: hint
All in all, a round has `beats = clock / per_second` beats. If this is 0, it is impossible. The prescaler must be at least `beats / 65536`, rounded up.
:::

::: hint
Rounded up: `(beats + 65535) / 65536`. Rounded to the nearest: `(clock / prescaler + per_second / 2) / per_second`. By rounding up, this can become 65,537. Then take 65,536.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { LARGEST = 65536 };

struct setting {
    uint32_t prescaler;                         /* 1 to 65536 */
    uint32_t reload;                            /* 0 to 65535 */
};

/* false if it is impossible. */
static bool calculate(uint32_t clock, uint32_t per_second, struct setting *s)
{
    if (per_second == 0) {
        return false;
    }

    uint32_t beats = clock / per_second;
    uint32_t prescaler = beats / LARGEST + (beats % LARGEST != 0);
    uint32_t count = 0;

    if (beats == 0 || prescaler > LARGEST) {
        return false;
    }
    count = (clock / prescaler + per_second / 2) / per_second;
    if (count > LARGEST) {                      /* only because of rounding */
        count = LARGEST;
    }
    s->prescaler = prescaler;
    s->reload = count - 1;
    return true;
}

static void show(uint32_t clock, uint32_t per_second)
{
    struct setting s = {0};

    if (calculate(clock, per_second, &s)) {
        printf("%u per second: prescaler %u, reload %u\n", (unsigned)per_second,
               (unsigned)s.prescaler, (unsigned)s.reload);
    } else {
        printf("%u per second: impossible\n", (unsigned)per_second);
    }
}

int main(void)
{
    show(72000000, 1000);
    show(72000000, 1);
    show(72000000, 440);
    show(72000000, 36000000);
    show(72000000, 0);
    show(100, 1000);
    return 0;
}
```

```output for=ex2.c
1000 per second: prescaler 2, reload 35999
1 per second: prescaler 1099, reload 65513
440 per second: prescaler 3, reload 54544
36000000 per second: prescaler 1, reload 1
0 per second: impossible
1000 per second: impossible
```

`beats % LARGEST != 0` is 1 or 0. This is another way to round up. It has the advantage that nothing can overflow, even with very large numbers.
:::
:::

::: exercise 3 The clock that loses a minute per day
This program imitates a clock: a timer comes 1000 times per second (or so everybody thinks), and the handler counts. After one simulated hour, it should print `3600 seconds`. Find the mistake, and repair only the constant that is wrong.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>

enum { CLOCK = 1000000, PRESCALER = 1, RELOAD = 1000 };

int main(void)
{
    long counter = RELOAD;
    long ticks = 0;

    for (long long beat = 0; beat < 3600LL * CLOCK / PRESCALER; beat++) {
        if (counter == 0) {
            counter = RELOAD;
            ticks++;                            /* the handler */
        } else {
            counter--;
        }
    }
    printf("%ld seconds\n", ticks / 1000);
    return 0;
}
```

::: hint
Let it begin at 3. How many beats pass until the handler comes?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>

enum { CLOCK = 1000000, PRESCALER = 1, RELOAD = CLOCK / PRESCALER / 1000 - 1 };

int main(void)
{
    long counter = RELOAD;
    long ticks = 0;

    for (long long beat = 0; beat < 3600LL * CLOCK / PRESCALER; beat++) {
        if (counter == 0) {
            counter = RELOAD;
            ticks++;                            /* the handler */
        } else {
            counter--;
        }
    }
    printf("%ld seconds\n", ticks / 1000);
    return 0;
}
```

```output for=ex3.c
3600 seconds
```

With 1000, a round has 1001 beats. This is an error of only one thousandth. But in an hour, it is nearly 4 seconds, and in a day, a minute and a half. So calculate the constant out of the wish, and write the `- 1` visibly behind it.
:::
:::

::: exercise 4 Which frequency is best?
A musical box is to play notes. The note A has 440 vibrations per second (Hz). The timer must run over 2 times for each vibration (once to switch the loudspeaker on, once to switch it off). Write `ex4.c`. `./ex4 CLOCK` reads one line for each note from standard input: `NAME HZ`, for example `A 440.00`. For each one, it prints the setting (any prescaler from 1 to 65,536, as small as possible, and a reload value with 16 bits), the frequency that really comes out, and the error in *cent*. A cent is a very small step in music, the hundredth part of the distance between two neighbouring keys of a piano: `1200 * log2(real / wished)`.

The form, here for a clock of 16 MHz: `A: prescaler 1, reload 18181, 440.00 Hz, -0.0 cent`. If it is impossible: `A: impossible`. At the end: `worst 0.1 cent`, the largest error without its sign (0.0 if there was none).

CLOCK is from 1000 to 200,000,000, HZ from 1 to 100,000, NAME has at most 7 characters. Wrong use: `Usage: ex4 CLOCK` on stderr and exit status 2. A wrong line: `line N: wrong` on stderr and 2. "Impossible" means that the timer would have to be faster than its clock (fewer than 1 beat for each round after rounding).

::: hint
Calculate with `double`. `beats = CLOCK / (2 * HZ)`, then the prescaler, then `round(beats / prescaler)`. `log2` and `round` are in `math.h`, so link with `-lm`.
:::

::: solution
```c file=ex4.c std=gnu17 flags="-lm" args="16000000" input="A 440\nC 261.63\nlow 27.5\nhigh 20000\n"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

enum { LARGEST = 65536 };

int main(int argc, char *argv[])
{
    char *end = NULL;
    double clock = argc == 2 ? strtod(argv[1], &end) : 0;
    char line[100];
    int number = 0;
    double worst = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || !(clock >= 1000 && clock <= 200e6)) {
        fprintf(stderr, "Usage: ex4 CLOCK\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[8] = "";
        char rest[2] = "";
        double hz = 0;

        number++;
        if (sscanf(line, "%7s %lf %1s", name, &hz, rest) != 2 || !(hz >= 1 && hz <= 100000)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        double beats = clock / (2 * hz);
        double prescaler = ceil(beats / LARGEST);
        double count = round(beats / prescaler);

        if (count < 1) {
            printf("%s: impossible\n", name);
            continue;
        }

        double real = clock / prescaler / count / 2;
        double cent = 1200 * log2(real / hz);

        printf("%s: prescaler %.0f, reload %.0f, %.2f Hz, %.1f cent\n", name, prescaler,
               count - 1, real, cent);
        worst = fmax(worst, fabs(cent));
    }
    printf("worst %.1f cent\n", worst);
    return 0;
}
```

```output for=ex4.c stream=stdout
A: prescaler 1, reload 18181, 440.00 Hz, -0.0 cent
C: prescaler 1, reload 30577, 261.63 Hz, -0.0 cent
low: prescaler 5, reload 58181, 27.50 Hz, -0.0 cent
high: prescaler 1, reload 399, 20000.00 Hz, 0.0 cent
worst 0.0 cent
```

```output for=ex4.c stream=stdout args="1000" input="A 440\nhigh 5000\n" exit=0
A: prescaler 1, reload 0, 500.00 Hz, 221.3 cent
high: impossible
worst 221.3 cent
```

```output for=ex4.c args="50" input="" exit=2
Usage: ex4 CLOCK
```

With 16 MHz, nobody can hear any error. Trained ears notice about 5 cent. In the second test, the clock is so slow that the A becomes an entirely different note: 1000 beats per second cannot be divided finely enough.
:::
:::

::: challenge 5 A timer made of registers
Write `ex5.c`, a simulation of our dual timer. Standard input contains one command per line:

- `load N`: writes the reload value (0 to 65,535). The counter begins anew from there.
- `control N`: a hexadecimal number (without `0x`) with the bits from the table in this chapter. The prescaler begins a new group of 1, 16 or 256 beats. Bit 1 (32 bits) is ignored.
- `clear`: deletes the flag.
- `beats N`: lets N beats of the clock pass (0 to 1,000,000,000).
- `show`: prints `value 5, flag 1, interrupts 2`.

The rules: if the timer is on, it counts down by one after each 1, 16 or 256 beats. If it is at 0 at such a moment, it takes the reload value again instead (if bit 6 is set), and sets the flag. If bit 6 is not set, it goes on from 65,535, and sets the flag as well. `interrupts` counts how many times the flag has changed from 0 to 1 while bit 5 was set. Bits 3 and 2 with the value 3 count as 256.

At the beginning, everything is 0, but the counter is at 65,535. A wrong line: `line N: wrong` on stderr and exit status 2.

A billion beats one by one takes a few seconds. Can you do it without a loop over every beat?

::: hint
How many steps does the counter make in N beats? The prescaler has already collected some beats for its present group. If these are `collected`, the counter makes `(collected + N) / prescaler` steps, and the remainder is the new `collected`.
:::

::: hint
As long as `steps > value`, a round comes to its end. That is a loop over the *rounds*, and not over the beats. With a reload value of 0, there are still a billion of them. There, division helps: only the first round can change the flag from 0 to 1.
:::

::: solution
```c file=ex5.c std=gnu17 input="load 4\ncontrol e0\nbeats 4\nshow\nbeats 1\nshow\nbeats 5\nshow\nclear\nbeats 5\nshow\ncontrol e4\nbeats 15\nshow\nbeats 1\nshow\nbeats 1000000000\nshow\n"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { INTERRUPT = 1u << 5, PERIODIC = 1u << 6, ON = 1u << 7, TOP = 65535 };

struct timer {
    uint32_t load;
    uint32_t value;
    uint32_t control;
    uint32_t phase;                             /* beats in the prescaler */
    bool flag;
    unsigned int interrupts;
};

static uint32_t prescaler_of(uint32_t control)
{
    static const uint32_t values[4] = {1, 16, 256, 256};

    return values[control >> 2 & 3u];
}

static void run(struct timer *t, uint32_t beats)
{
    uint32_t prescaler = prescaler_of(t->control);
    uint32_t begin = t->control & PERIODIC ? t->load : TOP;
    uint32_t steps = 0;

    if ((t->control & ON) == 0) {
        return;
    }
    steps = (t->phase + beats) / prescaler;
    t->phase = (t->phase + beats) % prescaler;
    if (steps <= t->value) {
        t->value -= steps;                      /* the round is not over */
        return;
    }
    steps -= t->value + 1;                      /* this one is over */
    steps %= begin + 1;                         /* complete rounds change nothing */
    t->value = begin - steps;
    if (!t->flag && (t->control & INTERRUPT)) {
        t->interrupts++;
    }
    t->flag = true;
}

int main(void)
{
    struct timer t = {.value = TOP};
    char line[100];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char word[10] = "";
        char rest[2] = "";
        unsigned int n = 0;
        int count = sscanf(line, "%9s %u %1s", word, &n, rest);

        number++;
        if (count == 2 && strcmp(word, "load") == 0 && n <= TOP) {
            t.load = n;
            t.value = n;
        } else if (count == 2 && strcmp(word, "beats") == 0 && n <= 1000000000) {
            run(&t, n);
        } else if (count == 1 && strcmp(word, "clear") == 0) {
            t.flag = false;
        } else if (count == 1 && strcmp(word, "show") == 0) {
            printf("value %u, flag %d, interrupts %u\n", (unsigned)t.value, t.flag,
                   t.interrupts);
        } else if (sscanf(line, "control %x %1s", &n, rest) == 1) {
            t.control = n;
            t.phase = 0;
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
value 0, flag 0, interrupts 0
value 4, flag 1, interrupts 1
value 4, flag 1, interrupts 1
value 4, flag 1, interrupts 2
value 4, flag 1, interrupts 2
value 3, flag 1, interrupts 2
value 3, flag 1, interrupts 2
```

```output for=ex5.c input="load 70000\n" exit=2
load 70000
line 1: wrong
```

Look at the line after `beats 5` for the first time: the flag is still set, and no new interrupt was counted. On the real chip, it would be similar. Whoever does not delete the flag cannot count how many rounds have passed.
:::
:::

## Quiz [Core]

```quiz
Q: Clock 8 MHz, prescaler 8, reload value 999. How many rounds per second?
- [ ] 1001 :: Then the reload value would have to be 998.
- [x] 1000 :: Yes. 1,000,000 beats per second, and 1000 for each round.
- [ ] 8000 :: The prescaler is missing here.
why: `clock / prescaler / (reload + 1)`.

Q: Why does one take the smallest prescaler that is possible?
- [ ] It saves current :: It is the other way round: a slower counter needs less.
- [ ] Otherwise, the counter overflows :: A larger prescaler makes the numbers smaller.
- [x] Then the counter has more steps, and the error from rounding is smaller :: Yes. 15,625 without a remainder, instead of 976.56.
why: Dividing roughly first throws away exactness that the counter cannot bring back.

Q: The handler of a timer is called again and again, and `main` stands still. What is missing?
- [x] deleting the flag in the timer :: Yes. As long as it is set, it asks for an interrupt.
- [ ] `volatile` at the counter variable :: Then `main` would run, but read an old number.
- [ ] permitting it in the NVIC :: Then the handler would never be called.
why: First line of each handler: delete the flag.

Q: What must be permitted so that the interrupt of a peripheral reaches the core?
- [ ] only the bit in the peripheral :: This was enough for SysTick, because it belongs to the core.
- [x] the bit in the peripheral and the one in the NVIC, and interrupts must not be locked by `cpsid i` :: Yes.
- [ ] only the place in the vector table :: There, the address of the function is, but no permission.
why: If one switch is missing, nothing comes, without any message.

Q: You want an interrupt once per minute, but the timer reaches at most 0.67 seconds. What do you do?
- [ ] use a larger reload value :: It has only 16 bits.
- [ ] lower the clock of the whole chip :: Then everything else becomes slower.
- [x] let it come twice per second, and count to 120 in the handler :: Yes. This costs nearly nothing.
why: Or chain two timers, if the chip can do it.
```

::: summary
- A timer counts beats of the clock without the program. Prescaler: divides before. Reload value: length of a round.
- `rounds per second = clock / prescaler / (reload + 1)`. Do not forget the `+ 1`.
- Take the smallest prescaler with which the number still fits.
- Interrupts of peripherals need two permissions: in the peripheral and in the NVIC. And the handler deletes the flag first.
- A timer that runs without interrupts is a stopwatch: `now() - start`.

| You see | Look at |
|---|---|
| all times wrong by a factor of 2 or 4 | clock of the timer |
| slightly wrong | the forgotten `- 1` |
| handler never comes | peripheral, NVIC, name, `cpsid i` |
| handler comes without end | the flag |
:::

Until now, we have looked at the timer. But it can also look for itself: at the moment when something changes at a pin, it notes its own count, exact to one beat, without any program. With this, one can measure how fast a wheel turns. More about this in [Input capture and encoders](17-04-input-capture-and-encoders.md).
