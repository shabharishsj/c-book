# Registers and bit masks

You are looking for a mistake in a device. With the debugger, you have stopped the program, and looked at one single register of the serial port. It contains this number:

```
0x01382037
```

This is the complete state of the port. Is it switched on? Can it receive? How fast is it? Does it check for errors? All the answers are in there. But the number 20,455,479, as which a normal program would print it, says nothing to anybody.

The key is a table in the manual. With it, the number can be taken apart in half a minute, by hand. And with the right pieces of C, your program can do the same, and in the other direction as well: change one of these settings, without disturbing the other ones, and without touching the bits next to which the manual says "reserved".

::: goals
- Read a register table, and take a number apart with it
- Read and change fields of several bits
- Treat reserved bits correctly
- Choose types that are exactly as wide as the register
- Give names to registers and bits that prevent mistakes
:::

## Reading the table [Core]

This is how the register would be described in the manual of our simulated chip *Tiny*. Real manuals look the same:

**CONTROL, address 0x40013800, value after reset 0x00002000**

| Bits | Name | Meaning |
|---|---|---|
| 0 | ON | 1: the port is switched on |
| 1 | SEND | 1: the sender is on |
| 2 | RECEIVE | 1: the receiver is on |
| 3 | | reserved |
| 5 to 4 | PARITY | 00: none, 10: even, 11: odd (01: not permitted) |
| 6 | STOP | 0: one stop bit, 1: two |
| 15 to 7 | | reserved, must keep the value after reset |
| 27 to 16 | DIVIDER | the clock is divided by this number, 1 to 4095 |
| 31 to 28 | | reserved |

Several settings lie in one register, side by side. A setting that needs several bits is called a **field**. PARITY has two bits, and DIVIDER twelve.

Now to our number. The first step is always the same: write it in binary, in groups of four, because one hexadecimal digit is exactly four bits.

```layers alt="0x01382037 in binary: 0000 0001 0011 1000 0010 0000 0011 0111. Bits 31 to 28 are 0. DIVIDER, bits 27 to 16, is 0x138, 312. Bits 15 to 7 are 0x2000, the reset value. STOP is 0. PARITY is 11. RECEIVE is 1, SEND is 1, ON is 1."
**hex** | 0 | 1 | 3 | 8 | 2 | 0 | 3 | 7
**binary** | 0000 | 0001 | 0011 | 1000 | 0010 | 0000 | 0011 | 0111
**bits** | 31-28 | 27-24 | 23-20 | 19-16 | 15-12 | 11-8 | 7-4 | 3-0
```

- The last digit is 7, so `0111`: ON, SEND and RECEIVE are 1. Bit 3 is 0.
- The next one is 3, so `0011`: PARITY is `11`, odd. STOP is 0.
- Then comes `20`. The reserved bits (also bit 7 in the digit before) are exactly as in the value after reset, `0x00002000`.
- DIVIDER is `138` in hexadecimal, so 312.

So the port is on, sends and receives, checks for odd parity, and divides its clock by 312. If the port gets a clock of 36 MHz, this makes about 115,385 bits per second, so the speed 115200. If the other side does *not* use parity, you have just found the mistake.

## Fields in C [Core]

You know the four operations for single bits: `|=`, `&= ~`, `^=`, and testing with `&`. For fields, two more are needed: getting a number out, and putting a new one in. For each field, one lays down two things: its **position** (the lowest bit), and its **mask** (all bits that belong to it).

```c file=port.h
#ifndef PORT_H
#define PORT_H

#include <stdint.h>

/* CONTROL of the serial port */
#define PORT_ON             (1u << 0)
#define PORT_SEND           (1u << 1)
#define PORT_RECEIVE        (1u << 2)

#define PORT_PARITY_POS     4
#define PORT_PARITY_MASK    (3u << PORT_PARITY_POS)
#define PORT_PARITY_NONE    (0u << PORT_PARITY_POS)
#define PORT_PARITY_EVEN    (2u << PORT_PARITY_POS)
#define PORT_PARITY_ODD     (3u << PORT_PARITY_POS)

#define PORT_STOP_TWO       (1u << 6)

#define PORT_DIVIDER_POS    16
#define PORT_DIVIDER_MASK   (0xFFFu << PORT_DIVIDER_POS)

/* The number in a field. */
static inline uint32_t get_field(uint32_t reg, uint32_t mask, unsigned int pos)
{
    return (reg & mask) >> pos;
}

/* reg with a new number in one field. All other bits stay as they are. */
static inline uint32_t with_field(uint32_t reg, uint32_t mask, unsigned int pos,
                                  uint32_t value)
{
    return (reg & ~mask) | ((value << pos) & mask);
}

#endif
```

`get_field` first keeps only the bits of the field, and then moves them to the right end. `with_field` works in three steps: first it empties the place (`reg & ~mask`), then it moves the new number there (`value << pos`), and finally it puts both together with `|`. The last `& mask` cuts off what does not fit. Without it, a number that is too large would destroy the neighbours.

```c file=decode.c std=gnu17
#include <stdio.h>
#include "port.h"

static void explain(uint32_t control)
{
    static const char *const parity[] = {"none", "not permitted!", "even", "odd"};

    printf("0x%08X: %s, send %s, receive %s, parity %s, %d stop, divided by %u\n",
           (unsigned)control,
           control & PORT_ON ? "on" : "off",
           control & PORT_SEND ? "yes" : "no",
           control & PORT_RECEIVE ? "yes" : "no",
           parity[get_field(control, PORT_PARITY_MASK, PORT_PARITY_POS)],
           control & PORT_STOP_TWO ? 2 : 1,
           (unsigned)get_field(control, PORT_DIVIDER_MASK, PORT_DIVIDER_POS));
}

int main(void)
{
    uint32_t control = 0x01382037;

    explain(control);
    control = with_field(control, PORT_PARITY_MASK, PORT_PARITY_POS, 0);
    control = with_field(control, PORT_DIVIDER_MASK, PORT_DIVIDER_POS, 3750);
    explain(control);
    control &= ~PORT_RECEIVE;
    explain(control);
    return 0;
}
```

```output for=decode.c
0x01382037: on, send yes, receive yes, parity odd, 1 stop, divided by 312
0x0EA62007: on, send yes, receive yes, parity none, 1 stop, divided by 3750
0x0EA62003: on, send yes, receive no, parity none, 1 stop, divided by 3750
```

::: mental-model The stencil
Imagine a wide board with 32 small switches. Somebody has put labels under groups of them: "parity", "divider". You are to set one group anew. So you take a stencil with a hole, exactly as wide as this group, and put it onto the board. Now you can only reach the switches that you want to move. The mask is this stencil.

**Where this breaks down:** a hand moves the switches one after the other. The processor always writes all 32 at once. So the ones that the stencil covers are written, too, with the values that were read before. When this is dangerous is the subject of the next chapter.
:::

## Changing a register [Core]

In a real driver, `control` is not a variable, but a register. So changing means: read, calculate, write back.

```c
uint32_t control = PORT_CONTROL;                        /* read once */

control = with_field(control, PORT_PARITY_MASK, PORT_PARITY_POS, 0);
control = with_field(control, PORT_DIVIDER_MASK, PORT_DIVIDER_POS, 3750);
PORT_CONTROL = control;                                 /* write once */
```

Notice that there is a local variable in between. One could also write `PORT_CONTROL = with_field(PORT_CONTROL, ...)` twice. But then the port would work for a moment with the new parity and the old speed. And each access to a register costs time, because peripherals are slower than the core. So: **read once, calculate everything, write once.**

Look at the machine code, too. This is what the compiler for the chip makes out of `with_field`, if mask and position are constants:

```c file=inline.c part
#include "port.h"

#define PORT_CONTROL (*(volatile uint32_t *)0x40013800)

void set_divider(uint32_t divider)
{
    PORT_CONTROL = with_field(PORT_CONTROL, PORT_DIVIDER_MASK, PORT_DIVIDER_POS, divider);
}
```

```console
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - inline.c | sed -n '/^set_divider:/,/bx/p' | grep -v '@'
set_divider:
	ldr	r2, .L3
	ldr	r3, [r2, #2048]
	bfi	r3, r0, #16, #12
	str	r3, [r2, #2048]
	bx	lr
```

`r2` gets the address, and `ldr` reads the register. (The compiler has divided the address into two parts, 0x40013000 and 2048 = 0x800.) Of all the functions, masks and shifts, one single instruction is left between reading and writing: `bfi`, *bit field insert*. It puts the lowest 12 bits of `r0` to place 16 in `r3`. The clear way of writing costs nothing.

```quiz
Q: `reg |= 2u << 4;` is to set the field PARITY to `10`. When does this go wrong?
- [ ] never :: Try it with `11` as the old value.
- [x] if the lower bit of the field was already 1, for example with `11` :: Yes. `|` can only add ones. `11 | 10` remains `11`.
- [ ] if the register is `volatile` :: This does not change the calculation.
why: With fields: first empty the place, and then put in the new number.
```

## Reserved bits [Core]

In the table, there are bits without a name: *reserved*. They belong to nobody. Why not simply ignore them?

There are two kinds of danger. First: in the *next* version of the chip, this bit could have a meaning. A program that has always written a 1 there would suddenly switch on something that nobody knows. Second: some of these bits already do something today. The maker uses them for testing, and says nothing about it.

So the rule is: **leave reserved bits as they are.** Read, change only your own bits, write back. Never write a constant for the whole register, unless you have built the reserved bits into it with their reset value.

There is one exception: if the manual says explicitly what must be written there, for example "must be written as 0", then do that.

Let us look at a real peripheral. In each Cortex-M3, there is a small counter called *SysTick*. Its register LOAD contains the starting value, and only has 24 bits. The upper eight are reserved. What happens if one writes ones everywhere? (In a real program, this would break the rule from above. Here, on the emulator, it is an experiment.) We also try it with the register CONTROL of a serial port of the board:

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

```c file=reserved.c part
#include "say.h"

#define SYSTICK_LOAD (*(volatile uint32_t *)0xE000E014)
#define UART1_CONTROL (*(volatile uint32_t *)0x40005008)

int main(void)
{
    SYSTICK_LOAD = 0xFFFFFFFF;
    say_hex("SysTick LOAD ", SYSTICK_LOAD);
    UART1_CONTROL = 0xFFFFFFFF;
    say_hex("UART1 CONTROL", UART1_CONTROL);
    return 0;
}
```

```console needs="qemu-system-arm" setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -O2 -ffreestanding -nostdlib -T chip.ld startup.c say.c reserved.c -o reserved.elf"
$ qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -kernel reserved.elf
SysTick LOAD  0x00ffffff
UART1 CONTROL 0x0000007f
```

What was written is not what one reads. In these two registers, the reserved bits do not exist in the hardware. There is no memory for them, and they read as 0. (In others, they do exist, as in our CONTROL.) (This is also a good trick for finding out how many bits a register really has.)

This has an unpleasant consequence. If you want to wait 20,000,000 beats with SysTick, the number does not fit into 24 bits (at most 16,777,215). There is no error message. The upper bits are simply missing, and it waits for 3,222,784 beats instead. So a driver must check the range *before* writing.

::: mistake The value does not fit
```c file=toolarge.c std=gnu17 broken
#include <stdio.h>
#include "port.h"

int main(void)
{
    uint32_t control = 0x2000;
    unsigned int clock = 72000000;
    unsigned int divider = clock / 9600;            /* 7500: too large for 12 bits */

    control = with_field(control, PORT_DIVIDER_MASK, PORT_DIVIDER_POS, divider);
    printf("wanted %u, in the register %u\n", divider,
           (unsigned)get_field(control, PORT_DIVIDER_MASK, PORT_DIVIDER_POS));
    return 0;
}
```

```output for=toolarge.c
wanted 7500, in the register 3404
```

**What you see:** with 115200, everything works. With 9600, only garbage arrives.

**Why:** 7500 needs 13 bits. `with_field` has cut off the uppermost one. This has protected the neighbours, but the speed is wrong.

**How to avoid it:** check first: `if (divider > (PORT_DIVIDER_MASK >> PORT_DIVIDER_POS)) return false;`. The largest value of a field is always `mask >> pos`.
:::

## Exactly as wide as the register [Core]

A register has a fixed width, often 32 bits. So the type must be exactly as wide: `uint32_t`, and not `unsigned int` or even `long`. On a Cortex-M3, `unsigned int` and `unsigned long` also have 32 bits. But the same header is often used elsewhere, too: on a chip with 16 bits, `unsigned int` is too small. And in a test on your PC, `unsigned long` has 64 bits, so one access would reach over two registers.

And always **unsigned**. A shift such as `1 << 31` with a signed `int` is undefined behaviour, because the result does not fit. `1u << 31` is all right. In headers of chip makers, you therefore see `1UL << 31` or `0x80000000U`. (They are only made for the chip, where `unsigned long` has 32 bits.)

The width of the *access* also matters. With many chips, some registers may only be written with 32 bits. If you write a single byte into them, there is a bus fault, or the byte is copied to all four places. The manual says so with words like "This register can only be accessed by words (32-bit)". (On Arm, a *word* means 32 bits, and a *half-word* 16.)

Four kinds of registers behave differently when reading and writing. In the manual, letters say so:

| Letters | Meaning | In C |
|---|---|---|
| `rw` | read and write | `volatile uint32_t` |
| `r` | only read, for example a state | `const volatile uint32_t` |
| `w` | only write. What one reads is worthless | `volatile uint32_t`, and never use `\|=`, because it reads first |
| `rc_w1` | read, and set bits back to 0 by writing a 1 there | see the [next chapter](16-04-register-hazards.md) |

`const volatile` looks like a contradiction, but it is exactly right: *you* may not change it (`const`), but somebody else does (`volatile`).

::: tip Names that prevent mistakes
Take the names from the manual, letter by letter, even if you do not like them. Then one can search for them in both places. Always add the peripheral in front: `PORT_ON`, and not only `ON`. And never write bare numbers such as `reg |= 0x40;` in the program. After three weeks, nobody knows any more what 0x40 was.
:::

::: under-the-hood One bit, one wire
Why are the bits packed so densely, although addresses are not scarce? Because each bit of a register is a real wire in the chip. Bit 6 of CONTROL leads to the circuit that decides about stop bits. If one writes the register, the core puts 32 voltages onto 32 wires at the same moment, and the peripheral stores them. It would be a waste to use such a big transport for one single bit.
:::

::: wondering Would bit-fields in a structure not be much nicer?
`port->parity = 2;` looks wonderful. In [Bit-fields](08-07-bit-fields.md), you saw that the compiler decides about their arrangement. For registers, there is a second problem: you no longer see when it reads and when it writes. The details follow in [Register structs and vendor headers](16-05-register-structs-and-vendor-headers.md). Until then: masks and shifts. You find these in nearly all professional code.
:::

## The position from the mask [Deeper]

Giving both the mask and the position is unnecessary: the position is contained in the mask, namely as the number of zeros at its right end. GCC has a function for this, `__builtin_ctz` (*count trailing zeros*). With a constant mask, it is already calculated when compiling:

```c file=ctz.c std=gnu17
#include <stdint.h>
#include <stdio.h>

#define FIELD_GET(mask, reg)    (((reg) & (mask)) >> __builtin_ctz(mask))
#define FIELD_PREP(mask, value) (((uint32_t)(value) << __builtin_ctz(mask)) & (mask))

#define DIVIDER_MASK 0x0FFF0000u
#define PARITY_MASK  0x00000030u

int main(void)
{
    /* 0x2000 after the reset, and ON */
    uint32_t control = 0x2001 | FIELD_PREP(DIVIDER_MASK, 312) | FIELD_PREP(PARITY_MASK, 2);

    printf("0x%08X\n", (unsigned)control);
    printf("%u %u\n", (unsigned)FIELD_GET(DIVIDER_MASK, control),
           (unsigned)FIELD_GET(PARITY_MASK, control));
    return 0;
}
```

```output for=ctz.c
0x01382021
312 2
```

Macros with these names exist in the Linux kernel, and similar ones in Zephyr. There, they also check when compiling whether a constant fits into its field.

## Single bits with an address of their own [Expert]

- **Bit-banding:** the Cortex-M3 has a curious ability. For the first megabyte of the RAM and of the peripherals, there is a second area in which each single *bit* has an address of its own. Writing 1 there sets exactly this bit, in one step. For bit `b` of the byte at `0x40000000 + n`, the address is `0x42000000 + n * 32 + b * 4`. Newer cores no longer have this.
- **Order:** accesses to `volatile` registers take place in the order of the program. With normal memory in between, the compiler may move things. And between two *different* buses, the later write can arrive first. For such cases, there is the instruction `dsb` (see [Memory ordering](13-14-memory-ordering.md)).
- **`with_field` as a function or as a macro:** as `static inline`, the types are checked, and each argument is evaluated only once. As a macro, an argument could be evaluated twice. If this argument is a register, it is then read twice, without anybody noticing.
- **The value of an assignment:** in `a = REG = 5;`, the compiler may read `REG` again in order to get the value for `a`, but it need not (section 6.5.16 of the C standard leaves this open, in a footnote even explicitly for `volatile`). So never use the value of such an assignment.

## Exercises [Core]

::: exercise 1 Take it apart
Without a computer: what does the number `0x0EA6206B` mean for the register CONTROL from this chapter? On or off, send, receive, parity, stop bits, divider? And there is something that ought not to be. Then check with this program:

```c file=ex1.c std=gnu17
#include <stdio.h>
#include "port.h"

int main(void)
{
    uint32_t c = 0x0EA6206B;

    printf("%d %d %d\n", (c & PORT_ON) != 0, (c & PORT_SEND) != 0, (c & PORT_RECEIVE) != 0);
    printf("%u\n", (unsigned)get_field(c, PORT_PARITY_MASK, PORT_PARITY_POS));
    printf("%d\n", (c & PORT_STOP_TWO) != 0);
    printf("%u\n", (unsigned)get_field(c, PORT_DIVIDER_MASK, PORT_DIVIDER_POS));
    return 0;
}
```

::: hint
The last two digits, `6B`, are `0110 1011`. And 0xEA6 is 14 · 256 + 10 · 16 + 6.
:::

::: solution
```output for=ex1.c
1 1 0
2
1
3750
```

- `1011`: ON is 1, SEND is 1, RECEIVE is 0. And bit 3 is 1, although it is reserved, and is 0 after the reset! Somebody has overwritten it.
- `0110`: PARITY is `10`, even. STOP is 1, so two stop bits.
- The divider is 3750. With 36 MHz, this makes 9600 bits per second.
:::
:::

::: exercise 2 Set it up
Complete `port_settings`. It calculates the value for CONTROL out of the present one: switched on, with sender and receiver, the wanted parity, one stop bit, and the divider for the speed. The divider is `clock / speed`, rounded down. Reserved bits remain. The first test should give `0x01382007`, and the second one `0x0EA6202F`. If the divider is 0 or does not fit into its field, it returns `false`, and changes nothing.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>
#include "port.h"

/* parity: PORT_PARITY_NONE, _EVEN or _ODD */
static bool port_settings(uint32_t *control, uint32_t clock, uint32_t speed, uint32_t parity)
{
    /* TODO */
    (void)control;
    (void)clock;
    (void)speed;
    (void)parity;
    return true;
}

static void test(uint32_t control, uint32_t clock, uint32_t speed, uint32_t parity)
{
    bool ok = port_settings(&control, clock, speed, parity);

    printf("%s 0x%08X\n", ok ? "ok    " : "refuse", (unsigned)control);
}

int main(void)
{
    test(0x00002000, 36000000, 115200, PORT_PARITY_NONE);
    test(0x0FFF2078, 36000000, 9600, PORT_PARITY_EVEN);
    test(0x00002000, 36000000, 1200, PORT_PARITY_NONE);
    test(0x00002000, 9600, 115200, PORT_PARITY_NONE);
    return 0;
}
```

::: hint
In the second test, there are old values in all fields. So a simple `|=` is not enough.
:::

::: hint
`parity` is already in the right place. So the field is emptied, and then `| parity`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdio.h>
#include "port.h"

/* parity: PORT_PARITY_NONE, _EVEN or _ODD */
static bool port_settings(uint32_t *control, uint32_t clock, uint32_t speed, uint32_t parity)
{
    uint32_t divider = clock / speed;
    uint32_t c = *control;

    if (divider == 0 || divider > PORT_DIVIDER_MASK >> PORT_DIVIDER_POS) {
        return false;
    }
    c = (c & ~PORT_PARITY_MASK) | parity;
    c = with_field(c, PORT_DIVIDER_MASK, PORT_DIVIDER_POS, divider);
    c &= ~PORT_STOP_TWO;
    c |= PORT_ON | PORT_SEND | PORT_RECEIVE;
    *control = c;
    return true;
}

static void test(uint32_t control, uint32_t clock, uint32_t speed, uint32_t parity)
{
    bool ok = port_settings(&control, clock, speed, parity);

    printf("%s 0x%08X\n", ok ? "ok    " : "refuse", (unsigned)control);
}

int main(void)
{
    test(0x00002000, 36000000, 115200, PORT_PARITY_NONE);
    test(0x0FFF2078, 36000000, 9600, PORT_PARITY_EVEN);
    test(0x00002000, 36000000, 1200, PORT_PARITY_NONE);
    test(0x00002000, 9600, 115200, PORT_PARITY_NONE);
    return 0;
}
```

```output for=ex2.c
ok     0x01382007
ok     0x0EA6202F
refuse 0x00002000
refuse 0x00002000
```

In the second test, bit 3 (reserved) was 1 before, and is still 1 afterwards. This is right: it is not our business.
:::
:::

::: exercise 3 The wrong mode
Each pin of a chip has a field of two bits in the register MODE, which says what the pin is used for. There are four possibilities: 00 input, 01 output, 10 and 11 for other purposes. Pin 0 uses the bits 1 and 0, pin 1 the bits 3 and 2, and so on up to pin 15. The function should change the mode of one pin. Repair it.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static uint32_t set_mode(uint32_t reg, unsigned int pin, uint32_t mode)
{
    return reg | mode << pin;
}

int main(void)
{
    uint32_t reg = 0xC000000F;              /* pins 0, 1 and 15: 11 */

    reg = set_mode(reg, 5, 1);
    printf("0x%08X\n", (unsigned)reg);
    reg = set_mode(reg, 0, 2);
    printf("0x%08X\n", (unsigned)reg);
    reg = set_mode(reg, 15, 0);
    printf("0x%08X\n", (unsigned)reg);
    return 0;
}
```

::: hint
Two mistakes: at which bit does the field of pin 5 begin? And what about the old value?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static uint32_t set_mode(uint32_t reg, unsigned int pin, uint32_t mode)
{
    unsigned int pos = pin * 2;

    return (reg & ~(3u << pos)) | (mode & 3u) << pos;
}

int main(void)
{
    uint32_t reg = 0xC000000F;              /* pins 0, 1 and 15: 11 */

    reg = set_mode(reg, 5, 1);
    printf("0x%08X\n", (unsigned)reg);
    reg = set_mode(reg, 0, 2);
    printf("0x%08X\n", (unsigned)reg);
    reg = set_mode(reg, 15, 0);
    printf("0x%08X\n", (unsigned)reg);
    return 0;
}
```

```output for=ex3.c
0xC000040F
0xC000040E
0x0000040E
```

Such registers with one small field for each pin exist in most chips. The calculation `pin * width` is the most frequent one in drivers for pins.
:::
:::

::: exercise 4 A decoder for the command line
Write `ex4.c`. `./ex4 VALUE HIGH LOW` prints the number in the bits HIGH to LOW of VALUE, first in hexadecimal, then in decimal, then in binary with exactly as many places as the field has bits: `0x138 312 000100111000`. VALUE has 32 bits at most, and is read with base 0 (so `0x...` or decimal). It must be 31 >= HIGH >= LOW >= 0. Otherwise, `Usage: ex4 VALUE HIGH LOW` on stderr and 2.

Pay attention to the case of all 32 bits: `./ex4 0xFFFFFFFF 31 0`.

::: hint
The width is `high - low + 1`. A mask with 32 ones is not `(1u << 32) - 1`, because this shift is undefined.
:::

::: solution
```c file=ex4.c std=gnu17 args="0x01382037 27 16"
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static bool parse(const char *text, unsigned long largest, uint32_t *value)
{
    char *end = NULL;

    errno = 0;

    unsigned long n = strtoul(text, &end, 0);

    if (end == text || *end != '\0' || text[0] == '-' || errno != 0 || n > largest) {
        return false;
    }
    *value = (uint32_t)n;
    return true;
}

int main(int argc, char *argv[])
{
    uint32_t value = 0;
    uint32_t high = 0;
    uint32_t low = 0;

    if (argc != 4 || !parse(argv[1], UINT32_MAX, &value) || !parse(argv[2], 31, &high)
        || !parse(argv[3], 31, &low) || high < low) {
        fprintf(stderr, "Usage: ex4 VALUE HIGH LOW\n");
        return 2;
    }

    uint32_t width = high - low + 1;
    uint32_t field = value >> low & (UINT32_MAX >> (32 - width));

    printf("0x%X %u ", (unsigned)field, (unsigned)field);
    for (uint32_t i = width; i > 0; i--) {
        putchar(field >> (i - 1) & 1u ? '1' : '0');
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c
0x138 312 000100111000
```

```output for=ex4.c args="0xFFFFFFFF 31 0"
0xFFFFFFFF 4294967295 11111111111111111111111111111111
```

```output for=ex4.c args="0x01382037 5 4"
0x3 3 11
```

```output for=ex4.c args="5 2 3" exit=2
Usage: ex4 VALUE HIGH LOW
```

`UINT32_MAX >> (32 - width)` makes a mask with `width` ones at the right end, also for 32. (The width is at least 1, so one never shifts by 32.)
:::
:::

::: challenge 5 The table as data
Write `ex5.c`: a decoder that knows the table of the manual as *data*. For each field, there is one entry with name, highest bit, lowest bit, and the value after reset. `./ex5 VALUE` prints each field of CONTROL in the order from bit 0 upwards, as `NAME = NUMBER` in decimal. Behind fields that are *not* reserved, nothing more follows. Reserved ones are only printed if they differ from the reset value, as `reserved 3 = 1, should be 0`, or `reserved 15 to 7 = 65, should be 64`. If all reserved bits are right, the last line is `reserved: ok`. Wrong use: `Usage: ex5 VALUE` on stderr and 2.

With `0x01382037`, it is: ON 1, SEND 1, RECEIVE 1, PARITY 3, STOP 0, DIVIDER 312, reserved ok.

Check at the start of the program that the table has neither gaps nor overlaps: each of the 32 bits belongs to exactly one entry. If not, `table is wrong`, and 1.

::: hint
For the check, calculate the mask of each entry, and collect them with `|`. If one of them has a bit in common with those collected before, there is an overlap. In the end, `0xFFFFFFFF` must be there.
:::

::: solution
```c file=ex5.c std=gnu17 args="0x01382037"
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct field {
    const char *name;                   /* NULL: reserved */
    unsigned int high;
    unsigned int low;
    uint32_t after_reset;
};

static const struct field control[] = {
    {"ON", 0, 0, 0}, {"SEND", 1, 1, 0}, {"RECEIVE", 2, 2, 0}, {NULL, 3, 3, 0},
    {"PARITY", 5, 4, 0}, {"STOP", 6, 6, 0}, {NULL, 15, 7, 0x40},
    {"DIVIDER", 27, 16, 0}, {NULL, 31, 28, 0}
};

enum { FIELDS = sizeof control / sizeof control[0] };

/* The largest number that fits into the field. */
static uint32_t largest(const struct field *f)
{
    return UINT32_MAX >> (31 - (f->high - f->low));
}

/* Every bit must belong to exactly one entry. */
static bool table_is_right(const struct field *fields, size_t count)
{
    uint32_t seen = 0;

    for (size_t i = 0; i < count; i++) {
        uint32_t mask = largest(&fields[i]) << fields[i].low;

        if ((seen & mask) != 0) {
            return false;
        }
        seen |= mask;
    }
    return seen == UINT32_MAX;
}

/* true if it is reserved and wrong. */
static bool print_field(const struct field *f, uint32_t reg)
{
    uint32_t value = reg >> f->low & largest(f);

    if (f->name != NULL) {
        printf("%s = %u\n", f->name, (unsigned)value);
        return false;
    }
    if (value == f->after_reset) {
        return false;
    }
    printf("reserved %u", f->high);
    if (f->high != f->low) {
        printf(" to %u", f->low);
    }
    printf(" = %u, should be %u\n", (unsigned)value, (unsigned)f->after_reset);
    return true;
}

int main(int argc, char *argv[])
{
    char *end = NULL;
    bool wrong = false;

    if (!table_is_right(control, FIELDS)) {
        printf("table is wrong\n");
        return 1;
    }
    errno = 0;

    unsigned long n = argc == 2 ? strtoul(argv[1], &end, 0) : 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || errno != 0 || n > UINT32_MAX) {
        fprintf(stderr, "Usage: ex5 VALUE\n");
        return 2;
    }
    for (size_t i = 0; i < FIELDS; i++) {
        wrong = print_field(&control[i], (uint32_t)n) || wrong;
    }
    if (!wrong) {
        printf("reserved: ok\n");
    }
    return 0;
}
```

```output for=ex5.c
ON = 1
SEND = 1
RECEIVE = 1
PARITY = 3
STOP = 0
DIVIDER = 312
reserved: ok
```

```output for=ex5.c args="0x0EA6206B"
ON = 1
SEND = 1
RECEIVE = 0
reserved 3 = 1, should be 0
PARITY = 2
STOP = 1
DIVIDER = 3750
```

```output for=ex5.c args="0x20FF"
ON = 1
SEND = 1
RECEIVE = 1
reserved 3 = 1, should be 0
PARITY = 3
STOP = 1
reserved 15 to 7 = 65, should be 64
DIVIDER = 0
```

```output for=ex5.c args="" exit=2
Usage: ex5 VALUE
```

Debuggers do exactly this. The makers of the chips publish the tables as files in the format *SVD*, and the debugger shows each field by its name. The same files are used to generate headers.
:::
:::

## Quiz [Core]

```quiz
Q: The field MODE has the bits 9 to 8. What is its mask?
- [ ] `2u << 8` :: This is only bit 9.
- [x] `3u << 8` :: Yes. Two ones, moved to place 8.
- [ ] `9u << 8` :: The numbers of the bits are not a value.
why: A field with n bits has the mask `((1u << n) - 1) << pos`.

Q: Why does `with_field` first calculate `reg & ~mask`?
- [ ] in order to delete the reserved bits :: They are not in the mask, so they remain.
- [ ] because the register is `volatile` :: This has nothing to do with it.
- [x] in order to remove the old number before the new one goes in :: Yes. Otherwise, old ones would remain standing.
why: `|` can only add ones.

Q: The manual says: "Bits 31:8 reserved, must be kept at reset value." What do you do?
- [x] read, change only your bits, write back :: Yes. Then the others stay as they were.
- [ ] always write 0 there :: The reset value could be something else.
- [ ] nothing, the hardware ignores them :: Perhaps today, but not in the next version.
why: What belongs to nobody is left alone.

Q: Why `1u << 31`, and not `1 << 31`?
- [ ] It is faster :: The machine code is the same.
- [x] With a signed `int`, the result does not fit, and this is undefined :: Yes. 2³¹ is one more than the largest `int`.
- [ ] `volatile` only works with unsigned types :: It works with all of them.
why: For bits, always use unsigned types.

Q: You set DIVIDER to 5000, but the field has 12 bits. What is in the register afterwards?
- [ ] 5000 :: It needs 13 bits.
- [ ] 4095, the largest value :: Nobody limits it.
- [x] 904 :: Yes. 5000 - 4096. The uppermost bit is cut off, without a message.
why: So check before writing: `value <= mask >> pos`.
```

::: summary
- A register often contains several fields. The table in the manual says which bits belong to what.
- For each field, there are a position and a mask. Getting out: `(reg & mask) >> pos`. Putting in: empty first, and then `|`.
- Read once, calculate everything in a variable, write once.
- Reserved bits stay as they are.
- Check whether a value fits into its field. Cutting off happens silently.
- `volatile uint32_t`, unsigned, exactly as wide as the register.

| Task | Code |
|---|---|
| set a bit | `reg \|= BIT;` |
| delete a bit | `reg &= ~BIT;` |
| test a bit | `if (reg & BIT)` |
| read a field | `(reg & MASK) >> POS` |
| change a field | `reg = (reg & ~MASK) \| (value << POS & MASK);` |
| largest value | `MASK >> POS` |
| only for reading | `const volatile uint32_t` |
:::

"Read, change, write back": three steps. As long as nobody else is there, this is perfect. But what if an interrupt comes between the first and the third step, and changes the same register? And why does `|=` do exactly the wrong thing with some registers, although it only sets one bit? These are the [hazards](16-04-register-hazards.md) of registers.
