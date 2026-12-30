# How integers are stored

In 2015, the American authority for the safety of planes sent an unusual instruction to all airlines that owned a Boeing 787: *switch the electrical power of the plane off and on again at least every 120 days.*

The reason: a Boeing 787 has four large generators, which make the electricity for the whole plane. Each of them is controlled by a small computer. Tests in the laboratory had shown that these computers stop working if they have been switched on for 248 days without a break. If all four had been switched on together, they would stop at the same moment, and in the worst case, that would be during a flight. Switching off and on helps, because the computers then begin again from the start. And 120 days is far enough from 248.

Why 248 days? The authority wrote only that a counter in the software overflows. But you can check a guess with a calculator. Suppose that the counter goes up by 1 a hundred times a second, and that it is a signed integer with 32 bits:

| | |
|---|---|
| Steps in one day | 100 x 60 x 60 x 24 = 8,640,000 |
| Largest value | 2,147,483,647 |
| Days until it is full | 2,147,483,647 / 8,640,000 = about 248.5 |

It fits exactly.

To understand what happens in that moment, you have to look at the bits. This chapter shows you how a pattern of zeros and ones becomes a negative number, and why the largest number is a direct neighbour of the smallest.

::: goals
- Read a negative number in binary
- Change the sign of a number, bit by bit
- Explain why the range of a signed type has one more number on the negative side
- Say what is guaranteed for unsigned types, and what is not for signed ones
:::

To keep the patterns short, this chapter uses types with 8 bits. For 16, 32 and 64 bits, everything is the same, only longer.

## Unsigned: all bits count [Core]

For an unsigned type, you know the rule since [Part 1](01-06-binary-and-hex.md). Each place has a value, and you add up the places with a 1. With 8 bits, the places are worth 128, 64, 32, 16, 8, 4, 2 and 1.

| Pattern | `uint8_t` |
|---|---|
| `0000 0000` | 0 |
| `0000 0101` | 5 |
| `1000 0000` | 128 |
| `1111 1111` | 255 |

What happens if you add 1 to 255? In binary, all the ones become zeros, and a new 1 appears in front: `1 0000 0000`. But there are only 8 bits. The new 1 has no place, and what remains is 0:

```c file=wrap.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t n = 253;

    for (int i = 0; i < 6; i++) {
        printf("%d ", n);
        n++;
    }
    printf("\n");

    unsigned int zero = 0;
    printf("%u\n", zero - 1);
    return 0;
}
```

```output for=wrap.c
253 254 255 0 1 2
4294967295
```

After 255 comes 0. The counter for the kilometres in an old car does the same: after 99999 comes 00000. This is called **wraparound**. It works in the other direction, too: one below 0 is the largest value. For an `unsigned int`, that is 4,294,967,295.

For unsigned types, this is *not* an error. The C standard guarantees it: if a result does not fit, 256 is added or subtracted until it does. (That is for 8 bits. In general, it is the number of all patterns, so the largest value plus 1.) 255 + 1 becomes 256 - 256 = 0. That is why these types are good for things that go round, such as a counter that measures time.

## Signed: one place becomes negative [Core]

How can a pattern of bits be a negative number? There is no minus sign in memory, only zeros and ones. So a rule is needed again. The one that practically all computers use is called **two's complement**, and it changes just one thing:

**The leftmost place counts negative.**

With 8 bits, the places are then worth **-128**, 64, 32, 16, 8, 4, 2 and 1:

| Pattern | Calculation | `int8_t` | `uint8_t` |
|---|---|---|---|
| `0000 0101` | 4 + 1 | 5 | 5 |
| `0111 1111` | 64 + 32 + 16 + 8 + 4 + 2 + 1 | 127 | 127 |
| `1000 0000` | -128 | **-128** | 128 |
| `1000 0001` | -128 + 1 | **-127** | 129 |
| `1111 1111` | -128 + 127 | **-1** | 255 |

From this rule, everything else follows:

- If the leftmost bit is 0, the number is not negative, and it looks the same in both types. If it is 1, the number is negative. That is why it is called the **sign bit**.
- The largest number is `0111 1111`, or 127. The smallest is `1000 0000`, or -128. There is **one more negative number** than positive ones, because there are 128 patterns with sign bit 1 and 128 with sign bit 0, and the zero needs one of the second group.
- -1 is always the pattern with only ones, no matter how many bits there are. The negative place is always worth one more than all the others together: -128 + 127 with 8 bits, and -32,768 + 32,767 with 16.

The same pattern means 255 in one type and -1 in the other. The bits do not know which is right. Only the *type* says how to read them.

Try it. The line about the signed number, which you had to ignore in Part 1, is now the interesting one:

```bits
prompt: Make the signed number -6. Begin with the leftmost bit, -128. How much do you have to add?
width: 8
value: 0x00
goal: 0xFA
```

::: mental-model A clock with 256 marks
Bend the row of numbers into a circle. At the top is 0. To the right come 1, 2, 3, and to the left of the 0 come -1, -2, -3. At the bottom, 127 and -128 are direct neighbours.

If you go one step further on this circle, you always get the next pattern of bits. The *unsigned* reading begins at 0 and goes all the way round to 255. The *signed* reading goes to the right up to 127 and to the left down to -128. It is the same clock, but with other numbers on the lower half.

**Where this breaks down:** for unsigned types, C guarantees that you can go round. For signed types, the step from the largest to the smallest is undefined behaviour. The two patterns are neighbours, but a C program must not take this step, and nobody guarantees what happens if it does.
:::

## Changing the sign [Core]

How do you find the pattern for -5? You could calculate: the leftmost place gives -128, and you need 123 more to reach -5. 123 is 64 + 32 + 16 + 8 + 2 + 1. So the pattern is `1111 1011`. But there is a quicker way:

1. Take the pattern of 5: `0000 0101`.
2. Turn round every bit: each 0 becomes a 1, and each 1 becomes a 0. That gives `1111 1010`.
3. Add 1: `1111 1011`.

This also works in the other direction. From `1111 1011`, turning round gives `0000 0100`, plus 1 is `0000 0101`, or 5.

```layers alt="Below each other, bit by bit: 5 is 0 0 0 0 0 1 0 1. All bits turned round: 1 1 1 1 1 0 1 0. Plus 1: 1 1 1 1 1 0 1 1, which is minus 128 plus 64 plus 32 plus 16 plus 8 plus 2 plus 1, so minus 5."
The places are worth | -128 | 64 | 32 | 16 | 8 | 4 | 2 | 1
5 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 1
All bits turned round | 1 | 1 | 1 | 1 | 1 | 0 | 1 | 0
Plus 1: this is -5 | 1 | 1 | 1 | 1 | 1 | 0 | 1 | 1
```

Check the last row: -128 + 64 + 32 + 16 + 8 + 2 + 1 is -5.

Why does it work? A number and its opposite must give 0 together. Add 5 and its turned-round version: `0000 0101` + `1111 1010` = `1111 1111`. There is a 1 in each place, and that is always -1. So the sum is one too small. With the 1 that you add at the end, it is 0. So the turned-round version *plus 1* is the opposite.

This is also the reason why computers use this rule at all. The processor adds signed and unsigned numbers in exactly the same way, bit by bit. It needs only one part for both, and subtracting is nothing but adding the opposite.

You can see it with your own eyes. This function prints the bits of a byte with the divisions you know. For example, is the place worth 4 in the number 5 a 1? 5 / 4 is 1, and 1 % 2 is 1. Yes. And the place worth 2? 5 / 2 is 2, and 2 % 2 is 0. No. (`%3d` prints a number with at least three places, so that the columns stand below each other.)

```c file=bits.c
#include <stdint.h>
#include <stdio.h>

void print_bits(uint8_t pattern)
{
    for (int place = 128; place > 0; place /= 2) {
        printf("%d", pattern / place % 2);
        if (place == 16) {
            printf(" ");
        }
    }
}

int main(void)
{
    for (int n = 2; n >= -3; n--) {
        int8_t number = (int8_t)n;

        printf("%3d  ", number);
        print_bits((uint8_t)number);
        printf("  %3d\n", (uint8_t)number);
    }
    return 0;
}
```

```output for=bits.c
  2  0000 0010    2
  1  0000 0001    1
  0  0000 0000    0
 -1  1111 1111  255
 -2  1111 1110  254
 -3  1111 1101  253
```

On the left is the number read as signed, and on the right the same pattern read as unsigned. Between 0 and -1, all bits change at once, and still it is only one step.

The cast `(uint8_t)number` keeps the bits and only changes the way they are read. [The next chapter](04-08-integer-conversions.md) explains the exact rules for such conversions.

```quiz
Q: What is the pattern `1111 1110` as an `int8_t`?
- [ ] 254 :: That is how a `uint8_t` reads it.
- [ ] -126 :: That would be `1000 0010`.
- [x] -2 :: Yes. -128 + 126. Or: one below -1.
why: All ones are -1. The last bit is missing here, so it is one less.

Q: What is the smallest value of a signed type with 16 bits?
- [ ] -32,767 :: The largest is 32,767, but there is one more on the negative side.
- [ ] -65,536 :: That is the number of all patterns, with a minus.
- [x] -32,768 :: Yes. The leftmost place alone is worth -32,768.
why: 65,536 patterns, one half with sign bit 1 and one half with 0, and the zero belongs to the second half.
```

## Overflow and wraparound [Core]

What happens when a signed number goes beyond its limit? If you look only at the bits, the answer seems clear: from `0111 1111`, or 127, one step leads to `1000 0000`, or -128. The computers in the plane probably did just this. The authority wrote that after the overflow, they go into a safe state, and in this state, the generator gives no electricity. A counter that jumps from a large positive time to a large negative one explains that well: for the program, a negative time must look like a serious fault.

But **in C, you may not rely on the jump.** For a signed type, a result that is too large is undefined behaviour. You saw in [Part 2](02-08-when-c-makes-no-promise.md) that GCC can draw conclusions from this that do not fit with the circle at all.

| | Unsigned | Signed |
|---|---|---|
| Too large | wraps around, guaranteed | **undefined behaviour** |
| Too small | wraps around, guaranteed | **undefined behaviour** |
| Is that an error? | not for C, but often for your program | always |

Even the guaranteed wraparound is often not what you want:

```c file=unsigned-loop.c broken build-only
#include <stdio.h>

int main(void)
{
    for (unsigned int i = 3; i >= 0; i--) {
        printf("%u\n", i);
    }
    return 0;
}
```

```output for=unsigned-loop.c tool=compiler
unsigned-loop.c: In function ‘main’:
unsigned-loop.c:5:32: warning: comparison of unsigned expression in ‘>= 0’ is always true [-Wtype-limits]
    5 |     for (unsigned int i = 3; i >= 0; i--) {
      |                                ^~
```

An unsigned number is *always* at least 0. After 0 comes 4,294,967,295, and the loop never ends. GCC notices it thanks to `-Wextra`. This is one of the reasons for the advice from the last chapter: count with `int`.

::: in-firmware The tick counter that may overflow
Many devices count milliseconds since they were switched on in a `uint32_t`. After about 49.7 days, the counter goes back to 0. Does that make trouble? Not if you calculate correctly:

`if (now - start >= 1000)`

Suppose that `start` is 4,294,967,290 and `now` is 994, because the counter has gone round in between. Then `now - start` is 1000, exactly right, because the subtraction wraps around as well. The comparison `now >= start + 1000` looks similar, but it goes wrong near the turn. Only 3 milliseconds after the start, `now` is 4,294,967,293. But `start + 1000` has already wrapped around to 994. So the condition is true, and the 1000 milliseconds seem to be over at once. This is one of the most important small tricks in firmware, and you will meet it again in [Part 17](17-03-timers.md).
:::

## Is char signed? [Core]

For `int`, `short`, `long` and `long long`, it is clear: without the word `unsigned`, they are signed. For `char`, it is **not** fixed. It is implementation-defined whether a plain `char` can be negative:

```c file=char-sign.c
#include <limits.h>
#include <stdio.h>

int main(void)
{
    char c = (char)200;

    printf("char goes from %d to %d\n", CHAR_MIN, CHAR_MAX);
    printf("%d\n", c);
    return 0;
}
```

```output for=char-sign.c
char goes from -128 to 127
-56
```

With GCC on an ordinary PC, a `char` is signed. With GCC for Arm, it is normally unsigned. (Arm is the family of processors in phones and in most small chips. Newer Macs have such a processor, too, but there, Apple has decided that `char` is signed.) The number 200 does not fit into a signed `char`. GCC keeps the eight bits, and read as signed, they mean 200 - 256 = -56.

The option `-funsigned-char` shows you the other case:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -funsigned-char char-sign.c -o char-sign
$ ./char-sign
char goes from 0 to 255
200
```

For letters, it makes no difference, because all ASCII characters are below 128. But if you store *numbers* or raw bytes in a `char`, the program works on one computer and not on the other. So there are three types for three purposes:

| Type | For |
|---|---|
| `char` | characters and texts |
| `signed char` or `int8_t` | small numbers with a sign |
| `unsigned char` or `uint8_t` | bytes, and small numbers without a sign |

## Mistakes everyone makes [Core]

::: mistake A difference that cannot be negative
```c file=difference.c broken
#include <stdio.h>

int main(void)
{
    unsigned int needed = 10;
    unsigned int in_stock = 7;

    if (in_stock - needed > 0) {
        printf("We have %u too many.\n", in_stock - needed);
    } else {
        printf("Order more!\n");
    }
    return 0;
}
```

```output for=difference.c
We have 4294967293 too many.
```

**What you see:** four billion things too many.

**Why:** 7 - 10 would be -3, but there is no -3 in an unsigned type. It wraps around. GCC gives no warning.

**Fixed:** compare directly, `if (in_stock > needed)`, or use `int`.

**How to avoid it:** never subtract unsigned numbers unless you are sure that the first one is not smaller.
:::

::: mistake The opposite of the smallest number
```c file=absolute.c broken
#include <limits.h>
#include <stdio.h>

/* The number without its minus sign: 5 for -5, and 5 for 5 */
int absolute(int n)
{
    return n < 0 ? -n : n;
}

int main(void)
{
    printf("%d\n", absolute(-5));
    printf("%d\n", absolute(INT_MIN));
    return 0;
}
```

```output for=absolute.c tool=sanitizer match="negation of" lines=1-2
5
absolute.c:6:23: runtime error: negation of -2147483648 cannot be represented in type 'int'; cast to an unsigned type to negate this value to itself
```

**Why:** there is no opposite for the smallest number, because the largest one is one less. So `-INT_MIN` is an overflow, and with that undefined behaviour. The report comes from `-fsanitize=undefined`. Its first part says the same: the result "cannot be represented", so it does not fit. (The second part is a hint for experts. You can ignore it.)

**Fixed:** decide what should happen in this case. Often an `assert(n > INT_MIN);` is right.

**How to avoid it:** think of the one extra number on the negative side whenever you change a sign. (Dividing by -1 changes the sign as well.)
:::

Some shorter ones:

- **Believing that the sign bit is a minus sign.** `1000 0001` is not -1 but -127.
- **"A `uint8_t` overflows at 256, and an `int8_t` at 256 as well."** The signed one ends at 127.
- **Relying on it that signed numbers wrap around, because "it worked".** It is undefined. Use an unsigned type if you want to go round.

::: wondering
**Are there other ways to store negative numbers?** In the past, there were two others, and C17 still allows them. No computer that you will meet uses them. Since C23, only two's complement is allowed.

**Why does C forbid the overflow of signed numbers, if all computers do the same?** Because compilers can make programs faster if they may assume that it does not happen. For example, `n + 1 > n` is then always true, and the compiler can leave the comparison out.

**How does the processor know whether a number is signed?** It does not. The *compiler* knows it from the type, and it chooses the right instructions, for example for comparing or dividing.
:::

::: tip Small numbers for trying things out
If you want to understand something about bits, do it with `int8_t` and `uint8_t`, and on paper with only 4 bits. With 4 bits, the circle has only 16 marks: from -8 to 7, or from 0 to 15.
:::

::: fun-fact A game that ended in a mess
In the arcade game Pac-Man from 1980, you play one level after the other. The number of the level is stored in 8 bits, and it starts at 0. So the 256th level has the number 255. Players who came that far saw a screen whose right half was full of random letters and signs. Why?

1. At the bottom of the screen, the program draws some pieces of fruit. To find out how many, it adds 1 to the number of the level. If the result is 8 or more, it uses 7, because there is room for only seven.
2. In the 256th level, that is 255 + 1. In 8 bits, the result wraps around to 0. And 0 is less than 8, so it is used as it is.
3. The loop that draws the fruit works like a `do` loop: it draws one piece, subtracts 1, and stops when the counter is 0. But 0 - 1 wraps around to 255. So it goes on for 256 rounds.
4. It draws 256 things in place of seven. The game knows only a few pictures of fruit. For all the rest, the program reads other data from its memory and draws them as if they were pictures. So letters and signs appear, and they cover half of the screen.

It was never repaired. To reach this screen with the highest possible number of points became the goal of the best players.
:::

## Width, precision and padding [Deeper]

The standard uses three words when it describes the bits of a type:

| Word | Meaning | For an `int` with 32 bits |
|---|---|---|
| value bits | the bits that make up the number | 31 |
| **precision** | the number of value bits | 31 |
| **width** | value bits plus the sign bit | 32 |
| **padding** | bits that belong to the type, but do not count | 0 |

For unsigned types, width and precision are the same. Padding bits were used by a few very old computers. Today, only `bool` has them on a usual PC: it takes up 8 bits, and only one of them counts. So `sizeof` tells you how much *memory* a type needs, but strictly speaking not how large its numbers can be. For that, use `limits.h`.

The types with exact sizes, such as `int32_t`, have no padding, and they use two's complement. The standard guaranteed that even before C23. That is one more reason to use them when you work with bits.

## Reading a pattern as another type [Expert]

If you convert a negative number into an unsigned type, the result is defined exactly: add or subtract the largest value of the *new* type plus one, until it fits. From -5 to a `uint8_t`, that is -5 + 256 = 251. For two's complement, that means that the bits stay as they are. In the other direction, from unsigned to signed, the result is implementation-defined if the number does not fit. GCC documents that it also keeps the bits. C23 did not change this rule: it only fixed two's complement as the way of storing.

`INT_MIN / -1` is undefined for the same reason as `-INT_MIN`. On the usual processors of PCs, it even stops the program with `Floating point exception`, the same message as for a division by zero. `INT_MIN % -1` is undefined as well, although the result would be 0. The reason is that the processor works out both with one instruction, and the division part of it does not fit.

With `<stdckdint.h>`, C23 has functions that calculate and tell you whether there was an overflow. GCC has had such functions of its own for a long time, `__builtin_add_overflow` and others. They are in [Part 13](13-21-c23-library.md).

## Exercises [Core]

Save your answers in `my-work/04-07/`, and check them from there with
`python3 ../../tools/try.py 04-07 1`.

::: exercise 1 Predict, then change
First work out on paper which signed numbers belong to these three patterns: `0100 0000`, `1100 0000` and `1111 0000`. Then predict the output. (GCC keeps the eight bits in the cast to `int8_t` and reads them as signed.)

```c file=ex1-start.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t a = 0x40;
    uint8_t b = 0xC0;
    uint8_t c = 0xF0;

    printf("%d %d %d\n", a, b, c);
    printf("%d %d %d\n", (int8_t)a, (int8_t)b, (int8_t)c);
    return 0;
}
```

```output for=ex1-start.c predict
64 192 240
64 -64 -16
```

Save it as `ex1.c`, and change the three hex numbers, so that the second line prints `-1 -128 127`. What stands in the first line then?

::: hint
Which pattern is -1? Which one is the smallest number, and which one the largest?
:::

::: hint
Write down the bits, and turn each group of four into a hex digit.
:::

::: solution
```c file=ex1.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t a = 0xFF;
    uint8_t b = 0x80;
    uint8_t c = 0x7F;

    printf("%d %d %d\n", a, b, c);
    printf("%d %d %d\n", (int8_t)a, (int8_t)b, (int8_t)c);
    return 0;
}
```

```output for=ex1.c
255 128 127
-1 -128 127
```
:::
:::

::: exercise 2 Complete the function
`signed_value` gets eight bits as an unsigned number and hands back the signed number that they mean. Do it with *calculation*, without a cast to `int8_t`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

int signed_value(int pattern)
{
    assert(pattern >= 0 && pattern <= 255);
    return pattern;
}

int main(void)
{
    assert(signed_value(0) == 0);
    assert(signed_value(127) == 127);
    assert(signed_value(128) == -128);
    assert(signed_value(255) == -1);
    assert(signed_value(251) == -5);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
For which patterns is the result already right?
:::

::: hint
If the leftmost bit is 1, it was counted as +128, and it should be -128. How large is the difference?
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

int signed_value(int pattern)
{
    assert(pattern >= 0 && pattern <= 255);
    return pattern >= 128 ? pattern - 256 : pattern;
}

int main(void)
{
    assert(signed_value(0) == 0);
    assert(signed_value(127) == 127);
    assert(signed_value(128) == -128);
    assert(signed_value(255) == -1);
    assert(signed_value(251) == -5);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

One turn round the circle is 256 steps.
:::
:::

::: exercise 3 Repair the countdown
This program should print `3 2 1 0`, then `missing: 3`. It has two mistakes, and both have to do with unsigned numbers. As it is, it never ends (Ctrl+C). Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    for (unsigned int i = 3; i >= 0; i--) {
        printf("%u ", i);
    }
    printf("\n");

    unsigned int have = 7;
    unsigned int need = 10;
    if (have - need < 0) {
        printf("missing: %u\n", need - have);
    }
    return 0;
}
```

::: hint
Both conditions ask whether an unsigned number is negative.
:::

::: hint
Count with `int`, and print with `%d`. For the second one, compare `have` and `need` directly.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    for (int i = 3; i >= 0; i--) {
        printf("%d ", i);
    }
    printf("\n");

    unsigned int have = 7;
    unsigned int need = 10;
    if (have < need) {
        printf("missing: %u\n", need - have);
    }
    return 0;
}
```

```output for=ex3.c
3 2 1 0
missing: 3
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads a number from -128 to 127 and prints its 8 bits, in two groups of four:

```
Number: -5
1111 1011
```

Write a function `void print_bits(int number)` for it. In contrast to the one in this chapter, its parameter is an `int`, which can be negative. It must work without a cast. For a wrong input, `main` returns 1 without a message.

::: hint
For a number that is not negative, you can take the function from this chapter. What do you have to add to a negative number, so that you get its pattern as an unsigned number?
:::

::: hint
It is exercise 2 in the other direction: add 256.
:::

::: solution
```c file=ex4.c input="-5\n"
#include <assert.h>
#include <stdio.h>

void print_bits(int number)
{
    assert(number >= -128 && number <= 127);

    int pattern = number < 0 ? number + 256 : number;

    for (int place = 128; place > 0; place /= 2) {
        printf("%d", pattern / place % 2);
        if (place == 16) {
            printf(" ");
        }
    }
    printf("\n");
}

int main(void)
{
    int number = 0;

    printf("Number: ");
    if (scanf("%d", &number) != 1 || number < -128 || number > 127) {
        return 1;
    }
    print_bits(number);
    return 0;
}
```

```output for=ex4.c
Number: -5
1111 1011
```

```output for=ex4.c input="127\n"
Number: 127
0111 1111
```

```output for=ex4.c input="-128\n"
Number: -128
1000 0000
```

```output for=ex4.c input="0\n"
Number: 0
0000 0000
```
:::
:::

::: challenge 5 The clock that goes round
A device counts milliseconds in a `uint32_t`. Write a function `bool is_over(uint32_t start, uint32_t now, uint32_t duration)`. It says whether at least `duration` milliseconds have passed since `start`, and it must also be right if the counter has gone round *once* in between.

Prove it with a function `test_is_over` that contains at least five [`assert`s](04-04-small-functions-and-assert.md), two of them with a counter that has gone round. After that, `main` prints how many full days it takes for the counter to go round, and how many hours are left. Calculate it with `UINT32_MAX` from `stdint.h`. One hour has 60 x 60 x 1000 milliseconds. For printing, cast the two small results to `int`, and use `%d`:

```
All tests passed.
49 days, 17 hours
```

::: hint
The function needs only one line. Which of the two forms from the firmware box is the right one?
:::

::: hint
For the tests at the turn: `UINT32_MAX - 9` is 10 steps before 0. So if `start` is that value and `now` is 5, 15 milliseconds have passed.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool is_over(uint32_t start, uint32_t now, uint32_t duration)
{
    return now - start >= duration;
}

void test_is_over(void)
{
    assert(!is_over(1000, 1499, 500));
    assert(is_over(1000, 1500, 500));
    assert(is_over(1000, 9999, 500));
    assert(is_over(UINT32_MAX - 9, 5, 15));
    assert(!is_over(UINT32_MAX - 9, 5, 16));
    assert(!is_over(UINT32_MAX - 9, UINT32_MAX, 15));
}

int main(void)
{
    test_is_over();
    printf("All tests passed.\n");

    uint32_t hours = UINT32_MAX / (60 * 60 * 1000);

    printf("%d days, %d hours\n", (int)(hours / 24), (int)(hours % 24));
    return 0;
}
```

```output for=ex5.c
All tests passed.
49 days, 17 hours
```
:::
:::

## Quiz [Core]

```quiz
Q: Why does an `int8_t` go from -128 to 127, and not to 128?
- [ ] One pattern is not used :: All 256 patterns are used.
- [ ] It is an old mistake that was never corrected :: It follows from the rule for two's complement.
- [x] The zero takes one of the patterns whose sign bit is 0 :: Yes. So only 127 are left for the positive numbers.
why: 128 patterns with sign bit 1, and 128 with sign bit 0, including the zero.

Q: How do you get from 12 to -12, bit by bit?
- [ ] Set the leftmost bit to 1 :: That would be -128 + 12 = -116.
- [x] Turn round all bits and add 1 :: Yes.
- [ ] Turn round all bits :: That gives -13. One step is missing.
why: A pattern and its turned-round version give -1 together. One more gives 0.

Q: `uint8_t a = 0; a--;` What is `a`?
- [ ] -1 :: A `uint8_t` cannot be negative.
- [x] 255, guaranteed :: Yes. Unsigned types wrap around.
- [ ] Undefined behaviour :: That holds for *signed* types.
why: One step to the left of 0 on the unsigned dial is the largest value.

Q: `int a = INT_MAX; a++;` What is `a`?
- [ ] `INT_MIN`, guaranteed :: The bits may suggest that, but C does not promise it.
- [ ] 0 :: Nothing leads to that value.
- [x] Undefined behaviour :: Yes. Make sure beforehand that this cannot happen.
why: Signed overflow is never allowed.
```

## Summary [Core]

::: summary
- Bits have no meaning of their own. The type says how to read them.
- Unsigned: all places count positive. Signed (two's complement): the leftmost place counts negative.
- Change the sign: turn round all bits, and add 1. -1 consists of ones only.
- Unsigned types wrap around, and that is guaranteed. Signed overflow is undefined behaviour.
- Whether a plain `char` is signed depends on the compiler. Use it only for characters.

| 8 bits | Signed | Unsigned |
|---|---|---|
| `0000 0000` | 0 | 0 |
| `0111 1111` | 127 | 127 |
| `1000 0000` | -128 | 128 |
| `1111 1111` | -1 | 255 |
:::

You have already used casts between signed and unsigned types here. Most conversions happen without any cast, silently, in the middle of a calculation. The next chapter makes them visible.
