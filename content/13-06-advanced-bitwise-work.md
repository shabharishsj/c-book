# Advanced bitwise work

In 1974, chess programs from several countries met in Stockholm for the first world championship of computers. The winner came from Moscow, was called Kaissa, and won all its four games.

Its authors used an idea that is found in most strong chess programs to this day. A chessboard has 64 squares. A large whole number has 64 bits. So one number can say for *each* square whether, for example, a white pawn stands on it. For the whole position, twelve such numbers are enough: one for each of the six kinds of piece, in each of the two colours.

That alone would only be a clever way of saving memory. The real gain lies in calculating. "Which squares are attacked by white pawns?" One could walk over the board with two loops. But if the squares are numbered row by row, then the square diagonally in front of each pawn is always the same number of bits away: 7 on the one side, and 9 on the other. So one shifts the *whole number* once by 7 and once by 9, and has the answer for all pawns at once. (Only the pawns at the edge need an additional mask.) And "is one of the attacked squares occupied by a black knight?" is a single `&`.

In [Bitwise basics](04-12-bitwise-basics.md), you have set, cleared and tested single bits. In this chapter, you treat all bits of a number at the same time: you cut out groups of bits, count ones, search for them, and rotate a number. These tricks are used in chess programs, in compression, in encryption, and every day in firmware.

::: goals
- Read and write a field of several bits in the middle of a number
- Count ones, and find the lowest and the highest one
- Go through all ones without testing each bit
- Use the special properties of powers of two
- Rotate a number without undefined behaviour
:::

(In this chapter, all numbers have an `unsigned` type. With a sign, nearly every one of these tricks has a trap.)

## Fields: a small number inside a large one [Core]

A field is a group of neighbouring bits with a meaning of its own. It is described by two numbers: the *position* of its lowest bit, and its *width*. A date can be packed into 16 bits in this way. The file system FAT, which is on nearly every memory card, does it like this:

```layers alt="Bits 15 to 9: year since 1980, 7 bits. Bits 8 to 5: month, 4 bits. Bits 4 to 0: day, 5 bits."
bits 15 to 9 | bits 8 to 5 | bits 4 to 0
year since 1980 | month | day
7 bits, 0 to 127 | 4 bits, 0 to 15 | 5 bits, 0 to 31
```

Two functions are enough for all fields. (Shifts come before `&`, and `&` comes before `|`. So `word >> position & ones(width)` means `(word >> position) & ones(width)`.)

```c file=fields.c flags="-Wshadow -Wconversion"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* width ones on the right. width: 1 to 32 */
static uint32_t ones(unsigned int width)
{
    assert(width >= 1 && width <= 32);
    return UINT32_MAX >> (32 - width);
}

static uint32_t field_get(uint32_t word, unsigned int position, unsigned int width)
{
    return word >> position & ones(width);
}

/* Changes only this field. Bits of value that do not fit are cut off. */
static uint32_t field_set(uint32_t word, unsigned int position, unsigned int width,
                          uint32_t value)
{
    uint32_t mask = ones(width) << position;

    return (word & ~mask) | (value << position & mask);
}

int main(void)
{
    uint32_t date = 0;

    date = field_set(date, 9, 7, 2027 - 1980);
    date = field_set(date, 5, 4, 1);
    date = field_set(date, 0, 5, 15);
    printf("packed %04x\n", (unsigned int)date);
    date = field_set(date, 5, 4, 12);           /* January becomes December */
    printf("%u-%02u-%02u\n", 1980 + (unsigned int)field_get(date, 9, 7),
           (unsigned int)field_get(date, 5, 4), (unsigned int)field_get(date, 0, 5));
    return 0;
}
```

```output for=fields.c
packed 5e2f
2027-12-15
```

`field_set` always works in three steps: make a **hole** (`word & ~mask`), move the value to its **place** (`value << position`), and **cut off** what does not belong there (`& mask`). Without the last step, a month 17 would change the year.

Why is `ones` written as `UINT32_MAX >> (32 - width)`, and not as `(1U << width) - 1`? Because of the width 32. `1U << 32` is undefined, as you know from [Undefined behaviour in depth](13-02-undefined-behaviour-in-depth.md). The form with `UINT32_MAX` is right for all widths from 1 to 32.

## The lowest one [Core]

What does `x & (x - 1)` do? Look at an example:

```layers alt="x is 0110 1000. x minus 1 is 0110 0111. Both joined with and: 0110 0000. The lowest one is gone."
`x` | `0110` | `1000`
`x - 1` | `0110` | `0111`
`x & (x - 1)` | `0110` | `0000`
```

Subtracting 1 borrows from the lowest 1: it becomes 0, and all zeros to the right of it become ones. Everything to the left stays as it is. With `&`, only the left part remains. So: **`x & (x - 1)` deletes the lowest 1.**

And its partner: **`x & -x` keeps only the lowest 1**, and deletes all others. Why? `-x` is the same as `~x + 1`:

```layers alt="x is 0110 1000. Not x is 1001 0111. Not x plus 1, which is minus x, is 1001 1000. x and minus x joined with and: 0000 1000."
`x` | `0110` | `1000`
`~x`: all bits flipped | `1001` | `0111`
`~x + 1`, so `-x` | `1001` | `1000`
`x & -x` | `0000` | `1000`
```

To the left of the lowest 1, all bits are flipped, so nothing remains there. The lowest 1 itself is the same in both. (With `unsigned` types, `-x` is defined. It means `0 - x`, and wraps around. Some compilers warn about the minus sign. In this case, write `x & (0U - x)`.)

Try it with this number, bit by bit, as in the chapter on the basics:

```bits
prompt: Delete only the lowest 1. Everything else must stay as it is.
width: 8
value: 0x68
mask: 0x08
goal: 0x60
```

With this, one can *count* the ones. Delete the lowest one, again and again, until nothing is left. The loop runs only as often as there are ones, and not 32 times:

```c file=count.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>

static int count_ones(uint32_t x)
{
    int count = 0;

    while (x != 0) {
        x &= x - 1;                     /* delete the lowest 1 */
        count++;
    }
    return count;
}

int main(void)
{
    printf("%d\n", count_ones(0x68));
    printf("%d\n", count_ones(0));
    printf("%d\n", count_ones(UINT32_MAX));
    return 0;
}
```

```output for=count.c
3
0
32
```

And one can *visit* all ones. For this, one must know the position of the lowest one. Processors have an instruction for it, and GCC offers it as a function: `__builtin_ctz(x)`, "count trailing zeros", how many zeros stand to the right of the lowest 1:

```c file=visit.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t open_doors = 1U << 3 | 1U << 7 | 1U << 30;

    for (uint32_t rest = open_doors; rest != 0; rest &= rest - 1) {
        printf("door %d is open\n", __builtin_ctz(rest));
    }
    return 0;
}
```

```output for=visit.c
door 3 is open
door 7 is open
door 30 is open
```

Three rounds in place of 32. This loop is worth remembering.

::: mental-model A row of light switches
Imagine a long row of switches, and all of them can be reached with *one* movement of the hand. Whoever thinks of single bits walks along the row, and looks at each switch. Whoever thinks in whole numbers lays a stencil on the row, and presses once.

- `&` with a stencil: everything off that is not under a hole.
- `x & (x - 1)`: the stencil that switches off the rightmost light. It is calculated from the row itself.
- A shift: the whole row moves by some places.

**Where this breaks down:** at a real row, one can see at once which light burns. The processor can only find out by calculating.
:::

### Ready-made functions

| GCC | Means | Careful |
|---|---|---|
| `__builtin_popcount(x)` | how many ones ("population count") | for 64 bits, all three have a version with `ll` at the end: `__builtin_popcountll` |
| `__builtin_ctz(x)` | zeros on the right = position of the lowest 1 | **undefined for 0** |
| `__builtin_clz(x)` | zeros on the left | **undefined for 0** |
| `31 - __builtin_clz(x)` | position of the highest 1 | **undefined for 0** |

They are extensions of GCC and Clang. In C23, there is a header with the same abilities, `<stdbit.h>`, and there, 0 is defined as well. (See [C23 library](13-21-c23-library.md).) If the processor for which you translate has an instruction for it, the function becomes this single instruction. The Cortex-M3, for example, has one for `clz`.

```quiz
Q: `x` is `0101 0000`. What is `x & (x - 1)`?
- [ ] `0001 0000` :: This is `x & -x`: only the lowest 1.
- [x] `0100 0000` :: Yes. The lowest 1 is gone.
- [ ] `0100 1111` :: This is `x - 1`, without the `&`.
why: `x - 1` changes everything from the lowest 1 to the right. The `&` removes what is new.
```

## Powers of two [Core]

1, 2, 4, 8, 16 ... are the numbers with exactly *one* 1. This has pleasant consequences. Let `n` be such a number:

| Question | Trick | Without the trick |
|---|---|---|
| is `x` a power of two? | `x != 0 && (x & (x - 1)) == 0` | a loop |
| remainder of `x / n` | `x & (n - 1)` | `x % n` |
| round down to a multiple of `n` | `x & ~(n - 1)` | `x / n * n` |
| round up to a multiple of `n` | `(x + n - 1) & ~(n - 1)` | `(x + n - 1) / n * n` |

Why is the remainder so simple? In the decimal system, the remainder of a division by 1000 consists of the last three digits. You can read it, without calculating. In the binary system, the remainder of a division by 8 consists of the last three bits, and `n - 1` is just the mask for them. Rounding down is the opposite: delete these last bits, and keep the rest. And rounding up is rounding down, after one has added a little less than `n`. (So `x + n - 1` must still fit into the type.)

If `n` is a constant, the compiler knows these tricks itself. For an unsigned `x`, it makes an `and` out of `x % 8`. So write `x % 8` there. The trick is worth it if `n` is a *variable* of which only you know that it is a power of two. This is so with memory managers, and with ring buffers such as the history of the thermostat. Division is one of the slowest instructions of a processor, and small chips have none at all.

```c file=round.c flags="-Wshadow -Wconversion"
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool is_power_of_two(uint32_t x)
{
    return x != 0 && (x & (x - 1)) == 0;
}

static uint32_t round_up(uint32_t x, uint32_t n)
{
    assert(is_power_of_two(n));
    return (x + n - 1) & ~(n - 1);
}

int main(void)
{
    printf("%u %u %u\n", round_up(1, 16), round_up(16, 16), round_up(17, 16));
    printf("%d %d %d\n", is_power_of_two(64), is_power_of_two(65), is_power_of_two(0));
    return 0;
}
```

```output for=round.c
16 16 32
1 0 0
```

(On a PC, `uint32_t` is an `unsigned int`, so `%u` fits. On a chip, use `PRIu32`.) You know `round_up` from [Alignment](07-07-alignment.md): this is how each memory manager finds the next permitted address.

## Rotating [Core]

When you shift, bits fall out on one side, and zeros come in on the other. When you **rotate**, what falls out on the left comes back on the right. C has no operator for it. One builds it from two shifts:

```layers alt="x is 1001 0110. Rotated left by 3: shifted left by 3 is 1011 0000, shifted right by 5 is 0000 0100. Joined: 1011 0100."
`x` | `1001 0110`
`x << 3` | `1011 0000`
`x >> 5` | `0000 0100`
joined | `1011 0100`
```

With 32 bits, this is `x << n | x >> (32 - n)`. But there is a trap: for `n == 0`, the second part becomes `x >> 32`, and this is undefined. This form is right for every `n`:

```c file=rotate.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>

static uint32_t rotate_left(uint32_t x, unsigned int n)
{
    n &= 31;                            /* 32 places are a full turn */
    return x << n | x >> (-n & 31);
}

int main(void)
{
    printf("%08x\n", (unsigned int)rotate_left(0x12345678, 8));
    printf("%08x\n", (unsigned int)rotate_left(0x12345678, 0));
    printf("%08x\n", (unsigned int)rotate_left(0x80000001, 1));
    return 0;
}
```

```output for=rotate.c
34567812
12345678
00000003
```

`-n & 31` is the same as `32 - n` for 1 to 31. For `n = 8`, for example, `-n` ends with the bits `11000`, and this is 24. For `n = 0`, it is 0. Then nothing is shifted at all, and `x | x` is `x`. GCC recognises the whole pattern, and makes one instruction out of it:

```console
$ sed 's/static //' rotate.c | gcc -std=c17 -O2 -S -masm=intel -fno-asynchronous-unwind-tables -x c -o - - | sed -n '/^rotate_left:/,/ret/p'
rotate_left:
	endbr64
	mov	eax, edi
	mov	ecx, esi
	rol	eax, cl
	ret
```

(`sed` removes the word `static`, so that the function is not left out. `-x c` says that the standard input contains C.) The first three lines only fetch `x` and `n`. `rol` means "rotate left". Rotations are the heart of many methods of encryption and of check numbers: they mix the bits, and lose nothing.

::: tip Give each trick a name
`x & (x - 1)` in the middle of a program is a riddle. `delete_lowest_one(x)` is not. Put each trick into a small `static inline` function with a comment. The compiler puts it in at the place where it is used, so it costs nothing. And when you find a mistake, you have to repair only one place.
:::

::: in-firmware Fields wherever you look
A data sheet describes registers just as in the table for the date: "Bits 7:4, prescaler. Bits 3:2, mode." With `field_set`, one can change one of them without disturbing the others. Many makers deliver macros for it. For a control register `UART_CR` of a serial interface, they could be called `UART_CR_MODE_Pos` for the position and `UART_CR_MODE_Msk` for the mask.

An important difference to an ordinary variable: `UART_CR = field_set(UART_CR, 2, 2, mode)` first *reads* the register, and then *writes* it. If an interrupt changes the same register in between, its change is lost. More about it comes in [Part 16](16-03-registers-and-bit-masks.md).
:::

## Mistakes everyone makes [Core]

::: mistake Making a hole with the wrong mask
```c file=hole.c broken
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint64_t board = 0xFFFFFFFFFFFFFFFF;        /* all 64 squares occupied */
    uint32_t square = 1U << 5;

    board &= ~square;                           /* free only square 5 */
    printf("%016llx\n", (unsigned long long)board);
    return 0;
}
```

```output for=hole.c
00000000ffffffdf
```

**What you see:** the whole upper half is gone, 33 squares in place of one.

**Why:** `~square` is calculated with 32 bits: `ffffffdf`. Then it is widened to 64 bits, and in front, there come *zeros*. The `&` deletes everything there.

**Fixed:** `uint64_t square = UINT64_C(1) << 5;`

**How to avoid it:** the mask gets the same type as the number, *before* you flip it with `~`.
:::

::: mistake 1 << 40
```c file=wide.c broken
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint64_t flag = 1 << 40;

    printf("%llu\n", (unsigned long long)flag);
    return 0;
}
```

```output for=wide.c tool=compiler
wide.c: In function ‘main’:
wide.c:6:23: warning: left shift count >= width of type [-Wshift-count-overflow]
    6 |     uint64_t flag = 1 << 40;
      |                       ^~
```

**What you see:** a warning. The number is not the right one, and it can be a different one each time, because this shift is undefined.

**Why:** the type of the result depends on the *left* side. `1` is an `int`, so there are only 32 bits. That the result goes into 64 bits does not help any more. If the 40 is in a variable, there is no warning at all.

**Fixed:** `UINT64_C(1) << 40`.

**How to avoid it:** never shift a bare `1`. Write `1U`, `UINT32_C(1)` or `UINT64_C(1)`.
:::

Some shorter ones:

- **`__builtin_ctz(0)`.** The result is undefined. Always check for 0 before, as the loop above does.
- **`x & n == 0`** means `x & (n == 0)`, because `==` comes before `&`. When `&` or `|` meet a comparison, always write brackets.
- **`x & (n - 1)` with an `n` that is not a power of two.** For `n = 10`, this gives nonsense. An `assert` at the beginning shows it.
- **Tricks where nobody measures.** `x / 8` is easier to read than `x >> 3`, and for unsigned numbers, the compiler makes the same instruction out of both.

::: wondering
**Are bit-fields in structures not made for this?** They are more convenient, but the compiler decides in which order they lie. (See [Bit-fields](08-07-bit-fields.md).) For registers and file formats, the order is given from outside, so shifts are safer.

**Do I have to know such tricks by heart?** `x & (x - 1)`, the mask with `n` ones, and the remainder with powers of two: yes, they come up everywhere. For the rest, there are books. The best-known one is *Hacker's Delight* by Henry Warren.

**Is `popcount` really needed so often?** Yes, whenever each bit means one thing. How many of 32 sensors have reported? How similar are two pictures, if each one is described by 64 yes-or-no features? The number of different bits between `a` and `b` is `popcount(a ^ b)`.
:::

## Counting all bits at once [Deeper]

One can also count ones without any loop that depends on them. The idea: treat the number as many small counters lying side by side, and add neighbours to each other, in parallel:

```c file=parallel.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>

static int count_ones(uint32_t x)
{
    x = (x & 0x55555555) + (x >> 1 & 0x55555555);       /* 16 counters of 2 bits */
    x = (x & 0x33333333) + (x >> 2 & 0x33333333);       /*  8 counters of 4 bits */
    x = (x & 0x0F0F0F0F) + (x >> 4 & 0x0F0F0F0F);       /*  4 counters of 8 bits */
    return (int)(x * 0x01010101 >> 24);                 /* add all four */
}

int main(void)
{
    printf("%d\n", count_ones(0x68));
    printf("%d\n", count_ones(UINT32_MAX));
    return 0;
}
```

```output for=parallel.c
3
32
```

`5` is `0101` in binary: every second bit. In the first line, each bit in an even place is added to its left neighbour. After that, there are 16 pairs, and each one says how many ones were in it: 0, 1 or 2. The next lines do the same with larger and larger groups. The multiplication at the end is a trick for adding four bytes. `x * 0x01010101` is the same as `x + (x << 8) + (x << 16) + (x << 24)`. In the highest byte, all four counters come together. What does not fit into 32 bits is cut off, and nobody needs it.

This way of calculating with many small numbers in one large one is called **SWAR**. (The letters stand for "SIMD within a register", and SIMD means: one instruction, many pieces of data.) If a processor has no instruction for counting, `__builtin_popcount` does something like this.

The same pattern also *reverses* the order of all bits: exchange neighbours, then pairs, then groups of four, then bytes. One needs this when one side sends the lowest bit first, and the other one expects the highest.

## The exact rules [Expert]

- `~`, `&`, `|`, `^` and the shifts first turn small types into `int`. `~(uint8_t)0` is therefore -1, and not 255. The shift operators do *not* bring both sides to a common type. The result has the type of the left one.
- For unsigned types, `x >> n` is a division by a power of two, rounded down. For negative signed numbers, `>>` is implementation-defined. GCC copies the sign bit, so -7 >> 1 is -4, and -7 / 2 is -3.
- If a field contains a number *with* a sign, it has to be extended. If `v` is the content of a field of `w` bits, then `(int32_t)(v ^ 1U << (w - 1)) - (int32_t)(1U << (w - 1))` is the right value, for `w` up to 31. With 4 bits, `1111` (15) becomes 7 - 8, so -1.
- `__builtin_popcount` becomes a function of `libgcc` on a PC, unless you allow the instruction, with `-mpopcnt` or `-march=x86-64-v2`. The first 64-bit processors did not have it yet.

## Exercises [Core]

Save your answers in `my-work/13-06/`, and check them from there with
`python3 ../../tools/try.py 13-06 1`.

::: exercise 1 Predict, then find the opposite
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    unsigned int x = 0xB4;              /* 1011 0100 */

    printf("%02x\n", x & (x - 1));
    printf("%02x\n", x & (0U - x));
    printf("%02x\n", x & 0x0F);
    printf("%02x\n", x & ~0x0FU);
    return 0;
}
```

```output for=ex1-start.c predict
b0
04
04
b0
```

There are also tricks for the lowest *zero*. Write `ex1.c`. For `0xB4`, `0xB7` and `0`, it prints the number with its lowest 0 turned into a 1: `b5`, `bf` and `01`, one per line.

::: hint
What does `x + 1` do with the ones on the right?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

/* Turns the lowest 0 into a 1. */
static unsigned int set_lowest_zero(unsigned int x)
{
    return x | (x + 1);
}

int main(void)
{
    printf("%02x\n", set_lowest_zero(0xB4));
    printf("%02x\n", set_lowest_zero(0xB7));
    printf("%02x\n", set_lowest_zero(0));
    return 0;
}
```

```output for=ex1.c
b5
bf
01
```

Adding 1 turns all ones on the right into zeros, and the lowest 0 into a 1. The `|` brings the lost ones back. It is the mirror image of `x & (x - 1)`.
:::
:::

::: exercise 2 Complete the colours
Many small displays have 16 bits for each point: 5 for red, 6 for green, 5 for blue, red in the bits 15 to 11, green in 10 to 5, and blue in 4 to 0 (this is called RGB565). Usual colours have 8 bits for each. Complete the two functions. `pack` keeps the *highest* 5 or 6 bits of each colour. `unpack_green` goes the other way: it brings the 6 bits back to the top of 8 bits, and fills the two empty places on the right with the two *highest* bits of the 6. (So the largest value becomes 255 again, and 0 stays 0.) Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdint.h>
#include <stdio.h>

static uint16_t pack(uint8_t red, uint8_t green, uint8_t blue)
{
    /* your code here */
    (void)red;
    (void)green;
    (void)blue;
    return 0;
}

static uint8_t unpack_green(uint16_t colour)
{
    /* your code here */
    (void)colour;
    return 0;
}

int main(void)
{
    printf("%04x\n", (unsigned int)pack(255, 0, 0));
    printf("%04x\n", (unsigned int)pack(0, 255, 0));
    printf("%04x\n", (unsigned int)pack(255, 165, 0));
    printf("%d %d %d\n", unpack_green(0x07E0), unpack_green(0xFD20), unpack_green(0));
    return 0;
}
```

It should print `f800`, `07e0`, `fd20`, and then `255 166 0`.

::: hint
The highest 5 bits of an 8-bit number are `red >> 3`. They belong at the bits 15 to 11.
:::

::: hint
If `g` is the number with 6 bits, then `g << 2` brings it to the top. And which shift leaves its two highest bits?
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>

static uint16_t pack(uint8_t red, uint8_t green, uint8_t blue)
{
    return (uint16_t)(red >> 3 << 11 | green >> 2 << 5 | blue >> 3);
}

static uint8_t unpack_green(uint16_t colour)
{
    unsigned int g = colour >> 5 & 0x3FU;

    return (uint8_t)(g << 2 | g >> 4);
}

int main(void)
{
    printf("%04x\n", (unsigned int)pack(255, 0, 0));
    printf("%04x\n", (unsigned int)pack(0, 255, 0));
    printf("%04x\n", (unsigned int)pack(255, 165, 0));
    printf("%d %d %d\n", unpack_green(0x07E0), unpack_green(0xFD20), unpack_green(0));
    return 0;
}
```

```output for=ex2.c
f800
07e0
fd20
255 166 0
```

165 has become 166: on the way through 6 bits, the last two are lost. Green has one bit more than the others because our eyes are most sensitive to it.
:::
:::

::: exercise 3 The mixer
This program mixes a text into a check number. On your PC, it even gives the expected numbers, but UBSan complains. And the function `is_power_of_two` is wrong for one number. Repair the two functions `rotate_left` and `is_power_of_two`, and leave `mix` as it is. Save the program as `ex3.c`.

```c file=ex3-starter.c starter quiet
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t rotate_left(uint32_t x, int n)
{
    return x << n | x >> (32 - n);
}

static uint32_t mix(const char *text)
{
    uint32_t sum = 1;
    int places = 0;

    for (; *text != '\0'; text++) {
        sum = rotate_left(sum, places) ^ (unsigned char)*text;
        places = (places + 7) % 40;
    }
    return sum;
}

static bool is_power_of_two(uint32_t x)
{
    return (x & (x - 1)) == 0;
}

int main(void)
{
    printf("%08x\n", (unsigned int)mix("Kaissa"));
    printf("%d %d %d\n", is_power_of_two(1024), is_power_of_two(1000),
           is_power_of_two(0));
    return 0;
}
```

It should print `86909644`, and then `1 0 0`.

::: hint
For "Kaissa", `places` is 0, 7, 14, 21, 28 and 35. Which of them are not permitted for `x << n | x >> (32 - n)`?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t rotate_left(uint32_t x, unsigned int n)
{
    n &= 31;
    return x << n | x >> (-n & 31);
}

static uint32_t mix(const char *text)
{
    uint32_t sum = 1;
    unsigned int places = 0;

    for (; *text != '\0'; text++) {
        sum = rotate_left(sum, places) ^ (unsigned char)*text;
        places = (places + 7) % 40;
    }
    return sum;
}

static bool is_power_of_two(uint32_t x)
{
    return x != 0 && (x & (x - 1)) == 0;
}

int main(void)
{
    printf("%08x\n", (unsigned int)mix("Kaissa"));
    printf("%d %d %d\n", is_power_of_two(1024), is_power_of_two(1000),
           is_power_of_two(0));
    return 0;
}
```

```output for=ex3.c
86909644
1 0 0
```

`places` is 0, 7, 14, 21, 28 and then 35. For 0, `x >> 32` is undefined, and for 35, the second shift even has a negative number of places. On a PC, the processor looks only at the lowest five bits of the number, so the right result comes out by chance. On a Cortex-M, it would be another one.
:::
:::

::: exercise 4 From an empty file
A device has 32 lockers, numbered from 0 to 31. *One* `uint32_t` says which ones are taken. Write `ex4.c`. It reads commands from the standard input:

| Command | Does | Output |
|---|---|---|
| `take` | takes the free locker with the lowest number | `locker N`, or `all taken` |
| `give N` | frees locker N | `ok`, or `not taken` |
| `show` | | the number of taken lockers, and their numbers, as in `2 taken: 0 3` |

- `N` is always from 0 to 31. If nothing is taken, `show` prints `0 taken:`.
- The program ends at the end of the input.
- No loop may go through all 32 bits. `take` needs no loop at all.

::: hint
The lowest free locker is the lowest 0 of the number, and so the lowest 1 of `~taken`. What if `~taken` is 0?
:::

::: hint
For `show`: `__builtin_popcount`, and the loop that visits all ones.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="show\ntake\ntake\ntake\ngive 1\nshow\ntake\ngive 9\nshow\n"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Returns the number, or -1 if all are taken. */
static int take(uint32_t *taken)
{
    uint32_t available = ~*taken;

    if (available == 0) {
        return -1;
    }
    *taken |= available & (0U - available);     /* its lowest 1 */
    return __builtin_ctz(available);
}

static void show(uint32_t taken)
{
    printf("%d taken:", __builtin_popcount(taken));
    for (uint32_t rest = taken; rest != 0; rest &= rest - 1) {
        printf(" %d", __builtin_ctz(rest));
    }
    printf("\n");
}

int main(void)
{
    uint32_t taken = 0;
    char command[10] = "";

    while (scanf("%9s", command) == 1) {
        if (strcmp(command, "take") == 0) {
            int number = take(&taken);

            if (number < 0) {
                printf("all taken\n");
            } else {
                printf("locker %d\n", number);
            }
        } else if (strcmp(command, "give") == 0) {
            unsigned int number = 0;

            if (scanf("%u", &number) != 1 || number > 31) {
                break;
            }

            uint32_t locker = UINT32_C(1) << number;

            printf("%s\n", (taken & locker) != 0 ? "ok" : "not taken");
            taken &= ~locker;
        } else if (strcmp(command, "show") == 0) {
            show(taken);
        }
    }
    return 0;
}
```

```output for=ex4.c
show
0 taken:
take
locker 0
take
locker 1
take
locker 2
give 1
ok
show
2 taken: 0 2
take
locker 1
give 9
not taken
show
3 taken: 0 1 2
```

Operating systems manage free blocks on a disk, free pages of memory and free numbers in exactly this way. For more than 32, one takes an array of such words, and looks for the first one that is not completely full.
:::
:::

::: challenge 5 Queens on a board
Place N queens on a board of N by N squares, so that none attacks another one: no two in the same row, column or diagonal. In how many ways is this possible? Write `ex5.c`. It reads N (1 to 13), and prints the number of solutions. For 8, it is `92`.

The board is not needed at all. Go through the rows from the top to the bottom, with one queen in each, and remember only three numbers. In each of them, bit `k` stands for column `k` of the *present* row:

- `columns`: columns in which there is already a queen
- `left`: columns that are attacked along a diagonal towards higher columns (bits move with `<<`)
- `right`: columns that are attacked along a diagonal towards lower columns (bits move with `>>`)

When you go to the next row, the attacks on the diagonals move by one square. This is a shift.

For N = 13, the program should not need longer than about a second.

::: hint
All free squares of the row at once: `~(columns | left | right) & full`, with N ones in `full`. This also removes attacks that have left the board.
:::

::: hint
Visit all ones in it. `place` is the lowest one. The function calls itself with `columns | place`, `(left | place) << 1` and `(right | place) >> 1`.
:::

::: hint
When is a solution found? When all columns are taken: `columns == full`.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="8\n"
#include <stdint.h>
#include <stdio.h>

/* How many ways are there for the remaining rows? */
static long count(uint32_t full, uint32_t columns, uint32_t left, uint32_t right)
{
    long ways = 0;

    if (columns == full) {
        return 1;                               /* a queen in each column */
    }
    for (uint32_t available = ~(columns | left | right) & full; available != 0;
         available &= available - 1) {
        uint32_t place = available & (0U - available);

        ways += count(full, columns | place, (left | place) << 1,
                      (right | place) >> 1);
    }
    return ways;
}

int main(void)
{
    int n = 0;

    if (scanf("%d", &n) != 1 || n < 1 || n > 13) {
        printf("1 to 13, please\n");
        return 1;
    }
    printf("%ld\n", count((UINT32_C(1) << n) - 1, 0, 0, 0));
    return 0;
}
```

```output for=ex5.c
8
92
```

```output for=ex5.c input="1\n"
1
1
```

```output for=ex5.c input="3\n"
3
0
```

```output for=ex5.c input="13\n"
13
73712
```

The usual solution with arrays checks each square against each queen. Here, a few instructions answer the question for the whole row. This is the idea of Kaissa.
:::
:::

## Quiz [Core]

```quiz
Q: Which expression writes the value `v` into the bits 4 to 6 of `x`, and leaves everything else as it was?
- [ ] `x | v << 4` :: Old ones in the field remain.
- [x] `(x & ~(7U << 4)) | (v & 7U) << 4` :: Yes: make a hole, cut the value, put it in.
- [ ] `x & v << 4` :: This deletes nearly everything.
why: Hole, place, cut off.

Q: `size` is 64, and `i` is an unsigned number. What is the same as `i % size`?
- [ ] `i & 64` :: This tests only one single bit.
- [x] `i & 63` :: Yes. The lowest six bits are the remainder.
- [ ] `i >> 6` :: This is `i / 64`.
why: For a power of two `n`, the mask is `n - 1`.

Q: What is wrong with `for (uint32_t r = x; r != 0; r &= r - 1) printf("%d ", __builtin_clz(r));` if one wants to have the positions of all ones?
- [ ] The loop never ends :: Each round deletes one 1.
- [x] `clz` counts the zeros on the *left*, and so always finds the highest 1 :: Yes. For the lowest one, one needs `ctz`.
- [ ] `r - 1` overflows :: `r` is not 0 in the loop, and it is unsigned.
why: ctz = trailing = at the end, clz = leading = in front.

Q: Why is `x << n | x >> (32 - n)` not right for each `n` from 0 to 31?
- [x] For `n == 0`, `x >> 32` is undefined :: Yes. `-n & 31` avoids it.
- [ ] `|` binds more strongly than `<<` :: The shifts come first.
- [ ] A rotation needs 64 bits :: 32 are enough.
why: A shift by the full width is never allowed.

Q: `uint64_t all = ~0U;` What is in `all`?
- [ ] 64 ones :: For this, one needs `~UINT64_C(0)` or `UINT64_MAX`.
- [x] 32 ones on the right, and zeros in front :: Yes. `~0U` was calculated as an `unsigned int`, and then widened.
- [ ] -1 :: The type has no negative numbers.
why: First comes the calculation in the type of the operand, and then the widening.
```

## Summary [Core]

::: summary
- A field has a position and a width. Writing it needs three steps: hole, place, cut off.
- `x & (x - 1)` deletes the lowest 1, and `x & -x` keeps only this one.
- By deleting the lowest 1 again and again, one counts and visits ones, without looking at each bit.
- Powers of two have exactly one 1. Then remainder and rounding become a mask.
- Rotate with `x << n | x >> (-n & 31)`, for `n` from 0 to 31.
- Everything `unsigned`, and the mask in the same type as the number.

| To do this | Write this |
|---|---|
| `w` ones on the right (1 to 32) | `UINT32_MAX >> (32 - w)` |
| read a field | `x >> p & ones(w)` |
| delete the lowest 1 | `x &= x - 1` |
| visit all ones | `for (r = x; r != 0; r &= r - 1) ... __builtin_ctz(r)` |
| count ones | `__builtin_popcount(x)` |
| highest 1 (`x` is not 0) | `31 - __builtin_clz(x)` |
| power of two? | `x != 0 && (x & (x - 1)) == 0` |
| round up to `n` (a power of two) | `(x + n - 1) & ~(n - 1)` |
| different bits | `__builtin_popcount(a ^ b)` |
:::

In all these examples, the compiler was allowed to join, leave out and rearrange your accesses to memory. That is fine as long as only your program looks at them. But what if the memory belongs to a piece of hardware? The next chapter is about the word with which you forbid it: `volatile`.
