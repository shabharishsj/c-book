# Inside a microcontroller

In 1969, the Japanese company Busicom wanted to build a new calculator. Its engineers had designed the electronics for it: seven different chips, each for a certain task. For making them, they went to a small company in California that had only existed for a year, Intel.

There, an engineer named Ted Hoff looked at the plans. Seven complicated chips: this would be expensive, and Intel did not even have enough people to design all of them. But he noticed something. The heart of the design was hardly different from a small computer. What made it a calculator was, above all, the *program* in one of the chips.

So he suggested: let us build a small processor that can do anything, and leave the rest to the program. The next customer can then use the same chip with another program. Busicom agreed. Out of the seven chips became four: processor, program memory, data memory, and one for the connections to keys and printer. In 1971, the processor from this project came onto the market, the Intel 4004.

A few years later, all four parts fitted into a *single* chip. This is a microcontroller. If you look inside one today, you find exactly these four things again, and a lot in addition. In this chapter, you get to know them, and learn why most of them are asleep at the beginning.

::: goals
- Name the parts of a microcontroller, and say what each one is for
- Read the memory map of a chip
- Ask a chip who it is
- Follow the clock from the crystal to the device
- Switch on the clock of a device, and recognise when one has forgotten it
:::

## The parts [Core]

```layers alt="A microcontroller from top to bottom: the core with its registers. The bus. On the bus: flash with the program, RAM with the variables, and the peripherals GPIO, timers, UART, ADC. Below them, clock and reset. At the edge, the pins."
**Core** | the processor itself, here a Cortex-M3
**Bus** | the connection between all parts. Each has its addresses there
**Flash** | the program and the constants. Keeps its content without power
**RAM** | variables, stack, heap. Is empty after switching on
**Peripherals** | pins, timers, serial ports, converters
**Clock and reset** | sets the pace for all of them, and starts them
**Pins** | the little metal legs to the outside
```

The **core** executes the instructions. The makers of the chips usually do not design it themselves, but buy the plans from the company Arm. That is why chips from completely different companies have the same core, and you need only one compiler for all of them.

The **peripherals** are what makes chips different. (*Peripheral* means "at the edge".) They are small machines that work beside the core, and independently of it. A timer counts, a serial port pushes out bits, a converter measures a voltage, while the core calculates something else or sleeps. These are the most important ones:

| Name | What it does |
|---|---|
| GPIO | switches pins, and asks them (*general purpose input/output*) |
| timer | counts, measures times, creates pulses |
| UART, SPI, I²C | talk to other chips and devices |
| ADC | turns a voltage into a number |
| DMA | moves data without the core |
| watchdog | starts the chip anew if the program hangs, and does not report to it in time |

Each of them gets a chapter of its own in Part 17 or 18.

## The memory map [Core]

All these parts are reached over addresses. Which part lies where is in the **memory map** of the data sheet. With a Cortex-M3, the rough division is always the same, and the details depend on the chip. This is our board:

| From | What | Notes |
|---|---|---|
| `0x00000000` | program memory, 4 MB | the first two words say how it starts |
| `0x20000000` | RAM, 4 MB | the stack begins at the upper end |
| `0x40000000` | timers | |
| `0x40004000` | serial port, UART 0 | |
| `0x40028000` | LEDs, buttons, counters | you know it from the last chapter |
| `0xE000E000` | things of the core itself | interrupts, system timer, identity |

(4 MB is a lot. Our board is made for developers. A usual chip for some cents has 64 KB of flash and 20 KB of RAM.)

Most of the 4 gigabytes of addresses are empty. What happens there? We ask. This program prints a few places over the serial port. (The functions `say` and `say_hex` are in a small file `say.c`. How they work comes in [UART](17-08-uart.md).)

```c file=startup.c hidden part
#include <stdint.h>

/* The first thing that runs. Explained in chapter 16-08. */
extern uint32_t stack_top, data_begin, data_end, data_source, bss_begin, bss_end;
int main(void);
void fault(void);
void stop(void);

void reset(void)
{
    uint32_t *from = &data_source;

    for (uint32_t *to = &data_begin; to < &data_end; to++) {
        *to = *from;
        from++;
    }
    for (uint32_t *to = &bss_begin; to < &bss_end; to++) {
        *to = 0;
    }
    main();
    stop();                             /* in this chapter, main may end */
}

__attribute__((section(".vectors"), used))
static const void *const vectors[] = {
    &stack_top, (const void *)reset,
    (const void *)fault, (const void *)fault    /* after a wrong access */
};
```

```c file=chip.ld hidden part
/* What goes where. Explained in chapter 16-09. */
MEMORY {
    rom (rx)  : ORIGIN = 0x00000000, LENGTH = 4M
    ram (rwx) : ORIGIN = 0x20000000, LENGTH = 4M
}
ENTRY(reset)
SECTIONS {
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > rom
    .data : { . = ALIGN(4); data_begin = .; *(.data*) . = ALIGN(4); data_end = .; } > ram AT > rom
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { . = ALIGN(4); bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
}
```

```c file=say.h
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

/* The core comes here after a wrong access. See startup.c. */
void fault(void)
{
    uint32_t reason = *(volatile uint32_t *)0xE000ED28;

    say("bus fault");
    if (reason & 1u << 15) {
        say_hex(" at", *(volatile uint32_t *)0xE000ED38);
    } else {
        say_hex(", reason", reason);
    }
    stop();
}
```

```c file=who.c part
#include "say.h"

#define READ(address) (*(volatile uint32_t *)(address))

int main(void)
{
    say_hex("core   ", READ(0xE000ED00));       /* who is the core? */
    say_hex("uart   ", READ(0x40004FE0));       /* the kind of a peripheral */
    say_hex("timer  ", READ(0x40000FE0));

    READ(0x20000100) = 0xCAFE;                  /* RAM keeps what one writes */
    say_hex("ram    ", READ(0x20000100));

    say_hex("nothing", READ(0x60000000));       /* nobody lives here */
    say("never reached\n");
    return 0;
}
```

```console needs="qemu-system-arm"
$ arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -O2 -Wall -ffreestanding -nostdlib -T chip.ld startup.c say.c who.c -o who.elf
$ qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -kernel who.elf
core    0x410fc231
uart    0x00000021
timer   0x00000022
ram     0x0000cafe
bus fault at 0x60000000
```

Three things can be seen here:

- **The chip can say who it is.** Every Cortex-M3 has a number at `0xE000ED00`: `0x41.FC23.`. The `41` stands for the company Arm, and `C23` is its number for the Cortex-M3. The two places with a dot are the version. Here, they are 0 and 1. The peripherals of our board have a number for their kind, too: 0x21 for the serial port, 0x22 for the timer. Debuggers and bootloaders ask it first, in order to know with whom they are talking.
- **RAM** behaves as expected.
- **Where nobody lives, there is a *bus fault*.** The core notices that nobody has answered. It breaks off the program, and jumps to a function that is there for this case. Ours prints the address, and stops. This is the "segmentation fault" of a chip. If nobody has written such a function, one usually finds an empty endless loop there. Then the device simply stands still.

::: mental-model A small town
The core is the town hall. The bus is the main street, and every building has a house number: the library (flash), the storehouse (RAM), and many workshops (peripherals). If the town hall wants something from a workshop, it sends a messenger to the house number, with a note.

At most numbers, there is only a meadow. A messenger who is sent there comes back without having achieved anything, and an alarm goes off.

**Where this breaks down:** in a town, the workshops are open in the morning by themselves. In a chip, nearly all of them are locked, and their electricity is switched off. This is the topic of the next section.
:::

## The clock [Core]

In a chip, everything happens in step. The **clock** is a signal that changes between 0 and 1 all the time. With each beat, the core goes one step further. The number of beats per second is the *frequency*: at 25 MHz, there are 25 million, so one beat takes 40 nanoseconds.

Where does the beat come from? Usually, there are two sources:

| Source | Exactness | Good for |
|---|---|---|
| an oscillator in the chip | about 1 percent | starting quickly, saving money |
| a **crystal** on the board | about 0.002 percent | clocks, serial ports, USB, radio |

A crystal is a tiny piece of quartz that vibrates very evenly, as in a wristwatch. It often has 8 MHz. If the core should run faster, a circuit called **PLL** multiplies the frequency. After that, *dividers* make it smaller again for each part, because not every peripheral is permitted to run as fast as the core:

```flow alt="An 8 MHz crystal goes into the PLL, times 9 gives 72 MHz for the core. Divided by 2, 36 MHz for the serial ports. Divided by 6, 12 MHz for the ADC." tree
Crystal, 8 MHz -> PLL, times 9 -> Core, 72 MHz
PLL, times 9 -> divided by 2 -> Serial port, 36 MHz
PLL, times 9 -> divided by 6 -> Converter, 12 MHz
```

(These are the usual numbers of a well-known chip, the STM32F103.)

Every calculation with time in firmware begins with the question: *which clock does this peripheral get?* If a serial port should send 115,200 bits per second and gets 36 MHz, it must divide by 36,000,000 / 115,200 = 312.5. (Many serial ports can also set halves and sixteenths.) If you wrongly believe that it gets 72 MHz, you divide by 625. Then it sends only half as fast as it should, and only garbage arrives.

Our board makes it easy for us: everything runs with 25 MHz. It has two counters that go up by themselves. `CLOCK_100HZ` is known from the last chapter: one step takes 10 ms. `COUNTER` normally goes up with every beat of the clock. But there is a divider in front of it, the register `DIVIDER`. If it divides by 25, the counter goes up once per microsecond. The program lets both run for 100 ms, and compares. It begins exactly at the moment in which `CLOCK_100HZ` changes. Otherwise, the first step would be too short:

```c file=measure.c part
#include "say.h"

#define CLOCK_100HZ (*(const volatile uint32_t *)0x40028014)
#define COUNTER (*(volatile uint32_t *)0x40028018)
#define DIVIDER (*(volatile uint32_t *)0x4002801C)

int main(void)
{
    DIVIDER = 25 - 1;                           /* counts 0 to 24, so 25 beats */

    uint32_t tick = CLOCK_100HZ;

    while (CLOCK_100HZ == tick) {
        /* wait for the beginning of a tick */
    }

    uint32_t start = COUNTER;

    tick = CLOCK_100HZ;
    while (CLOCK_100HZ - tick < 10) {
        /* 10 ticks are 100 ms */
    }

    uint32_t us = COUNTER - start;

    say("100 ms measured with the counter: ");
    say(us > 99000 && us < 101000 ? "about 100000 us\n" : "something else\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -O2 -ffreestanding -nostdlib -T chip.ld startup.c say.c measure.c -o measure.elf"
$ qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -kernel measure.elf
100 ms measured with the counter: about 100000 us
```

Both counters agree. Note the `25 - 1`: many dividers in chips count from 0, so one enters one less. Others, such as the one for the speed of our serial port, want the number itself. The data sheet tells you which kind it is. This is one of the most frequent mistakes when calculating times.

**A faster clock is not always better.** Each beat costs energy. A chip with 72 MHz needs many times as much current as one with 1 MHz. For a device with a battery, one chooses the slowest clock that is just enough, and lets the chip sleep in between.

## Nothing works without a clock [Core]

After switching on, most peripherals get *no clock at all*. This saves current: why should a converter run that nobody needs? So before you use a peripheral, you must switch on its clock. For this, there is a register with one bit for each peripheral.

What happens if one forgets it? Usually, nothing at all. No error message, no fault. The peripheral is asleep. It does not take what you write, and when reading, you get 0.

On our emulated board, all clocks are always on. So here, we use a small simulated chip on the PC. We call it *Tiny*. It behaves like most real ones. One writes and reads with two functions:

```c file=tiny.h
#ifndef TINY_H
#define TINY_H

#include <stdint.h>

/* The memory map of the chip Tiny. */
#define CLOCK_ENABLE 0x40021018u        /* one bit for each peripheral */
#define PORT_A 0x40010800u              /* 8 pins */
#define PORT_B 0x40010C00u

enum { CLOCK_PORT_A = 1u << 2, CLOCK_PORT_B = 1u << 3 };

/* Registers of a port, as distances from its beginning. One bit for each pin. */
enum {
    DIRECTION = 0x00,                   /* 1: output, 0: input */
    OUTPUT = 0x04,
    INPUT = 0x08                        /* only for reading */
};

void write_register(uint32_t address, uint32_t value);
uint32_t read_register(uint32_t address);

/* What one could measure at the pins: H high, L low, - input. */
void show_pins(const char *title);

#endif
```

```c file=tiny.c std=gnu17 part hidden
#include <stdio.h>
#include <stdlib.h>
#include "tiny.h"

struct port {
    uint32_t direction;
    uint32_t output;
};

static uint32_t clocks;
static struct port ports[2];

/* 0 or 1, or -1 if the address does not belong to a port. */
static int port_number(uint32_t address)
{
    if (address >= PORT_A && address < PORT_A + 0x0C) {
        return 0;
    }
    return address >= PORT_B && address < PORT_B + 0x0C ? 1 : -1;
}

static void check(uint32_t address)
{
    if (address % 4 != 0 || (address != CLOCK_ENABLE && port_number(address) == -1)) {
        printf("bus fault at 0x%08X\n", (unsigned)address);
        exit(1);
    }
}

static int is_awake(int port)
{
    return clocks >> (port == 0 ? 2 : 3) & 1u;
}

void write_register(uint32_t address, uint32_t value)
{
    check(address);
    if (address == CLOCK_ENABLE) {
        clocks = value;
        return;
    }

    int port = port_number(address);

    if (!is_awake(port)) {
        return;                         /* it sleeps, and hears nothing */
    }
    if ((address & 0x0F) == DIRECTION) {
        ports[port].direction = value & 0xFF;
    } else if ((address & 0x0F) == OUTPUT) {
        ports[port].output = value & 0xFF;
    }
}

uint32_t read_register(uint32_t address)
{
    check(address);
    if (address == CLOCK_ENABLE) {
        return clocks;
    }

    const struct port *p = &ports[port_number(address)];

    if (!is_awake(port_number(address))) {
        return 0;
    }
    switch (address & 0x0F) {
    case DIRECTION:
        return p->direction;
    case OUTPUT:
        return p->output;
    default:                            /* outputs can be read back */
        return p->output & p->direction;
    }
}

void show_pins(const char *title)
{
    printf("%-12s", title);
    for (int port = 0; port < 2; port++) {
        printf(" %c:", 'A' + port);
        for (int pin = 7; pin >= 0; pin--) {
            char c = '-';

            if (ports[port].direction >> pin & 1u) {
                c = ports[port].output >> pin & 1u ? 'H' : 'L';
            }
            putchar(c);
        }
    }
    printf("\n");
}
```

```c file=asleep.c std=gnu17 with="tiny.c"
#include <stdio.h>
#include "tiny.h"

int main(void)
{
    write_register(PORT_A + DIRECTION, 0x0F);           /* pins 0 to 3: output */
    write_register(PORT_A + OUTPUT, 0x05);
    show_pins("no clock");
    printf("direction reads as 0x%02X\n", (unsigned)read_register(PORT_A + DIRECTION));

    write_register(CLOCK_ENABLE, read_register(CLOCK_ENABLE) | CLOCK_PORT_A);
    write_register(PORT_A + DIRECTION, 0x0F);
    write_register(PORT_A + OUTPUT, 0x05);
    show_pins("with clock");
    printf("direction reads as 0x%02X\n", (unsigned)read_register(PORT_A + DIRECTION));
    return 0;
}
```

```output for=asleep.c
no clock     A:-------- B:--------
direction reads as 0x00
with clock   A:----LHLH B:--------
direction reads as 0x0F
```

The same two lines, first without, and then with a clock. (In the picture, pin 7 is on the left and pin 0 on the right.)

So for each peripheral, there is a fixed order:

1. **Switch on the clock.** Only change the one bit, because the others belong to other peripherals.
2. **Set it up:** direction, speed, mode.
3. **Switch it on.** Many peripherals have a second switch of their own for this, one bit in one of their registers: "the settings are finished, begin".
4. **Use it.**

::: mistake The register remains 0
**What you see:** you write a number into a register of a peripheral. In the debugger, there is still 0. The pin does nothing. There is no error message.

**Why:** nearly always, the clock is missing. (Otherwise, it is often a wrong address.)

**How to avoid it:** if a peripheral does not react at all, first look at its clock bit, before you doubt anything else. A trick for searching: write into a register, and read it back. If you get 0, the peripheral is asleep.
:::

::: tip Wait for a moment after switching on
With some chips, a peripheral needs one or two beats until it is awake. The first access directly after switching on its clock can then be lost. The usual way: read the clock register once more after writing. This takes just long enough. In the code of the makers, this strange line often appears without an explanation.
:::

```quiz
Q: You set up the serial port of a new chip exactly as in the example of the maker, but nothing arrives. All its registers read as 0. What do you check first?
- [ ] the cable :: The cable cannot change what the registers contain.
- [x] whether its clock is switched on :: Yes. A sleeping peripheral ignores everything, and reads as 0.
- [ ] whether the compiler is right :: Its last, not its first suspect.
why: Clock first, then setting up, then using.
```

## Reset: how everything begins [Core]

There are several reasons for a chip to start anew: the current was switched on, somebody has pressed the reset button, the watchdog has started it anew, the voltage was too low for a moment, or the program has asked for it itself. After each **reset**, the peripherals have fixed starting values, which are in the data sheet under "reset value". Usually, this is 0. RAM, on the other hand, keeps what was in it, if the current was not switched off. Otherwise, it contains anything.

Most chips have a register that tells the *reason* for the last start. Read it at the beginning, and write it into the log. "The device started anew 40 times last night, each time because of the watchdog" is priceless information.

::: wondering Do I have to know all of this by heart?
No. Nobody does. The manual of a medium-sized chip has more than 1000 pages. What you need is the pattern: find the peripheral in the memory map, switch on its clock, look up its registers, set it up. This pattern is the same with all makers. How to read such a manual comes in [Datasheets and pins](16-06-datasheets-and-pins.md).
:::

## Several buses, and a slow memory [Deeper]

In reality, the "main street" consists of several roads. The Cortex-M3 has one path for instructions and another one for data. So it can fetch the next instruction while it is storing a number. (This is called *Harvard architecture*.) The peripherals hang on slower side roads of their own, often called APB1 and APB2. Therefore they can have different clocks, and it matters on which one your peripheral hangs.

The flash memory cannot keep up with a fast core. With an STM32F103, for example, the core has to wait one beat for each access from 24 MHz on, and two from 48 MHz on. These are *wait states*. One must set them *before* one raises the clock. In the wrong order, the core reads garbage from the flash, and the program crashes at the very moment in which it becomes faster. So the order is: first the wait states, then the crystal, wait until it runs evenly, then the PLL, wait again, and only then switch over.

To make up for the waiting, chips fetch several instructions at once, and keep them in a small buffer. That is why the duration of a loop can change if it moves by two bytes in memory. For exact times, never count instructions. Use a timer.

## What is printed on the chip [Expert]

- **The name** says a lot. `STM32F103C8T6`: family STM32, model F103 (the group F1 has a Cortex-M3), C for 48 pins, 8 for 64 KB of flash, T for the form of the case, 6 for the temperature range from -40 to 85 degrees. Each maker has its own key for this.
- **Errata:** chips have mistakes, too. For each one, there is a list, the *errata sheet*. Whoever searches for a mistake for days should look into it at least once.
- **Voltages:** most chips run with 1.8 to 3.6 volts. Not all pins tolerate 5 volts. The *absolute maximum ratings* in the data sheet are limits beyond which the chip dies, and not suggestions.
- **Identity:** many chips contain a number with 96 bits that is different in each copy. One can use it as a serial number, or as a start value for random pauses.
- **Our board** is an exception in one respect: its "flash" is RAM in reality. In QEMU, one can write to `0x00000100`, and it works. On a normal chip, this leads to a fault, or to nothing. An emulator is not a data sheet.

## Exercises [Core]

For the exercises on the PC, copy `tiny.h` and `tiny.c` from `code/16-02-inside-a-microcontroller/`. Compile with `gcc -std=gnu17 ex1.c tiny.c -o ex1`.

::: exercise 1 Which pins move?
What does this program print? Draw the 8 pins of both ports, pin 7 on the left: `H`, `L`, or `-` for an input.

```c file=ex1.c std=gnu17 with="tiny.c"
#include <stdio.h>
#include "tiny.h"

int main(void)
{
    write_register(CLOCK_ENABLE, CLOCK_PORT_A);
    write_register(PORT_A + DIRECTION, 0xC0);
    write_register(PORT_A + OUTPUT, 0x41);
    write_register(PORT_B + DIRECTION, 0xFF);
    show_pins("first");

    write_register(CLOCK_ENABLE, CLOCK_PORT_B);
    write_register(PORT_B + DIRECTION, 0x81);
    write_register(PORT_A + OUTPUT, 0xFF);
    show_pins("second");
    return 0;
}
```

In the second part, the whole register `CLOCK_ENABLE` is overwritten, and not only one bit changed. What does this mean for port A? (A port that loses its clock keeps the state of its pins.)

::: hint
0xC0 is `11000000`. A pin only shows `H` or `L` if its direction is 1.
:::

::: solution
```output for=ex1.c
first        A:LH------ B:--------
second       A:LH------ B:L------L
```

- **First:** port A has a clock. Pins 7 and 6 are outputs, and of these, only pin 6 is 1 (0x41 is `01000001`). Bit 0 is also 1, but pin 0 is an input. Port B is asleep, and has not heard anything.
- **Second:** port B is awake now. But the assignment has switched off the clock of port A. So writing 0xFF there has no effect. Its pins keep their last state. In real programs, this is a nasty mistake: a part that worked a moment ago is suddenly deaf.
:::
:::

::: exercise 2 Wake it up properly
Complete `set_output`. It makes one pin (0 to 7) of a port an output and sets it to 1 or 0. All other pins, and the clocks of all other peripherals, must remain as they are. It switches on the clock of the port itself.

```c file=ex2-start.c std=gnu17 starter with="tiny.c"
#include <stdbool.h>
#include <stdio.h>
#include "tiny.h"

static void set_output(uint32_t port, int pin, bool high)
{
    /* TODO: clock, output, direction */
    (void)port;
    (void)pin;
    (void)high;
}

int main(void)
{
    set_output(PORT_A, 3, true);
    show_pins("A3 high");
    set_output(PORT_B, 7, false);
    show_pins("B7 low");
    set_output(PORT_A, 0, true);
    show_pins("A0 high");
    set_output(PORT_A, 3, false);
    show_pins("A3 low");
    return 0;
}
```

::: hint
Three times the same pattern: read, change one bit, write back. Write a small function for it.
:::

::: solution
```c file=ex2.c std=gnu17 with="tiny.c"
#include <stdbool.h>
#include <stdio.h>
#include "tiny.h"

/* Sets the bits of mask to 1 or 0, and leaves all others as they are. */
static void change_bits(uint32_t address, uint32_t mask, bool on)
{
    uint32_t value = read_register(address);

    write_register(address, on ? value | mask : value & ~mask);
}

static void set_output(uint32_t port, int pin, bool high)
{
    change_bits(CLOCK_ENABLE, port == PORT_A ? CLOCK_PORT_A : CLOCK_PORT_B, true);
    change_bits(port + OUTPUT, 1u << pin, high);
    change_bits(port + DIRECTION, 1u << pin, true);
}

int main(void)
{
    set_output(PORT_A, 3, true);
    show_pins("A3 high");
    set_output(PORT_B, 7, false);
    show_pins("B7 low");
    set_output(PORT_A, 0, true);
    show_pins("A0 high");
    set_output(PORT_A, 3, false);
    show_pins("A3 low");
    return 0;
}
```

```output for=ex2.c
A3 high      A:----H--- B:--------
B7 low       A:----H--- B:L-------
A0 high      A:----H--H B:L-------
A3 low       A:----L--H B:L-------
```

Why first the value, and only then the direction? If the pin became an output first, it would show the old value for a moment. If a motor hangs on it, it twitches. So first prepare, then switch on.
:::
:::

::: exercise 3 The dead port
Port B should show the pattern `HLHLHLHL`. But the program stops with a bus fault, because registers can only be reached at addresses that are divisible by 4. If one repairs this, the pins still do not move. Find both mistakes.

```c file=ex3-start.c std=gnu17 starter with="tiny.c"
#include <stdio.h>
#include "tiny.h"

int main(void)
{
    write_register(CLOCK_ENABLE, 3);            /* port B is bit 3 */
    write_register(PORT_B + DIRECTION, 0xFF);
    write_register(PORT_B + 1, 0xAA);           /* the second register */
    show_pins("pattern");
    return 0;
}
```

::: hint
Registers have 32 bits. How many bytes lie between one and the next? And is "bit 3" the same as the number 3?
:::

::: solution
```c file=ex3.c std=gnu17 with="tiny.c"
#include <stdio.h>
#include "tiny.h"

int main(void)
{
    write_register(CLOCK_ENABLE, read_register(CLOCK_ENABLE) | 1u << 3);
    write_register(PORT_B + DIRECTION, 0xFF);
    write_register(PORT_B + OUTPUT, 0xAA);
    show_pins("pattern");
    return 0;
}
```

```output for=ex3.c
pattern      A:-------- B:HLHLHLHL
```

- The second register lies 4 bytes further on, and not 1. The addresses count bytes.
- 3 is `11` in binary, so it switches on the clocks of bits 0 and 1. Bit 3 is `1 << 3`, so 8. With the name `CLOCK_PORT_B`, this would not have happened.
:::
:::

::: exercise 4 How does one get 72?
Write `ex4.c`. `./ex4 CRYSTAL TARGET` gets two frequencies in MHz, whole numbers from 1 to 1000. The PLL first divides the crystal by 1 or 2, and then multiplies by a number from 2 to 16. Print all possibilities that give *exactly* the target, as `8 / 1 * 9 = 72`, first those with divider 1. If there is none, `not possible`, and return 1. After dividing, the frequency need not be a whole number: 25 / 2 * 4 is 50. Everything else, also numbers outside of the range, is wrong use: `Usage: ex4 CRYSTAL TARGET` on stderr and 2.

::: hint
Calculate without fractions: `crystal * factor == target * divider`.
:::

::: solution
```c file=ex4.c std=gnu17 args="8 72"
#include <stdio.h>
#include <stdlib.h>

/* A whole number from 1 to 1000, or 0. */
static int parse(const char *text)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= 1 && n <= 1000 ? (int)n : 0;
}

int main(int argc, char *argv[])
{
    int crystal = argc == 3 ? parse(argv[1]) : 0;
    int target = argc == 3 ? parse(argv[2]) : 0;
    int found = 0;

    if (crystal == 0 || target == 0) {
        fprintf(stderr, "Usage: ex4 CRYSTAL TARGET\n");
        return 2;
    }
    for (int divider = 1; divider <= 2; divider++) {
        for (int factor = 2; factor <= 16; factor++) {
            if (crystal * factor == target * divider) {
                printf("%d / %d * %d = %d\n", crystal, divider, factor, target);
                found++;
            }
        }
    }
    if (found == 0) {
        printf("not possible\n");
        return 1;
    }
    return 0;
}
```

```output for=ex4.c
8 / 1 * 9 = 72
```

```output for=ex4.c args="8 64"
8 / 1 * 8 = 64
8 / 2 * 16 = 64
```

```output for=ex4.c args="25 50"
25 / 1 * 2 = 50
25 / 2 * 4 = 50
```

```output for=ex4.c args="8 71" exit=1
not possible
```

```output for=ex4.c args="8" exit=2
Usage: ex4 CRYSTAL TARGET
```

The makers offer such programs with a graphical picture of the whole clock tree. Inside, they do nothing else.
:::
:::

::: challenge 5 A chip of your own
Write `ex5.c` with a small simulated chip of your own, and a self-test. The chip has one peripheral, a *down counter*, with these registers:

| Address | Register | Meaning |
|---|---|---|
| `0x40000000` | START | the value from which it counts |
| `0x40000004` | CONTROL | bit 0: 1 runs, 0 stands still |
| `0x40000008` | VALUE | the present value, only for reading |
| `0x4000000C` | STATE | bit 0: becomes 1 when the counter reaches 0, and remains 1 until the program sets it back |
| `0x40021018` | CLOCK | bit 0: the clock of the counter |

- Writing START also sets VALUE to this number.
- `beat()` is one beat of the clock. If the counter has a clock and runs, VALUE decreases by 1. When it becomes 0, STATE gets a 1, and with the next beat, the counter begins again at START. If START is 0, nothing happens.
- Without a clock, the counter stands still, ignores all writing, and reads as 0. CLOCK itself can always be written and read.
- Writing a 1 to bit 0 of STATE sets this bit back to 0. Writing a 0 changes nothing. (This is usual in real chips. The next chapters explain why.)
- Other addresses, also those not divisible by 4: `bus fault` and exit with 1.

The program treats its arguments as commands: `w ADDRESS VALUE` writes, `r ADDRESS` reads and prints the value in decimal, `b N` lets N beats pass. Addresses and values as for `strtoul` with base 0, so `0x...` or decimal.

For example: `./ex5 w 0x40021018 1 w 0x40000000 3 w 0x40000004 1 b 2 r 0x40000008 r 0x4000000C b 1 r 0x4000000C w 0x4000000C 1 r 0x4000000C b 1 r 0x40000008`

::: hint
A structure with the members `clock`, `start`, `control`, `value` and `state`, and three functions: `chip_write`, `chip_read`, `beat`.
:::

::: solution
```c file=ex5.c std=gnu17 args="w 0x40021018 1 w 0x40000000 3 w 0x40000004 1 b 2 r 0x40000008 r 0x4000000C b 1 r 0x4000000C w 0x4000000C 1 r 0x4000000C b 1 r 0x40000008"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { START = 0x40000000, CONTROL = 0x40000004, VALUE = 0x40000008, STATE = 0x4000000C,
       CLOCK = 0x40021018 };

static struct {
    uint32_t clock;
    uint32_t start;
    uint32_t control;
    uint32_t value;
    uint32_t state;
} chip;

static void bus_fault(void)
{
    printf("bus fault\n");
    exit(1);
}

static void chip_write(uint32_t address, uint32_t value)
{
    if (address == CLOCK) {
        chip.clock = value & 1u;
        return;
    }
    if (address < START || address > STATE || address % 4 != 0) {
        bus_fault();
    }
    if (chip.clock == 0) {
        return;                                 /* asleep */
    }
    if (address == START) {
        chip.start = value;
        chip.value = value;
    } else if (address == CONTROL) {
        chip.control = value & 1u;
    } else if (address == STATE) {
        chip.state &= ~value;                   /* a 1 deletes */
    }
}

static uint32_t chip_read(uint32_t address)
{
    if (address == CLOCK) {
        return chip.clock;
    }
    if (address < START || address > STATE || address % 4 != 0) {
        bus_fault();
    }
    if (chip.clock == 0) {
        return 0;
    }
    switch (address) {
    case START:
        return chip.start;
    case CONTROL:
        return chip.control;
    case VALUE:
        return chip.value;
    default:
        return chip.state;
    }
}

static void beat(void)
{
    if (chip.clock == 0 || chip.control == 0 || chip.start == 0) {
        return;
    }
    if (chip.value == 0) {
        chip.value = chip.start;
        return;
    }
    chip.value--;
    if (chip.value == 0) {
        chip.state = 1;
    }
}

static uint32_t number(const char *text)
{
    return text == NULL ? 0 : (uint32_t)strtoul(text, NULL, 0);
}

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "w") == 0 && i + 2 < argc) {
            chip_write(number(argv[i + 1]), number(argv[i + 2]));
            i += 2;
        } else if (strcmp(argv[i], "r") == 0 && i + 1 < argc) {
            printf("%u\n", (unsigned)chip_read(number(argv[i + 1])));
            i++;
        } else if (strcmp(argv[i], "b") == 0 && i + 1 < argc) {
            for (uint32_t n = number(argv[i + 1]); n > 0; n--) {
                beat();
            }
            i++;
        } else {
            fprintf(stderr, "Usage: ex5 [w ADDRESS VALUE] [r ADDRESS] [b N] ...\n");
            return 2;
        }
    }
    return 0;
}
```

```output for=ex5.c
1
0
1
0
3
```

```output for=ex5.c args="w 0x40000000 5 r 0x40000000 r 0x50000000" exit=1
0
bus fault
```

This is how one tests drivers without hardware: the driver writes into registers, and behind them, there is a small model of the device. The core has a counter much like this one, SysTick. You will use it in [Interrupt basics](16-13-interrupt-basics.md).
:::
:::

## Quiz [Core]

```quiz
Q: Where is the program of a microcontroller while it is switched off?
- [x] in the flash memory :: Yes. It keeps its content without current.
- [ ] in the RAM :: It forgets everything.
- [ ] in the core :: The core only has a few registers.
why: Flash for what must remain, RAM for what changes.

Q: A peripheral ignores everything that you write, and always reads as 0. What is the most likely reason?
- [ ] It is broken :: This is much rarer than one thinks.
- [ ] `volatile` is missing :: Then single accesses would be missing, and not all.
- [x] Its clock is not switched on :: Yes. After a reset, most peripherals are asleep.
why: First the clock, then everything else.

Q: The core runs with 72 MHz. The serial port hangs on a bus with 36 MHz. With which number do you calculate its speed?
- [ ] 72 MHz :: Then everything is wrong by a factor of 2.
- [x] 36 MHz :: Yes. What counts is the clock that arrives at the peripheral.
- [ ] 8 MHz, the crystal :: This is only the source.
why: Follow the clock tree up to the peripheral.

Q: What is a bus fault?
- [ ] a loose contact :: The bus lies inside the chip.
- [ ] too high a speed :: This leads to other mistakes.
- [x] an access to an address at which nobody answers :: Yes. The core breaks off, and jumps to a function for errors.
why: It is the relative of the segmentation fault.

Q: A divider register is to divide the clock by 100. What do you usually write into it?
- [ ] 100 :: With most chips, this divides by 101.
- [x] 99 :: Yes. It counts from 0 to 99, so 100 beats. But look into the data sheet.
- [ ] 1/100 :: A register contains whole numbers.
why: Counters in chips begin at 0.
```

::: summary
- A microcontroller contains core, flash, RAM and peripherals. All of them are connected by the bus, and are reached over addresses.
- The memory map says what lies where. Where nothing lies, there is a bus fault.
- The clock comes from an oscillator or a crystal, is multiplied by the PLL, and divided for the peripherals.
- Most peripherals are asleep after a reset. First switch on the clock, then set up, then use.
- For all times, the clock that arrives at the peripheral counts. Dividers mostly want "one less".

| Question | Where to look |
|---|---|
| Who is the core? | address `0xE000ED00` |
| Where is the peripheral? | memory map in the manual |
| Does it have a clock? | register for clock enabling, one bit each |
| How fast is it? | clock tree: source, PLL, dividers |
| Why did the chip restart? | register with the reason for the reset |
| Is it a known mistake of the chip? | errata sheet |
:::

In all these programs, there was `| 1u << 3` and `& ~mask`. With the registers of real peripherals, it gets denser: several fields of two or three bits in one register, and bits that one must not touch at all. How to deal with this safely is shown in [Registers and bit masks](16-03-registers-and-bit-masks.md).
