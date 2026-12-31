# Staying alive

In January 1994, a small spacecraft with the name Clementine set off for the Moon. For two months, it photographed nearly the whole surface, and it did this so well that people were enthusiastic. After that, it was to fly on to an asteroid.

On 7 May, this plan ended within a few minutes:

1. A computer on board controlled in which direction the spacecraft pointed. Because of a mistake in its software, this computer hung. It no longer reacted to commands from the Earth.
2. At this moment, one of the small rocket engines for turning was switched on. And it stayed on.
3. Only the computer could have switched it off, and it was hanging. Nobody was there who could have pressed a button.
4. After about eleven minutes, the fuel was used up. The spacecraft was turning round itself 80 times per minute, and the flight to the asteroid was cancelled.

The spacecraft had been built in less than two years, and there had not been enough time for the software. According to a later report by engineers, the processor even had a circuit that restarts a hanging computer by itself. But nobody had found the time to use it. (This last point comes from only one source, so take it with a little care.)

On your desk, you press the reset button when a program hangs. A device in a heating cellar, in a pacemaker or on the way to an asteroid has nobody who presses it. It has to notice itself that something is wrong, and come back to a safe state. This chapter is about three dangers: the program hangs, the voltage drops, and the battery runs empty.

::: goals
- Set up a watchdog, and feed it at the right place
- Find out after a restart why it happened
- Avoid a device that restarts for ever
- Say what a brown-out is, and what a chip does about it
- Choose a sleep mode, and calculate what it saves
:::

## The watchdog [Core]

A **watchdog** is a counter that runs by itself, from a fixed value down to 0. Your program must set it back regularly. This is called *feeding* it (or *kicking* it). If nobody does so in time, the watchdog reaches 0, and triggers a reset. It does not ask, and it does not care why.

::: mental-model The dead man's pedal
In many trains, the driver has to press a pedal every half a minute. If the driver does not press it, there is a warning tone. If the driver still does not react, the train brakes by itself. The pedal does not know whether the driver has fallen asleep or fainted. It only knows: there is no sign of life.

The pedal also shows what the difficulty is. If somebody puts a stone on it, everything is quiet, and nobody is watching any more. An astonishing number of programs put a stone on their watchdog.

**Where this breaks down:** a train stands still after that, and somebody comes. A chip starts again from the beginning, and then the same thing can happen once more.
:::

This is the watchdog of our board, from address `0x40008000` on:

| Register | Offset | Meaning |
|---|---|---|
| `LOAD` | `0x00` | from here, it counts down, in clock cycles |
| `CONTROL` | `0x08` | bit 0: count and warn. Bit 1: reset |
| `CLEAR` | `0x0C` | writing anything feeds it |
| `LOCK` | `0xC00` | `0x1ACCE551` unlocks the registers, anything else locks them |

(At `0x04`, there is also `VALUE`, the present count. We do not need it.)

It works in two steps, like the pedal. When it reaches 0 for the first time, it triggers the interrupt NMI, which cannot be locked. This is the warning tone. Then it begins again from `LOAD`. If nobody feeds it now, either, and it reaches 0 a second time, there is a reset.

Why is there a lock? A program that has gone wild writes anywhere. It should not be able to switch off its own watchdog by chance.

```c file=watchdog.h
#ifndef WATCHDOG_H
#define WATCHDOG_H

#include <stdint.h>

/* From now on, watchdog_feed must be called at least every so many ms.
   Otherwise nmi() is called, and after the same time again, the chip restarts.
   At most 170000, because the counter has 32 bits, and our clock 25 MHz. */
void watchdog_start(uint32_t ms);
void watchdog_feed(void);

#endif
```

```c file=watchdog.c std=gnu17 part
#include "watchdog.h"

struct watchdog {
    volatile uint32_t load;
    const volatile uint32_t value;
    volatile uint32_t control;
    volatile uint32_t clear;                    /* write only */
    uint32_t reserved[764];                     /* up to offset 0xC00 */
    volatile uint32_t lock;
};

_Static_assert(sizeof(struct watchdog) == 0xC04, "the lock is at 0xC00");

#define WATCHDOG ((struct watchdog *)0x40008000)

enum { CYCLES_PER_MS = 25000, KEY = 0x1ACCE551, COUNT_AND_WARN = 1u << 0, RESET = 1u << 1 };

void watchdog_start(uint32_t ms)
{
    WATCHDOG->lock = KEY;
    WATCHDOG->load = ms * CYCLES_PER_MS;
    WATCHDOG->control = COUNT_AND_WARN | RESET;
    WATCHDOG->lock = 0;
}

void watchdog_feed(void)
{
    WATCHDOG->lock = KEY;
    WATCHDOG->clear = 1;
    WATCHDOG->lock = 0;
}
```

Now a program that hangs in its third round. In a memory area that the startup code does not touch (`.noinit`, from [Startup code](16-08-startup-code.md)), we note how many times it has started, and what the last warning was:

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

```c file=hang.c part
#include "say.h"
#include "systick.h"
#include "watchdog.h"

enum { VALID = 0x600DDA7A };                    /* "good data" */

/* Not cleared at the start. Survives a reset, but not a power failure. */
static struct note {
    uint32_t valid;
    uint32_t starts;
    uint32_t warnings;
    uint32_t round;                             /* here we were at the end */
} note __attribute__((section(".noinit")));

static volatile uint32_t ms;

void systick(void);
void systick(void)
{
    ms++;
}

/* The last chance to write something down. */
void nmi(void);
void nmi(void)
{
    note.warnings++;
    for (;;) {
        /* do not go on: the reset is coming */
    }
}

static void wait_ms(uint32_t duration)
{
    uint32_t start = ms;

    while (ms - start < duration) {
        /* plays work */
    }
}

int main(void)
{
    if (note.valid != VALID) {                  /* the power was off */
        note = (struct note){.valid = VALID};
    }
    note.starts++;
    say_number("start number", note.starts);
    if (note.warnings > 0) {
        say_number("  the watchdog had to restart us in round", note.round);
        return 0;                               /* the end of the experiment */
    }
    systick_start(1000);
    watchdog_start(100);
    for (uint32_t round = 1;; round++) {
        note.round = round;
        watchdog_feed();
        wait_ms(20);
        say_number("  round", round);
        if (round == 3) {
            for (;;) {
                /* BROKEN on purpose: a loop without an end */
            }
        }
    }
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }; sed -i '/^    stack_top = /i .noinit (NOLOAD) : { *(.noinit*) } > ram' placement.ld"
$ build hang.c watchdog.c -o hang.elf
$ board -kernel hang.elf
start number 1
  round 1
  round 2
  round 3
start number 2
  the watchdog had to restart us in round 3
```

(In `placement.ld`, there is one more section here, `.noinit`, as in [Attributes and placement](16-10-attributes-and-placement.md).)

The device has freed itself. And after the restart, it even knows where it got stuck. This is worth a lot: a device that only restarts hides its mistakes. One that writes down why helps you to find them.

On most chips, there is also a register that says what the last reset came from: power on, reset pin, watchdog, or software. Its name is different with each maker, for example `RCC_CSR` with ST. Read it at the start, store it, and then delete it, because the bits usually stay until somebody does. (QEMU does not imitate it for our board. That is why we use a note of our own.)

::: tip How long?
Measure the longest round of your main loop, and take at least three times as much. Too short, and the device restarts without a reason, perhaps only in winter, when a sensor is slower. Too long, and a hanging motor runs on for too long. The upper limit comes from the machine: after how many seconds without control does something break?
:::

## Feeding at the right place [Core]

The most frequent mistake with watchdogs is not that there is none. It is the stone on the pedal:

::: mistake Fed by the timer
**What you see:** the device has a watchdog, and it hangs all the same. For hours.

**Why:** somebody was annoyed because the watchdog came during a long calculation. So they moved the feeding into the timer interrupt:

```c
void systick(void)
{
    ms++;
    watchdog_feed();                    /* BROKEN - do not copy */
}
```

Interrupts also go on running when `main` hangs in an endless loop. So this watchdog now only watches whether SysTick is running.

**How to avoid it:** feed at exactly *one* place, in the main loop, after everything important has been done.
:::

But is one place in the main loop enough? The loop can be running nicely, while one *job* has not been doing its work for a long time. For example, the control waits for a new measured value, and the sensor delivers none any more. So each important job should report itself: "I have done my work." Only when *all* of them have reported is the watchdog fed:

```c file=alive.h
#ifndef ALIVE_H
#define ALIVE_H

#include <stdbool.h>

/* The jobs that must show signs of life. */
enum alive_job { ALIVE_CONTROL, ALIVE_SENSOR, ALIVE_RADIO, ALIVE_JOBS };

/* The job calls this when it has really done something useful. */
void alive_report(enum alive_job job);

/* true if all have reported since the last time that it was true. */
bool alive_all(void);

/* For the message after a restart: one bit for each job that is missing. */
unsigned int alive_missing(void);

#endif
```

```c file=alive.c std=gnu17 part
#include "alive.h"

enum { ALL = (1u << ALIVE_JOBS) - 1 };

static unsigned int reported;

void alive_report(enum alive_job job)
{
    reported |= 1u << job;
}

bool alive_all(void)
{
    if (reported != ALL) {
        return false;
    }
    reported = 0;                               /* now everybody once more */
    return true;
}

unsigned int alive_missing(void)
{
    return ALL & ~reported;
}
```

Here, the sensor reports for the last time at 250 milliseconds, and then it fails. The loop is still running, and so is the radio. We simulate the watchdog on the PC: `last_fed = ms` is the feeding, and after 250 milliseconds without it, there is a reset.

```c file=jobs-alive.c std=gnu17 with="alive.c"
#include <stdio.h>
#include "alive.h"

enum { LIMIT = 250 };                           /* ms without food */

int main(void)
{
    int last_fed = 0;

    for (int ms = 0; ms < 2000; ms += 10) {     /* the main loop */
        if (ms % 50 == 0 && ms < 300) {
            alive_report(ALIVE_SENSOR);
        }
        if (ms % 20 == 0) {
            alive_report(ALIVE_CONTROL);
        }
        if (ms % 100 == 0) {
            alive_report(ALIVE_RADIO);
        }
        if (alive_all()) {
            last_fed = ms;
        }
        if (ms - last_fed >= LIMIT) {
            printf("%d ms: reset, last fed at %d, missing: %s\n", ms, last_fed,
                   alive_missing() == 1u << ALIVE_SENSOR ? "only the sensor" : "others");
            return 0;
        }
    }
    printf("no reset\n");
    return 0;
}
```

```output for=jobs-alive.c predict
550 ms: reset, last fed at 300, missing: only the sensor
```

```flow alt="Each round of the main loop: do the jobs, each reports. Have all reported? If yes, feed the watchdog and begin again. If no: do not feed. If this goes on for too long, the watchdog resets the chip."
Main loop runs all jobs -> Have all reported? -yes-> feed the watchdog [good]
Have all reported? -no-> do not feed -> Goes on for too long? -yes-> reset [bad]
Goes on for too long? -no-> next round
```

On the chip, the NMI handler would store `alive_missing()` in `.noinit`. Then the next start can print who was missing.

Where does the job report itself? Not at its beginning, but where the work has *succeeded*. "I was called" proves nothing. "I have a new measured value, and it is plausible" does.

## After the restart [Core]

A reset is not a cure. It is only a chance. Three questions decide whether it helps.

**1. What do the outputs do meanwhile?** During a reset, all pins become inputs. Nobody drives them. So the circuit must be built in such a way that this state is safe: a resistor pulls the control line of the motor to "off". A program cannot do this later. If you develop a board, ask for each output: "what happens if the chip is not there at all?"

**2. What does the device know after that?** Settings from the flash are still valid, but a running procedure is not. After a restart, a washing machine must not simply begin to spin. First look at the sensors, then decide.

**3. What if it does not help?** If the cause is still there, the device restarts, hangs, restarts, hangs. Perhaps it switches a relay each time, a thousand times per hour. So count the restarts, and give up at some point:

```c file=too-often.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { TOO_MANY = 3, GOOD_AFTER_MS = 60000 };

struct note {                                   /* in .noinit on the chip */
    unsigned int resets;                        /* in a row, without power off */
};

/* At the start. true: only do what is absolutely necessary. */
static bool safe_mode_needed(struct note *n, bool power_was_off)
{
    if (power_was_off) {
        n->resets = 0;                          /* somebody has switched it on anew */
    } else {
        n->resets++;                            /* watchdog, brown-out, crash ... */
    }
    return n->resets >= TOO_MANY;
}

/* From the main loop: if it has run well for a while, forget the past. */
static void running_well(struct note *n, uint32_t ms_since_start)
{
    if (ms_since_start >= GOOD_AFTER_MS) {
        n->resets = 0;
    }
}

int main(void)
{
    struct note n = {0};

    printf("%d ", safe_mode_needed(&n, true));          /* switched on */
    printf("%d ", safe_mode_needed(&n, false));         /* 1st reset in a row */
    printf("%d ", safe_mode_needed(&n, false));         /* 2nd */
    running_well(&n, 5000);                             /* not for long */
    printf("%d ", safe_mode_needed(&n, false));         /* 3rd: enough */
    running_well(&n, 60000);                            /* a whole minute */
    printf("%d\n", safe_mode_needed(&n, false));        /* 1st again */
    return 0;
}
```

```output for=too-often.c
0 0 0 1 0
```

In **safe mode**, the device does as little as possible: outputs off, a blinking lamp, and the serial port open, so that somebody can ask what has happened. For a heating control, it could mean: hold 15 degrees with the simplest possible rule, so that no pipe freezes.

## When the voltage drops [Core]

A complete power failure is harmless for a chip. It starts anew after that. More dangerous is the state in between: the voltage does not go away, but drops. A motor starts, a battery is nearly empty, a plug has a loose contact. This is called a **brown-out**, because lamps become only brownish then, and not dark (as in a *black-out*).

What does a chip do at 1.9 volts, if it needs at least 2.0? Nobody knows. It does not stop politely. Perhaps the flash delivers wrong instructions, and the core executes them all the same. A chip in this state can write into its own flash.

So nearly every chip has a guard for the voltage, the **brown-out reset** (BOR). If the voltage falls below a threshold, it holds the chip in the reset state until there is enough again. Often, one can choose the threshold, or it has to be switched on first, in the option bytes. Look into the manual whether it is active in your device, and at which value.

In addition, many chips have an *early warning*: an interrupt that comes already at a somewhat higher voltage than the reset. From there until the reset, only a few milliseconds are left, as long as the capacitors on the board still contain something. This is enough to switch off large consumers and to finish the last write. It is not enough to erase a page of the flash and begin a new one.

This program plays both thresholds with a voltage that drops and comes back:

```c file=voltage.c std=gnu17
#include <stdio.h>

enum { WARNING = 2900, LOW = 2400, OK = 2500 };         /* millivolts */

int main(void)
{
    static const int supply[] = {3300, 3000, 2850, 2700, 2450, 2380, 2430, 2390, 2520, 3300};
    enum { RUNNING, WARNED, RESET } state = RUNNING;

    for (size_t i = 0; i < sizeof supply / sizeof supply[0]; i++) {
        int mv = supply[i];

        printf("%zu ms: %d mV", i, mv);
        if (state != RESET && mv < LOW) {
            state = RESET;
            printf(", held in reset");
        } else if (state == RUNNING && mv < WARNING) {
            state = WARNED;
            printf(", warning: motor off, finish writing");
        } else if (state == RESET && mv >= OK) {
            state = RUNNING;
            printf(", starts anew");
        }
        printf("\n");
    }
    return 0;
}
```

```output for=voltage.c
0 ms: 3300 mV
1 ms: 3000 mV
2 ms: 2850 mV, warning: motor off, finish writing
3 ms: 2700 mV
4 ms: 2450 mV
5 ms: 2380 mV, held in reset
6 ms: 2430 mV
7 ms: 2390 mV
8 ms: 2520 mV, starts anew
9 ms: 3300 mV
```

(If the voltage comes back after the warning without a reset, the program must also notice this, and switch the motor on again. This is left out here.)

Look at 5 to 8 milliseconds. The voltage crosses 2400 several times, but the chip starts only once. The threshold for starting is 100 millivolts higher than the one for stopping. You know this *hysteresis* from the thermostat. Without it, the chip would start and stop several times while the voltage is trembling.

What must your program do? Two things:

- **Never rely on finishing something.** Every write into the flash can be the last one. How to do this so that the old value survives is in [Flash and EEPROM](17-14-flash-and-eeprom.md).
- **Check `.noinit` before using it.** After a short brown-out, the RAM may be half right. A single magic number is not enough for important data. Put a [CRC](18-11-crc.md) over them.

::: mistake The motor that restarts the computer
**What you see:** each time the pump starts, the display goes dark for a moment, and the time is wrong. The program is examined for weeks.

**Why:** there is no mistake in the program. When a motor starts, it needs up to ten times its normal current for a moment. The common supply drops, and the brown-out reset does its duty.

**How to avoid it:** first read the register with the cause of the reset. If it says "brown-out", stop searching in the code. The cure is in the circuit: a larger capacitor, a supply of its own for the motor, or a soft start with rising [PWM](17-05-pwm.md).
:::

## Needing little [Core]

The third danger is quiet: the battery is empty. In the wrap-up of [Part 17](17-99-wrap-up.md), you calculated how long it lasts. The result was: what counts is how long the chip is awake. So let it sleep as often and as deeply as possible.

Most chips have several **sleep modes**. The names are different everywhere, but the idea is always the same: the deeper the sleep, the less current, and the longer it takes to wake up. These are typical numbers for a small modern chip. (uA stands for microampere, a millionth of an ampere, and us for microsecond.)

| Mode | What goes on running | Current | Waking takes |
|---|---|---|---|
| running | everything | 5000 uA | - |
| sleep (`wfi`) | peripherals, clocks | 1500 uA | a few cycles |
| deep sleep (*stop*) | RAM is kept, slow clock for the RTC | 5 uA | about 10 us |
| *standby* | only the RTC, the RAM is lost | 1 uA | 1 ms and more, as after a reset |

On the Cortex-M, `wfi` always leads into sleep. Bit 2 (`SLEEPDEEP`) in the register `SCR` (`0xE000ED10`) decides whether it is the light one or a deep one. Everything else, such as which clocks are switched off, is set in registers of the maker.

Three things decide about success:

**1. Do not wake up for nothing.** With a tick every millisecond, the chip wakes up 1000 times per second, only to add 1. In deep sleep, SysTick does not even run. So one calculates when the next job is due, sets the alarm of the [RTC](17-06-real-time-clock.md) to it, and sleeps until then. After waking up, one adds the time that has passed to the milliseconds. This is called *tickless*:

```c file=next.c std=gnu17
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct job {
    const char *name;
    uint32_t period;
    uint32_t last;
};

/* So many ms until the first job is due. */
static uint32_t until_next(const struct job *jobs, size_t count, uint32_t now)
{
    uint32_t least = UINT32_MAX;

    for (size_t i = 0; i < count; i++) {
        uint32_t since = now - jobs[i].last;
        uint32_t left = since >= jobs[i].period ? 0 : jobs[i].period - since;

        least = left < least ? left : least;
    }
    return least;
}

int main(void)
{
    struct job jobs[] = {{"measure", 1000, 0}, {"send", 2500, 0}};
    uint32_t now = 0;
    int woken = 0;

    while (now < 5000) {
        now += until_next(jobs, 2, now);        /* sleep, and correct the clock */
        woken++;
        printf("%u:", (unsigned)now);
        for (size_t i = 0; i < 2; i++) {
            if (now - jobs[i].last >= jobs[i].period) {
                jobs[i].last += jobs[i].period;
                printf(" %s", jobs[i].name);
            }
        }
        printf("\n");
    }
    printf("woken %d times instead of 5000\n", woken);
    return 0;
}
```

```output for=next.c
1000: measure
2000: measure
2500: send
3000: measure
4000: measure
5000: measure send
woken 6 times instead of 5000
```

**2. Be fast, then sleep.** It is usually better to calculate at full speed and then sleep for longer than to calculate slowly at a low clock. Many parts of the chip need their current all the time as long as it is awake, no matter how fast it is.

**3. Switch off what is not needed.** Every running clock costs something. So does each pin that floats between 0 and 1. And often, it is not the chip at all that needs the most. A small lamp needs 5000 uA. A pull-up resistor of 10,000 ohms needs 330 uA for as long as its line is pulled down (3.3 volts divided by 10,000 ohms). A sensor without a sleep mode can be supplied over a pin, and so be switched off completely.

This calculation shows how much each step brings. The device works for 2 milliseconds every second. (The short work for the ticks is left out in the second line. So the real value is a little worse.)

```c file=battery.c std=gnu17
#include <stdio.h>

enum { CAPACITY_UAH = 1000000 };                /* 1000 mAh */

static void show(const char *name, double awake_ms, double sleep_ua, double extra_ua)
{
    double average = (awake_ms * 5000 + (1000 - awake_ms) * sleep_ua) / 1000 + extra_ua;

    printf("%-28s %7.1f uA, %6.1f days\n", name, average, CAPACITY_UAH / average / 24);
}

int main(void)
{
    show("never sleeps", 1000, 0, 0);
    show("wfi with a tick", 2, 1500, 0);
    show("deep sleep", 2, 5, 0);
    show("deep sleep, forgotten pull-up", 2, 5, 330);
    return 0;
}
```

```output for=battery.c
never sleeps                  5000.0 uA,    8.3 days
wfi with a tick               1507.0 uA,   27.6 days
deep sleep                      15.0 uA, 2779.6 days
deep sleep, forgotten pull-up   345.0 uA,  120.8 days
```

From 8 days to more than 7 years. And the last line shows how a single forgotten resistor destroys nearly all of it. So *measure* the current of the finished device. No program can tell you this number.

(At 7 years, the battery itself becomes the limit. It loses some of its charge every year, even if nobody uses it.)

::: in-firmware Watchdog and sleep
They get in each other's way. If the device sleeps for ten minutes, nobody feeds the watchdog. Some chips can stop it during sleep. With others, it goes on running, and cannot be switched off. Then the device has to wake up briefly every few seconds, only for feeding. Look this up *before* you choose the chip and promise a lifetime for the battery.

And during debugging: if you stop the program at a breakpoint, the watchdog goes on counting, and restarts the chip under your hands. There is usually a bit in the debug registers that lets it stop as well.
:::

::: wondering
**Isn't a watchdog an admission that the program is bad?** No more than a fire extinguisher is an admission that you want to start a fire. Some causes do not lie in the program at all: a disturbance from a motor, or a particle from space that flips a bit in the RAM.

**Should I switch it on during development?** Yes, as early as possible. If you only add it at the end, you find out just before the delivery that some function takes four seconds.

**Can I feed it in several places, just to be safe?** Then it becomes less safe. With each place, there are more ways of hanging in which it is still fed.
:::

## Better dogs [Deeper]

**Independent watchdog.** Ours runs with the clock of the core. If the crystal that makes this clock breaks, both stand still, and nobody barks. Good chips have a second one with a small clock of its own. It is inexact (sometimes 30 percent off), but it lives when everything else is dead. Once started, it usually cannot be stopped.

**Window watchdog.** It also resets if it is fed *too early*. So a program that hangs in a small loop that contains the feeding is noticed as well. The feeding must fall into a time window, for example between 20 and 50 milliseconds after the last one.

**External watchdog.** For dangerous machines, a separate small chip is used, which wants to see a change at a pin regularly. It works even if the main chip has burnt out, and can switch off the supply of the motor itself, without asking anybody.

**Question and answer.** The strictest form: the watchdog asks a question, for example a random number, and the program must calculate the right answer from it with the help of all its important parts. A loop that hangs cannot do this by chance. It is used in the control of engines and brakes.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-12/`.

::: exercise 1 Does it bark?
What does this program print? Each dot is a round in which the watchdog counts down by 1. At each `F`, it is fed.

```c file=ex1.c std=gnu17
#include <stdio.h>

int main(void)
{
    const char *story = "F..F...F....F.F";
    int left = 3;

    for (int i = 0; story[i] != '\0'; i++) {
        if (story[i] == 'F') {
            left = 3;
            continue;
        }
        left--;
        if (left == 0) {
            printf("reset at %d\n", i);
            left = 3;
        }
    }
    return 0;
}
```

How large must the starting value be at least, so that there is no reset?

::: hint
Count the dots between two `F`.
:::

::: solution
```output for=ex1.c
reset at 6
reset at 10
```

The longest pause has four dots. With 4, it would be 0 just at the last one. So it must be at least 5. In a real device, you would take 12 or 15: three times the longest pause that you have ever seen.
:::
:::

::: exercise 2 Everybody at their own pace
In `alive.c`, all jobs must report before the watchdog is fed. If one of the jobs comes only every 10 seconds, the watchdog would also be fed only every 10 seconds. So its time would have to be longer than that, and a hanging control would run on for too long. So here, each job has a time limit of its own. Complete `all_alive`: it returns `true` if each job has reported within its limit. (Exactly at the limit is still all right.)

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct life {
    const char *name;
    uint32_t limit;                             /* ms */
    uint32_t last;                              /* reported at this time */
};

static bool all_alive(const struct life *jobs, int count, uint32_t now)
{
    /* TODO */
    (void)jobs;
    (void)count;
    (void)now;
    return true;
}

int main(void)
{
    struct life jobs[] = {{"control", 50, 0u - 20}, {"radio", 10000, 0u - 9000}};

    printf("%d", all_alive(jobs, 2, 0u - 10));
    printf("%d", all_alive(jobs, 2, 30));
    printf("%d", all_alive(jobs, 2, 31));
    jobs[0].last = 900;
    printf("%d", all_alive(jobs, 2, 940));
    jobs[0].last = 1000;
    printf("%d\n", all_alive(jobs, 2, 1001));
    return 0;
}
```

::: hint
Compare the difference `now - last` with the limit. It is right across the overflow.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct life {
    const char *name;
    uint32_t limit;                             /* ms */
    uint32_t last;                              /* reported at this time */
};

static bool all_alive(const struct life *jobs, int count, uint32_t now)
{
    for (int i = 0; i < count; i++) {
        if (now - jobs[i].last > jobs[i].limit) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    struct life jobs[] = {{"control", 50, 0u - 20}, {"radio", 10000, 0u - 9000}};

    printf("%d", all_alive(jobs, 2, 0u - 10));
    printf("%d", all_alive(jobs, 2, 30));
    printf("%d", all_alive(jobs, 2, 31));
    jobs[0].last = 900;
    printf("%d", all_alive(jobs, 2, 940));
    jobs[0].last = 1000;
    printf("%d\n", all_alive(jobs, 2, 1001));
    return 0;
}
```

```output for=ex2.c
11010
```

At the start of the device, `last` of all jobs must be set to the present time. Otherwise, somebody is dead before they had a chance to live.
:::
:::

::: exercise 3 The stone on the pedal
In this simulation, `tick` is the timer interrupt, and `main_round` the main loop, which hangs from round 50 on. The watchdog should notice it at 79 ms, but the program prints `never noticed`. Repair it by moving one line.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

enum { LIMIT = 30 };

static int food = LIMIT;

static void feed(void)
{
    food = LIMIT;
}

static void tick(void)
{
    feed();
    food--;
}

static bool main_round(int ms)
{
    if (ms >= 50) {
        return false;                           /* hangs, does not get further */
    }
    return true;
}

int main(void)
{
    for (int ms = 0; ms < 1000; ms++) {
        main_round(ms);
        tick();
        if (food == 0) {
            printf("noticed at %d ms\n", ms + 1);
            return 0;
        }
    }
    printf("never noticed\n");
    return 0;
}
```

::: hint
Which function no longer gets to its end when the main loop hangs?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { LIMIT = 30 };

static int food = LIMIT;

static void feed(void)
{
    food = LIMIT;
}

static void tick(void)
{
    food--;
}

static bool main_round(int ms)
{
    if (ms >= 50) {
        return false;                           /* hangs, does not get further */
    }
    feed();
    return true;
}

int main(void)
{
    for (int ms = 0; ms < 1000; ms++) {
        main_round(ms);
        tick();
        if (food == 0) {
            printf("noticed at %d ms\n", ms + 1);
            return 0;
        }
    }
    printf("never noticed\n");
    return 0;
}
```

```output for=ex3.c
noticed at 79 ms
```

Feeding belongs at the *end* of the round. If it stood in front of the `if`, it would still be called.
:::
:::

::: exercise 4 The diary of a device
Write `ex4.c`, which evaluates a log. Each line of standard input is `TIME CAUSE`: the time in seconds since the installation (0 to 1,000,000,000, in rising order), and why the device started: `power`, `brownout`, `watchdog` or `software`. It is running from this moment until the next start.

Print, in this order:

- for each of the four causes that appears, in the order `power`, `brownout`, `watchdog`, `software`: `watchdog 3 times`. (Also `1 times`.)
- `longest run 86400 s`: the longest time between two starts that follow each other. With only one start: `longest run unknown`.
- `RESTART LOOP at 1200` if there are three starts by `watchdog` in a row (with no other cause in between) within 60 seconds, so if the third one is at most 60 seconds after the first one. TIME is the one of the third start. Only the first such place counts. The exit status is then 1, otherwise 0.

A wrong line, or a TIME smaller than the one before: `line N: wrong` on stderr and exit status 2. Without any line: `no starts` and 0.

::: hint
For the loop, it is enough to remember the times of the last two starts by `watchdog`. If another cause comes, forget them.
:::

::: solution
```c file=ex4.c std=gnu17 input="0 power\n86400 watchdog\n90000 brownout\n90010 watchdog\n90030 watchdog\n90055 watchdog\n90090 watchdog\n" exit=1
#include <stdio.h>
#include <string.h>

enum { CAUSES = 4, WATCHDOG = 2, WINDOW = 60 };

static const char *const names[CAUSES] = {"power", "brownout", "watchdog", "software"};

static int cause_of(const char *name)
{
    for (int i = 0; i < CAUSES; i++) {
        if (strcmp(names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

int main(void)
{
    int counts[CAUSES] = {0};
    char line[100];
    int number = 0;
    long before = 0;
    long longest = -1;
    long recent[2] = {-1, -1};                  /* the last two by the watchdog */
    long loop = -1;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[12] = "";
        char rest[2] = "";
        long time = 0;
        int cause = -1;

        if (sscanf(line, "%ld %11s %1s", &time, name, rest) == 2) {
            cause = cause_of(name);
        }
        if (cause == -1 || time < before || time > 1000000000) {
            fprintf(stderr, "line %d: wrong\n", number + 1);
            return 2;
        }
        counts[cause]++;
        if (number > 0 && time - before > longest) {
            longest = time - before;
        }
        if (cause != WATCHDOG) {
            recent[0] = recent[1] = -1;
        } else {
            if (loop == -1 && recent[0] != -1 && time - recent[0] <= WINDOW) {
                loop = time;
            }
            recent[0] = recent[1];
            recent[1] = time;
        }
        before = time;
        number++;
    }
    if (number == 0) {
        printf("no starts\n");
        return 0;
    }
    for (int i = 0; i < CAUSES; i++) {
        if (counts[i] > 0) {
            printf("%s %d times\n", names[i], counts[i]);
        }
    }
    if (longest == -1) {
        printf("longest run unknown\n");
    } else {
        printf("longest run %ld s\n", longest);
    }
    if (loop != -1) {
        printf("RESTART LOOP at %ld\n", loop);
        return 1;
    }
    return 0;
}
```

```output for=ex4.c stream=stdout
power 1 times
brownout 1 times
watchdog 5 times
longest run 86400 s
RESTART LOOP at 90055
```

```output for=ex4.c stream=stdout input="5 power\n" exit=0
power 1 times
longest run unknown
```

```output for=ex4.c input="5 power\n4 power\n" exit=2
5 power
4 power
line 2: wrong
```

If many devices send such a diary home, one can see things that never appear in the laboratory: "all brown-outs are in the same building", or "the watchdog comes only since version 14".
:::
:::

::: challenge 5 Which sleep for which pause?
A deep sleep needs less current, but waking up takes time, and in this time, the chip needs the full current without doing anything useful. So for short pauses, a light sleep can be better.

Write `ex5.c`. `./ex5 RUN_UA` gets the current while running, in microamperes. Standard input contains lines of two kinds. First the modes, then the pauses:

- `mode NAME UA WAKE_US`: the current in this mode, and the time for waking up in microseconds
- `pause US`: a pause of this length

For each pause, find the mode that needs the least *charge*. This is current times time, so what is taken out of the battery. For a pause, it is: `(US - WAKE_US) * UA + WAKE_US * RUN_UA`. A mode is only possible if WAKE_US is at most US. Staying awake (`run`) is always possible: `US * RUN_UA`. If two are equal, take the one that comes first, beginning with `run`.

Print for each pause: `pause 100: sleep, 30% of running`, the charge relative to staying awake, rounded to the nearest whole percent.

RUN_UA from 1 to 1,000,000, UA from 0 to 1,000,000, WAKE_US from 0 to 1,000,000, US from 1 to 1,000,000,000. NAME has at most 15 characters, at most 10 modes. Wrong use: `Usage: ex5 RUN_UA` on stderr and exit status 2. A wrong line, a `mode` after a `pause`, or too many modes: `line N: wrong` on stderr and 2.

::: hint
Calculate with `double`. The largest charge is 10 to the power of 15, and a `double` still represents this exactly.
:::

::: solution
```c file=ex5.c std=gnu17 args="5000" input="mode sleep 1500 1\nmode stop 5 10\nmode standby 1 2000\npause 5\npause 12\npause 100\npause 1000000\npause 1000000000\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MODES = 10, NAME = 16 };

struct mode {
    char name[NAME];
    long ua;
    long wake_us;
};

int main(int argc, char *argv[])
{
    struct mode modes[MODES];
    char *end = NULL;
    long run = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    char line[100];
    int count = 0;
    int number = 0;
    bool pauses = false;

    if (argc != 2 || end == argv[1] || *end != '\0' || run < 1 || run > 1000000) {
        fprintf(stderr, "Usage: ex5 RUN_UA\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        struct mode m = {0};
        char rest[2] = "";
        long us = 0;

        number++;
        if (sscanf(line, "mode %15s %ld %ld %1s", m.name, &m.ua, &m.wake_us, rest) == 3
            && !pauses && count < MODES && m.ua >= 0 && m.ua <= 1000000 && m.wake_us >= 0
            && m.wake_us <= 1000000) {
            modes[count] = m;
            count++;
            continue;
        }
        if (sscanf(line, "pause %ld %1s", &us, rest) != 1 || us < 1 || us > 1000000000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        pauses = true;

        const char *best = "run";
        double running = (double)us * (double)run;
        double least = running;

        for (int i = 0; i < count; i++) {
            double charge = (double)(us - modes[i].wake_us) * (double)modes[i].ua
                            + (double)modes[i].wake_us * (double)run;

            if (modes[i].wake_us <= us && charge < least) {
                least = charge;
                best = modes[i].name;
            }
        }
        printf("pause %ld: %s, %.0f%% of running\n", us, best, least / running * 100);
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
pause 5: sleep, 44% of running
pause 12: sleep, 36% of running
pause 100: stop, 10% of running
pause 1000000: stop, 0% of running
pause 1000000000: standby, 0% of running
```

```output for=ex5.c stream=stdout args="100" input="pause 5\n" exit=0
pause 5: run, 100% of running
```

```output for=ex5.c args="100" input="pause 5\nmode a 1 1\n" exit=2
pause 5
pause 5: run, 100% of running
mode a 1 1
line 2: wrong
```

Look at the last two pauses. Even for a second, `stop` is better than the deepest mode: starting anew costs more than the difference of 4 microamperes saves. `standby` begins to pay off only from about 2.5 seconds on. (Calculate it: waking up costs 2000 x 5000 = 10,000,000, and each microsecond saves 4.) And with `standby`, all variables are lost.
:::
:::

## Quiz [Core]

```quiz
Q: Where should the watchdog be fed?
- [ ] in the timer interrupt, then it is never forgotten :: The timer also runs when `main` hangs.
- [ ] in every long function :: Then a hanging program may still be feeding it.
- [x] at one place in the main loop, when all important jobs have reported :: Yes.
why: Feeding must prove that the work is being done.

Q: The device restarts every two seconds because of the watchdog. What is missing?
- [x] counting the restarts, and a safe mode :: Yes. After a few times, it should do only the most necessary things.
- [ ] a longer time for the watchdog :: Then it restarts every four seconds.
- [ ] a second watchdog :: It would not change anything about the cause.
why: A reset is a chance, not a cure.

Q: What is dangerous about a brown-out?
- [ ] The chip switches off :: This would be harmless.
- [x] The chip goes on running, but calculates or writes wrongly :: Yes. That is why it is held in reset below a threshold.
- [ ] The clock becomes faster :: Nobody can say what happens. That is the problem.
why: "A little too little" is worse than "nothing".

Q: A device wakes up 1000 times per second to count a tick. What helps?
- [ ] a slower clock for the core :: It still wakes up just as often, and stays awake for longer.
- [ ] a larger battery :: This only shifts the problem.
- [x] calculate when the next job is due, and sleep until then :: Yes. This is called tickless.
why: Do not wake up for nothing.

Q: The pump starts, and the display restarts. What do you look at first?
- [ ] the driver of the display :: It is only the victim.
- [x] the register with the cause of the reset :: Yes. If it says brown-out, the cause is in the supply.
- [ ] the priorities of the interrupts :: They do not cause a restart.
why: The cause register saves days of searching.
```

::: summary
- A watchdog restarts the chip if it is not fed in time. Feed it at one place, when all important jobs have reported their success.
- After the restart: read the cause, write it down, and go into a safe mode after several in a row.
- During a reset, nobody drives the pins. The circuit must be safe then.
- Brown-out: too little voltage is worse than none. Switch on the brown-out reset, and use the early warning.
- Sleep as deeply as the pause allows. Do not wake up for nothing. Switch off everything that is not needed, and measure.

| Danger | Guard | Your part |
|---|---|---|
| program hangs | watchdog | feed honestly, note the cause |
| voltage drops | brown-out reset | never rely on finishing a write |
| battery empty | sleep modes | be fast, sleep long, measure |
| restarts for ever | counter in `.noinit` | safe mode |
:::

The watchdog says *that* something went wrong. In a crash, the core knows much more: which instruction it was, which address, and who had called. All of this lies on the stack at this moment. One only has to be able to read it: [Decoding a HardFault](18-13-decoding-a-hardfault.md).
