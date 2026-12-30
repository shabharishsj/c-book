# Numbers from text

In January 2011, people found out that they could stop a web server by sending it one single number:

`2.2250738585072011e-308`

This is a very small number, 0.000...0002225, with 307 zeros between the point and the first 2. You cannot see anything special about it.

How can a number stop a server? Many websites are written in the language PHP. When you type something into a form on such a website, for example a price, the server first receives it as *text*. PHP then has to turn the text into a number. PHP itself is a large C program, and for this job, it had its own copy of a well-known C function: `strtod`. The name stands for "string to double".

`strtod` works in steps. It first calculates a `double` that is nearly right. Then it calculates how far this `double` is away from the number in the text, and corrects it a little. It repeats this until there is no better `double`.

On some computers with older 32-bit processors, this went wrong for exactly this number. A processor calculates in a few places of its own, the *registers*, and only afterwards stores the result in memory. In these older processors, a register had room for more digits than a `double`. So a result was more exact as long as it was in the register. When it was stored in memory as a `double`, the additional digits were rounded away. So this happened:

1. The function corrected its result a little.
2. For nearly all numbers, this correction is large enough to be seen in the `double`. But this number lies at a very special place: it is at the border below which a `double` can store fewer digits than usual. Here, the correction was so tiny that it was only in the additional digits. When the result was stored, it was rounded, and the correction was gone.
3. The function compared again, saw the same difference as before, and went back to step 1.

So it never finished. The program was in an endless loop, and kept the processor busy. Whoever sent the number a few times kept the whole server busy, and other visitors got no answer any more.

The mistake was only in the copy that belonged to PHP. The makers of PHP published a repaired version within a few days.

There are two lessons in this. Turning text into numbers is so hard that even experts made a mistake that nobody noticed for years. So do not write such a function yourself, and do not copy one into your program, where nobody repairs it any more. Use the one in the library of your system. If a mistake is found in it, the next update repairs it. And a text from outside can be *anything*, also something that nobody has ever tried. This chapter shows you all the functions for this job, what they accept without telling you, and how to check their results.

::: goals
- Choose the right function from the `strtol` family, and say why `atoi` is not one of them
- Read several numbers in a row out of one text
- Read numbers without a sign, and close the gap that `strtoul` leaves open
- Read `double` values, and refuse `inf`, `nan` and everything outside of your range
- Read and print the fixed-size types with `inttypes.h`
:::

## The family, and the ones to avoid [Core]

In [Safe input](06-13-safe-input.md), you learned `strtol`. It has many relatives. Each one is for a different type:

| Function | Result | Has a base? |
|---|---|---|
| `strtol` | `long` | yes |
| `strtoll` | `long long` | yes |
| `strtoul` | `unsigned long` | yes |
| `strtoull` | `unsigned long long` | yes |
| `strtof`, `strtod`, `strtold` | `float`, `double`, `long double` | no |

The names are built in the same way: *string to l*ong, *string to u*nsigned *l*ong, *string to d*ouble. All are in `stdlib.h`, and all work alike. They skip white space at the beginning, take as many characters as they can use, and store in `end` where they stopped.

There is none for `int`, and none for `short`. For these, take the larger type, check the range, and then convert. That is what your function `parse_int` does.

And then there are `atoi`, `atol`, `atoll` and `atof`. They are older, shorter, and very popular. Compare:

```c file=atoi.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *const texts[] = {"0", "zero", "12", "12 apples", "1e3", ""};

    printf("%-12s %5s  %6s  %s\n", "text", "atoi", "strtol", "left over");
    for (int i = 0; i < 6; i++) {
        char *end = NULL;
        long n = strtol(texts[i], &end, 10);

        printf("%-12s %5d  %6ld  [%s]%s\n", texts[i], atoi(texts[i]), n, end,
               end == texts[i] ? "  no number at all" : "");
    }
    return 0;
}
```

```output for=atoi.c
text          atoi  strtol  left over
0                0       0  []
zero             0       0  [zero]  no number at all
12              12      12  []
12 apples       12      12  [ apples]
1e3              1       1  [e3]
                 0       0  []  no number at all
```

Both give the same values. But with `atoi`, the value is *all* you get. Then `0` and `zero` and an empty text are the same thing. Only the last column tells them apart, and it needs `end`.

It gets worse with a number that is too large. For `strtol`, the behaviour is defined: you get the largest value, and `errno` is `ERANGE`. For `atoi("99999999999")`, the standard promises nothing at all. The behaviour is undefined.

> **Use `atoi` only for a text that your own program has written.** For everything else, take a function that has an `end`.

::: mental-model A coin counting machine
You pour a handful of things into a coin counting machine. It counts coin after coin, until something arrives that is no coin: a button. There it stops. `strtol` shows you two things: the sum so far, and the place where the button lies. `atoi` shows only the sum. If it says 0, you do not know whether you poured in nothing, or whether the very first thing was a button.

**Where this breaks down:** with coins, the order does not matter. With digits, it does: 12 is not 21. And if too many coins come, a real machine shows a message that it is full. If a number is too large, `atoi` tells you nothing.
:::

### Several numbers in one text

`end` is good for more than checking. It is also the place where the *next* number can begin:

```c file=sum.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *p = "12 -7  30 x 5";
    long sum = 0;

    for (;;) {
        char *end = NULL;
        long n = strtol(p, &end, 10);

        if (end == p) {
            break;
        }
        sum += n;
        p = end;
    }
    printf("sum %ld, stopped at [%s]\n", sum, p);
    return 0;
}
```

```output for=sum.c
sum 35, stopped at [ x 5]
```

```step-through for=sum.c vars="p, n, sum"
13 | the first number has been read, but not yet added to sum | p = 0x555555556004 "12 -7  30 x 5" ; n = 12 ; sum = 0
16 | this line will add it, and the next one moves p to the place where strtol stopped | p = 0x555555556004 "12 -7  30 x 5" ; n = 12 ; sum = 0
13 | strtol skips the space by itself, and also understands the minus sign | p = 0x555555556006 " -7  30 x 5" ; n = -7 ; sum = 12
16 | - | p = 0x555555556006 " -7  30 x 5" ; n = -7 ; sum = 12
13 | two spaces are no problem either | p = 0x555555556009 "  30 x 5" ; n = 30 ; sum = 5
16 | - | p = 0x555555556009 "  30 x 5" ; n = 30 ; sum = 5
13 | strtol skips the space and finds an x: no number, so end == p | p = 0x55555555600d " x 5" ; n = 0 ; sum = 35
19 | p still points in front of the gap | p = 0x55555555600d " x 5" ; n = - ; sum = 35
```

The loop has two properties that you should look for in every loop of this kind. It ends at the first thing that is not a number, because then `end == p`. And it always moves forward otherwise, because then at least one character was used.

Without the line `if (end == p)`, the program would stand still at the `x` forever.

```quiz
Q: `strtol("7,5", &end, 10)`: what are the result and the rest?
- [ ] 7.5, and nothing is left :: `strtol` reads whole numbers.
- [x] 7, and `",5"` is left :: Yes. The comma is no digit, so it stops there.
- [ ] 75, and nothing is left :: It never jumps over a character in the middle.
why: It takes the longest beginning that is a number, and shows you the rest.
```

## Bases [Core]

The third argument of the whole-number functions is the base. For input from people, it is 10. But there is more:

```c file=bases.c
#include <stdio.h>
#include <stdlib.h>

struct sample {
    const char *text;
    int base;
};

int main(void)
{
    const struct sample samples[] = {
        {"1010", 2}, {"ff", 16}, {"0xFF", 16}, {"fog", 16}, {"z", 36},
        {"77", 0}, {"0x77", 0}, {"077", 0}
    };

    for (size_t i = 0; i < sizeof samples / sizeof samples[0]; i++) {
        char *end = NULL;
        long n = strtol(samples[i].text, &end, samples[i].base);

        printf("%-5s base %2d: %4ld  left over [%s]\n",
               samples[i].text, samples[i].base, n, end);
    }
    return 0;
}
```

```output for=bases.c
1010  base  2:   10  left over []
ff    base 16:  255  left over []
0xFF  base 16:  255  left over []
fog   base 16:   15  left over [og]
z     base 36:   35  left over []
77    base  0:   77  left over []
0x77  base  0:  119  left over []
077   base  0:   63  left over []
```

- Every base from 2 to 36 is possible. After the digit 9, the letters go on: `a` is 10, and `z` is 35. Capital and small letters are the same.
- In base 16, a `0x` in front is allowed, but not necessary.
- **Base 0 means: decide by the beginning, as in C source code.** `0x` stands for hexadecimal, a leading `0` for octal, everything else is decimal.

Base 0 is practical for tools for programmers, where somebody types `0x4000` in one case and `16384` in another. For everybody else, it is a trap, as you will see in the mistakes.

## Without a sign: the gap in strtoul [Core]

Sizes and counts are often `unsigned`. `strtoul` seems made for them. Look at what it does with a minus sign:

```c file=minus.c
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *end = NULL;

    errno = 0;
    unsigned long n = strtoul("-1", &end, 10);

    printf("%lu\nerror: %s, left over [%s]\n", n,
           errno == ERANGE ? "yes" : "no", end);
    return 0;
}
```

```output for=minus.c
18446744073709551615
error: no, left over []
```

No error, nothing left over, and a gigantic number. This is not a fault in the library. The standard demands it: `strtoul` accepts a minus sign, and calculates "minus 1" in the unsigned type. There, as you know from [How integers are stored](04-07-how-integers-are-stored.md), it wraps round.

So with `strtoul`, `end` and `errno` are not enough. You must look at the text yourself. The simplest rule is: *the first character must be a digit.* This refuses the minus sign, and an empty text at the same time:

```c file=parse-u32.c
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Is text a number from 0 to max, and nothing else? */
static bool parse_u32(const char *text, uint32_t max, uint32_t *result)
{
    if (!isdigit((unsigned char)text[0])) {
        return false;                   /* sign, space, letter or empty */
    }

    char *end = NULL;

    errno = 0;
    unsigned long long n = strtoull(text, &end, 10);

    if (*end != '\0' || errno == ERANGE || n > max) {
        return false;
    }
    *result = (uint32_t)n;
    return true;
}

int main(void)
{
    uint32_t n = 7;

    assert(parse_u32("0", 100, &n) && n == 0);
    assert(parse_u32("4294967295", UINT32_MAX, &n) && n == UINT32_MAX);
    assert(!parse_u32("4294967296", UINT32_MAX, &n));
    assert(!parse_u32("99999999999999999999999", UINT32_MAX, &n));
    assert(!parse_u32("101", 100, &n));
    assert(!parse_u32("-1", 100, &n));
    assert(!parse_u32("", 100, &n));
    assert(!parse_u32("5 ", 100, &n));
    assert(n == UINT32_MAX);            /* a failure leaves it alone */
    printf("All tests passed.\n");
    return 0;
}
```

```output for=parse-u32.c
All tests passed.
```

Three details are worth copying:

- **A larger type for reading.** `n` is an `unsigned long long`, and this has at least 64 bits everywhere. Why not the shorter `unsigned long`? On Windows and on most microcontrollers, it has only 32 bits. Then `n` could never be larger than `UINT32_MAX`, and the check `n > max` would be useless there.
- **The check comes before the cast.** Afterwards, it would be too late.
- **`*result` is written only on success.** Whoever calls the function can put a start value into the variable, and it stays if the text is nonsense.

Here is the order of the questions for all functions of this family:

```flow alt="Did it use at least one character? If no: not a number. If yes: is anything left over? If yes: rubbish behind the number. If no: ERANGE or outside of my range? If yes: too large or too small. If no: use it."
Read the text with a function of the `strto...` family -> Did it use at least one character? -no-> It is not a number [bad]
Did it use at least one character? -yes-> Is anything left over? -yes-> There is something else behind the number [bad]
Is anything left over? -no-> Is `errno` equal to `ERANGE`, or is the value outside of your range? -yes-> It is too large or too small [bad]
Is `errno` equal to `ERANGE`, or is the value outside of your range? -no-> Use the value [good]
```

## Numbers with a point: strtod [Core]

`strtod(text, &end)` reads a `double`. It has no base, but it accepts more forms than most people expect:

```c file=strtod.c
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *const texts[] = {
        "21.5", "-.5", "1e3", "1e", "21,5",
        "0x10", "inf", "nano", "1e999", "1e-999"
    };

    for (size_t i = 0; i < sizeof texts / sizeof texts[0]; i++) {
        char *end = NULL;

        errno = 0;
        double x = strtod(texts[i], &end);

        printf("%-7s %6g  left over [%s]%s\n", texts[i], x, end,
               errno == ERANGE ? "  ERANGE" : "");
    }
    return 0;
}
```

```output for=strtod.c
21.5      21.5  left over []
-.5       -0.5  left over []
1e3       1000  left over []
1e           1  left over [e]
21,5        21  left over [,5]
0x10        16  left over []
inf        inf  left over []
nano       nan  left over [o]
1e999      inf  left over []  ERANGE
1e-999       0  left over []  ERANGE
```

Go through the surprises:

- **`1e`** is read as 1, and the `e` is left over. An `e` belongs to the number only if digits follow.
- **`21,5`** gives 21. In many countries, people write a comma. `strtod` accepts only a point, as long as the program has not chosen a language with `setlocale` ([10-09](10-09-locale-and-wide-text.md)).
- **`0x10`** is read as hexadecimal, and gives 16.
- **`inf`** and **`nan`** are words that `strtod` knows. You get the special values infinity and NaN, and for `strtod`, this is a success. In `nano`, it reads the first three letters as NaN, and the `o` is left over.
- **`1e999`** is too large for a `double`. You get infinity and `ERANGE`. **`1e-999`** is too close to 0. You get 0, and here also `ERANGE`. (For numbers that are too small, the standard leaves it to the library whether it sets `errno`.)

Do you need a separate check for each surprise? No. These three questions are enough for nearly every program:

```c
if (end == text || *end != '\0' || !(x >= low && x <= high)) {
    return false;
}
```

The first two questions refuse rubbish. The third asks for the *permitted* range. Infinity is not in your range. And with NaN, every comparison is false, so `x >= low` is false, too. This is why the condition is written with `!( ... && ... )`. The seemingly equal `x < low || x > high` would let NaN pass. Your `parse_double` from [Safe input](06-13-safe-input.md) works in just this way.

Two of the surprises still pass: `0x10` counts as 16, and `1e-999` as 0. For a temperature or a price, this does no harm. If it matters to you, look at the text itself before, or at `errno` afterwards.

::: tip Say what you expect
A message such as "invalid input" helps nobody. If you ask the three questions one after the other, each in an `if` of its own, you know *which* one failed, and can answer precisely. If something is left over, look at `*end`. If it is a comma, write: `"21,5" is not a number. Write it with a point: 21.5`. This costs a few more lines, and saves the person in front of the screen a lot of trouble.
:::

::: in-firmware strtod is large
On a small chip, every kilobyte of program memory counts. For this book, a tiny program was compiled for a common small processor, the Cortex-M3 from Arm, together with a C library that is made for such chips. With `strtol`, it grew by about 700 bytes. With `strtod`, it grew by about 20,000. On a chip with 32 kilobytes, that is more than half.

So firmware often avoids it. A temperature of `21.5` is read as a whole number of tenths: 215. In the challenge, you write a function that does this. How calculating with such numbers works in detail is the topic of 18-10.
:::

```quiz
Q: A program checks `if (x < 0.0 || x > 50.0) { reject }`. Which text gets through?
- [ ] `inf` :: Infinity is larger than 50, so it is rejected.
- [ ] `1e999` :: This becomes infinity, and is rejected as well.
- [x] `nan` :: Yes. Both comparisons are false, so nothing is rejected.
why: Ask for what is allowed: `!(x >= 0.0 && x <= 50.0)`.
```

## Types with a fixed size: inttypes.h [Core]

`int32_t` and its relatives have a problem: which letter does `printf` need for them? For `int64_t`, it is `%ld` on 64-bit Linux and `%lld` on Windows. That is why `inttypes.h` has a name for each one. You have already met them in [Integer types and limits](04-06-integer-types-and-limits.md):

- `PRId32`, `PRIu8`, `PRIx64` and so on for **printing**: `PRI`, then the letter, then the size.
- `SCNd32`, `SCNu8`, `SCNx64` and so on for **`scanf`** and `sscanf`.

Each name stands for a short string without the `%`, for example `"d"` or `"ld"`. And when strings stand side by side in C, the compiler joins them. So `"%" PRId32 "\n"` becomes one format string, such as `"%d\n"`.

```c file=fixed.c
#include <inttypes.h>
#include <stdio.h>

int main(void)
{
    uint8_t channel = 0;
    uint16_t address = 0;
    int64_t total = INT64_C(-5000000000);

    if (sscanf("7 1f40", "%" SCNu8 " %" SCNx16, &channel, &address) != 2) {
        return 1;
    }
    printf("channel %" PRIu8 ", address 0x%04" PRIX16 "\n", channel, address);
    printf("total %" PRId64 "\n", total);

    intmax_t largest = INTMAX_MAX;

    printf("largest %jd\n", largest);
    return 0;
}
```

```output for=fixed.c
channel 7, address 0x1F40
total -5000000000
largest 9223372036854775807
```

For `printf`, `%u` works for a `uint8_t` as well, because small types become `int` in the call. For `scanf`, it is a memory bug: `%u` writes four bytes to the address of `channel`, and there is only room for one. So with `scanf` and fixed sizes, the `SCN` names are not a luxury.

`INT64_C(...)`, from `stdint.h`, puts the right suffix behind a number, so that it has at least 64 bits.

The last lines show `intmax_t`, the **largest integer type** that the library knows. It has its own letter in `printf`, `j`, and so does its sister `uintmax_t` (`%ju`). For them, there are `strtoimax` and `strtoumax` in `inttypes.h`. They work like `strtol`, and are practical if a function should work for every integer type:

```c file=parse-any.c
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>

static bool parse_integer(const char *text, intmax_t low, intmax_t high,
                          intmax_t *result)
{
    char *end = NULL;

    errno = 0;
    intmax_t n = strtoimax(text, &end, 10);

    if (end == text || *end != '\0' || errno == ERANGE || n < low || n > high) {
        return false;
    }
    *result = n;
    return true;
}

int main(void)
{
    intmax_t n = 0;

    if (parse_integer("-129", INT8_MIN, INT8_MAX, &n)) {
        printf("fits into int8_t: %jd\n", n);
    }
    if (parse_integer("-129", INT16_MIN, INT16_MAX, &n)) {
        int16_t value = (int16_t)n;

        printf("fits into int16_t: %" PRId16 "\n", value);
    }
    return 0;
}
```

```output for=parse-any.c
fits into int16_t: -129
```

One function, and the limits from `stdint.h` decide for which type it is meant.

## Mistakes everyone makes [Core]

::: mistake A leading zero with base 0
```c file=octal.c broken
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *const rooms[] = {"7", "010", "08"};

    for (int i = 0; i < 3; i++) {
        printf("room %-4s -> %ld\n", rooms[i], strtol(rooms[i], NULL, 0));
    }
    return 0;
}
```

```output for=octal.c
room 7    -> 7
room 010  -> 8
room 08   -> 0
```

**What you see:** two wrong rooms, and no message.

**Why:** base 0 follows the rules of C source code. A leading 0 means octal: `010` is 8. In octal, there is no digit 8, so `08` ends after the `0`.

**Fixed:** `strtol(rooms[i], &end, 10)`. Then `010` is 10, and `08` is 8.

**How to avoid it:** write 10, unless your users really are programmers. People like to write leading zeros: rooms, months, times.
:::

::: mistake Cutting first, checking afterwards
Programs that talk over a network use *port numbers*, from 0 to 65535. They fit exactly into 16 bits. This program reads one:

```c file=late-check.c broken
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *end = NULL;
    const char *text = "65616";
    unsigned short port = (unsigned short)strtol(text, &end, 10);

    if (end == text || *end != '\0' || port > 65535) {
        printf("not a port\n");
        return 1;
    }
    printf("port %d\n", port);
    return 0;
}
```

```output for=late-check.c
port 80
```

```output for=late-check.c tool=compiler
late-check.c: In function ‘main’:
late-check.c:10:45: warning: comparison is always false due to limited range of data type [-Wtype-limits]
   10 |     if (end == text || *end != '\0' || port > 65535) {
      |                                             ^
```

**What you see:** 65616 is accepted, and becomes port 80.

**Why:** the cast has cut the number down to 16 bits: 65616 - 65536 is 80. After that, `port > 65535` can never be true. GCC has noticed this: "comparison is always false". The warning comes from `-Wextra`. Without this option, you would see nothing at all.

**Fixed:** `long n = strtol(text, &end, 10);`, then check `n`, and only then convert.

**How to avoid it:** let the result stay in its own type until all the questions have been answered.
:::

Some shorter ones:

- **Forgetting `errno = 0`.** Then an old `ERANGE` from an earlier call makes a good number look bad.
- **`strtoul` without looking for a minus sign.** `-1` becomes the largest number there is.
- **`(int)strtod(text, NULL)`** for whole numbers. With `1e300`, the conversion is undefined behaviour.
- **`end` declared as `const char *`.** The functions want a `char **`, so `end` has to be a `char *`, even if the text is `const`.
- **Trusting the text "because the web page has already checked it".** Somebody can send the text to your program directly, without the web page.

::: wondering
**Why are spaces in front allowed, but not behind?** The functions skip white space at the start, as `scanf` does. Behind the number, they stop at once. If you want to allow spaces there, skip them: `end += strspn(end, " \t");`.

**How do I turn a number into a text?** With `snprintf`. There is no `itoa` in the standard. Some libraries have one, but it is not portable.

**Is `sscanf` not simpler?** For reading several fields with a fixed form, yes. But for a number that is too large, its behaviour is undefined, and it does not tell you so. For input from outside, take the `strto...` functions.
:::

## There and back again [Deeper]

If you print a `double` and read it in again, do you get the same value? With `%g` or `%f`, often not, because digits are missing. With 17 significant digits, always:

```c file=round-trip.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    double x = 0.1 + 0.2;
    const char *const formats[] = {"%g", "%.15g", "%.17g", "%a"};

    for (int i = 0; i < 4; i++) {
        char text[40] = "";

        switch (i) {
        case 0: snprintf(text, sizeof text, "%g", x); break;
        case 1: snprintf(text, sizeof text, "%.15g", x); break;
        case 2: snprintf(text, sizeof text, "%.17g", x); break;
        default: snprintf(text, sizeof text, "%a", x); break;
        }
        printf("%-6s %-22s %s\n", formats[i], text,
               strtod(text, NULL) == x ? "same value" : "different value");
    }
    return 0;
}
```

```output for=round-trip.c
%g     0.3                    different value
%.15g  0.3                    different value
%.17g  0.30000000000000004    same value
%a     0x1.3333333333334p-2   same value
```

`%a` prints the number exactly as it is stored, in hexadecimal. In `0x1.3333333333334p-2`, there are hexadecimal digits also behind the point, and `p-2` means "times 2 to the power of -2", so divided by 4. Nothing is rounded here. `strtod` reads this form, too. The name `DBL_DECIMAL_DIG` from `float.h` stands for the 17.

With 17 digits, the way back works because `strtod` finds the `double` that is *nearest* to the text. The usual libraries for PCs do this. (The standard only recommends it.) To find the nearest one, `strtod` sometimes has to calculate with hundreds of digits. This is why it is such a large function.

### C23 reads binary numbers

In C23, you may write whole numbers in binary, with `0b` in front: `0b101` is 5. `strtol` and its relatives accept this form as well, in base 2 and in base 0. This changes what an old program does if you compile it again as C23. The same file, first as C17 and then as C23 (this needs glibc 2.38 or newer, and GCC 13 or newer):

```c file=binary.c quiet
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *end = NULL;
    long n = strtol("0b101", &end, 0);

    printf("%ld, left over [%s]\n", n, end);
    return 0;
}
```

```console needs="gcc>=13"
$ gcc -std=c17 -Wall -Wextra -Wpedantic binary.c -o binary && ./binary
0, left over [b101]
$ gcc -std=c23 -Wall -Wextra -Wpedantic binary.c -o binary && ./binary
5, left over []
```

## The exact rules [Expert]

- If no number can be read, the result is 0 and `end` is the address of the *beginning of the text*, before any white space. C17 does not promise that `errno` is set in this case. POSIX allows `EINVAL`.
- If the base is not 0 and not from 2 to 36, the behaviour is undefined in C17. POSIX demands 0 and `EINVAL`.
- For `strtoul`, a value counts as too large if the number *without* its sign does not fit. So `-1` is no error, and with 64 bits, neither is `-18446744073709551615`: it gives 1.
- `atoi(s)` is the same as `(int)strtol(s, NULL, 10)`, "except for the behaviour on error". If the value cannot be represented, the behaviour is undefined.
- On too large a value, `strtod` gives plus or minus `HUGE_VAL`, which is infinity with IEEE 754.
- `strtod` accepts `nan(...)` with letters, digits and underscores in the brackets. What they mean is implementation-defined.
- `inttypes.h` also has `imaxabs` and `imaxdiv`, which do for `intmax_t` what `abs` and `div` (from [Map of the library](10-01-map-of-the-library.md)) do for `int`.
- `intmax_t` is not always the largest type in reality. GCC has `__int128` on 64-bit systems, as an extension, but `intmax_t` has 64 bits.

## Exercises [Core]

Save your answers in `my-work/10-03/`, and check them from there with
`python3 ../../tools/try.py 10-03 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *end = NULL;
    const char *text = "20x10";
    long a = strtol(text, &end, 10);

    printf("%ld [%s]\n", a, end);

    long b = strtol(end, NULL, 10);

    printf("%ld\n", b);
    return 0;
}
```

```output for=ex1-start.c predict
20 [x10]
0
```

Save it as `ex1.c`. Change it so that it reads both numbers, and prints `20 times 10 is 200`. Print nothing else. If there is no `x` between the numbers, it should print `no x` and return 1.

::: hint
After the first call, `*end` is the character `'x'`. The second number begins one character further on.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *end = NULL;
    const char *text = "20x10";
    long a = strtol(text, &end, 10);

    if (*end != 'x') {
        printf("no x\n");
        return 1;
    }

    long b = strtol(end + 1, NULL, 10);

    printf("%ld times %ld is %ld\n", a, b, a * b);
    return 0;
}
```

```output for=ex1.c
20 times 10 is 200
```

In the first program, `b` was 0, because an `x` is not a number. A program that ignores `end` would not have noticed.
:::
:::

::: exercise 2 Complete the list reader
`read_list` should read numbers that are separated by exactly one comma, such as `3,-4,15`. It stores at most `size` numbers in `list`, and hands back how many there were. Spaces in front of a number and a plus sign are allowed, because `strtol` accepts them. For anything that is not a clean list, it hands back -1. Complete it, and save the program as `ex2.c`. (The three lines with `(void)` only keep the compiler from warning about unused variables. Delete them.)

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/* Reads "3,-4,15". Returns the number of values, or -1. */
static int read_list(const char *text, long *list, int size)
{
    int count = 0;

    for (;;) {
        char *end = NULL;
        long n = strtol(text, &end, 10);

        /* your code here */
        (void)n;
        (void)list;
        (void)size;
        return count;
    }
}

int main(void)
{
    long list[3] = {0};

    assert(read_list("3,-4,15", list, 3) == 3);
    assert(list[0] == 3 && list[1] == -4 && list[2] == 15);
    assert(read_list("8", list, 3) == 1 && list[0] == 8);
    assert(read_list("", list, 3) == -1);
    assert(read_list("1,,2", list, 3) == -1);
    assert(read_list("1,2,", list, 3) == -1);
    assert(read_list("1;2", list, 3) == -1);
    assert(read_list("1,2,3,4", list, 3) == -1);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
In each turn, there are three questions, in this order: Was a number read, and is there still room? Then store it. Is the text at its end? Then you are finished. Is the next character a comma? If not, it is an error.
:::

::: hint
At the end of the turn, `text = end + 1;` jumps over the comma. After `1,2,`, the text is then empty, `strtol` finds no number, and the first question catches it.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/* Reads "3,-4,15". Returns the number of values, or -1. */
static int read_list(const char *text, long *list, int size)
{
    int count = 0;

    for (;;) {
        char *end = NULL;
        long n = strtol(text, &end, 10);

        if (end == text || count == size) {
            return -1;
        }
        list[count] = n;
        count++;
        if (*end == '\0') {
            return count;
        }
        if (*end != ',') {
            return -1;
        }
        text = end + 1;
    }
}

int main(void)
{
    long list[3] = {0};

    assert(read_list("3,-4,15", list, 3) == 3);
    assert(list[0] == 3 && list[1] == -4 && list[2] == 15);
    assert(read_list("8", list, 3) == 1 && list[0] == 8);
    assert(read_list("", list, 3) == -1);
    assert(read_list("1,,2", list, 3) == -1);
    assert(read_list("1,2,", list, 3) == -1);
    assert(read_list("1;2", list, 3) == -1);
    assert(read_list("1,2,3,4", list, 3) == -1);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

This version does not look at `ERANGE`. For numbers that come from outside, add `errno = 0;` before the call and one more question behind it.
:::
:::

::: exercise 3 Repair the timer
This program gets a waiting time in seconds, from 1 to 3600, and prints it in minutes and seconds. For `90` it works. But it also accepts `-1`, `5x`, `0` and `99999999999999999999`. Close all the gaps. For everything that is not allowed, it should print `Give a whole number from 1 to 3600.` on `stderr` and return 2. Save it as `ex3.c`.

```c file=ex3-starter.c starter args="-1"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: timer SECONDS\n");
        return 2;
    }

    char *end = NULL;
    unsigned long seconds = strtoul(argv[1], &end, 10);

    if (end == argv[1]) {
        fprintf(stderr, "Give a whole number from 1 to 3600.\n");
        return 2;
    }
    printf("%lu min %lu s\n", seconds / 60, seconds % 60);
    return 0;
}
```

::: hint
Which of the three questions from the flow chart is asked here, and which two are missing?
:::

::: hint
With `strtol` in place of `strtoul`, `-1` really is -1, and the check of the range catches it. Then you do not even need `errno`: for a number that is too large, `strtol` hands back `LONG_MAX`, and this is larger than 3600.
:::

::: solution
```c file=ex3.c args="-1" exit=2
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: timer SECONDS\n");
        return 2;
    }

    char *end = NULL;
    long seconds = strtol(argv[1], &end, 10);

    if (end == argv[1] || *end != '\0' || seconds < 1 || seconds > 3600) {
        fprintf(stderr, "Give a whole number from 1 to 3600.\n");
        return 2;
    }
    printf("%ld min %ld s\n", seconds / 60, seconds % 60);
    return 0;
}
```

```output for=ex3.c
Give a whole number from 1 to 3600.
```

```output for=ex3.c args="90" exit=0
1 min 30 s
```

```output for=ex3.c args="5x" exit=2
Give a whole number from 1 to 3600.
```

```output for=ex3.c args="99999999999999999999" exit=2
Give a whole number from 1 to 3600.
```

Two questions were missing: is anything left over, and is it in the range? With the check of the range, even `strtoul` would refuse `-1`, because it turns it into a gigantic number. But with `strtol`, the code says what you mean. `errno` is needed only if `LONG_MAX` itself lies in the permitted range.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, a converter for temperatures. It gets *one* argument, a number with its unit directly behind it, and converts it into the other unit:

```
./ex4 21.5C
21.5 C = 70.7 F
./ex4 14F
14.0 F = -10.0 C
```

Rules:

- The unit is `C` or `F`, also as a small letter. Spaces between number and unit are allowed: `"21.5 C"`.
- The formulas are `c * 9.0 / 5.0 + 32.0` and `(f - 32.0) * 5.0 / 9.0`. All numbers are printed with one digit behind the point.
- The number that is typed must be from -1000 to 1000. (The converted one may be larger.) This must also refuse `infC` and `nanC`.
- For anything else, print `Usage: ex4 NUMBER(C or F), for example 21.5C` on `stderr`, and return 2.

::: hint
`strtod` stops at the unit, and `end` points to it. Do not check `*end != '\0'` then, but what stands at `end`, and that *behind* it the text is finished.
:::

::: hint
`end += strspn(end, " ");` skips the spaces. Then `toupper((unsigned char)*end)` is the unit, and `end[1]` must be `'\0'`. Is `end[1]` allowed if `*end` is already the end mark? No. So check `*end` first.
:::

::: solution
```c file=ex4.c args="21.5C"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int usage(void)
{
    fprintf(stderr, "Usage: ex4 NUMBER(C or F), for example 21.5C\n");
    return 2;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        return usage();
    }

    char *end = NULL;
    double value = strtod(argv[1], &end);

    if (end == argv[1] || !(value >= -1000.0 && value <= 1000.0)) {
        return usage();
    }
    end += strspn(end, " ");

    int unit = toupper((unsigned char)*end);

    if ((unit != 'C' && unit != 'F') || end[1] != '\0') {
        return usage();
    }
    if (unit == 'C') {
        printf("%.1f C = %.1f F\n", value, value * 9.0 / 5.0 + 32.0);
    } else {
        printf("%.1f F = %.1f C\n", value, (value - 32.0) * 5.0 / 9.0);
    }
    return 0;
}
```

```output for=ex4.c
21.5 C = 70.7 F
```

```output for=ex4.c args="'14 f'"
14.0 F = -10.0 C
```

```output for=ex4.c args="nanC" exit=2
Usage: ex4 NUMBER(C or F), for example 21.5C
```

```output for=ex4.c args="21.5" exit=2
Usage: ex4 NUMBER(C or F), for example 21.5C
```

```output for=ex4.c args="21.5CF" exit=2
Usage: ex4 NUMBER(C or F), for example 21.5C
```

Why is `end[1]` safe here? Because `||` stops early. If `*end` is the end mark, `unit` is neither `C` nor `F`, and the right side is not looked at any more.
:::
:::

::: challenge 5 Tenths without strtod
Write the function that a small thermostat needs:

`static bool parse_tenths(const char *text, int *tenths)`

It stores the temperature in tenths of a degree in `*tenths`, and hands back `true`. If the text is not usable, it hands back `false`, and leaves `*tenths` as it is.

`"21.5"` gives 215, `"-0.5"` gives -5, and `"7"` gives 70. It uses no `double` and no `strtod`. Exactly one digit may follow the point. The number in front of the point has a limit of 999. Refuse everything else: `""`, `"-"`, `"."`, `"5."`, `".5"`, `"21.55"`, `"21,5"`, `"1000"`, `"+3"`, `" 3"`.

Test it with `assert`, for all the examples in this text. The program then prints `All tests passed.` Save it as `ex5.c`.

::: hint
`"-0.5"` is the hard one. If you read the part in front of the point with `strtol`, you get 0, and the sign is lost. So first remember the sign and jump over it. Then the rest has no sign.
:::

::: hint
Four steps: the sign; then at least one digit (`isdigit`), building the number with `n = n * 10 + digit` and giving up as soon as `n > 999`; then perhaps a point with exactly one digit; then the end mark.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

/* "21.5" -> 215. One digit behind the point at most, up to 999.9. */
static bool parse_tenths(const char *text, int *tenths)
{
    bool negative = *text == '-';

    if (negative) {
        text++;
    }
    if (!isdigit((unsigned char)*text)) {
        return false;
    }

    int n = 0;

    while (isdigit((unsigned char)*text)) {
        n = n * 10 + (*text - '0');
        if (n > 999) {
            return false;
        }
        text++;
    }
    n *= 10;
    if (*text == '.') {
        text++;
        if (!isdigit((unsigned char)*text)) {
            return false;
        }
        n += *text - '0';
        text++;
    }
    if (*text != '\0') {
        return false;
    }
    *tenths = negative ? -n : n;
    return true;
}

int main(void)
{
    const char *const bad[] = {
        "", "-", ".", "5.", ".5", "21.55", "21,5", "1000", "+3", " 3"
    };
    int t = 0;

    assert(parse_tenths("21.5", &t) && t == 215);
    assert(parse_tenths("-0.5", &t) && t == -5);
    assert(parse_tenths("7", &t) && t == 70);
    assert(parse_tenths("999.9", &t) && t == 9999);
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        assert(!parse_tenths(bad[i], &t));
    }
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex5.c
All tests passed.
```

The check `n > 999` stands *inside* the loop. After the loop would be too late: a text with twenty digits would already have caused an overflow.
:::
:::

## Quiz [Core]

```quiz
Q: What is the real problem with `atoi`?
- [x] You cannot tell a 0 from an error :: Yes. And for numbers that are too large, the behaviour is undefined.
- [ ] It cannot read negative numbers :: It can: `atoi("-7")` is -7.
- [ ] It is slow :: Speed is not the problem.
why: It gives you a value, but no way to find out how much of the text it used.

Q: What does `strtoul("-1", &end, 10)` do?
- [ ] It hands back 0 and sets `errno` :: There is no error here at all.
- [x] It hands back the largest `unsigned long`, without an error :: Yes. The standard wants it so.
- [ ] It stops at the minus sign, so `end` is the start of the text :: The minus sign is accepted.
why: So check the first character yourself if there must not be a sign.

Q: Which base do you choose for the number of a month, typed by a person?
- [ ] 0, because it finds out by itself :: Then `08` becomes 0, and `010` becomes 8.
- [ ] 16, because it accepts all digits :: Then `12` would become 18.
- [x] 10 :: Yes. Leading zeros do no harm there.
why: Base 0 treats a leading zero as a sign for octal.

Q: `end == text` after a call of `strtod`. What does that mean?
- [ ] The whole text was a number :: Then `*end` would be the end mark.
- [ ] The number was too large :: Then `errno` is `ERANGE`, and the digits were still used.
- [x] Not a single character could be used :: Yes, there is no number at the beginning.
why: `end` shows how far the function got. Here, it did not get anywhere.

Q: A `uint8_t` is to be read with `sscanf`. What do you write?
- [ ] `"%u"` :: This writes four bytes into a variable of one byte.
- [x] `"%" SCNu8` :: Yes. The name contains the right letters for this type.
- [ ] `"%" PRIu8` :: The `PRI` names are for printing. For small types, they are different.
why: `scanf` must know exactly how many bytes it may write.
```

## Summary [Core]

::: summary
- The `strto...` functions hand back a value *and* the place where they stopped. `atoi` keeps the second part to itself.
- Always ask three questions: Was anything used? Is anything left over? Is it in my range?
- If you look at `errno` afterwards, set it to 0 directly before the call.
- `strtoul` accepts `-1`. Look at the first character yourself.
- `strtod` accepts `inf`, `nan`, `1e3` and `0x10`. A check for the permitted range, written with `!( ... && ... )`, catches the first two.
- Check first, then convert to the smaller type.
- For `int32_t` and its relatives, use `PRId32` for printing and `SCNd32` for `scanf`.

| To do this | Write this |
|---|---|
| read a whole number | `long n = strtol(text, &end, 10);` |
| no number at all? | `end == text` |
| something left over? | `*end != '\0'` |
| too large? | `errno == ERANGE` |
| read the next one | `text = end;` and call it again |
| read a `double` | `double x = strtod(text, &end);` |
| in the range, and not NaN | `x >= low && x <= high` |
| print an `int64_t` | `printf("%" PRId64 "\n", n);` |
| print an `intmax_t` | `printf("%jd\n", n);` |
:::

Now that the numbers are in your program, you can calculate with them. For roots, powers and angles, there is a header of its own: `math.h`. And for one thing that sounds too simple to need a function, it even has a whole group of functions: rounding.
