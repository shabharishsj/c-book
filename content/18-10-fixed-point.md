# Fixed point

A small riddle. A cheap chip can only calculate with whole numbers. It has no circuit for numbers with a decimal point. In its memory, there are these three whole numbers:

| Name | Value in memory |
|---|---|
| length | 384 |
| width | 576 |
| area | 864 |

And yet, it has just calculated correctly that a table of 1.5 by 2.25 metres has an area of 3.375 square metres. How do these numbers fit together? Divide each of them by 256, and look at what comes out.

384 / 256 is 1.5, 576 / 256 is 2.25, and 864 / 256 is 3.375. So the chip does not store the number itself, but how many 256ths it contains. For the chip, they are perfectly normal whole numbers. Only you know that they mean fractions.

You know the idea from the thermostat, which has calculated in tenths of a degree from the beginning. This is called **fixed point**: the point is always at the same place, and nobody stores where it is. This chapter turns the trick into a method.

::: goals
- Convert numbers into fixed point and back
- Multiply and divide without losing the point or the upper bits
- Read names such as Q16.16 and Q15, and choose a format
- Say what happens at the edge of the range, and use saturation
- Avoid the filter that never arrives
:::

## A number and a secret [Core]

Every number in fixed point consists of two parts: an integer in memory, the **raw value**, and a **scale** that is only in your head (and in the comment):

`real value = raw value / scale`

The thermostat has the scale 10. For calculating, a power of two is more convenient, such as 256 or 65,536, because then the processor can shift instead of dividing. Here are the four basic operations with the scale 256:

```c file=four.c std=gnu17
#include <stdint.h>
#include <stdio.h>

enum { ONE = 256 };                             /* the raw value of 1.0 */

static void show(const char *name, int32_t raw)
{
    printf("%-9s raw %5d means %.4f\n", name, (int)raw, (double)raw / ONE);
}

int main(void)
{
    const int32_t a = 384;                      /* 1.5 */
    const int32_t b = 576;                      /* 2.25 */

    show("a", a);
    show("b", b);
    show("a + b", a + b);
    show("a * b ?", a * b);                     /* BROKEN - do not copy */
    show("a * b", a * b / ONE);
    show("a / b ?", a / b);                     /* BROKEN - do not copy */
    show("a / b", a * ONE / b);
    return 0;
}
```

```output for=four.c predict
a         raw   384 means 1.5000
b         raw   576 means 2.2500
a + b     raw   960 means 3.7500
a * b ?   raw 221184 means 864.0000
a * b     raw   864 means 3.3750
a / b ?   raw     0 means 0.0000
a / b     raw   170 means 0.6641
```

- **Adding and subtracting** work without any change. 384 parts and 576 parts are 960 parts. Comparing works, too.
- **Multiplying** needs a correction. Each factor carries the scale in it, so the result contains it twice: 256 x 256. One of them has to go. So divide by 256 *afterwards*.
- **Dividing** needs the opposite. In 384 / 576, the two scales cancel each other out. The result is the plain quotient, 0.67, without any scale. As an integer, this is cut off to 0. So multiply by 256 *beforehand*: 384 x 256 / 576 is 170, and this means 0.664.

::: mental-model Paying in cents
A shop calculates in cents. 150 cents plus 225 cents are 375 cents, and nobody has to think of a decimal point. But what is 150 cents *times* 225 cents? 33,750 "square cents", and one euro has 10,000 of them. Whoever forgets this writes 337.50 on the bill instead of 3.375.

The unit "cent" is not on the coin tray. Everybody in the shop has to know it. If a new colleague thinks that it contains euros, the total is wrong by a factor of 100, and no machine notices it.

**Where this breaks down:** a shop rounds a few times per day. A control loop rounds a thousand times per second, and always in the same direction. So here, you have to think about rounding.
:::

So the unit is a secret between you and your code. Do not keep it to yourself. Write it into the name of the type or the variable. A structure with only one member is even better, because then the compiler refuses to mix the two kinds of numbers. You have seen this in [Inline functions](09-06-inline-functions.md).

## The names of the formats [Core]

The usual scales have names of the form Qm.n. **Q16.16** means: 16 bits in front of the point, 16 bits behind it. The number behind the point says how fine the steps are, and the one in front of it how large the values may become:

| Format | Type | Scale | Range | Smallest step |
|---|---|---|---|---|
| Q8.8 | `int16_t` | 256 | -128 to about 127.996 | 0.0039 |
| Q16.16 | `int32_t` | 65,536 | -32768 to about 32767.99998 | 0.000015 |
| Q24.8 | `int32_t` | 256 | about -8.4 to 8.4 million | 0.0039 |
| Q15 | `int16_t` | 32,768 | -1 to about 0.99997 | 0.00003 |
| Q31 | `int32_t` | 2,147,483,648 | -1 to just below 1 | 0.0000000005 |

**Q15** and **Q31** have no digits in front of the point at all (apart from the sign). That is why one leaves out the first number of the name. (Written out, Q15 would be Q1.15: one bit for the sign, 15 behind the point.) They are the formats for sound and other signals: "1" is the full volume, and nothing is louder.

```layers alt="The 32 bits of a Q16.16 number: 16 bits for the whole part, with the sign, and 16 bits for the fraction. 2.25 is 0002 4000 in hexadecimal."
**Q16.16** | sign and whole part, 16 bits | fraction, 16 bits
**2.25** | `0002` | `4000` (in hexadecimal, a quarter of `10000`)
```

(Careful: not all books count the sign in the same way. Some call the same format Q15.16, because one of the 16 bits in front is the sign. If you read a manual, look at the range that is given, and not at the name.)

How do you choose? In this order: first the *largest* value that can ever occur, also in the middle of a calculation. This gives the bits in front of the point. Everything that is left goes behind it.

An example: the largest value is 1000, and it can also be negative. 9 bits reach only up to 511, and 10 bits up to 1023. With one bit for the sign, this makes 11 bits in front of the point. In 32 bits, 21 are left for behind it: Q11.21.

## A small library [Core]

This is Q16.16 in the form in which you can use it. Look at the types in the multiplication:

```c file=q16.h
#ifndef Q16_H
#define Q16_H

#include <stdint.h>

/* Q16.16: the raw value is the number times 65536. */
typedef int32_t q16;

enum { Q16_ONE = 65536 };

/* For constants: Q16(1.5). The compiler calculates it, not the chip. */
#define Q16(x) ((q16)((x) * 65536.0 + ((x) >= 0 ? 0.5 : -0.5)))

static inline q16 q16_from_int(int n)
{
    return (q16)(n * Q16_ONE);
}

/* Rounded to the nearest whole number. */
static inline int q16_to_int(q16 a)
{
    return (int)(((int64_t)a + (a >= 0 ? Q16_ONE / 2 : -Q16_ONE / 2)) / Q16_ONE);
}

/* The result must fit into the range. Nobody checks this here. */
static inline q16 q16_mul(q16 a, q16 b)
{
    int64_t product = (int64_t)a * b;           /* up to 64 bits */

    return (q16)((product + (product >= 0 ? Q16_ONE / 2 : -Q16_ONE / 2)) / Q16_ONE);
}

/* b must not be 0. */
static inline q16 q16_div(q16 a, q16 b)
{
    return (q16)((int64_t)a * Q16_ONE / b);
}

#endif
```

**The product needs 64 bits.** 2.0 times 3.0 is 131,072 x 196,608 as raw values, so 25,769,803,776. This does not fit into 32 bits, although the result, 6.0, fits easily. So first convert to `int64_t`, *then* multiply. `(int64_t)(a * b)` would be too late. On a Cortex-M3, this is cheap: there is one instruction, `smull`, which multiplies two 32-bit numbers and delivers 64 bits.

**Rounding.** An integer division cuts off everything behind the point. If you add a half beforehand (for negative numbers: subtract it), the result is the *nearest* number. This is what `? Q16_ONE / 2 : -Q16_ONE / 2` does. The error of a single product without it is tiny. If you add up a thousand products, all these small losses add up as well.

**The macro `Q16`** contains a floating-point number, but only for the compiler. It calculates the constant when it builds the program. In the machine code, there is only the finished integer.

```c file=use.c std=gnu17
#include <stdio.h>
#include "q16.h"

/* Prints with three digits, without any floating point. */
static void show(const char *name, q16 a)
{
    int64_t thousandths = ((int64_t)a * 1000 + (a >= 0 ? 32768 : -32768)) / Q16_ONE;
    int64_t positive = thousandths < 0 ? -thousandths : thousandths;

    printf("%s %s%d.%03d\n", name, thousandths < 0 ? "-" : "", (int)(positive / 1000),
           (int)(positive % 1000));
}

int main(void)
{
    const q16 celsius = Q16(-12.4);
    const q16 fahrenheit = q16_mul(celsius, Q16(1.8)) + q16_from_int(32);

    show("fahrenheit:", fahrenheit);
    show("a third:   ", q16_div(q16_from_int(1), q16_from_int(3)));
    show("very small:", q16_mul(Q16(0.01), Q16(0.01)));
    printf("rounded: %d and %d\n", q16_to_int(Q16(2.5)), q16_to_int(Q16(-2.5)));
    return 0;
}
```

```output for=use.c
fahrenheit: 9.680
a third:    0.333
very small: 0.000
rounded: 3 and -3
```

-12.4 times 1.8 plus 32 is 9.68. Right. But 0.01 times 0.01 is 0.0001, and this is shown as 0.000. The raw value of 0.01 is 655, and 655 x 655 / 65536 is about 7. So 7 steps are left, and they mean 0.000107. With only three digits, one does not see them. The smaller the numbers, the fewer digits they have. A `float` would move its point here, and keep all its digits. This is the price: **in fixed point, you have to think about the size of your numbers yourself.**

### Is it worth it?

A Cortex-M3 has no circuit for `float`. Each addition is a call of a function from the library, with dozens of instructions. We count roughly how much longer this takes. The timer runs with the simulated instructions here:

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

```c file=speed.c part
#include "q16.h"
#include "say.h"

#define TIMER0_CONTROL (*(volatile uint32_t *)0x40000000)
#define TIMER0_VALUE   (*(volatile uint32_t *)0x40000004)
#define TIMER0_RELOAD  (*(volatile uint32_t *)0x40000008)

enum { ROUNDS = 10000 };

int main(void)
{
    volatile float f = 1.0f;
    volatile q16 q = Q16_ONE;
    uint32_t start = 0;
    uint32_t with_float = 0;
    uint32_t with_fixed = 0;

    TIMER0_RELOAD = 0xFFFFFFFF;
    TIMER0_VALUE = 0xFFFFFFFF;
    TIMER0_CONTROL = 1;
    start = TIMER0_VALUE;
    for (int i = 0; i < ROUNDS; i++) {
        f = f * 0.75f + 0.5f;
    }
    with_float = start - TIMER0_VALUE;
    start = TIMER0_VALUE;
    for (int i = 0; i < ROUNDS; i++) {
        q = q16_mul(q, Q16(0.75)) + Q16(0.5);
    }
    with_fixed = start - TIMER0_VALUE;
    say(with_float > 3 * with_fixed ? "float takes more than 3 times as long\n"
                                    : "no large difference\n");
    say_hex("the last value:", (uint32_t)q);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build speed.c -o speed.elf
$ board -kernel speed.elf
float takes more than 3 times as long
the last value: 0x0001ffff
```

(QEMU counts instructions, not cycles. So on a real chip, the factor will be a different one, but in the same direction. The last value should be 2.0, because 2 x 0.75 + 0.5 is 2 again. This would be `0x20000`. One single step is missing: the value has crept closer and closer to 2.0, and at the last step, the difference was so small that rounding made it disappear.)

In addition, the functions for `float` need about one to two kilobytes of flash, and those for `double` even more. And there is one more advantage: fixed point gives exactly the same result on every chip and on the PC, bit by bit. This makes testing easy.

If your chip *has* a floating-point unit (many with a Cortex-M4F or M7 do), take `float`, and be glad. Then fixed point is needed only for special cases, such as money or exact repeatability.

::: fun-fact Monsters without a decimal point
In December 1993, the game Doom was released. It showed rooms, stairs and monsters that seemed to have depth, up to 35 pictures per second, on normal PCs. Many of these had a processor 386 or 486SX, and those had no unit for floating-point numbers.

So the developers did without them. In the source code, which was published in 1997, there is a small file with the name `m_fixed.c`. In it stands `typedef int fixed_t;` with 16 bits behind the point, and a function `FixedMul`, which multiplies two numbers and then shifts by 16. Every position, every wall and every flying ball of fire is calculated with it. It is the same Q16.16 as in our `q16.h`.

What it teaches: the format was sufficient because the developers knew their numbers. No level is larger than 32,768 units, and a difference of 1/65536 of a unit cannot be seen by anybody.
:::

## When it becomes too large: saturation [Core]

Digital sound is a long row of numbers, the *samples*, thousands per second. Two sounds are mixed by adding them, number by number. Both are quite loud here, 20,000 each, in a range up to 32,767:

```c file=mix.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static int16_t mix_wrapping(int16_t a, int16_t b)
{
    return (int16_t)(a + b);                    /* BROKEN - do not copy */
}

/* What does not fit becomes the nearest value that does. */
static int16_t mix_saturating(int16_t a, int16_t b)
{
    int32_t sum = (int32_t)a + b;

    return (int16_t)(sum > INT16_MAX ? INT16_MAX : sum < INT16_MIN ? INT16_MIN : sum);
}

int main(void)
{
    static const int16_t pairs[][2] = {{1000, 2000}, {20000, 20000}, {-30000, -5000}};

    for (int i = 0; i < 3; i++) {
        printf("%6d and %6d: %6d, or %6d\n", pairs[i][0], pairs[i][1],
               mix_wrapping(pairs[i][0], pairs[i][1]), mix_saturating(pairs[i][0], pairs[i][1]));
    }
    return 0;
}
```

```output for=mix.c
  1000 and   2000:   3000, or   3000
 20000 and  20000: -25536, or  32767
-30000 and  -5000:  30536, or -32768
```

The first result, behind the colon, is the one of `mix_wrapping`. There, two loud positive values become a *negative* one: 40,000 does not fit into 16 bits, and 40,000 - 65,536 is -25,536. In a loudspeaker, this is an ugly crack. With a motor control, it is worse: "a little too much power forwards" becomes "full power backwards".

In the second result, the value stays at the edge. This is called **saturation**. It is still wrong, but only a little, and in the right direction. For everything that goes to an output, this is nearly always what you want.

(The conversion of 40,000 into an `int16_t` is implementation-defined in C17. GCC takes the lower 16 bits. With `int32_t`, an overflow of an addition would even be undefined behaviour.)

The Cortex-M3 has an instruction of its own for this: `ssat` brings a number into the range of 16 bits (or any other number of bits), with saturation. The compiler often finds it by itself. With inline assembly, it looks like this:

```c file=ssat.c part
#include "say.h"

/* Cuts to 16 bits with sign: -32768 to 32767. */
static int32_t saturate16(int32_t value)
{
    int32_t result = 0;

    __asm__ ("ssat %0, #16, %1" : "=r" (result) : "r" (value) : "cc");
    return result;
}

int main(void)
{
    say_number("40000 becomes", (uint32_t)saturate16(40000));
    say_number("1234 becomes", (uint32_t)saturate16(1234));
    say_number("-99999 becomes minus", (uint32_t)-saturate16(-99999));
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build ssat.c -o ssat.elf
$ board -kernel ssat.elf
40000 becomes 32767
1234 becomes 1234
-99999 becomes minus 32768
```

With CMSIS, it is `__SSAT(value, 16)`. The Cortex-M4 also has additions that saturate by themselves (`qadd`, `qadd16`).

::: mistake The one case that does not fit
**What you see:** a multiplication in Q15 works for all test values. Once in a million times, a loud crack comes out of the loudspeaker.

**Why:** two numbers below 1 always give a number below 1. So the result always fits? Not quite. The range begins at -1 *exactly*. And (-1) x (-1) is +1, which does not exist in Q15. As raw values: -32768 x -32768 / 32768 = 32768, and this is one too many.

**How to avoid it:** saturate the result. Or keep -32768 out of the data from the beginning. In your tests, always include the smallest number of the type.
:::

## The filter that never arrives [Core]

This smoothing filter is in countless devices. The new value moves by a sixteenth of the distance towards the measured one, each time: `y += (x - y) / 16`. The measured value is 100 all the time. After 1000 steps, `y` should be at 100:

```c file=stuck.c std=gnu17
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    int32_t coarse = 0;                         /* whole numbers: BROKEN */
    int32_t fine = 0;                           /* the same in Q24.8 */

    for (int i = 0; i < 1000; i++) {
        coarse += (100 - coarse) / 16;
        fine += (100 * 256 - fine) / 16;
    }
    printf("whole numbers: %d\n", (int)coarse);
    printf("with 8 bits behind the point: %.2f\n", fine / 256.0);
    return 0;
}
```

```output for=stuck.c
whole numbers: 85
with 8 bits behind the point: 99.94
```

The first one is stuck at 85. The distance is 15 there, and 15 / 16 is 0. So nothing moves any more, no matter how long you wait. A heating control with this filter would always read 15 degrees too little.

The second one calculates with 8 more bits. It gets stuck as well, but only just before the end, at a distance of about 0.06.

The rule: **inside a loop that adds up small steps, you need more bits behind the point than at the output.** For a filter with 1/16, at least 4 more, because dividing by 16 costs 4 bits. Only at the very end, you round to the format that is needed.

::: tip Test with the PC as the ruler
Write the same calculation a second time with `double`, on the PC. Let both run with thousands of values, and look at the largest difference. If it is larger than you expect, somewhere an intermediate result has too few bits, or it overflows. This test takes ten minutes, and it finds nearly every mistake of this chapter.
:::

::: mistake Shifting negative numbers
**What you see:** a value around zero drifts slowly downwards.

**Why:** for speed, somebody has replaced `/ 256` with `>> 8`. For positive numbers, this is the same. But `-1 / 256` is 0, and `-1 >> 8` is -1. The shift always rounds down, and the division towards zero. If many small negative numbers are added up, each one makes the sum smaller by 1, although it should have been 0.

In addition, the result of `>>` with a negative number is implementation-defined in C17. GCC does what one expects here, and fills up with the sign.

**How to avoid it:** write the division. The compiler knows the fast instructions for it anyway. If you shift on purpose, first add a half: `(x + 128) >> 8`. This rounds to the nearest number, for negative ones as well.
:::

::: in-firmware Where the scale often comes from
Often you do not choose the scale. It comes from the hardware: an ADC with 12 bits and a reference of 3.3 volts counts in 3300/4096 millivolts. The thermometer TMP105 counts in sixteenths of a degree, so its values have 4 bits behind the point from the beginning. Leave the values in *their* scale for as long as possible, and convert only once, at the end. Each conversion in between costs time and accuracy.
:::

::: wondering
**Why not simply take tenths or hundredths?** For values that a person types in or reads, this is even better: 0.1 is exact there, and in binary fixed point it is not. For filters and controls that multiply a lot, a power of two is faster.

**Is fixed point less exact than `float`?** Not in general. A `float` has 24 bits for its digits, no matter how large the number is. Q16.16 has 32 bits, but small numbers use only some of them. So for numbers close to the upper end of the range, fixed point is even more exact. For very small ones, `float` wins.

**Is there a type for it in C?** There is an extension of the standard (ISO/IEC TR 18037) with types such as `_Fract` and `_Accum`. GCC knows them for some chips. They are rarely used. Nearly everybody writes a small header, as above.
:::

## A sine without a library [Deeper]

For the sine, one often takes a table, and draws a straight line between the entries. With 16 steps for a quarter of the circle, this is exact enough for sound signals and motors. The program first finds out in which quarter of the circle the angle lies. In the second and fourth one, the curve is the mirror image of the first one, so it goes through the table backwards. `i` is the entry in front of the angle, and `between` (0 to 1023) says how far it is on the way to the next one. The angle is also a fixed-point number: a full circle is 65,536, so an `uint16_t` overflows just when the circle is complete. This is no mistake here, but just what one wants:

```c file=sine.c std=gnu17 flags="-lm"
#include <math.h>
#include <stdint.h>
#include <stdio.h>

/* sin(i * 90 / 16 degrees) in Q15 */
static const int16_t table[17] = {
    0, 3212, 6393, 9512, 12539, 15446, 18204, 20787, 23170,
    25329, 27245, 28898, 30273, 31356, 32137, 32609, 32767
};

/* angle: 65536 is a full circle. */
static int32_t sine(uint16_t angle)
{
    unsigned int quarter = angle >> 14;
    unsigned int rest = angle & 0x3FFF;
    unsigned int i = 0;
    int32_t between = 0;
    int32_t value = 0;

    if (quarter & 1u) {
        rest = 0x4000 - rest;                   /* 2nd and 4th: a mirror image */
    }
    i = rest >> 10;
    between = (int32_t)(rest & 0x3FF);          /* 0 to 1023 */
    value = i == 16 ? table[16]
                    : table[i] + (table[i + 1] - table[i]) * between / 1024;
    return quarter >= 2 ? -value : value;
}

int main(void)
{
    double worst = 0;

    for (unsigned int angle = 0; angle < 65536; angle++) {
        double right = sin(angle * 2 * acos(-1.0) / 65536);

        worst = fmax(worst, fabs(sine((uint16_t)angle) / 32768.0 - right));
    }
    printf("30 degrees: %d of 32768\n", (int)sine(65536 / 12));
    printf("largest error: %.4f\n", worst);
    return 0;
}
```

```output for=sine.c
30 degrees: 16364 of 32768
largest error: 0.0013
```

17 numbers with 2 bytes each, and the largest error is about a thousandth. With 64 steps, it would be about 16 times smaller, because the error of a straight line falls with the square of the distance.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-10/`.

::: exercise 1 Raw and real
These numbers are in Q8.8. What does the program print? Calculate it by hand.

```c file=ex1.c std=gnu17
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const int32_t a = 640;
    const int32_t b = -128;

    printf("%.2f %.2f\n", a / 256.0, b / 256.0);
    printf("%.2f\n", (a + b) / 256.0);
    printf("%.2f\n", a * b / 256 / 256.0);
    printf("%d\n", (int)(a * 256 / b));
    return 0;
}
```

Then: what is the raw value of 0.1 in Q8.8, and how large is the error?

::: hint
640 = 2 x 256 + 128.
:::

::: solution
```output for=ex1.c
2.50 -0.50
2.00
-1.25
-1280
```

2.5 and -0.5. The last line shows the raw value of 2.5 / -0.5 = -5, so -1280. And 0.1 x 256 is 25.6, rounded 26. This means 0.1016. The error is 1.6 percent, and this is a lot. In Q16.16, the raw value is 6554, and the error is only 0.006 percent.
:::
:::

::: exercise 2 Multiply and divide in Q8.8
Complete both functions. The parameters and the result are Q8.8 in an `int16_t`. The result is rounded to the nearest step, and saturated. (If it lies exactly in the middle between two steps, take the one that is further away from 0.) A division by 0 gives the largest number, or the smallest if `a` is negative.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

typedef int16_t q8;

static q8 q8_mul(q8 a, q8 b)
{
    /* TODO */
    return (q8)(a * b);
}

static q8 q8_div(q8 a, q8 b)
{
    /* TODO */
    return b == 0 ? 0 : (q8)(a / b);
}

int main(void)
{
    printf("%d %d %d\n", q8_mul(384, 576), q8_mul(-384, 1), q8_mul(25600, 512));
    printf("%d %d %d\n", q8_div(256, 768), q8_div(-25600, 64), q8_div(-1, 0));
    return 0;
}
```

::: hint
Write a helper function `saturate(int32_t)`, and one that divides with rounding. Rounded division for positive numbers: `(n + d / 2) / d`. For negative ones, calculate with the positive number, and put the sign in front at the end.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

typedef int16_t q8;

static q8 saturate(int32_t n)
{
    return (q8)(n > INT16_MAX ? INT16_MAX : n < INT16_MIN ? INT16_MIN : n);
}

/* Rounded to the nearest number, a half away from zero. d is not 0. */
static int32_t divide(int32_t n, int32_t d)
{
    int32_t positive_n = n < 0 ? -n : n;
    int32_t positive_d = d < 0 ? -d : d;
    int32_t result = (positive_n + positive_d / 2) / positive_d;

    return (n < 0) != (d < 0) ? -result : result;
}

static q8 q8_mul(q8 a, q8 b)
{
    return saturate(divide((int32_t)a * b, 256));
}

static q8 q8_div(q8 a, q8 b)
{
    if (b == 0) {
        return a < 0 ? INT16_MIN : INT16_MAX;
    }
    return saturate(divide((int32_t)a * 256, b));
}

int main(void)
{
    printf("%d %d %d\n", q8_mul(384, 576), q8_mul(-384, 1), q8_mul(25600, 512));
    printf("%d %d %d\n", q8_div(256, 768), q8_div(-25600, 64), q8_div(-1, 0));
    return 0;
}
```

```output for=ex2.c
864 -2 32767
85 -32768 -32768
```

100 x 2 is 200, and Q8.8 ends at 127.996. So the third result is the edge, 32767. In 32 bits, nothing can overflow here on the way: the largest product is 32768 x 32768.
:::
:::

::: exercise 3 The filter that hangs
The filter should reach 1000 exactly, but it stops earlier. Repair it. The parameter `x` and the return value remain whole numbers. Only the memory `state` may have another scale.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static int32_t state;

/* Moves by 1/32 of the distance at each call. */
static int32_t filter(int32_t x)
{
    state += (x - state) / 32;
    return state;
}

int main(void)
{
    int32_t y = 0;

    for (int i = 0; i < 500; i++) {
        y = filter(1000);
    }
    printf("%d\n", (int)y);
    for (int i = 0; i < 500; i++) {
        y = filter(-20);
    }
    printf("%d\n", (int)y);
    return 0;
}
```

::: hint
Keep `state` in 256ths. Then it stops at a distance of less than 32 steps, so 1/8. And round when returning it.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static int32_t state;                           /* in 256ths */

/* Moves by 1/32 of the distance at each call. */
static int32_t filter(int32_t x)
{
    state += (x * 256 - state) / 32;
    return (state + (state >= 0 ? 128 : -128)) / 256;
}

int main(void)
{
    int32_t y = 0;

    for (int i = 0; i < 500; i++) {
        y = filter(1000);
    }
    printf("%d\n", (int)y);
    for (int i = 0; i < 500; i++) {
        y = filter(-20);
    }
    printf("%d\n", (int)y);
    return 0;
}
```

```output for=ex3.c
1000
-20
```

The state still does not arrive completely, but the rest is smaller than half a step. So rounding hides it. Without rounding, it would print 999.
:::
:::

::: exercise 4 Which format fits?
Write `ex4.c`. `./ex4 BITS` reads one number per line from standard input (such as `-3.14`), and converts all of them into 16 bits with BITS bits behind the point (0 to 15). For each number, it prints the raw value, what it means, and how large the error is:

```text
1.5: raw 384, 1.5000, error 0.0000
0.1: raw 26, 0.1016, error 0.0016
200: raw 32767, 127.9961, error 72.0039 SATURATED
largest error 72.0039
```

This is the output for `./ex4 8`. In front of the colon, repeat the number as it was typed in. The raw value is rounded with `lround`, and saturated. The error is printed without its sign. Without any line, print only `largest error 0.0000`. The exit status is 1 if something was saturated, otherwise 0.

The numbers are from -1,000,000 to 1,000,000, with at most 15 characters. Wrong use: `Usage: ex4 BITS` on stderr and exit status 2. A wrong line: `line N: wrong` on stderr and 2.

::: hint
The scale is `1 << BITS`. Here on the PC, `double` is allowed: the program is a tool for you, and does not run on the chip.
:::

::: solution
```c file=ex4.c std=gnu17 flags="-lm" args="8" input="1.5\n0.1\n200\n-128\n" exit=1
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    char *end = NULL;
    long bits = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    char line[100];
    int number = 0;
    double worst = 0;
    int saturated = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || bits < 0 || bits > 15) {
        fprintf(stderr, "Usage: ex4 BITS\n");
        return 2;
    }

    const double scale = 1 << bits;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char word[16] = "";
        char rest[2] = "";
        double value = 0;

        number++;
        if (sscanf(line, "%15s %1s", word, rest) != 1 || (value = strtod(word, &end), end == word)
            || *end != '\0' || !(value >= -1e6 && value <= 1e6)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        /* lround returns a long, and it has at least 32 bits */
        long wanted = lround(value * scale > 1e9 ? 1e9 : value * scale < -1e9 ? -1e9
                                                                              : value * scale);
        long raw = wanted > INT16_MAX ? INT16_MAX : wanted < INT16_MIN ? INT16_MIN : wanted;
        double error = fabs((double)raw / scale - value);

        printf("%s: raw %ld, %.4f, error %.4f%s\n", word, raw, (double)raw / scale, error,
               raw != wanted ? " SATURATED" : "");
        worst = fmax(worst, error);
        saturated += raw != wanted;
    }
    printf("largest error %.4f\n", worst);
    return saturated > 0;
}
```

```output for=ex4.c stream=stdout
1.5: raw 384, 1.5000, error 0.0000
0.1: raw 26, 0.1016, error 0.0016
200: raw 32767, 127.9961, error 72.0039 SATURATED
-128: raw -32768, -128.0000, error 0.0000
largest error 72.0039
```

```output for=ex4.c stream=stdout args="15" input="0.5\n-1\n" exit=0
0.5: raw 16384, 0.5000, error 0.0000
-1: raw -32768, -1.0000, error 0.0000
largest error 0.0000
```

```output for=ex4.c args="16" input="" exit=2
Usage: ex4 BITS
```

```output for=ex4.c args="8" input="1.5x\n" exit=2
1.5x
line 1: wrong
```

Feed it with the largest and smallest values of your own project, and try out several BITS. The best format is the one with the most bits behind the point in which nothing is saturated.
:::
:::

::: challenge 5 Sine and cosine by turning
In 1959, Jack Volder described a method for the navigation computer of an aircraft that calculates sine and cosine with nothing but additions, shifts and a tiny table. It is called CORDIC, and it is still built into many chips today.

The idea: begin with an arrow of length 1 that points to the right. Turn it by 45 degrees, then by 26.565, then by 14.036 and so on, each time to the left or to the right, until all turns together give the wished angle. The angles are chosen so that `tan(angle) = 1, 1/2, 1/4, 1/8 ...`. Then each turn needs only shifts:

For step number i (from 0 on), and a turn to the left: x becomes `x - y / (1 << i)`, and y becomes `y + x / (1 << i)`, both calculated from the *old* values. For a turn to the right, plus and minus are exchanged.

Each turn makes the arrow a little longer. All turns together make it 1.6467603 times as long, no matter in which direction they go. So one begins with a shorter arrow, 1 / 1.6467603 = 0.6072529, and at the end it has the length 1. Then `x` is the cosine, and `y` the sine.

Write `ex5.c`. It reads one angle per line, whole degrees from -90 to 90, and prints `30: sin 0.500 cos 0.866`, three digits behind the point. The calculation itself may contain no floating point. (For the table and the starting value, take constants. Printing with `double` is allowed.) A value that is rounded to 0 is printed without a minus sign. A wrong line: `line N: wrong` on stderr and exit status 2.

::: hint
Take 32 bits with 16 behind the point for the angles, and 28 or 30 for x and y. The table in degrees: 45, 26.56505, 14.03624, 7.12502, 3.57633, 1.78991, 0.89517, 0.44761, 0.22381, 0.11191, 0.05595, 0.02798, 0.01399, 0.00699, 0.00350, 0.00175.
:::

::: hint
Keep the angle that is still missing. If it is 0 or positive, turn to the left and subtract the angle of the table. Otherwise turn to the right and add it. For 90 degrees, all turns go to the left at first, and the sum of the table is about 99.9, so it is just enough.
:::

::: solution
```c file=ex5.c std=gnu17 input="0\n30\n45\n-60\n90\n-1\n"
#include <stdint.h>
#include <stdio.h>

enum { STEPS = 16 };

#define ANGLE(d) ((int32_t)((d) * 65536.0 + 0.5))               /* Q16.16 */
#define Q28(x) ((int32_t)((x) * 268435456.0 + 0.5))

static const int32_t turns[STEPS] = {
    ANGLE(45), ANGLE(26.56505), ANGLE(14.03624), ANGLE(7.12502),
    ANGLE(3.57633), ANGLE(1.78991), ANGLE(0.89517), ANGLE(0.44761),
    ANGLE(0.22381), ANGLE(0.11191), ANGLE(0.05595), ANGLE(0.02798),
    ANGLE(0.01399), ANGLE(0.00699), ANGLE(0.00350), ANGLE(0.00175)
};

static void sine_cosine(int32_t angle, int32_t *sine, int32_t *cosine)
{
    int32_t x = Q28(0.6072529);
    int32_t y = 0;

    for (int i = 0; i < STEPS; i++) {
        int32_t dx = y / (1 << i);
        int32_t dy = x / (1 << i);

        if (angle >= 0) {
            x -= dx;
            y += dy;
            angle -= turns[i];
        } else {
            x += dx;
            y -= dy;
            angle += turns[i];
        }
    }
    *sine = y;
    *cosine = x;
}

/* Thousandths, rounded. As an integer, there is no "-0". */
static double rounded(int32_t q28)
{
    int32_t half = q28 >= 0 ? 134217 : -134217;

    return (q28 + half) / 268435 / 1000.0;
}

int main(void)
{
    char line[100];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char rest[2] = "";
        int degrees = 0;
        int32_t s = 0;
        int32_t c = 0;

        number++;
        if (sscanf(line, "%d %1s", &degrees, rest) != 1 || degrees < -90 || degrees > 90) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        sine_cosine(degrees * 65536, &s, &c);
        printf("%d: sin %.3f cos %.3f\n", degrees, rounded(s), rounded(c));
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
0: sin 0.000 cos 1.000
30: sin 0.500 cos 0.866
45: sin 0.707 cos 0.707
-60: sin -0.866 cos 0.500
90: sin 1.000 cos 0.000
-1: sin -0.017 cos 1.000
```

```output for=ex5.c input="91\n" exit=2
91
line 1: wrong
```

Each step brings about one more bit. With 16 steps, the error is about 0.00003. There is no multiplication at all in it, and this was the whole point in 1959: a circuit for multiplying was large and expensive.
:::
:::

## Quiz [Core]

```quiz
Q: In Q8.8, a variable contains the raw value 320. What does it mean?
- [ ] 320 :: This is the raw value, without the scale.
- [x] 1.25 :: Yes. 320 / 256.
- [ ] 3.2 :: This would be with a scale of 100.
why: Real value = raw value / scale.

Q: You multiply two numbers in Q16.16 with `(int64_t)(a * b) / 65536`. What is wrong?
- [ ] One must divide by 65536 twice :: One of the two scales remains in the result.
- [ ] nothing :: Then 2.0 times 3.0 would also have to be right.
- [x] `a * b` overflows before it is converted :: Yes. `(int64_t)a * b` is right.
why: Convert first, then multiply.

Q: Why is saturation better than wrapping around for a motor?
- [ ] It is faster :: Usually, it costs an instruction more.
- [ ] The result is then exactly right :: It is still wrong, but only a little.
- [x] The value stays at the edge, instead of jumping to the opposite side :: Yes.
why: "Too much forwards" must never become "backwards".

Q: `y += (x - y) / 64;` with whole numbers stops before it reaches `x`. Why?
- [x] When the distance is smaller than 64, the step is 0 :: Yes. More bits behind the point help.
- [ ] `y` overflows :: The numbers become smaller, not larger.
- [ ] The compiler removes the loop :: It must not do that if `y` is used.
why: Small steps need small units.

Q: The largest value in your calculation is 300, and the type is `int32_t`. Which format is the most exact one that is possible?
- [ ] Q8.24 :: It only reaches up to about 128.
- [x] Q10.22 :: Yes. It reaches up to about 512.
- [ ] Q16.16 :: It works, but gives away 6 bits.
why: First the range, then all the rest behind the point.
```

::: summary
- Fixed point: an integer in memory, and a scale that is only in the name and the comment.
- Adding and comparing: as usual. Multiplying: divide by the scale afterwards. Dividing: multiply by it beforehand.
- Qm.n: m bits in front of the point (with the sign), n behind it. Choose the range first.
- The product needs double the bits: `(int64_t)a * b`.
- Saturation keeps the value at the edge. Always use it for outputs.
- In filters, calculate with more bits than at the output. Round at the end.

| Mistake | Sign of it |
|---|---|
| scale forgotten when multiplying | result far too large |
| 32 bits for the product | right for small numbers only |
| too few bits in the filter | stops before the goal |
| `>>` in place of `/` | drifts downwards slowly |
| -1 x -1 in Q15 | one crack in a million values |
:::

Every bit counts in such a number. What if one of them falls over on the way through a cable? The receiver gets a number that looks perfectly normal. So one sends something along with which it can check the whole message. The best known check for this comes from dividing, too, but in a very strange way: [CRC](18-11-crc.md).
