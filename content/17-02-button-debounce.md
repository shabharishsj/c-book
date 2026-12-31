# Button debounce

Jack Ganssle, an engineer who has written about embedded systems for decades, wanted to know what really happens when somebody presses a button. It was known that the metal contact does not close once, but springs back and touches again several times before it is quiet. Everybody said that this takes a few milliseconds. But hardly anybody had measured it. So he collected 18 different switches, old ones and new ones, cheap and expensive. He pressed each of them many times, and recorded with a measuring device how long the wire was restless.

With most of these switches, it was indeed a few milliseconds. But one of them, a nice red button, stood out. When it was pressed, everything was calm. When it was *released*, it needed up to 157 milliseconds until the wire was quiet, almost a sixth of a second. During this time, the contact opened and closed again and again.

A program that looks at such a button 1000 times per second sees many presses where there was only one. So in this chapter, we do two things: we build a button that bounces, and then a function that is not impressed by it.

::: goals
- Explain what bouncing is, and why it confuses a program, although a lamp does not mind
- Write a debouncer that depends on time, and test it with a bouncing button
- Turn a state ("is down") into an event ("was pressed just now")
- Recognise long presses
- Say why an interrupt at a button pin is usually the wrong tool
:::

## One press, many edges [Core]

A button is a springy piece of metal that touches another one. When they meet, it springs back a little, touches again, springs back again, like a ball on the floor. This is called **bouncing**. It takes some milliseconds. For a person, this is nothing. For a chip with 25 million clock cycles per second, it is an eternity.

```timeline alt="The wire of a button with a pull-up. At first it is high. Then the button bounces: low, high, low, high, low. After that it is low for a long time. On release it bounces again."
unit: ms
high | 0-5 released, 7-9 up, 11-13 up, 27-29 up, 31-38 released
low | 5-7 down, 9-11 down, 13-27 pressed, 29-31 down
```

We need such a button for our tests. Its behaviour is written down as a text, one character for each millisecond: `1` for high (released, because of the pull-up), and `0` for low (pressed). Here, a naive program counts how many times the button was pressed. It compares each value with the one before:

```c file=naive.c std=gnu17
#include <stdio.h>

int main(void)
{
    const char *wire = "11110100101000000000000000000001011011111111111";
    char before = '1';
    int presses = 0;

    for (const char *now = wire; *now != '\0'; now++) {
        if (before == '1' && *now == '0') {     /* high, then low: pressed */
            presses++;
        }
        before = *now;
    }
    printf("pressed %d times\n", presses);
    return 0;
}
```

```output for=naive.c predict
pressed 6 times
```

The button was pressed once. The change from high to low is called a **falling edge**, and the one from low to high a **rising edge**. The program has counted the falling edges correctly. It is only that falling edges and presses are not the same thing.

If the button switches a lamp directly, nobody notices any of this. The lamp flickers for a few milliseconds. But if a program counts, or inverts something at each press, one press becomes six.

## Wait until it is quiet [Core]

The solution is called **debouncing**: believe a new level only when it has not changed for a certain time. Every change starts the time anew.

```flow alt="Read the wire every millisecond. Is it the same as the accepted level? Then set the counter to 0. Otherwise count up. Has it been different for 20 in a row? Then accept the new level. If not, wait."
Read the wire, once per millisecond -> Different from the accepted level?
Different from the accepted level? -no-> Counter to 0
Different from the accepted level? -yes-> Counter + 1. Is it 20 now?
Counter + 1. Is it 20 now? -no-> Wait for the next millisecond
Counter + 1. Is it 20 now? -yes-> Accept the new level [good]
```

::: mental-model The cautious receptionist
At the entrance, a receptionist notes who is in the building. Somebody comes in, goes out again, comes in, looks for their keys outside, comes in. The receptionist does not write anything down as long as this goes on. Only when the person has been inside for a while without a break, they write: "is here."

**Where this breaks down:** a receptionist recognises the person. The function only sees high and low. If somebody really presses twice very quickly, within the waiting time, it takes this for bouncing, too.
:::

Here is the module. It knows nothing about pins and nothing about time. Somebody has to call it once per millisecond, and tell it what is at the wire:

```c file=button.h
#ifndef BUTTON_H
#define BUTTON_H

#include <stdbool.h>

enum { BUTTON_QUIET = 20 };             /* so many ms without a change */

enum button_event { BUTTON_NOTHING, BUTTON_PRESSED, BUTTON_RELEASED };

/* One for each button. Begin with {0}: it is released. */
struct button {
    bool down;                          /* what we believe */
    int different;                      /* for so long, the wire has said otherwise */
};

/* Call it once per millisecond. raw: is the button down at this moment? */
enum button_event button_update(struct button *b, bool raw);

#endif
```

```c file=button.c std=gnu17 part
#include "button.h"

enum button_event button_update(struct button *b, bool raw)
{
    if (raw == b->down) {
        b->different = 0;                       /* all as before */
        return BUTTON_NOTHING;
    }
    b->different++;
    if (b->different < BUTTON_QUIET) {
        return BUTTON_NOTHING;                  /* perhaps it only bounces */
    }
    b->down = raw;
    b->different = 0;
    return raw ? BUTTON_PRESSED : BUTTON_RELEASED;
}
```

```c file=calm.c std=gnu17 with="button.c"
#include <stdio.h>
#include "button.h"

int main(void)
{
    const char *wire = "111101001010000000000000000000000000000000"
                       "010110111111111111111111111111111";
    struct button b = {0};

    for (int ms = 0; wire[ms] != '\0'; ms++) {
        switch (button_update(&b, wire[ms] == '0')) {
        case BUTTON_PRESSED:
            printf("%d ms: pressed\n", ms);
            break;
        case BUTTON_RELEASED:
            printf("%d ms: released\n", ms);
            break;
        case BUTTON_NOTHING:
            break;
        }
    }
    return 0;
}
```

```output for=calm.c
30 ms: pressed
67 ms: released
```

One press, one release. Follow the beginning by hand. The first character is number 0. At millisecond 4, there is a `0`, but at 5, a `1` comes again. So the counter goes back to 0. Only from 11 on does the wire remain at `0`. The twentieth one in a row comes at 30. There, the function believes it.

The price is a delay: the finger came at 4, and we find out about it at 30. These 26 milliseconds are made up of the bouncing and the 20 milliseconds of quiet. Nobody notices this. Only from about 100 milliseconds on do people begin to feel that a device is slow.

### Which time is the right one?

| Time | Result |
|---|---|
| 1 to 5 ms | too short for many buttons |
| 10 to 30 ms | good for most of them |
| 50 ms | safe, also for old ones, and still not noticeable |
| over 100 ms | feels slow, and quick double presses get lost |

Measure *your* button if you can, also after a year in dust and cold. Buttons bounce more when they get old. The red one from the beginning would need more than 157 milliseconds. For this one, there is only one good piece of advice: take a different button.

## State and event [Core]

Notice what `button_update` returns: an *event*. It comes exactly once for each press. `b.down`, on the other hand, is a *state*. It lasts as long as the finger does. Next to bouncing, confusing these two is the most frequent mistake with buttons:

```c
if (b.down) {
    target++;                           /* BROKEN - do not copy */
}
```

::: mistake Thirty degrees at once
**What you see:** you press "warmer" briefly, and the target jumps from 20 to 30 degrees, the maximum.

**Why:** a short press lasts about 100 milliseconds. The main loop comes by many times during this time, and adds one each time.

**How to avoid it:** use the event for everything that should happen *once*. Use the state for everything that should last *as long as* the button is down, such as a motor that moves a blind.
:::

With both together, one can do more. A **long press**, for example: the event says when it has begun, and the state says that it is still going on. Many devices use it for "switch off", because nobody does this by accident:

```c file=long.c std=gnu17 with="button.c"
#include <stdio.h>
#include "button.h"

enum { LONG = 1000 };                           /* ms */

struct press {
    struct button button;
    int held;                                   /* ms since "pressed" */
};

/* Called once per millisecond. */
static void update(struct press *p, bool raw, int now)
{
    switch (button_update(&p->button, raw)) {
    case BUTTON_PRESSED:
        p->held = 0;
        break;
    case BUTTON_RELEASED:
        if (p->held < LONG) {
            printf("%d ms: short press\n", now);
        }
        break;
    case BUTTON_NOTHING:
        if (p->button.down) {
            p->held++;
            if (p->held == LONG) {              /* exactly once */
                printf("%d ms: long press\n", now);
            }
        }
        break;
    }
}

int main(void)
{
    struct press p = {0};

    for (int ms = 0; ms < 3000; ms++) {
        bool raw = (ms >= 100 && ms < 250) || (ms >= 500 && ms < 2000);

        update(&p, raw, ms);
    }
    return 0;
}
```

```output for=long.c
269 ms: short press
1519 ms: long press
```

The long press is reported while the finger is still on the button. So the user feels at once that it has worked. The short one can only be reported when the button is released, because before, it could still become a long one.

```quiz
Q: A button is to switch the light on and off alternately. What do you use?
- [x] the event "pressed", and invert the lamp at each one :: Yes. Exactly once per press.
- [ ] the state "down", and invert the lamp while it lasts :: Then it would flicker as long as the finger is there.
- [ ] each falling edge of the wire :: With bouncing, there are several for one press.
why: "Once" needs an event, "as long as" needs a state.
```

## Who calls it every millisecond? [Core]

There are two good places. Either the SysTick handler calls `button_update`, and leaves the event as a flag for `main`. Or `main` does it itself whenever the millisecond counter has moved on, as in [Interrupt basics](16-13-interrupt-basics.md). The second way is simpler, because then only the millisecond counter is shared with the handler, and not the button and its events.

It is not important that it is *exactly* one millisecond. That is why some people call the function only every 5 or 10 milliseconds, and then with a smaller number: 4 in a row at 5 milliseconds are also about 20 milliseconds.

With a real pin, the call looks like this, for a button to ground with a pull-up: `button_update(&b, !gpio_read(port, BUTTON))`.

Here, the module runs on the chip. We have no finger for QEMU, so a table plays the wire. The time comes from the real SysTick:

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

```c file=chip.c part
#include "button.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

/* From this moment on (in ms), the wire has the other level. */
static const uint16_t changes[] = {50, 52, 53, 57, 58, 200, 203, 204};

static bool raw_at(uint32_t ms)
{
    bool down = false;

    for (unsigned int i = 0; i < sizeof changes / sizeof changes[0]; i++) {
        if (ms >= changes[i]) {
            down = !down;
        }
    }
    return down;
}

int main(void)
{
    struct button button = {0};
    uint32_t last = 0;

    systick_start(1000);
    while (last < 300) {
        if (ticks == last) {
            continue;                           /* here, one could sleep */
        }
        last++;

        enum button_event e = button_update(&button, raw_at(last));

        if (e == BUTTON_PRESSED) {
            say_number("pressed at", last);
        } else if (e == BUTTON_RELEASED) {
            say_number("released at", last);
        }
    }
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build chip.c button.c -o button.elf
$ board -kernel button.elf
pressed at 77
released at 223
```

The table contains eight changes, and out come two events. `button.c` is the same file as on the PC. (With `last++`, our simulation catches up with every millisecond, even if `say_number` has taken longer. With a real pin, write `last = ticks;` instead. Otherwise, after a delay, the function would be called several times within one moment, and would believe that this was a long quiet phase.)

::: mistake The interrupt at the button
**What you see:** somebody lets the pin trigger an interrupt at each falling edge. With one press, the handler runs six times. "So I wait 20 milliseconds in the handler", they think. After that, the clock of the device goes slow: it counts milliseconds with SysTick, and during the waiting, most ticks are lost.

**Why:** the bouncing delivers many edges, and each one is an interrupt. And waiting in a handler stops everything else, as you know from [Interrupt basics](16-13-interrupt-basics.md).

**How to avoid it:** ask regularly. A finger is slow. Once per 5 milliseconds is quick enough for every human being. An interrupt at a button pin is useful for only one purpose: waking the device from a deep sleep. After waking up, one asks regularly again.
:::

::: tip The capacitor
One can also calm a button with hardware: a resistor and a small *capacitor*. A capacitor is a component that stores a little electricity. So it bridges the short breaks, as a water tank on the roof bridges a short break in the supply. This costs a few cents per device, and the program becomes simpler. For ten devices, take the capacitor. For a million, take the software, because it costs nothing per device.
:::

::: in-firmware Not only buttons
Everything that comes from a mechanical contact bounces: relays, door contacts, the float in a water tank, plugs that somebody is just pushing in. Signals from other chips do not bounce. But a long cable acts like an antenna. When a motor is switched on nearby, there can be a short wrong level on it. Then the same function helps, with a shorter time.
:::

::: wondering
**Why does it not matter which level I see while it is bouncing?** Because `button_update` does not believe any of them. Only the last long quiet phase counts.

**Can I not simply ignore everything for 20 ms after the first edge?** This also works, and the reaction comes at once, without a delay. The disadvantage: a single short disturbance on the wire counts as a press. This is exercise 5.
:::

## Eight buttons at once [Deeper]

For each button, `struct button` needs a few bytes and a call. There is a well-known trick with which one can debounce 8 or 32 buttons with a few bit operations, all at the same time.

The idea: each button gets a counter with only 2 bits. But these two bits do not stand next to each other. The *lower* bits of all eight counters are in the variable `count0`, and the *upper* bits of all eight are in `count1`. So bit 5 of both variables together is the counter of button 5. A bit operation on the whole variable then changes all eight counters at once.

The counters count down: 3, 2, 1, 0, and then to 3 again. As long as a button is as we believe, its counter is held at 3 (both bits 1). If it is different, the counter goes down by one at each call. After the fourth time in a row, it is at 3 again. This is the sign to accept the new level.

Here, 1 means pressed, for the raw values as well:

```c file=vertical.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static uint8_t state;                   /* believed: 1 is down */
static uint8_t count0 = 0xFF;           /* the lower bits of eight counters */
static uint8_t count1 = 0xFF;           /* the upper bits */

/* Returns the buttons that have just been pressed. 4 equal values are needed. */
static uint8_t update(uint8_t raw)
{
    uint8_t different = state ^ raw;

    count0 = (uint8_t)~(count0 & different);
    count1 = count0 ^ (count1 & different);
    different &= count0 & count1;               /* the counter has run over */
    state ^= different;
    return state & different;
}

int main(void)
{
    const uint8_t wire[] = {0x01, 0x81, 0x01, 0x81, 0x81, 0x81, 0x81, 0x80, 0x80};

    for (unsigned int i = 0; i < sizeof wire; i++) {
        uint8_t pressed = update(wire[i]);

        printf("%u: raw %02X, pressed %02X, state %02X\n", i, (unsigned)wire[i],
               (unsigned)pressed, (unsigned)state);
    }
    return 0;
}
```

```output for=vertical.c
0: raw 01, pressed 00, state 00
1: raw 81, pressed 00, state 00
2: raw 01, pressed 00, state 00
3: raw 81, pressed 01, state 01
4: raw 81, pressed 00, state 01
5: raw 81, pressed 00, state 01
6: raw 81, pressed 80, state 81
7: raw 80, pressed 00, state 81
8: raw 80, pressed 00, state 81
```

Button 0 (bit 0) is pressed from the first value on, and is accepted at the fourth one. Button 7 bounces once, so it takes longer. Each bit goes its own way, although there is no loop over the buttons.

If you want to check the two lines with `count0` and `count1`, take a single button that is different four times. `count0` changes 1, 0, 1, 0, 1, and `count1` changes 1, 1, 0, 0, 1. Read together, this is 3, 2, 1, 0, 3. And `state & different` contains the bits that have just changed *and* are 1 now, so the buttons that have just been pressed.

## Exercises [Core]

Save your answers in `my-work/17-02/`. The files `button.h` and `button.c` are in `code/17-02-button-debounce/`.

::: exercise 1 With a shorter time
Here, `QUIET` is only 3. When does this program report something? Write it down first.

```c file=ex1.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { QUIET = 3 };

int main(void)
{
    const char *wire = "110010000110011111";
    bool down = false;
    int different = 0;

    for (int ms = 0; wire[ms] != '\0'; ms++) {
        bool raw = wire[ms] == '0';

        different = raw == down ? 0 : different + 1;
        if (different == QUIET) {
            down = raw;
            different = 0;
            printf("%d: %s\n", ms, down ? "pressed" : "released");
        }
    }
    return 0;
}
```

And what would it print with `QUIET = 1`?

::: hint
Number the characters from 0 on. Look for the first three equal ones in a row that are different from the accepted level.
:::

::: solution
```output for=ex1.c
7: pressed
15: released
```

The zeros at 2 and 3 are only two. From 5 on, there are four, so the third one is at 7. The two ones at 9 and 10 do not suffice for "released", but those from 13 on do.

With `QUIET = 1`, every change counts: 2 pressed, 4 released, 5 pressed, 9 released, 11 pressed, 13 released. This is the naive program.
:::
:::

::: exercise 2 Up and down
Complete `buttons_round`. There are two buttons, "warmer" and "colder". Each *press* changes the target by 5 tenths of a degree, within 50 to 300. If both are held down at the same time, nothing should change: when one is pressed while the other one is down, this press does not count.

```c file=ex2-start.c std=gnu17 starter with="button.c"
#include <stdio.h>
#include "button.h"

enum { STEP = 5, LEAST = 50, MOST = 300 };

struct panel {
    struct button warmer;
    struct button colder;
    int target;
};

/* Called once per millisecond. */
static void buttons_round(struct panel *p, bool raw_warmer, bool raw_colder)
{
    /* TODO */
    (void)p;
    (void)raw_warmer;
    (void)raw_colder;
}

static void hold(struct panel *p, bool warmer, bool colder, int ms)
{
    for (int i = 0; i < ms; i++) {
        buttons_round(p, warmer, colder);
    }
}

int main(void)
{
    struct panel p = {.target = 290};

    for (int i = 0; i < 3; i++) {
        hold(&p, true, false, 100);
        hold(&p, false, false, 100);
        printf("%d\n", p.target);
    }
    hold(&p, false, true, 100);
    printf("%d\n", p.target);
    hold(&p, true, true, 100);
    hold(&p, false, false, 100);
    printf("%d\n", p.target);
    return 0;
}
```

::: hint
Call `button_update` for *both* buttons first, and store both events. `down` of the other button then already has its new value.
:::

::: solution
```c file=ex2.c std=gnu17 with="button.c"
#include <stdio.h>
#include "button.h"

enum { STEP = 5, LEAST = 50, MOST = 300 };

struct panel {
    struct button warmer;
    struct button colder;
    int target;
};

/* Called once per millisecond. */
static void buttons_round(struct panel *p, bool raw_warmer, bool raw_colder)
{
    enum button_event warmer = button_update(&p->warmer, raw_warmer);
    enum button_event colder = button_update(&p->colder, raw_colder);

    if (warmer == BUTTON_PRESSED && !p->colder.down && p->target + STEP <= MOST) {
        p->target += STEP;
    }
    if (colder == BUTTON_PRESSED && !p->warmer.down && p->target - STEP >= LEAST) {
        p->target -= STEP;
    }
}

static void hold(struct panel *p, bool warmer, bool colder, int ms)
{
    for (int i = 0; i < ms; i++) {
        buttons_round(p, warmer, colder);
    }
}

int main(void)
{
    struct panel p = {.target = 290};

    for (int i = 0; i < 3; i++) {
        hold(&p, true, false, 100);
        hold(&p, false, false, 100);
        printf("%d\n", p.target);
    }
    hold(&p, false, true, 100);
    printf("%d\n", p.target);
    hold(&p, true, true, 100);
    hold(&p, false, false, 100);
    printf("%d\n", p.target);
    return 0;
}
```

```output for=ex2.c
295
300
300
295
295
```

A trap would be `if (button_update(...) == ... && button_update(...) == ...)`. Because of the short circuit of `&&`, the second button would often not be asked at all.
:::
:::

::: exercise 3 It never lets go
This version reports "pressed", but never "released", and a second press is not reported either. Repair `update` without changing `main`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

enum { QUIET = 4 };

static bool down;
static int count;

/* 1: pressed just now. -1: released just now. 0: nothing. */
static int update(bool raw)
{
    if (raw) {
        count++;
        if (count == QUIET) {
            down = true;
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    const char *wire = "1100000001111111000010000011111";

    for (int ms = 0; wire[ms] != '\0'; ms++) {
        int event = update(wire[ms] == '0');

        if (event != 0) {
            printf("%d: %s\n", ms, event == 1 ? "pressed" : "released");
        }
    }
    printf("at the end: %s\n", down ? "down" : "up");
    return 0;
}
```

::: hint
What must be counted is not "low", but "different from what we believe".
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { QUIET = 4 };

static bool down;
static int count;

/* 1: pressed just now. -1: released just now. 0: nothing. */
static int update(bool raw)
{
    if (raw == down) {
        count = 0;
        return 0;
    }
    count++;
    if (count < QUIET) {
        return 0;
    }
    down = raw;
    count = 0;
    return down ? 1 : -1;
}

int main(void)
{
    const char *wire = "1100000001111111000010000011111";

    for (int ms = 0; wire[ms] != '\0'; ms++) {
        int event = update(wire[ms] == '0');

        if (event != 0) {
            printf("%d: %s\n", ms, event == 1 ? "pressed" : "released");
        }
    }
    printf("at the end: %s\n", down ? "down" : "up");
    return 0;
}
```

```output for=ex3.c
5: pressed
12: released
19: pressed
29: released
at the end: up
```

The old version had a second mistake: its counter never went back to 0 while bouncing. So it added up short contacts until there were four.
:::
:::

::: exercise 4 How long does it bounce?
Before you choose a time, you want to measure. Write `ex4.c`. It reads recordings of a wire from standard input, one per line, as a text of `0` and `1`, one character per millisecond, at most 200.

An *edge* is a place at which a character is different from the one before it. (The first character of a line is never an edge.) Edges that are less than 50 characters apart belong to the same bounce. The length of a bounce is the distance from its first to its last edge.

For each line, print the number of all edges in it, and the length of the longest bounce: `edges 9, longest bounce 6 ms`. At the end, over all lines: `recommended: N ms`, namely the longest bounce plus half of it, rounded up, but at least 10. A line without any edge has 0 edges and bounce 0. At the first line that is empty, too long or contains other characters, it stops: `line N: wrong` on stderr and exit status 2.

::: hint
Remember the place of the first and the last change of the present group. If the next change comes 50 or more later, a new group begins.
:::

::: hint
The longest bounce plus half of it, rounded up: `longest + (longest + 1) / 2`.
:::

::: solution
```c file=ex4.c std=gnu17 input="1111010010100000000000000000000000000000000000000000000000000000000000000000000010110111111\n111100000000\n11111\n"
#include <stdio.h>
#include <string.h>

enum { LINE = 210, GAP = 50, LEAST = 10 };

struct result {
    int edges;
    int longest;
};

static struct result measure(const char *wire)
{
    struct result r = {0};
    int first = 0;
    int last = 0;

    for (int i = 1; wire[i] != '\0'; i++) {
        if (wire[i] == wire[i - 1]) {
            continue;
        }
        if (r.edges == 0 || i - last >= GAP) {
            first = i;                          /* a new group */
        }
        last = i;
        r.edges++;
        if (last - first > r.longest) {
            r.longest = last - first;
        }
    }
    return r;
}

int main(void)
{
    char line[LINE];
    int number = 0;
    int longest = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        number++;
        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0' || line[strspn(line, "01")] != '\0' || strlen(line) > 200) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        struct result r = measure(line);

        printf("edges %d, longest bounce %d ms\n", r.edges, r.longest);
        if (r.longest > longest) {
            longest = r.longest;
        }
    }
    longest += (longest + 1) / 2;
    printf("recommended: %d ms\n", longest < LEAST ? LEAST : longest);
    return 0;
}
```

```output for=ex4.c stream=stdout
edges 12, longest bounce 7 ms
edges 1, longest bounce 0 ms
edges 0, longest bounce 0 ms
recommended: 11 ms
```

```output for=ex4.c input="10x\n" exit=2
10x
line 1: wrong
```

With a real button, one would record a few hundred presses, and not three. And one would do it with an old one from a used device as well.
:::
:::

::: challenge 5 At once, and still calm
For a game, 20 milliseconds of delay are too many. Write `ex5.c` with a debouncer that reports a change *immediately*, and then ignores everything for LOCK milliseconds. `./ex5 LOCK` reads one recording (a line as in exercise 4) from standard input, and prints one line for each event:

`4 pressed` or `43 released`

When the lock ends, and the wire has a different level from the believed one at this moment, this is a new event, at once. At the end, it prints `presses N`.

LOCK from 1 to 1000. Wrong use: `Usage: ex5 LOCK` on stderr and exit status 2. A wrong line: `wrong` on stderr and 2.

Then test it with a disturbance: a single `0` in the middle of many ones. What happens, and what would `button.c` do in this case?

::: hint
Remember until which millisecond the lock lasts. An event at `ms` locks everything before `ms + LOCK`.
:::

::: solution
```c file=ex5.c std=gnu17 args="20" input="11110100101000000000000000000000000000000001011011111111111111111111111\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINE = 210 };

struct quick {
    bool down;
    int locked_until;
};

/* true if the believed level has changed just now. */
static bool update(struct quick *q, bool raw, int ms, int lock)
{
    if (ms < q->locked_until || raw == q->down) {
        return false;
    }
    q->down = raw;
    q->locked_until = ms + lock;
    return true;
}

int main(int argc, char *argv[])
{
    char line[LINE] = "";
    char *end = NULL;
    long lock = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    struct quick q = {0};
    int presses = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || lock < 1 || lock > 1000) {
        fprintf(stderr, "Usage: ex5 LOCK\n");
        return 2;
    }
    if (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
    }
    if (line[0] == '\0' || line[strspn(line, "01")] != '\0' || strlen(line) > 200) {
        fprintf(stderr, "wrong\n");
        return 2;
    }
    for (int ms = 0; line[ms] != '\0'; ms++) {
        if (update(&q, line[ms] == '0', ms, (int)lock)) {
            printf("%d %s\n", ms, q.down ? "pressed" : "released");
            presses += q.down;
        }
    }
    printf("presses %d\n", presses);
    return 0;
}
```

```output for=ex5.c stream=stdout
4 pressed
43 released
presses 1
```

```output for=ex5.c stream=stdout args="20" input="1111101111111111111111111111111111111\n" exit=0
5 pressed
25 released
presses 1
```

```output for=ex5.c args="0" input="" exit=2
Usage: ex5 LOCK
```

The press is reported at millisecond 4, and not only at 30. But a disturbance of one single millisecond also counts as a press here, and `button.c` would have ignored it. So you have the choice: quick, or safe against disturbances. For a game controller with short wires, take the first. For the emergency stop of a machine with a cable of 10 metres, take the second.
:::
:::

## Quiz [Core]

```quiz
Q: Why does a button bounce?
- [ ] The program reads it too often :: The program only makes it visible.
- [x] Its metal springs back several times when it touches :: Yes. Like a ball on the floor.
- [ ] The pull-up resistor is too large :: Even with the best resistor, the metal bounces.
why: It is mechanics, not electronics.

Q: The debouncer needs 20 new values in a row. After 15, the old level comes once. What happens?
- [x] It begins to count from 0 again :: Yes. Only an uninterrupted quiet phase counts.
- [ ] It goes on counting at 15 :: Then many short contacts would add up to a press.
- [ ] It accepts the level, because most of them were equal :: This would be a different method.
why: Otherwise, bouncing itself could look like a press.

Q: A person holds the button "warmer" for one second. The target rises by 1. What did the program use?
- [ ] the state :: Then it would have risen many times.
- [x] the event :: Yes. It comes once per press.
- [ ] an interrupt :: This would have come several times because of the bouncing.
why: What should happen once needs an event.

Q: You call `button_update` only every 10 ms, and still want about 20 ms of quiet. What must be changed?
- [ ] nothing :: Then it would need 20 calls, so 200 ms.
- [x] `BUTTON_QUIET` to 2 :: Yes. The function counts calls, not milliseconds.
- [ ] the pull-up :: It has nothing to do with time.
why: The module knows no time. It trusts that somebody calls it regularly.

Q: When is an interrupt at a button pin useful?
- [ ] always, because it is the quickest :: The bouncing makes many interrupts out of one press.
- [ ] when the main loop is slow :: Then ask in the timer handler.
- [x] to wake up a sleeping device :: Yes. After that, one asks regularly again.
why: Nobody can ask while the core is asleep.
```

::: summary
- Buttons bounce when pressed and when released, usually for a few milliseconds, sometimes much longer.
- Believe a new level only when it has remained the same for 10 to 50 milliseconds without a break.
- Event: once per press. State: as long as the finger is there. A long press needs both.
- Ask regularly, every 1 to 10 milliseconds. An interrupt at the button only helps for waking up.
- The module knows neither pins nor time. So it can be tested with a text of ones and zeros.

| Situation | Solution |
|---|---|
| normal button | wait for 20 ms of quiet |
| game (must be quick; a short wire catches few disturbances) | report at once, then ignore for 20 ms |
| long press | event starts the time, state keeps it running |
| 8 buttons at once | vertical counters (Deeper) |
:::

Again and again, we needed something that counts milliseconds. Until now, this was SysTick. But a chip has many more timers, and they can do much more: count slower, count outside events, and report when a certain number is reached. The [next chapter](17-03-timers.md) looks inside one.
