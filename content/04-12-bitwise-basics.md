# Bitwise basics

In April 2010, the space probe Voyager 2 suddenly sent nonsense. It had been on its way for 33 years, and was almost 14 billion kilometres from Earth. A radio signal needs about 13 hours for this distance, one way.

Voyager 2 has several small computers. One of them prepares the measurements before they are sent to Earth. The engineers asked the probe to send them everything that was in the memory of this computer, and compared it, bit by bit, with what should be there. One single bit was different: a 1 stood where a 0 belonged. Through this one bit, the computer put the measurements together in a wrong way, and on Earth, nobody could read them any more. Nobody knows how it happened. Perhaps a tiny particle from
space had hit it. They sent a command that set this one bit back to 0, and a few days later, Voyager 2 sent sensible measurements again.

How do you change *one* bit and leave all the others alone? C has six operators for that. On a PC, you can live without them for a long time. In firmware, you will use them every day.

::: goals
- Predict the result of `&`, `|`, `^` and `~`
- Switch single bits on and off, test them and flip them
- Move bits with `<<` and `>>`, and know the limits
- Store several small values in one byte
:::

You need [the chapter on binary and hex](01-06-binary-and-hex.md) here. If you have to think long about `0x2C`, look at the table there once more.

## Four operators that work on bits [Core]

These operators do not look at the value of a number. They look at its bits, place by place. The rule for one single bit is always the same for all places:

| `a` | `b` | `a & b` (and) | `a \| b` (or) | `a ^ b` (exclusive or) |
|---|---|---|---|---|
| 0 | 0 | 0 | 0 | 0 |
| 0 | 1 | 0 | 1 | 1 |
| 1 | 0 | 0 | 1 | 1 |
| 1 | 1 | 1 | 1 | 0 |

In words:

- **`&`**: 1 only if *both* are 1.
- **`|`**: 1 if *at least one* is 1.
- **`^`**: 1 if they are *different*. It is called "exclusive or", or *XOR*.
- **`~`** has only one operand. It *flips* every bit: each 0 becomes a 1, and each 1 becomes a 0.

Written below each other, it looks like a calculation from school, but without carrying anything over to the next place:

```layers alt="Place by place. a is 1 1 0 0 1 0 1 0. b is 0 0 0 0 1 1 1 1. a and b: 0 0 0 0 1 0 1 0. a or b: 1 1 0 0 1 1 1 1. a exclusive or b: 1 1 0 0 0 1 0 1. a flipped: 0 0 1 1 0 1 0 1."
`a` | 1 | 1 | 0 | 0 | 1 | 0 | 1 | 0
`b` | 0 | 0 | 0 | 0 | 1 | 1 | 1 | 1
`a & b`: both | 0 | 0 | 0 | 0 | 1 | 0 | 1 | 0
`a \| b`: at least one | 1 | 1 | 0 | 0 | 1 | 1 | 1 | 1
`a ^ b`: different | 1 | 1 | 0 | 0 | 0 | 1 | 0 | 1
`~a`: flipped | 0 | 0 | 1 | 1 | 0 | 1 | 0 | 1
```

Look closely at `b`, `0000 1111`, and at what it does to the bits of `a`:

| | Where `b` has a 0 | Where `b` has a 1 |
|---|---|---|
| `a & b` | the result is 0 | the bit of `a` stays as it is |
| `a \| b` | the bit of `a` stays as it is | the result is 1 |
| `a ^ b` | the bit of `a` stays as it is | the bit of `a` is flipped |

So with a well-chosen `b`, you can change certain bits of `a` and leave all the others alone. Everything in this chapter is built on that.

```c file=four.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t a = 0xCA;    /* 1100 1010 */
    uint8_t b = 0x0F;    /* 0000 1111 */

    printf("0x%02X\n", a & b);
    printf("0x%02X\n", a | b);
    printf("0x%02X\n", a ^ b);
    printf("0x%02X\n", (uint8_t)~a);
    return 0;
}
```

```output for=four.c
0x0A
0xCF
0xC5
0x35
```

(`%02X` prints hex with capital letters.) Why does the last line need a cast? By [the first rule of conversions](04-08-integer-conversions.md), `a` becomes an `int` before anything else happens. In front of its eight bits, there are now 24 zeros. `~` flips all *32* bits, so these zeros become ones, and the result is `0xFFFFFF35`. The cast keeps only the lowest eight. In the other three lines, the 24 bits in front are 0 in the result as well, so no cast is needed.

Do not confuse `&`, `|` and `~` with `&&`, `||` and `!`:

| Works on bits | Works on true and false |
|---|---|
| `5 & 2` is 0 (`101` and `010`) | `5 && 2` is 1 (both are true) |
| `5 \| 2` is 7 | `5 \|\| 2` is 1 |
| `~5` flips all bits | `!5` is 0 |

And `&&` and `||` stop as soon as the result is known. `&` and `|` always work out both sides.

```quiz
Q: What is `0x3C & 0x0F`?
- [ ] `0x3F` :: That is `0x3C | 0x0F`.
- [ ] `0x33` :: That is `0x3C ^ 0x0F`.
- [x] `0x0C` :: Yes. The left half is deleted, and the right half stays.
why: `0011 1100` and `0000 1111`: only where both have a 1 is there a 1 in the result.
```

## Moving bits [Core]

The two other operators *shift* all bits to the left or to the right:

- `x << n` moves all bits by `n` places to the **left**. Zeros come in on the right. What no longer has room on the left is gone.
- `x >> n` moves all bits by `n` places to the **right**. What falls off on the right is gone. With unsigned numbers, zeros come in on the left.

| Expression | Bits | Value |
|---|---|---|
| `5` | `0000 0101` | 5 |
| `5 << 1` | `0000 1010` | 10 |
| `5 << 3` | `0010 1000` | 40 |
| `40 >> 2` | `0000 1010` | 10 |
| `5 >> 1` | `0000 0010` | 2 |

One place to the left doubles the number. One place to the right halves it, and the rest of the division is lost: 5 becomes 2. In decimal, it is the same with 10: a zero at the end makes it ten times as large.

The most important use is this one: **`1 << n` is a number in which only bit `n` is 1.** The bits are counted from the right, beginning with 0:

| | bit 7 | bit 6 | bit 5 | bit 4 | bit 3 | bit 2 | bit 1 | bit 0 |
|---|---|---|---|---|---|---|---|---|
| Value | 128 | 64 | 32 | 16 | 8 | 4 | 2 | 1 |
| As a shift | `1 << 7` | `1 << 6` | `1 << 5` | `1 << 4` | `1 << 3` | `1 << 2` | `1 << 1` | `1 << 0` |
| In hex | `0x80` | `0x40` | `0x20` | `0x10` | `0x08` | `0x04` | `0x02` | `0x01` |

### The limits

Shifting has stricter rules than you might think. (The *width* of a type is the number of its bits: 32 for an `int` on a PC.)

| Situation | What C says |
|---|---|
| shift by a negative number, or by the width of the type or more | **undefined** |
| `<<` of a signed number, if the result does not fit | **undefined** |
| `<<` of a negative number | **undefined**, also in C23 |
| `>>` of a negative number | implementation-defined |
| unsigned numbers, shifted by 0 to 31 places (with 32 bits) | always fine; what falls off is gone |

The last line contains the advice. **Use unsigned types for everything that has to do with bits.** For a literal, write `1U`:

```c file=shift-limit.c broken
#include <stdio.h>

int main(void)
{
    unsigned int fine = 1U << 31;
    int wrong = 1 << 32;

    printf("%u %d\n", fine, wrong);
    return 0;
}
```

```output for=shift-limit.c tool=compiler
shift-limit.c: In function ‘main’:
shift-limit.c:6:19: warning: left shift count >= width of type [-Wshift-count-overflow]
    6 |     int wrong = 1 << 32;
      |                   ^~
```

`1U << 31` is fine: the 1 lands on the last place on the left. But bit 32 does not exist. The message says: the number of places ("shift count") is as large as the width of the type, or larger. The behaviour is undefined.

## Masks: on, off, flip, test [Core]

Now the parts come together. A pattern that marks the interesting bits is called a **mask**. With a mask and one operator, you can do four things. You need these four lines so often that you should know them by heart. (`x |= mask` is short for `x = x | mask`, as `x += 1` is short for `x = x + 1`. The same goes for `&=` and `^=`.)

| Task | Code | Why it works |
|---|---|---|
| **set** a bit (to 1) | `x \|= mask;` | "or" with 1 gives 1, "or" with 0 changes nothing |
| **clear** a bit (to 0) | `x &= ~mask;` | "and" with 0 gives 0, "and" with 1 changes nothing |
| **flip** a bit | `x ^= mask;` | "exclusive or" with 1 flips, with 0 changes nothing |
| **test** a bit | `(x & mask) != 0` | all other bits become 0. If anything is left, the bit was 1 |

For clearing, look at `~mask`. If the mask is `0000 1000`, then `~mask` is `1111 0111`: ones everywhere, except at the one place. With `&`, only this place becomes 0.

Here is a lamp controller. Each bit of one byte stands for one lamp:

```c file=lamps.c
#include <stdint.h>
#include <stdio.h>

enum {
    LAMP_KITCHEN = 1 << 0,
    LAMP_HALL = 1 << 1,
    LAMP_STAIRS = 1 << 2,
    LAMP_GARDEN = 1 << 3
};

void print_lamps(uint8_t lamps)
{
    printf("0x%02X  kitchen %d, hall %d, stairs %d, garden %d\n", lamps,
           (lamps & LAMP_KITCHEN) != 0, (lamps & LAMP_HALL) != 0,
           (lamps & LAMP_STAIRS) != 0, (lamps & LAMP_GARDEN) != 0);
}

int main(void)
{
    uint8_t lamps = 0;

    lamps |= LAMP_KITCHEN | LAMP_GARDEN;
    print_lamps(lamps);

    lamps &= (uint8_t)~LAMP_KITCHEN;
    print_lamps(lamps);

    lamps ^= LAMP_STAIRS;
    print_lamps(lamps);

    lamps ^= LAMP_STAIRS;
    print_lamps(lamps);
    return 0;
}
```

```output for=lamps.c
0x09  kitchen 1, hall 0, stairs 0, garden 1
0x08  kitchen 0, hall 0, stairs 0, garden 1
0x0C  kitchen 0, hall 0, stairs 1, garden 1
0x08  kitchen 0, hall 0, stairs 0, garden 1
```

Two remarks on this program. The masks are `enum` constants, and those always have the type `int`, so they are signed. For small masks, that does no harm. Only bit 31 would be a problem, because it is the sign bit.

And why is there a cast in the line with `~`, but not in the others? `~LAMP_KITCHEN` has 32 bits, with ones in front. That does not fit into a `uint8_t`, and `-Wconversion` reports it. The cast says that only the lowest eight bits are meant. `LAMP_KITCHEN | LAMP_GARDEN` is 9, and that fits. If the variable *and* the mask are both `unsigned int`, as in `x &= ~(1U << 3);`, you need no cast. If only the mask is signed, because it is an `enum` constant, `-Wconversion` still reports `~`. The bits are right all the same: -2, for example, has the same 32 bits as 4294967294.

Several masks can be joined with `|`: `LAMP_KITCHEN | LAMP_GARDEN` marks both bits. And each step changes only the marked lamps. The others stay as they are, on or off. The program does not even have to know which of them are on.

::: mental-model A sheet with holes
A mask is like a sheet of paper that you lay on the row of bits. Where the mask has a 1, there is a hole. You can change only what you see through the holes. With `x |= mask`, you write a 1 into each hole. With `x &= ~mask`, you write a 0 into each hole. With `x ^= mask`, you flip what you see in each hole. Under the paper, nothing changes.

**Where this breaks down:** with a real sheet, you would use the same one for all three. In C, clearing needs the *opposite* mask, `~mask`, because `&` changes the places with a 0. People forget the `~` very often.
:::

Try it out. The task is to clear bit 6 without touching anything else:

```bits
prompt: Switch off only bit 6, the second from the left. Everything else must stay as it is.
width: 8
value: 0xE5
mask: 0x40
goal: 0xA5
```

How should you write masks? In C17, you have two good ways: in hex, `0x08`, or as a shift, `1U << 3`. The shift tells the reader the number of the bit at once. Literals in binary, such as `0b00001000`, belong to the standard only since C23. GCC accepts them in older versions of C as well, but that is an addition of GCC.

## Several values in one byte [Core]

Often a whole *group* of bits forms a number. The time on many clock chips is stored like this: one byte holds two digits, each in four bits. To get at them, you shift and mask:

```c file=pack.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* Puts two digits from 0 to 9 into one byte. */
uint8_t pack_digits(unsigned int tens, unsigned int ones)
{
    assert(tens <= 9);
    assert(ones <= 9);
    return (uint8_t)((tens << 4) | ones);
}

unsigned int unpack_tens(uint8_t packed)
{
    return packed >> 4;
}

unsigned int unpack_ones(uint8_t packed)
{
    return packed & 0x0FU;
}

int main(void)
{
    uint8_t minutes = pack_digits(5, 9);

    printf("packed:   0x%02X\n", minutes);
    printf("unpacked: %u%u\n", unpack_tens(minutes), unpack_ones(minutes));
    return 0;
}
```

```output for=pack.c
packed:   0x59
unpacked: 59
```

This is what happens to the bits when 5 and 9 are packed:

```layers alt="tens is 5: 0000 0101. tens shifted left by 4: 0101 0000. ones is 9: 0000 1001. Joined with or: 0101 1001, which is hex 59."
`tens` is 5 | `0000` | `0101`
`tens << 4`: moved to the left half | `0101` | `0000`
`ones` is 9 | `0000` | `1001`
joined with "or" | `0101` | `1001`
in hex | `5` | `9`
```

And this is the way back:

```layers alt="packed is 0101 1001. Shifted right by 4: 0000 0101, so 5. packed and hex 0F: 0000 1001, so 9."
`packed` | `0101` | `1001`
`packed >> 4`: the left half, moved to the right | `0000` | `0101`, so 5
`packed & 0x0F`: only the right half | `0000` | `1001`, so 9
```

The pattern is always the same. To pack: shift each value to its place, and join them with `|`. To unpack: shift back with `>>`, and keep only the bits you want with `&`.

For a group of `n` bits, you need a mask with `n` ones: `(1U << n) - 1`. For four bits, `1U << 4` is `1 0000`, and one less is `0 1111`, or `0x0F`. (It works for every `n` that is smaller than the width of the type.)

::: in-firmware This is what programming a chip looks like
A chip has *registers*: places in memory whose bits are connected with the hardware. Bit 5 of a certain register is a wire that leads to a lamp. If the bit is 1, the lamp is on. In the same register, the other bits belong to other wires. If you want to switch only the lamp on, you must not simply store a new number in the register, because then you would also switch everything else. You write

`PORT |= 1U << 5;`

Now you know what that means. In [Part 16](16-03-registers-and-bit-masks.md), you will do it on a simulated chip.
:::

## Mistakes everyone makes [Core]

::: mistake & is weaker than ==
```c file=precedence.c broken
#include <stdio.h>

int main(void)
{
    unsigned int flags = 0x06;    /* 0110: bits 1 and 2 */

    if (flags & 0x04 == 0x04) {
        printf("bit 2 is set\n");
    } else {
        printf("bit 2 is not set\n");
    }
    return 0;
}
```

```output for=precedence.c
bit 2 is not set
```

```output for=precedence.c tool=compiler
precedence.c: In function ‘main’:
precedence.c:7:15: warning: suggest parentheses around comparison in operand of ‘&’ [-Wparentheses]
    7 |     if (flags & 0x04 == 0x04) {
      |               ^
```

**What you see:** bit 2 is set, but the program denies it.

**Why:** `==` is done first. `0x04 == 0x04` is 1, and `flags & 1` is 0. You read [the story behind this](04-10-order-in-expressions.md) two chapters ago.

**Fixed:** `if ((flags & 0x04) != 0)`

**How to avoid it:** put brackets around every `&`, `|`, `^`, `<<` and `>>` that stands next to something else.
:::

::: mistake = in place of |=
```c file=overwrite.c broken
#include <stdio.h>

int main(void)
{
    unsigned int lamps = 0x03;

    lamps = 1U << 3;
    printf("0x%02X\n", lamps);
    return 0;
}
```

```output for=overwrite.c
0x08
```

**What you see:** the new lamp is on, and all the others are off.

**Why:** `=` replaces all bits. The old value is lost.

**Fixed:** `lamps |= 1U << 3;`

**How to avoid it:** ask yourself for each line what should happen to the *other* bits.
:::

Some shorter ones:

- **`x &= mask` for clearing.** That clears everything *except* the marked bits. The `~` is missing.
- **Mixing up the number of a bit and its mask.** Bit 3 has the mask 8. `x |= 3` sets the bits 0 and 1.
- **`(x & mask) == 1` as a test.** It is right only for bit 0. For bit 3, the result is 8, not 1. Always compare with 0.
- **`!` in place of `~`.** `!mask` is 0, and then `x &= !mask` deletes everything.
- **`2 ^ 3` for "2 to the power of 3".** It is 1. A power of two is `1U << 3`.

::: wondering
**Is `x << 1` faster than `x * 2`?** No. The compiler knows this trick and uses whatever is best. If you want to calculate, write `* 2`. If you mean bits, write `<<`. Then the reader knows what you are thinking.

**Why not simply use eight `bool` variables?** On a PC, that is usually better, because it is easier to read. Packed bits make sense if the hardware or a file format demands them, if there are very many of them, or if you want to change several at once.

**How many bits can I use?** As many as the type has. For more than 32, take `uint64_t` and the literal `1ULL`, a 1 of the type `unsigned long long`.
:::

::: tip Turn it into words
Read the four lines aloud: `x |= mask` is "switch on", `x &= ~mask` is "switch off", `x ^= mask` is "flip", and `(x & mask) != 0` is "is it on?". After a week, you will not have to think about them any more.
:::

::: fun-fact A secret message with ^
`^` has a remarkable property. If you use the same mask twice, you are back at the beginning: `(x ^ key) ^ key` is `x`. With that, you can send a secret message. You and your friend both know the same number, the key. You send `message ^ key`. For everybody else, that is a meaningless number. Your friend uses `^` with the same key once more, and gets the message back. For example, the message is 5 and the key is 12: 5 ^ 12 is 9, and 9 ^ 12 is 5 again.

If the key is as long as the message, really random, and used only once, nobody can break it, not even with the fastest computer. That was proved by Claude Shannon in the 1940s, the same man who made the word *bit* known.

Some old programs also used it to exchange two variables without a third one: `a ^= b; b ^= a; a ^= b;`. With `a` = 5 and `b` = 12, `a` first becomes 9 (that is 5 ^ 12). Then `b` becomes 12 ^ 9 = 5, and `a` becomes 9 ^ 5 = 12. It works. But it is harder to read than a third variable, and it is not faster.
:::

## Moving to the right with a sign [Deeper]

For unsigned numbers, `>>` always brings in zeros on the left. For negative numbers, there are two possibilities: bring in zeros, or repeat the sign bit. With 8 bits, -8 is `1111 1000`. If the sign bit is repeated, `-8 >> 1` is `1111 1100`, and that is -4, so the number stays negative. GCC does this, and practically all other compilers do as well. But the standard leaves the choice to them.

There is still a difference to the division: `-7 / 2` is -3, because it cuts towards zero, and `-7 >> 1` is -4: `1111 1001` becomes `1111 1100`. The exact result would be -3.5, and the shift always takes the next *smaller* whole number.

```c file=signed-shift.c
#include <stdio.h>

int main(void)
{
    printf("%d %d\n", -7 / 2, -7 >> 1);
    printf("%u\n", 4294967289U >> 1);
    return 0;
}
```

```output for=signed-shift.c
-3 -4
2147483644
```

4294967289 is 4294967296 - 7, so it has the same 32 bits as -7. But the type is unsigned. So a zero comes in on the left, and the result is a large positive number.

## Small types and the ~ operator [Expert]

The promotion to `int` has consequences for all bit operators. For a `uint8_t x`, the comparison `~x == 0xF0` is never true, not even for `x` equal to `0x0F`, because `~x` has 24 more ones on its left. Write `(uint8_t)~x`.

`x << 8` with a `uint8_t` is an `int`, so the bits still have room, as long as you do not store the result in a `uint8_t` again. But a `uint8_t` with the value 128 or more, shifted by 24 places, reaches the sign bit of the `int`, and that is undefined behaviour. If you join four bytes into a 32-bit number, convert the byte that belongs to the front *before* you shift it: `((uint32_t)high << 24) | ...`.

A shift by the full width is undefined because the processors differ. The processor in most PCs looks only at the lowest five bits of the number of places. 32 is `10 0000`, and its lowest five bits are 0. So there, `x << 32` often gives `x` itself. Many processors in small chips give 0.

Rotating the bits, so that those that fall off come in again on the other side, has no operator of its own in C. The usual form is `(x << n) | (x >> (32 - n))` for a `uint32_t` and `n` from 1 to 31. GCC recognises it and makes one instruction of it. C23 has functions for this and for counting bits, in the header `stdbit.h`.

## Exercises [Core]

Save your answers in `my-work/04-12/`, and check them from there with
`python3 ../../tools/try.py 04-12 1`.

::: exercise 1 Predict, then change
Write the bits below each other on paper, and work out the five results.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    unsigned int x = 0x5A;    /* 0101 1010 */

    printf("0x%02X\n", x & 0xF0U);
    printf("0x%02X\n", x | 0x01U);
    printf("0x%02X\n", x ^ 0xFFU);
    printf("0x%02X\n", x >> 4);
    printf("0x%02X\n", (x << 4) & 0xFFU);
    return 0;
}
```

```output for=ex1-start.c predict
0x50
0x5B
0xA5
0x05
0xA0
```

Save it as `ex1.c`. Change only the *masks* in the first three `printf` lines (not the operators), so that they print `0x0A`, `0xDA` and `0x50`.

::: hint
`0x0A` is the right half of `x`. `0xDA` is `1101 1010`: which bit is new?
:::

::: hint
For the third line: at which places do `0101 1010` and `0101 0000` differ? Exactly there, the mask needs ones.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    unsigned int x = 0x5A;    /* 0101 1010 */

    printf("0x%02X\n", x & 0x0FU);
    printf("0x%02X\n", x | 0x80U);
    printf("0x%02X\n", x ^ 0x0AU);
    printf("0x%02X\n", x >> 4);
    printf("0x%02X\n", (x << 4) & 0xFFU);
    return 0;
}
```

```output for=ex1.c
0x0A
0xDA
0x50
0x05
0xA0
```
:::
:::

::: exercise 2 Complete the bit tools
Save this program as `ex2.c`, and complete the four functions. `bit` is the number of a bit, from 0 to 31. Each function needs only one line.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

uint32_t set_bit(uint32_t x, unsigned int bit)
{
    return x + bit;
}

uint32_t clear_bit(uint32_t x, unsigned int bit)
{
    return x + bit;
}

uint32_t flip_bit(uint32_t x, unsigned int bit)
{
    return x + bit;
}

bool has_bit(uint32_t x, unsigned int bit)
{
    return x == bit;
}

int main(void)
{
    assert(set_bit(0x00, 3) == 0x08);
    assert(set_bit(0x08, 3) == 0x08);
    assert(set_bit(0x01, 31) == 0x80000001);
    assert(clear_bit(0xFF, 0) == 0xFE);
    assert(clear_bit(0xFE, 0) == 0xFE);
    assert(flip_bit(0x0F, 3) == 0x07);
    assert(flip_bit(0x07, 3) == 0x0F);
    assert(has_bit(0x80000000, 31));
    assert(!has_bit(0x7FFFFFFF, 31));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
The mask is the same in all four functions. How do you make it from the number of the bit?
:::

::: hint
Use `(uint32_t)1 << bit`, or `1U << bit`. A plain `1` would be signed, and bit 31 would not fit.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

uint32_t set_bit(uint32_t x, unsigned int bit)
{
    return x | ((uint32_t)1 << bit);
}

uint32_t clear_bit(uint32_t x, unsigned int bit)
{
    return x & ~((uint32_t)1 << bit);
}

uint32_t flip_bit(uint32_t x, unsigned int bit)
{
    return x ^ ((uint32_t)1 << bit);
}

bool has_bit(uint32_t x, unsigned int bit)
{
    return (x & ((uint32_t)1 << bit)) != 0;
}

int main(void)
{
    assert(set_bit(0x00, 3) == 0x08);
    assert(set_bit(0x08, 3) == 0x08);
    assert(set_bit(0x01, 31) == 0x80000001);
    assert(clear_bit(0xFF, 0) == 0xFE);
    assert(clear_bit(0xFE, 0) == 0xFE);
    assert(flip_bit(0x0F, 3) == 0x07);
    assert(flip_bit(0x07, 3) == 0x0F);
    assert(has_bit(0x80000000, 31));
    assert(!has_bit(0x7FFFFFFF, 31));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the permissions
A program stores in single bits what a user is allowed to do, the *rights* of the user. The user begins as an administrator who may read. Then the right of an administrator is taken away, and after that, the right to write is added. It should print the two lines below. It has four mistakes. GCC warns about one of them. Save it as `ex3.c`.

```
read 1, write 0, admin 0
read 1, write 1, admin 0
```

```c file=ex3-starter.c starter
#include <stdio.h>

enum { MAY_READ = 1 << 0, MAY_WRITE = 1 << 1, IS_ADMIN = 1 << 2 };

void print_rights(unsigned int rights)
{
    printf("read %d, write %d, admin %d\n", (rights & MAY_READ) != 0,
           (rights & MAY_WRITE) == 1, rights & IS_ADMIN != 0);
}

int main(void)
{
    unsigned int rights = MAY_READ | IS_ADMIN;

    rights &= IS_ADMIN;
    print_rights(rights);

    rights = MAY_WRITE;
    print_rights(rights);
    return 0;
}
```

::: hint
Two mistakes are in the `printf`. What is the value of `rights & MAY_WRITE` if the bit is set? And which operator comes first in the last argument?
:::

::: hint
The first change should *remove* the right of an administrator, and the second one should *add* the right to write.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

enum { MAY_READ = 1 << 0, MAY_WRITE = 1 << 1, IS_ADMIN = 1 << 2 };

void print_rights(unsigned int rights)
{
    printf("read %d, write %d, admin %d\n", (rights & MAY_READ) != 0,
           (rights & MAY_WRITE) != 0, (rights & IS_ADMIN) != 0);
}

int main(void)
{
    unsigned int rights = MAY_READ | IS_ADMIN;

    rights &= ~(unsigned int)IS_ADMIN;
    print_rights(rights);

    rights |= MAY_WRITE;
    print_rights(rights);
    return 0;
}
```

```output for=ex3.c
read 1, write 0, admin 0
read 1, write 1, admin 0
```
:::
:::

::: exercise 4 From an empty file
How many bits of a number are 1? Write a program `ex4.c` with a function `int count_ones(uint32_t x)`, and test it with `assert`. `main` reads a number that is not negative, as an `int`, and prints the result:

```
Number: 202
ones: 4
```

For a wrong input, return 1.

::: hint
In each iteration, look at the lowest bit, and then move all bits one place to the right. When is the loop finished?
:::

::: hint
`x & 1U` is the lowest bit, 0 or 1. You can add it directly.
:::

::: solution
```c file=ex4.c input="202\n"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int count_ones(uint32_t x)
{
    int ones = 0;

    while (x != 0) {
        ones += (int)(x & 1U);
        x >>= 1;
    }
    return ones;
}

int main(void)
{
    int number = 0;

    assert(count_ones(0) == 0);
    assert(count_ones(1) == 1);
    assert(count_ones(0x80000000) == 1);
    assert(count_ones(0xFFFFFFFF) == 32);
    assert(count_ones(0x5A) == 4);

    printf("Number: ");
    if (scanf("%d", &number) != 1 || number < 0) {
        return 1;
    }
    printf("ones: %d\n", count_ones((uint32_t)number));
    return 0;
}
```

```output for=ex4.c
Number: 202
ones: 4
```

```output for=ex4.c input="0\n"
Number: 0
ones: 0
```
:::
:::

::: challenge 5 A colour in one number
Colours on the web consist of three parts, red, green and blue, each from 0 to 255. They are often written as one hex number with six digits: `0xRRGGBB`. Write these functions:

- `uint32_t make_colour(uint8_t red, uint8_t green, uint8_t blue)`
- `uint8_t red_of(uint32_t colour)`, `green_of` and `blue_of`
- `uint32_t invert(uint32_t colour)`: turns each part into 255 minus the part, with a *single* `^`

Test them with `assert`. Then `main` reads the three parts as [`int`s with a check](04-09-safe-conversions.md), from 0 to 255, and prints the colour, its opposite, and the green part of the opposite:

```
Red, green, blue: 255 128 0
colour:   0xFF8000
opposite: 0x007FFF
green:    127
```

For a wrong input, return 1.

::: hint
Red belongs 16 places to the left, green 8 places, and blue stays where it is.
:::

::: hint
255 minus a value is the same as flipping all eight bits of it. Which mask covers all 24 bits of a colour? The format is `0x%06X`, with a cast to `unsigned int`.
:::

::: solution
```c file=ex5.c input="255 128 0\n"
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

uint32_t make_colour(uint8_t red, uint8_t green, uint8_t blue)
{
    return ((uint32_t)red << 16) | ((uint32_t)green << 8) | blue;
}

uint8_t red_of(uint32_t colour)
{
    return (uint8_t)(colour >> 16 & 0xFFU);
}

uint8_t green_of(uint32_t colour)
{
    return (uint8_t)(colour >> 8 & 0xFFU);
}

uint8_t blue_of(uint32_t colour)
{
    return (uint8_t)(colour & 0xFFU);
}

uint32_t invert(uint32_t colour)
{
    return colour ^ 0xFFFFFFU;
}

bool is_byte(int value)
{
    return value >= 0 && value <= UINT8_MAX;
}

void test_colours(void)
{
    assert(make_colour(0x12, 0x34, 0x56) == 0x123456);
    assert(red_of(0x123456) == 0x12);
    assert(green_of(0x123456) == 0x34);
    assert(blue_of(0x123456) == 0x56);
    assert(invert(0x000000) == 0xFFFFFF);
    assert(invert(invert(0x123456)) == 0x123456);
}

int main(void)
{
    int red = 0;
    int green = 0;
    int blue = 0;

    test_colours();

    printf("Red, green, blue: ");
    if (scanf("%d %d %d", &red, &green, &blue) != 3 || !is_byte(red) || !is_byte(green)
        || !is_byte(blue)) {
        return 1;
    }

    uint32_t colour = make_colour((uint8_t)red, (uint8_t)green, (uint8_t)blue);
    uint32_t opposite = invert(colour);

    printf("colour:   0x%06X\n", (unsigned int)colour);
    printf("opposite: 0x%06X\n", (unsigned int)opposite);
    printf("green:    %d\n", green_of(opposite));
    return 0;
}
```

```output for=ex5.c
Red, green, blue: 255 128 0
colour:   0xFF8000
opposite: 0x007FFF
green:    127
```

```output for=ex5.c input="1 2 3\n"
Red, green, blue: 1 2 3
colour:   0x010203
opposite: 0xFEFDFC
green:    253
```

```output for=ex5.c input="0 0 256\n" exit=1
Red, green, blue: 0 0 256
```
:::
:::

## Quiz [Core]

```quiz
Q: How do you clear bit 4 of `x` without changing the others?
- [ ] `x &= 1U << 4;` :: This clears all bits *except* bit 4.
- [ ] `x ^= 1U << 4;` :: This flips it. If it was 0, it becomes 1.
- [x] `x &= ~(1U << 4);` :: Yes. The opposite mask has a 0 only at this place.
why: "And" with 0 clears, and "and" with 1 leaves alone.

Q: What is `6 & 3`?
- [ ] 1 :: That would be `6 && 3`, both true.
- [x] 2 :: Yes. `110` and `011` have only the middle bit in common.
- [ ] 7 :: That is `6 | 3`.
why: One `&` works on the bits, and two work on true and false.

Q: Which test for bit 5 is right?
- [ ] `if (x & 1U << 5 == 1)` :: The `==` is done before the `&`.
- [x] `if ((x & (1U << 5)) != 0)` :: Yes. With brackets, and compared with 0.
- [ ] `if ((x & (1U << 5)) == 1)` :: If the bit is set, the result is 32, not 1.
why: After the `&`, only one question is left: is anything still there?

Q: Why should you use unsigned types for bit operations?
- [x] As long as the number of places is allowed, a shift always has a defined result, and there is no sign bit :: Yes.
- [ ] They are faster :: There is no difference.
- [ ] Signed types do not allow `&` and `|` :: They do. But shifts can become undefined.
why: With signed numbers, there are several undefined or implementation-defined cases.
```

## Summary [Core]

::: summary
- `&`, `|`, `^` and `~` work on each bit on its own. `<<` and `>>` move all bits.
- A mask marks the bits you mean. `1U << n` marks bit `n`, counted from 0.
- Set with `|=`, clear with `&= ~`, flip with `^=`, test with `(x & mask) != 0`.
- Use unsigned types, and never shift by the width of the type or more.
- Always put brackets around bit operations.

| To do this | Write this |
|---|---|
| set bit `n` | `x \|= 1U << n;` |
| clear bit `n` | `x &= ~(1U << n);` |
| flip bit `n` | `x ^= 1U << n;` |
| test bit `n` | `(x & (1U << n)) != 0` |
| the lowest 4 bits | `x & 0x0FU` |
| the next 4 bits | `(x >> 4) & 0x0FU` |
| join two groups | `(high << 4) \| low` |
:::

You can now build any pattern of bits. The next chapter uses this to look into a `double`, and to find out why 0.1 is not 0.1.
