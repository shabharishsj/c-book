# Bytes behind the values

A `bool` is true or false. There is nothing in between, and certainly not both at once. Or is there?

```c file=both.c part
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    unsigned char seven = 7;
    bool ready = false;

    memcpy(&ready, &seven, 1);          /* put the byte 7 into the bool */
    if (ready) {
        printf("it is true\n");
    }
    if (!ready) {
        printf("it is false\n");
    }
    return 0;
}
```

```console
$ gcc -std=c17 -Wall -Wextra both.c -o both
$ ./both
it is true
it is false
```

The first `if` asks whether the byte is something other than 0. 7 is not 0, so it is true. For "not", GCC takes a shorter way. It knows that a `bool` contains only the byte 0 or the byte 1. So it only flips the lowest bit. From 1, it makes 0, and from 0 it makes 1. But from 7, it makes 6, and 6 is not 0 either. So "not ready" counts as true as well.

Every variable has two sides: the *value* that your program calculates with, and the *bytes* in which it is stored. Mostly, you need not care about the second one. But whoever sends data, compares it, or looks for a mistake in memory has to do with the bytes. In this chapter, you learn what may be done with them, and what may not.

::: goals
- Look at the bytes of any variable, in the permitted way
- Say why equal values can have different bytes, and the other way round
- Read the same bytes as another type, without undefined behaviour
- Know which types have byte patterns that are no value
:::

## Two sides of a variable [Core]

The bytes in which a variable is stored are called its **object representation**. ("Object" is the word of the standard for a piece of memory with a value in it.) You may look at them always, and for every type. For this, convert the address into a pointer to `unsigned char`. This is the one cast between pointer types that is always allowed.

```c file=dump.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>

static void dump(const char *label, const void *start, size_t size)
{
    const unsigned char *bytes = start;

    printf("%-8s", label);
    for (size_t i = 0; i < size; i++) {
        printf(" %02x", (unsigned int)bytes[i]);
    }
    printf("\n");
}

int main(void)
{
    int32_t year = 2027;
    int32_t minus = -1;
    double half = 0.5;
    char word[] = "Ada";

    dump("2027", &year, sizeof year);
    dump("-1", &minus, sizeof minus);
    dump("0.5", &half, sizeof half);
    dump("Ada", word, sizeof word);
    return 0;
}
```

```output for=dump.c
2027     eb 07 00 00
-1       ff ff ff ff
0.5      00 00 00 00 00 00 e0 3f
Ada      41 64 61 00
```

2027 is `7eb` in hexadecimal. In memory, the lowest byte comes first: `eb 07 00 00`. You know this from [How integers are stored](04-07-how-integers-are-stored.md). Keep this small function. It is worth more than many a debugger.

::: mental-model A letter in an envelope
The value is what is written in the letter. The bytes are the paper, with everything that can be seen on it: the text, the margins, and a coffee stain.

- Usually, you *read* the letter. That is a calculation with the value.
- `memcpy` makes a *photocopy*: text, margins and stain.
- `memcmp` compares two sheets *spot by spot*. Two letters with exactly the same text are different for it if one has a stain.
- And if somebody puts a sheet with scribbles into the envelope, it is no letter at all. This was the `bool` with the 7.

**Where this breaks down:** a stain can be seen while one is reading the letter. In C, nobody who only works with the value ever notices the other bytes.
:::

## Equal, or equal bytes? [Core]

Let us build two structures with the same content, but in memory that was not empty before:

```c file=stain.c
#include <stdio.h>
#include <string.h>

struct seat {
    char row;
    int number;
};

static void dump(const void *start, size_t size)
{
    const unsigned char *bytes = start;

    for (size_t i = 0; i < size; i++) {
        printf(" %02x", (unsigned int)bytes[i]);
    }
    printf("\n");
}

int main(void)
{
    struct seat a;
    struct seat b;

    memset(&a, 0xAA, sizeof a);         /* what happened to be there before */
    memset(&b, 0x55, sizeof b);
    a.row = b.row = 'C';
    a.number = b.number = 5;
    dump(&a, sizeof a);
    dump(&b, sizeof b);
    printf("members equal: %d\n", a.row == b.row && a.number == b.number);
    printf("bytes equal:   %d\n", memcmp(&a, &b, sizeof a) == 0);
    return 0;
}
```

```output for=stain.c
 43 aa aa aa 05 00 00 00
 43 55 55 55 05 00 00 00
members equal: 1
bytes equal:   0
```

Between `row` and `number`, there are three bytes of padding, as you know from [Struct layout](08-06-struct-layout.md). They belong to the structure, but to none of its members. Nobody promises what is in them. Whenever you store something in a structure, they may even change.

So a comparison with `memcmp` can say "different" although all members are equal. And there are more such cases. This table shows when values and bytes do *not* tell you the same thing:

| Type | Equal values, different bytes | Equal bytes, but not equal |
|---|---|---|
| `int`, `uint32_t` and the like | no | no |
| structure with padding | **yes**: the padding | only if one of its members does it |
| structure without padding | only if one of its members does it | only if one of its members does it |
| `float`, `double` | **yes**: 0.0 and -0.0 | **yes**: NaN is not even equal to itself |
| pointer | no, but two different pointers can lead to equal *texts* | no |

From this follows a simple rule: **compare structures member by member.** For our seats, this would be a small function `seat_equal(a, b)` with the condition that you see in `main`. `memcmp` is right for arrays of `unsigned char` and of whole numbers.

```quiz
Q: Two `struct seat` are filled with `memset(&s, 0, sizeof s)` at the beginning, and then the members are set. May one now compare them with `memcmp`?
- [ ] Yes, now each byte has a known value :: When a member is stored, the padding may change again.
- [x] It mostly works, but nobody promises it :: Yes. The standard allows the compiler to write anything into the padding when a member is stored.
- [ ] No, `memset` is forbidden for structures :: It is allowed.
why: A function that compares the members is always right.
```

::: fun-fact 100,000 in place of 65,535
In September 2007, people noticed something strange in the new Excel 2007. If one typed `=77.1*850` into a cell, the answer was 100000. It should have been 65535.

Had Excel forgotten how to multiply? No. If one added 2 to the cell, the result was 65537, just as it should be. A chart drew the bar at the right height, too. The number in the memory was good. Only the *text* that Excel made out of its bytes was wrong. For displaying a number, a program has to round it and turn it into digits, and this part had a mistake for a few very special numbers.

77.1 cannot be stored exactly as a `double`. So the product is not exactly 65535, but lies a tiny bit below it. (Rounded for the screen, this is 65535.) You can look at it:

```c file=excel.c
#include <stdio.h>

int main(void)
{
    double product = 77.1 * 850;
    const unsigned char *bytes = (const unsigned char *)&product;

    printf("%.17g\n", product);
    for (size_t i = 0; i < sizeof product; i++) {
        printf("%02x ", (unsigned int)bytes[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=excel.c
65534.999999999993
ff ff ff ff df ff ef 40
```

According to Microsoft, exactly 12 bit patterns were displayed wrongly, all of them extremely close to 65535 or 65536. There are more than 18 million million million possible patterns. No test with random numbers would ever have found them. Somebody who just happened to calculate 77.1 times 850 did.
:::

## Reading the same bytes as another type [Core]

Sometimes you *want* to read the same paper as something else: take the four bytes of a `float`, and look at them as a whole number. This is called **type punning**. It is needed for sending a `float` over a cable, for calculating a check number, or for taking a number apart. There are three ways that people write. One of them is wrong:

| Way | Allowed in C? |
|---|---|
| `memcpy(&u, &f, sizeof u);` | yes, always |
| write one member of a `union`, and read the other one | yes, in C. Not in C++. |
| `u = *(uint32_t *)&f;` | **no**: undefined behaviour |

The third one is the shortest, and unfortunately, it stands in many old programs. Why it is wrong, and what happens then, is the subject of the [next chapter](13-04-strict-aliasing.md).

`memcpy` looks as if it were slow: calling a function for four bytes! But the compiler knows `memcpy`. Look at what is left of it:

```c file=bits.c part
#include <stdint.h>
#include <string.h>

uint32_t float_to_bits(float f)
{
    uint32_t u = 0;

    _Static_assert(sizeof u == sizeof f, "float must have 32 bits");
    memcpy(&u, &f, sizeof u);
    return u;
}
```

```console
$ gcc -std=c17 -O2 -S -masm=intel -fno-asynchronous-unwind-tables -o - bits.c | grep -A3 '^float_to_bits:'
float_to_bits:
	endbr64
	movd	eax, xmm0
	ret
```

`movd eax, xmm0` means: move the 32 bits from a register for floating-point numbers into one for whole numbers. `ret` ends the function, and `endbr64` is only a protection against attacks. So the work itself is one single instruction, without any call.

And what can one do with the bits? A `float` consists of three parts. (You know the idea of digits and exponent from [How floating point works](04-13-how-floating-point-works.md).)

```layers alt="A float has 32 bits. Bit 31 is the sign. Bits 30 to 23 are the exponent plus 127, 8 bits. Bits 22 to 0 are the bits behind the 1 and the point, 23 bits."
bit 31 | bits 30 to 23 | bits 22 to 0
sign | exponent, plus 127 | the bits behind the "1."
```

```c file=parts.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void take_apart(float f)
{
    uint32_t u = 0;

    memcpy(&u, &f, sizeof u);
    printf("%6g: sign %u, exponent %d, digits %06x\n", (double)f,
           (unsigned int)(u >> 31), (int)(u >> 23 & 0xFF) - 127,
           (unsigned int)(u & 0x7FFFFF));
}

int main(void)
{
    take_apart(1.0f);
    take_apart(-1.0f);
    take_apart(8.0f);
    take_apart(0.75f);
    return 0;
}
```

```output for=parts.c
     1: sign 0, exponent 0, digits 000000
    -1: sign 1, exponent 0, digits 000000
     8: sign 0, exponent 3, digits 000000
  0.75: sign 0, exponent -1, digits 400000
```

The exponent is stored with 127 added, so that negative exponents need no sign. That is why the program subtracts 127.

8 is 1.0 times 2 to the power of 3, so the exponent is 3. 0.75 is 1.5 times 2 to the power of -1. And why is `400000` the ".5"? The first bit behind the point is worth one half. Of 23 bits, only the first one is set, and this is `400000` in hexadecimal.

## Patterns that are no value [Core]

An `int` has 32 bits, and each of the more than four thousand million patterns is a number. With other types, there are patterns that mean nothing. The standard calls such a pattern a **trap representation**. (In C23, it has a new name that says better what it is: *non-value representation*.)

| Type | Patterns without a value? (GCC on a PC) |
|---|---|
| `unsigned char` | never. The standard promises it. |
| `int32_t`, `uint16_t` and the like | never. The standard promises it. |
| `int`, `long` | none on all usual machines |
| `bool` | 2 to 255 |
| an `enum` | any number may be in it, but perhaps none of your constants fits it |
| pointer | nearly all of them point to nothing |
| `float`, `double` | none, but some mean NaN |

For the `bool` and for pointers, reading a variable with such a pattern is undefined behaviour. A strange number in an `enum`, and a NaN, may be read. They only lead your program astray if it does not expect them. The `bool` from the beginning has shown what that looks like. UBSan knows this case. (`_Bool` is the real name of the type. `bool` is a macro from `<stdbool.h>`.)

```console
$ gcc -std=c17 -g -fsanitize=undefined both.c -o both
$ ./both 2>&1 | head -n 1
both.c:11:9: runtime error: load of value 7, which is not a valid value for type '_Bool'
```

How does a 7 get into a `bool` in a real program? Nobody writes `memcpy` with a 7. But many write this: a whole structure is read from a file or from a cable directly into memory. If the other side is defective, or an attacker, *anything* can be in it. So:

```flow alt="Bytes arrive from outside. Copy them into an array of unsigned char. Put each number together yourself. Check it: a bool must be 0 or 1, an enum must be a known constant. Only then store it in the structure."
Bytes from outside -> Into an array of `unsigned char` -> Put each number together yourself -> Is it a permitted value?
Is it a permitted value? -yes-> Into the structure [good]
Is it a permitted value? -no-> Refuse the message [bad]
```

You have already done this in [Saving data that travels](09-19-saving-data-that-travels.md). Now you know one more reason for it.

::: tip Never send a whole structure
`fwrite(&s, sizeof s, 1, file)` writes the padding as well. What is in there? Whatever was in this memory *before*. This can be a piece of a password. In the Linux kernel, such leaks have been found and repaired again and again: a structure was filled member by member, and handed over to a program together with its padding.
:::

::: in-firmware The same bytes, seen by two sides
In firmware, two sides often look at the same bytes: your program and the hardware, or two chips on one cable. Neither of them knows anything about types. A sensor sends `eb 07`, and it is up to you to know whether this is 2027, or 60167, or two separate values.

So look into the data sheet for three things: how many bytes, in which order, and with or without a sign. Write these three into a comment above the function that puts the bytes together. Half of all mistakes with new sensors are in one of these three.
:::

## Mistakes everyone makes [Core]

::: mistake Printing bytes through a char
```c file=signed-dump.c broken drop="-Wall -Wextra"
#include <stdio.h>

int main(void)
{
    int number = 200;
    const char *bytes = (const char *)&number;

    for (size_t i = 0; i < sizeof number; i++) {
        printf("%02x ", bytes[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=signed-dump.c
ffffffc8 00 00 00
```

**What you see:** `ffffffc8` in place of `c8`.

**Why:** `char` is signed here. The byte `c8` is the number -56. When it is handed to `printf`, it becomes an `int`, and -56 as an `int` has the pattern `ffffffc8`.

**Fixed:** `const unsigned char *bytes`.

**How to avoid it:** bytes are always `unsigned char` (or `uint8_t`).
:::

::: mistake A hash over a whole structure
Somebody calculates a check number over all bytes of a `struct seat`, in order to find equal seats quickly.

**What you see:** two equal seats get different numbers, but only sometimes. In the tests, it always works, because fresh memory often contains zeros.

**Why:** the padding is part of the bytes.

**Fixed:** calculate over `row`, and then over `number`.

**How to avoid it:** everything that works on *bytes* (hash, `memcmp`, `fwrite`, sending) needs data without padding. Structures are for calculating, and arrays of bytes are for travelling.
:::

Some shorter ones:

- **`memcpy` between different sizes.** `memcpy(&u, &d, sizeof d)` with a 4-byte `u` and an 8-byte `d` writes beyond the end. Put a `_Static_assert` in front.
- **`(uint32_t)f` in place of the bits.** This cast converts the *value*: 1.5 becomes 1.
- **`memset` with 0 for setting pointers to `NULL`, or a `double` to 0.0.** On all usual machines, zero bytes are `NULL` and 0.0. The standard does not promise it. `= {0}` is certain.
- **`memset(a, 1, sizeof a)` for an `int` array.** Each *byte* becomes 1, so each `int` becomes 16843009.

::: wondering
**Why just `unsigned char`?** The standard promises three things about it: it has no padding bits, each pattern is a value, and one may look at every object through it. In practice, `uint8_t` is the same type.

**May I use `union` in place of `memcpy`?** In C, yes. Both are right, and equally fast. `memcpy` has the advantage that it is also right in C++, and works with an address that is not aligned.

**And the other way round: bytes into a `float`?** In the same way, with `memcpy` from the array into the `float`. But first put them into the right order, for example with shifts into a `uint32_t`.
:::

## The neighbour of a number [Deeper]

The bits of a `double` are arranged in a clever way. For positive numbers, the larger number also has the larger bit pattern, read as a whole number. So one can find the *next larger* `double` by adding 1 to its bits:

```c file=neighbour.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(double) == sizeof(uint64_t), "double must have 64 bits");

/* Only for positive numbers that are not infinite. */
static double next_larger(double d)
{
    uint64_t bits = 0;

    memcpy(&bits, &d, sizeof bits);
    bits++;
    memcpy(&d, &bits, sizeof d);
    return d;
}

int main(void)
{
    printf("%.20g\n", next_larger(1.0));
    printf("%.20g\n", next_larger(1000000.0));
    printf("%.20g\n", next_larger(9007199254740992.0));
    return 0;
}
```

```output for=neighbour.c
1.000000000000000222
1000000.0000000001164
9007199254740994
```

9007199254740992 is 2 to the power of 53. From there on, the next `double` is larger by 2, so odd numbers cannot be stored any more. (The library has a function for this, `nextafter` in `<math.h>`, which also knows the special cases.) With this order, one can also count how many `double`s lie between two results. This is a very exact answer to the question "how wrong is it?". You build it in the challenge.

## The exact rules [Expert]

- The bits of a whole-number type are *value bits*, the sign bit, and possibly *padding bits* that take part in nothing. Only `unsigned char` and the types `intN_t` and `uintN_t` are guaranteed to have none.
- When a structure or a union is stored, also only one member of it, the padding bytes get *unspecified* values (section 6.2.6.1 of the standard). In practice, they often keep the old ones, and sometimes the compiler writes them together with the member, because one large store is faster.
- When a trap representation is read through a type that is not a character type, this is undefined. *Copying* with `memcpy` is always allowed.
- The value of a pointer after `free` is indeterminate, although its bytes have not changed. So even looking at it as a pointer is not allowed any more.
- A `long double` on a PC has 10 bytes with meaning in an object of 16. The other six are padding. So `memcmp` is wrong here even for a single number.

## Exercises [Core]

Save your answers in `my-work/13-03/`, and check them from there with
`python3 ../../tools/try.py 13-03 1`.

::: exercise 1 Predict, then turn it round
Which bytes does this program print on your PC?

```c file=ex1-start.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t number = 258;
    const unsigned char *bytes = (const unsigned char *)&number;

    for (size_t i = 0; i < sizeof number; i++) {
        printf("%02x ", (unsigned int)bytes[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
02 01 00 00
```

On other machines, they could come in another order. Save as `ex1.c` a program that prints the same number with the *highest* byte first, `00 00 01 02 `, on every machine. Do not look at the memory for it, but calculate with the value.

::: hint
258 = 256 + 2.
:::

::: hint
`number >> 24` is the highest byte. Which shifts come after it?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t number = 258;

    for (int shift = 24; shift >= 0; shift -= 8) {
        printf("%02x ", (unsigned int)(number >> shift & 0xFF));
    }
    printf("\n");
    return 0;
}
```

```output for=ex1.c
00 00 01 02
```

Shifts work with the *value*, and the value is the same everywhere. Only when you look at the memory does the order of the bytes become visible.
:::
:::

::: exercise 2 Complete the question about the sign
`-0.0 < 0` is false, and `0.0 == -0.0` is true. So with comparisons alone, one cannot see the sign of a zero. Complete the two functions with the help of the bits. `has_minus` is true if the sign bit is set. `same_bits` is true if two numbers have exactly the same pattern. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(float) == sizeof(uint32_t), "float must have 32 bits");

static bool has_minus(float f)
{
    /* your code here */
    return false;
}

static bool same_bits(float a, float b)
{
    /* your code here */
    return false;
}

int main(void)
{
    printf("%d %d %d\n", has_minus(1.5f), has_minus(-1.5f), has_minus(-0.0f));
    printf("zeros:  equal %d, same bits %d\n", 0.0f == -0.0f, same_bits(0.0f, -0.0f));
    printf("NaN:    equal %d, same bits %d\n", NAN == NAN, same_bits(NAN, NAN));
    return 0;
}
```

It should print:

```
0 1 1
zeros:  equal 1, same bits 0
NaN:    equal 0, same bits 1
```

::: hint
A helper function `static uint32_t bits_of(float f)` is useful for both.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(float) == sizeof(uint32_t), "float must have 32 bits");

static uint32_t bits_of(float f)
{
    uint32_t u = 0;

    memcpy(&u, &f, sizeof u);
    return u;
}

static bool has_minus(float f)
{
    return bits_of(f) >> 31 == 1;
}

static bool same_bits(float a, float b)
{
    return bits_of(a) == bits_of(b);
}

int main(void)
{
    printf("%d %d %d\n", has_minus(1.5f), has_minus(-1.5f), has_minus(-0.0f));
    printf("zeros:  equal %d, same bits %d\n", 0.0f == -0.0f, same_bits(0.0f, -0.0f));
    printf("NaN:    equal %d, same bits %d\n", NAN == NAN, same_bits(NAN, NAN));
    return 0;
}
```

```output for=ex2.c
0 1 1
zeros:  equal 1, same bits 0
NaN:    equal 0, same bits 1
```

The two lines at the end are the table of this chapter in short: equal values with different bits, and equal bits that are not equal. (`<math.h>` has `signbit(f)` for the first question.)
:::
:::

::: exercise 3 The list of seats
This program should count how many *different* bookings a list contains. There are three: C5 for 12.50, C6 for 0, and C5 for 0. It prints 6. Repair it, and save it as `ex3.c`. The function `book` must stay as it is. With `rubbish`, it imitates memory that was used before.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct booking {
    char row;
    int number;
    double price;
};

/* Fills a booking in memory that was not empty before. */
static void book(struct booking *b, int rubbish, char row, int number, double price)
{
    memset(b, rubbish, sizeof *b);
    b->row = row;
    b->number = number;
    b->price = price;
}

static bool equal(const struct booking *a, const struct booking *b)
{
    return memcmp(a, b, sizeof *a) == 0;
}

int main(void)
{
    struct booking list[6];
    int different = 0;

    book(&list[0], 0x11, 'C', 5, 12.50);
    book(&list[1], 0x22, 'C', 6, 0.0);
    book(&list[2], 0x33, 'C', 5, 12.50);
    book(&list[3], 0x44, 'C', 5, 0.0);
    book(&list[4], 0x55, 'C', 6, -0.0);
    book(&list[5], 0x66, 'C', 5, 12.50);
    for (int i = 0; i < 6; i++) {
        bool seen = false;

        for (int k = 0; k < i; k++) {
            seen = seen || equal(&list[i], &list[k]);
        }
        if (!seen) {
            different++;
        }
    }
    printf("%d different bookings\n", different);
    return 0;
}
```

::: hint
Which two things of this chapter are different here although the values are equal?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct booking {
    char row;
    int number;
    double price;
};

/* Fills a booking in memory that was not empty before. */
static void book(struct booking *b, int rubbish, char row, int number, double price)
{
    memset(b, rubbish, sizeof *b);
    b->row = row;
    b->number = number;
    b->price = price;
}

static bool equal(const struct booking *a, const struct booking *b)
{
    return a->row == b->row && a->number == b->number && a->price == b->price;
}

int main(void)
{
    struct booking list[6];
    int different = 0;

    book(&list[0], 0x11, 'C', 5, 12.50);
    book(&list[1], 0x22, 'C', 6, 0.0);
    book(&list[2], 0x33, 'C', 5, 12.50);
    book(&list[3], 0x44, 'C', 5, 0.0);
    book(&list[4], 0x55, 'C', 6, -0.0);
    book(&list[5], 0x66, 'C', 5, 12.50);
    for (int i = 0; i < 6; i++) {
        bool seen = false;

        for (int k = 0; k < i; k++) {
            seen = seen || equal(&list[i], &list[k]);
        }
        if (!seen) {
            different++;
        }
    }
    printf("%d different bookings\n", different);
    return 0;
}
```

```output for=ex3.c
3 different bookings
```

The padding, and the two zeros. Comparing prices with `==` is right here, because they were not *calculated*: the question is whether the same number was stored. (For real money, whole cents would be the better type.)
:::
:::

::: exercise 4 From an empty file
A device sends measured values as a `double`: eight bytes, the lowest first. In the log, they are written as hexadecimal numbers. Write `ex4.c`. It reads the bytes from the standard input, always eight for one value, and prints each value with `%.17g`:

| Input | Output |
|---|---|
| `00 00 00 00 00 00 e0 3f` | `0.5` |
| `ff ff ff ff df ff ef 40` | `65534.999999999993` |
| `00 00 00 00 00 00 f0 7f` | `not a measured value` |

- For infinity and NaN, print `not a measured value`.
- You need not look for the ends of the lines. Only the number of bytes counts.
- If the input ends in the middle of a value, or if something comes that is not a byte, print `value N is damaged`, and end the program with 1. N counts from 1.
- The program must also be right on a machine that stores its numbers in the other order. So do not copy the bytes directly into the `double`.

::: hint
First put a `uint64_t` together: `bits |= (uint64_t)byte << (8 * i)`. Then use `memcpy`.
:::

::: hint
`scanf("%x", &value)` with an `unsigned int` reads a hexadecimal number. Is it at most `0xFF`? For the end: did *no* byte of a new value arrive, or only some of them? `isfinite` from `<math.h>` answers the other question.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="00 00 00 00 00 00 e0 3f\nff ff ff ff df ff ef 40\n00 00 00 00 00 00 f0 7f\n"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { BYTES = 8 };

_Static_assert(sizeof(double) == BYTES, "double must have 64 bits");

/* Returns how many bytes were read: 8, or fewer if something is wrong,
   or EOF if there was nothing at all. */
static int read_bits(uint64_t *bits)
{
    *bits = 0;
    for (int i = 0; i < BYTES; i++) {
        unsigned int byte = 0;
        int got = scanf("%x", &byte);

        if (got == EOF && i == 0) {
            return EOF;
        }
        if (got != 1 || byte > 0xFF) {
            return i;
        }
        *bits |= (uint64_t)byte << (8 * i);
    }
    return BYTES;
}

int main(void)
{
    uint64_t bits = 0;
    int number = 1;
    int count = read_bits(&bits);

    while (count == BYTES) {
        double value = 0.0;

        memcpy(&value, &bits, sizeof value);
        if (isfinite(value)) {
            printf("%.17g\n", value);
        } else {
            printf("not a measured value\n");
        }
        number++;
        count = read_bits(&bits);
    }
    if (count != EOF) {
        printf("value %d is damaged\n", number);
        return 1;
    }
    return 0;
}
```

```output for=ex4.c
00 00 00 00 00 00 e0 3f
0.5
ff ff ff ff df ff ef 40
65534.999999999993
00 00 00 00 00 00 f0 7f
not a measured value
```

```output for=ex4.c input="00 00 00 00 00 00 08 40\n00 00 100\n" exit=1
00 00 00 00 00 00 08 40
3
00 00 100
value 2 is damaged
```

On all usual machines, a `uint64_t` and a `double` have the same byte order, so copying the finished number is right.
:::
:::

::: challenge 5 How many steps apart?
0.1 + 0.2 is not equal to 0.3. But how far are they apart? One can answer this in *steps*: how many times must one go to the next `double` in order to get from one to the other? Write `ex5.c`. It reads pairs of numbers from the standard input with `%lf`, and prints the number of steps between them:

| Input | Output |
|---|---|
| `0.3 0.30000000000000004` | `1` |
| `1 1` | `0` |
| `1 2` | `4503599627370496` |
| `0 -0` | `0` |
| `-5e-324 5e-324` | `2` |

- The order of the two must not matter.
- 0.0 and -0.0 count as the same place. `5e-324` is the smallest positive `double`, so it is the first one after 0.
- If one of them is NaN, print `no distance`. Infinity counts as the number that comes directly after the largest one.

::: hint
For positive numbers, the distance is the difference of the bit patterns. For negative ones, the pattern without the sign bit says how far the number is away from 0.
:::

::: hint
Two cases: do both have the same sign, or not? In the second case, the way leads through 0, and the two distances from 0 are added. Can this sum overflow a `uint64_t`?
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="0.3 0.30000000000000004\n1 1\n1 2\n0 -0\n-5e-324 5e-324\n-2 -1\nnan 1\n1.7976931348623157e308 inf\n"
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(double) == sizeof(uint64_t), "double must have 64 bits");

static const uint64_t sign_bit = UINT64_C(1) << 63;

static uint64_t bits_of(double d)
{
    uint64_t bits = 0;

    memcpy(&bits, &d, sizeof bits);
    return bits;
}

/* Neither a nor b may be NaN. */
static uint64_t steps(double a, double b)
{
    uint64_t x = bits_of(a) & ~sign_bit;        /* steps from 0 to a */
    uint64_t y = bits_of(b) & ~sign_bit;
    bool same_sign = (bits_of(a) & sign_bit) == (bits_of(b) & sign_bit);

    if (!same_sign) {
        return x + y;                           /* the way through 0 */
    }
    return x > y ? x - y : y - x;
}

int main(void)
{
    double a = 0.0;
    double b = 0.0;

    while (scanf("%lf %lf", &a, &b) == 2) {
        if (isnan(a) || isnan(b)) {
            printf("no distance\n");
        } else {
            printf("%" PRIu64 "\n", steps(a, b));
        }
    }
    return 0;
}
```

```output for=ex5.c
0.3 0.30000000000000004
1
1 1
0
1 2
4503599627370496
0 -0
0
-5e-324 5e-324
2
-2 -1
4503599627370496
nan 1
no distance
1.7976931348623157e308 inf
1
```

Without the sign bit, each pattern is less than 2 to the power of 63, so the sum of two always fits. This distance is called ULP, "units in the last place". Between 1 and 2, there are more than four thousand million million steps, and just as many between 2 and 4, and between 4 and 8. That is why `double` becomes coarser, the larger the numbers are.
:::
:::

## Quiz [Core]

```quiz
Q: Through which type may you look at the bytes of *every* variable?
- [ ] `int` :: Only at things that are an `int`.
- [x] `unsigned char` :: Yes. The standard makes an exception for the character types.
- [ ] `void` :: One cannot read anything through a `void *`.
why: Bytes are `unsigned char`.

Q: `struct a { short x; long y; }` was compared with `memcmp`. Sometimes equal ones count as different. Why?
- [x] Between `x` and `y`, there are bytes that belong to no member :: Yes, six of them on a 64-bit PC with Linux.
- [ ] `memcmp` only works with texts :: It compares any bytes.
- [ ] `long` has two ways of storing the same number :: Whole numbers have only one.
why: `memcmp` also sees the padding.

Q: What does `(uint32_t)1.5f` give?
- [ ] the bit pattern of 1.5 :: For that, you need `memcpy` or a union.
- [x] 1 :: Yes. A cast of the value converts, and cuts off what is behind the point.
- [ ] undefined behaviour :: 1.5 fits, so everything is fine.
why: Converting a value and reading its bytes differently are two separate things.

Q: A file contains a `bool` as one byte. The byte is 2. What is right?
- [ ] Read it directly into a `bool`: everything except 0 is true :: This is so when a *number* is converted. Here, the byte itself lands in the `bool`.
- [x] Read it into an `unsigned char`, and check that it is 0 or 1 :: Yes. Then you can also refuse the file.
- [ ] Nothing, 2 is a permitted `bool` :: It is a pattern without a value.
why: Check bytes from outside *before* they become a value.

Q: Why is `memcpy` with 4 bytes not slow?
- [ ] Because it works in the background :: It does not.
- [x] Because the compiler replaces it by one instruction :: Yes, if the size is known while translating.
- [ ] It is slow, but correct :: Look at the machine code: there is no call.
why: The compiler knows what `memcpy` does.
```

## Summary [Core]

::: summary
- Each variable has a value and an object representation: its bytes.
- One may look at the bytes of everything through `unsigned char *`.
- Equal values can have different bytes (padding, two zeros), and equal bytes need not be equal (NaN). Compare member by member.
- To read bytes as another type, use `memcpy` or a union, and never a cast of the pointer to this other type.
- Some patterns are no value. For a `bool`, only 0 and 1 are allowed.
- Bytes from outside: first check, then store. Never read or send whole structures.

| To do this | Write this |
|---|---|
| look at the bytes | `const unsigned char *p = (const unsigned char *)&x;` |
| bits of a `float` | `uint32_t u; memcpy(&u, &f, sizeof u);` |
| make sure that the sizes fit | `_Static_assert(sizeof u == sizeof f, "...");` |
| compare structures | a function that compares each member |
| sign, exponent, digits of a `float` | `u >> 31`, `(u >> 23 & 0xFF) - 127`, `u & 0x7FFFFF` |
:::

For one line in this chapter, you have not been told the reason why it is forbidden: `*(uint32_t *)&f`. The bytes are there, the size is right, and it works on so many computers. What is supposed to be bad about it? The next chapter shows what the compiler does with this line.
