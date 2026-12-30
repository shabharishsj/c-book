# Portability

This program has no mistake that a compiler could complain about. It searches a text for characters that are not in ASCII, such as the degree sign.

```c file=search.c
#include <stdio.h>

int main(void)
{
    const char text[] = "21 \xC2\xB0" "C";      /* 21 °C, in UTF-8 */
    int special = 0;

    for (int i = 0; text[i] != '\0'; i++) {
        int code = text[i];

        if (code < 0) {                 /* ASCII is 0 to 127 */
            special++;
        }
    }
    printf("%d special bytes\n", special);
    return 0;
}
```

```output for=search.c
2 special bytes
```

Right: in UTF-8, the degree sign consists of two bytes, 194 and 176. (The text is in two pieces, so that the `C` is not taken for a third hexadecimal digit.) On your PC, a `char` goes only from -128 to 127. So these two bytes become negative numbers, and `code < 0` finds them. Now the same file, but this time, GCC should behave as it does on many Arm chips, where `char` has no negative values:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -funsigned-char search.c -o search
$ ./search
0 special bytes
```

The same source text, the same compiler, no warning, no undefined behaviour, and another result. Here, the two bytes stay 194 and 176, and nothing is ever less than 0. Neither compiler has made a mistake: the standard leaves open whether a `char` can be negative. The mistake is in the program. It relies on one of the two answers without knowing. (`(unsigned char)text[i] > 127` would work with both.)

A program that does the same everywhere is called **portable**. You have met many single traps already. In this chapter, you put them in order: what exactly does the standard leave open, who decides instead, and what can you do about it?

::: goals
- Tell apart what the standard defines, and four kinds of what it leaves open
- Recognise extensions of the compiler, and use them on purpose or not at all
- Know what is left of C when there is no operating system
- Write down your assumptions so that the compiler checks them
:::

## Five words, one question [Core]

In [When C makes no promise](02-08-when-c-makes-no-promise.md), you learned three words. Two more belong to them. For each of them, the question is the same: *who* decides what happens?

| Behaviour | Who decides? | Can you look it up? | Example |
|---|---|---|---|
| defined | the standard | it is all in there | `unsigned` goes round like a clock |
| **locale-specific** | the settings for country and language | yes | `isalpha` of a letter with an accent, the character for the decimal point |
| **implementation-defined** | the compiler and its library | yes, in the manual | size of `long`, is `char` signed, `>>` with a negative number |
| **unspecified** | the compiler, at each place in the program as it likes | no | order in which arguments are calculated |
| **undefined** | nobody | no | overflow of an `int`, reading beyond an array |

**Implementation** is the standard's word for everything together that runs your program: compiler, options, library and target. So GCC on your PC and GCC for a chip are *two* implementations. And with `-funsigned-char`, it is a third one.

::: mental-model A recipe that travels
You send a recipe to friends in several countries.

- "Two eggs": this is the same everywhere. **Defined.**
- "Serve it at the usual time for dinner": this depends on the country. **Locale-specific.**
- "A cup of flour": each kitchen has its own cup. It always holds the same amount there, and one can measure it. **Implementation-defined.**
- "Add the salt and the pepper": in which order? The cook decides, perhaps differently each time. **Unspecified.**
- "Fry it for minus five minutes": nobody can tell what will happen in the kitchen. **Undefined.**

A recipe that works everywhere says "120 grams" in place of "a cup".

**Where this breaks down:** cooks ask if they do not understand something. A compiler does not ask. It takes its own cup, and says nothing.
:::

"Locale-specific" is the rarest of them. You know the function `setlocale` from [Locale and wide text](10-09-locale-and-wide-text.md). It takes over the settings of the user, and after that, some functions of the library behave differently:

```c file=locale.c
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    printf("%zu\n", MB_CUR_MAX);        /* the most bytes for one character */
    if (setlocale(LC_ALL, "C.UTF-8") != NULL) {
        printf("%zu\n", MB_CUR_MAX);
    }
    return 0;
}
```

```output for=locale.c
1
6
```

The same expression has two values. A program that never calls `setlocale` always runs with the simple locale `"C"`, and does not have this question.

Only "undefined" is always a mistake. With the others, the question is whether your program *relies* on one of the possibilities. An order that is left open does no harm if every order gives the same result.

Here is another unspecified case. Two equal string literals: do they lie in memory once or twice?

```c file=literals.c
#include <stdio.h>

int main(void)
{
    const char *a = "rain";
    const char *b = "rain";

    printf("%s\n", a == b ? "one place" : "two places");
    return 0;
}
```

```output for=literals.c
one place
```

GCC saves space here, and puts the text into memory only once. Another compiler may do it differently, and so may GCC with other options. So never compare texts with `==`: it *looks* as if it worked.

```quiz
Q: `int x = -7 >> 1;` GCC gives -4, and its manual says so. What kind of behaviour is this?
- [ ] undefined :: That is so for shifting to the *left* with a negative number (before C23).
- [x] implementation-defined :: Yes. Each compiler decides, and must write it down.
- [ ] unspecified :: Then the manual would not have to say anything about it.
why: "It is in the manual" is the sign of implementation-defined behaviour.
```

## What differs in practice [Core]

A few differences cause most of the trouble: the sizes of the types, and the sign of `char`. You can ask your compilers for them. GCC prints all its built-in macros with `-dM -E`, and `-` stands for the standard input, which is empty here. First your PC, then the compiler for a Cortex-M chip:

```console needs="arm-none-eabi-gcc"
$ gcc -dM -E - < /dev/null | grep -E '_SIZEOF_(INT|LONG|POINTER|LONG_DOUBLE)__|CHAR_UNSIGNED' | sort
#define __SIZEOF_INT__ 4
#define __SIZEOF_LONG_DOUBLE__ 16
#define __SIZEOF_LONG__ 8
#define __SIZEOF_POINTER__ 8
$ arm-none-eabi-gcc -dM -E - < /dev/null | grep -E '_SIZEOF_(INT|LONG|POINTER|LONG_DOUBLE)__|CHAR_UNSIGNED' | sort
#define __CHAR_UNSIGNED__ 1
#define __SIZEOF_INT__ 4
#define __SIZEOF_LONG_DOUBLE__ 8
#define __SIZEOF_LONG__ 4
#define __SIZEOF_POINTER__ 4
```

(The macro `__CHAR_UNSIGNED__` exists only if `char` has no negative values.) The same maker, the same language, and three of four sizes are different.

Here is what programs often rely on without knowing, and what to write instead:

| You assume that ... | But | So write |
|---|---|---|
| `long` has 64 bits, as on Linux | on Windows and on most chips, it has 32 | `int64_t`, or `long long` |
| `int` has 32 bits | on 8-bit and 16-bit chips, it has 16 | `int32_t` if it matters |
| a pointer fits into an `int` | on a 64-bit PC, it does not | do not convert it, or use `uintptr_t` |
| `char` can be negative (or cannot) | both exist | `unsigned char` or `signed char` for numbers, `int` for the result of `getchar` |
| the lowest byte comes first | nearly always today, but not in network formats and not everywhere | put the number together with shifts, as in [Saving data that travels](09-19-saving-data-that-travels.md) |
| a structure has the same size everywhere | alignment and padding differ | never write whole structures into files |
| `%d` fits for a `size_t` | it is always wrong, but on 32 bits, one often does not notice | `%zu`, and for `int64_t`, `PRId64` from `<inttypes.h>` |
| folders are separated by `/`, and there is `<unistd.h>` | this is Linux, and not C | one file per system, see below |

### Let the compiler check your assumptions

Must a program run *everywhere*? No. Hardly anybody writes for machines whose bytes have 9 bits. It is quite all right to say: "This program needs an `int` of 32 bits." But then *say* it, so that the compiler notices when it is no longer true:

```c file=assumptions.c
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

_Static_assert(CHAR_BIT == 8, "this program needs bytes of 8 bits");
_Static_assert(sizeof(int) >= 4, "this program needs an int of 32 bits");
_Static_assert((-7 >> 1) == -4, "a shift to the right must keep the sign");

int main(void)
{
    printf("all assumptions are true\n");
    return 0;
}
```

```output for=assumptions.c
all assumptions are true
```

These three lines cost nothing in the finished program. On a machine where one of them is wrong, there will be no program at all, but a clear message. That is much better than a program that calculates wrongly there in silence.

### Keep the rest in one place

Some things simply are different on each system: keys, the screen, precise time, pins on a chip. No trick helps there, only order:

```flow alt="Is the thing described in the C standard? Yes: use the standard library. No: write a small header of your own that says what you need, and one .c file per system behind it. The rest of the program knows only the header."
Is it described in the C standard? -yes-> Use the standard library [good]
Is it described in the C standard? -no-> Write a small header that says what *you* need -> One `.c` file for each system behind it -> The rest of the program knows only the header [good]
```

So `#ifdef __linux__` does not stand in fifty places, but the build system chooses *one* file: `clock_linux.c`, `clock_windows.c` or `clock_stm32.c`. For the thermostat, you have already done this without a name for it: `control` knows no system at all, and so it could be built for a chip.

::: fun-fact As different as possible
In the middle of the 1970s, an operating system belonged to *one* kind of computer. Unix ran on the PDP-11, a machine with 16 bits, and people thought of it as the system of this machine.

Dennis Ritchie and Steve Johnson at Bell Labs wanted to know whether Unix, now written in C, could be moved to another machine. For the experiment, they did not choose one that was similar. They chose one that was as different from the PDP-11 as possible: the Interdata 8/32, with 32 bits. What runs on both of them will probably run on others, too.

What they did not know was that at the same time, at the University of Wollongong in Australia, Richard Miller was doing nearly the same for a smaller model, the Interdata 7/32. The two groups heard about each other only when both had finished. In 1977, Unix ran on both.

Twenty years later, the people who had been part of it named the places where it had been hardest: alignment, the order of the bytes, and bit-fields. These are exactly the places at which programs still break today.
:::

## Extensions: more than C [Core]

A compiler may know more than the standard demands. These additions are called **extensions**. GCC has many of them, and some are so handy that people forget that they are not C at all:

```c file=extensions.c drop="-Wpedantic"
#include <stdio.h>

int main(void)
{
    int hour = 14;
    int name_length = 0;

    switch (hour) {
    case 6 ... 11:                      /* a range */
        printf("morning\n");
        break;
    case 12 ... 17:
        printf("afternoon\n");
        break;
    default:
        printf("evening or night\n");
        break;
    }
    printf("%d\n", name_length ?: 20);  /* the same as name_length ? name_length : 20 */
    return 0;
}
```

```output for=extensions.c
afternoon
20
```

(`6 ... 11` means from 6 to 11, both included.) `-Wpedantic` tells you what is not C17:

```console
$ gcc -std=c17 -Wpedantic extensions.c -o extensions 2>&1 | grep warning
extensions.c:9:5: warning: ISO C does not support range expressions in switch statements before C2Y [-Wpedantic]
extensions.c:12:5: warning: ISO C does not support range expressions in switch statements before C2Y [-Wpedantic]
extensions.c:19:33: warning: ISO C forbids omitting the middle term of a ‘?:’ expression [-Wpedantic]
```

("C2Y" is the working name of the version of C that comes after C23. This extension may become part of the language there.) Notice: these are only warnings. Without `-Wpedantic`, there would not be a single word. `-std=c17` alone does *not* forbid extensions. It only switches off those that would break a correct C program. If you want to be certain, write `-pedantic-errors`.

And what is the difference to `-std=gnu17`, the mode with all extensions? The clearest example is this correct C program:

```c file=linux.c std=c17
#include <stdio.h>

int main(void)
{
    int linux = 1991;

    printf("%d\n", linux);
    return 0;
}
```

```output for=linux.c
1991
```

```console
$ gcc -std=gnu17 linux.c -o linux 2>&1 | grep error
linux.c:5:9: error: expected identifier or ‘(’ before numeric constant
```

In the `gnu` modes, `linux` is a macro with the value 1, for historical reasons. So line 5 becomes `int 1 = 1991;`. In the `c17` mode, only names such as `__linux__` exist, which the standard reserves for the compiler.

Are extensions bad? No. The Linux kernel is full of them, and firmware cannot do without them. For example, standard C has no way of saying "put this function at the address 0x08000000". But decide it on purpose:

- **Do not use it** if standard C can do it almost as well. `case 6 ... 11` can also be an `if`.
- **Hide it in a macro** if it only helps, and the program also works without it:

```c file=likely.c
#include <stdio.h>

#if defined __GNUC__            /* GCC and Clang define this */
#define MUST_USE __attribute__((warn_unused_result))
#else
#define MUST_USE                /* other compilers: nothing */
#endif

MUST_USE static int open_valve(int number)
{
    return number < 4 ? 0 : -1;
}

int main(void)
{
    if (open_valve(2) != 0) {
        printf("there is no such valve\n");
        return 1;
    }
    printf("open\n");
    return 0;
}
```

```output for=likely.c
open
```

- **Use it openly** if nothing else works. Then this file belongs to one compiler, and that is all right, as long as it is *one* file.

## C without an operating system [Core]

The standard knows two kinds of implementation:

| | **hosted** | **freestanding** |
|---|---|---|
| typical | program on a PC | firmware, or an operating system itself |
| the start | `main` | whatever the implementation says |
| library | everything | only a few headers |
| `__STDC_HOSTED__` | 1 | 0 |

In a freestanding implementation, C17 promises only these headers: `<float.h>`, `<iso646.h>`, `<limits.h>`, `<stdalign.h>`, `<stdarg.h>`, `<stdbool.h>`, `<stddef.h>`, `<stdint.h>` and `<stdnoreturn.h>`. What do they have in common? They contain only types, constants and macros. Not one of them needs a function from a library. There is no `printf`, no `malloc`, and not even `strlen`.

With GCC, you choose this kind with `-ffreestanding`:

```console
$ echo __STDC_HOSTED__ | gcc -E -P -
1
$ echo __STDC_HOSTED__ | gcc -ffreestanding -E -P -
0
```

(`-P` leaves out the lines with `#` that the preprocessor adds.) In practice, most chips are something in between. The toolchain for Arm brings a small library, *newlib*, with `strlen`, `snprintf` and more. But that is an extra of the toolchain, and not a promise of the standard.

There is one trap: even with `-ffreestanding`, GCC may itself insert calls to `memcpy`, `memmove`, `memset` and `memcmp`, for example when a structure is copied. If you build without any library, you have to write these four functions.

::: tip Portable parts are worth more
Write everything that only calculates so that it needs nothing but the freestanding headers. Such a file runs on every PC, on every chip, and inside an operating system, and you can test it wherever it is most convenient.
:::

::: in-firmware Changing the chip
A chip can disappear from the market. During the shortage of chips in 2021, many companies had to rebuild their devices for whatever could be bought at that moment.

How much work this is hardly ever depends on the calculating part. It depends on whether the registers of the old chip stood in one folder, or in every second file. A layer between the program and the chip is called a *hardware abstraction layer*. You build one in Part 18.
:::

## Mistakes everyone makes [Core]

::: mistake Storing the result of getchar in a char
```c file=count.c part
#include <stdio.h>

int main(void)
{
    char c = 0;
    int count = 0;

    while ((c = getchar()) != EOF) {
        count++;
    }
    printf("%d characters\n", count);
    return 0;
}
```

```console
$ gcc -std=c17 count.c -o count-signed
$ gcc -std=c17 -funsigned-char count.c -o count-unsigned
$ printf 'ab\377cd\n' | ./count-signed
2 characters
$ printf 'ab\377cd\n' | timeout 1 ./count-unsigned; echo "exit status $?"
exit status 124
```

**What you see:** the input has six bytes. `\377` is the byte 255, written with three octal digits. On a PC, the program stops after two. With an unsigned `char`, it never stops at all. (`timeout 1` ends it after a second, and 124 is its way of saying so.)

**Why:** `getchar` returns an `int`: 0 to 255, or `EOF`, which is negative. On the PC, the byte 255 becomes -1 in a `char`, and looks like `EOF`. With an unsigned `char`, `EOF` becomes 255, and is never equal to -1 again.

**Fixed:** `int c`.

**How to avoid it:** store a value in the type that the function returns. If the program had been tried with `-funsigned-char` once, everybody would have noticed.
:::

::: mistake #ifdef for the wrong question
```c
#ifdef __linux__
    typedef unsigned long number64;
#else
    typedef unsigned long long number64;
#endif
```

**What you see:** it works for years. Then somebody builds it for a small computer with a 32-bit Linux, and all large numbers are cut off.

**Why:** the question was "how large is `long`?", but the `#ifdef` asks "which system is this?". These are two different things.

**Fixed:** `uint64_t` from `<stdint.h>`.

**How to avoid it:** ask for the *property*, and not for the name. `#if ULONG_MAX > 0xFFFFFFFF` (with `<limits.h>`) really asks whether `long` has more than 32 bits, on every system.
:::

Some shorter ones:

- **"It works here, so it is right."** "Here" is one single implementation.
- **Relying on a warning.** GCC sometimes warns about such things (`-Wtype-limits` belongs to `-Wextra`), but not in every form. In the first program of this chapter, it says nothing.
- **Testing with only one compiler.** Clang warns about other things than GCC. If both are silent, that is worth more.
- **Portability for machines that nobody has.** Code full of special cases for computers of 1985 is hard to read, and nobody tests it. Write down your assumptions instead.
- **`<stdbool.h>` is there, so `<string.h>` will be, too.** Not in a freestanding implementation.

::: wondering
**How do I find out what my compiler does?** The manual of GCC has a chapter "C Implementation-Defined Behavior", which goes through all the points in order. For the library, it is the manual of glibc.

**Is POSIX something like C?** POSIX is a second standard, on top of C. It describes what Unix systems have in common, such as `open` and `fork`. A program for POSIX runs on Linux and macOS, but not directly on Windows. Part 15 is about it.

**Should I write everything with `int32_t` then?** No. For a counter or an index, `int` or `size_t` is better, and easier to read. Fixed widths belong where the number of bits *matters*: in files, in messages, in registers, and in calculations that need more than 32,767.
:::

## Annex F and Annex J [Deeper]

At the end of the standard, there are several additional parts, the *annexes*, with letters from A onwards. Two of them are useful here:

- **Annex J** is a list. J.1 names everything that is unspecified, J.2 what is undefined, J.3 what is implementation-defined, and J.4 what is locale-specific. J.5 names extensions that many compilers have. If you want to know in which drawer something belongs, look there first.
- **Annex F** is about floating point. C itself promises little about `double`. An implementation that follows Annex F promises much more: `float` and `double` are the formats of IEC 60559 (also known as IEEE 754), 1.0 / 0.0 is infinity, and `sqrt` returns the `double` that lies nearest to the exact result. Such an implementation defines the macro `__STDC_IEC_559__`:

```c file=annex-f.c
#include <stdio.h>

int main(void)
{
#ifdef __STDC_IEC_559__
    printf("floating point as in Annex F\n");
#else
    printf("no promise beyond the basic rules\n");
#endif
    return 0;
}
```

```output for=annex-f.c
floating point as in Annex F
```

Without Annex F, dividing a `double` by 0 is simply undefined, as with integers. And with the option `-ffast-math`, GCC gives up the promises of Annex F, in order to be faster.

## Strictly conforming [Expert]

- A **strictly conforming** program uses only what the standard describes, and its *output* does not depend on anything unspecified, undefined or implementation-defined. Hardly any useful program is strictly conforming. `printf("%zu\n", sizeof(int))` is not.
- A **conforming** program is one that some conforming implementation accepts. This says so little that the word is hardly useful.
- In C23, there are fewer choices: negative numbers must be stored in two's complement. (Before, two other ways were allowed as well, although nobody used them any more.) And the list of headers for freestanding implementations has become longer. Among others, `<stdbit.h>` and parts of `<string.h>` and `<stdlib.h>` were added.
- Implementation-defined does not mean "anything". For many points, the standard names the possible answers, or limits. An `int`, for example, has at least 16 bits, and `long` at least 32.

## Exercises [Core]

Save your answers in `my-work/13-01/`, and check them from there with
`python3 ../../tools/try.py 13-01 1`.

::: exercise 1 Predict, then make it portable
What does this program print on your PC? And what would it print on a chip whose `char` is unsigned?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    char level = 100;

    level += 50;
    if (level > 120) {
        printf("alarm\n");
    } else {
        printf("fine\n");
    }
    return 0;
}
```

```output for=ex1-start.c predict
fine
```

Change it so that it prints `alarm` everywhere. Do not use `char` for a number. Save the program as `ex1.c`.

::: hint
150 does not fit into a `signed char`. Which types hold it everywhere?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

int main(void)
{
    int level = 100;

    level += 50;
    if (level > 120) {
        printf("alarm\n");
    } else {
        printf("fine\n");
    }
    return 0;
}
```

```output for=ex1.c
alarm
```

With `-funsigned-char`, the first version prints `alarm`. On the PC, 150 became -106. An `int` is right here. If memory is scarce, `uint8_t` works as well.
:::
:::

::: exercise 2 Complete the question sheet
This program asks the machine what it is like. Complete the two functions, without `#ifdef`, and without macros that only one compiler has (such as `__CHAR_UNSIGNED__`). Everything from the standard library is allowed, and you may add headers. `char_is_signed` finds out whether a `char` can be negative. `low_byte_first` stores a number, and looks at its first byte in memory. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static bool char_is_signed(void)
{
    /* your code here */
    return false;
}

static bool low_byte_first(void)
{
    /* your code here */
    return false;
}

int main(void)
{
    printf("char: %s\n", char_is_signed() ? "signed" : "unsigned");
    printf("byte order: %s byte first\n", low_byte_first() ? "low" : "high");
    printf("int %zu, long %zu, pointer %zu bytes\n", sizeof(int), sizeof(long),
           sizeof(void *));
    return 0;
}
```

On a PC with Linux, also in WSL, it should print:

```
char: signed
byte order: low byte first
int 4, long 8, pointer 8 bytes
```

::: hint
`<limits.h>` has a constant for the smallest value of a `char`.
:::

::: hint
Copy a `uint16_t` with the value 1 into an array of two `unsigned char`, with `memcpy`.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static bool char_is_signed(void)
{
    return CHAR_MIN < 0;
}

static bool low_byte_first(void)
{
    uint16_t number = 1;
    unsigned char bytes[sizeof number] = {0};

    memcpy(bytes, &number, sizeof number);
    return bytes[0] == 1;
}

int main(void)
{
    printf("char: %s\n", char_is_signed() ? "signed" : "unsigned");
    printf("byte order: %s byte first\n", low_byte_first() ? "low" : "high");
    printf("int %zu, long %zu, pointer %zu bytes\n", sizeof(int), sizeof(long),
           sizeof(void *));
    return 0;
}
```

```output for=ex2.c
char: signed
byte order: low byte first
int 4, long 8, pointer 8 bytes
```

`CHAR_MIN` is part of the standard, and is available even in a freestanding implementation. Such a sheet is useful as the very first program on a new chip.
:::
:::

::: exercise 3 The program that has moved
This program was written for a computer on which `long` has 32 bits. It calculates a check number for a text. There, it always printed `check: 1335831723`, and all stored files contain such numbers. On your PC, it prints something else. Repair it so that it gives the old number *everywhere*. Save it as `ex3.c`.

```c file=ex3-starter.c starter quiet
#include <stdio.h>

static unsigned long check_number(const char *text)
{
    unsigned long hash = 2166136261;

    while (*text != '\0') {
        hash ^= (unsigned long)*text;
        hash *= 16777619;
        text++;
    }
    return hash;
}

int main(void)
{
    printf("check: %lu\n", check_number("hello"));
    return 0;
}
```

::: hint
The calculation relies on the number going round at 4,294,967,296 (2 to the power of 32). Which type does this on every machine?
:::

::: hint
There is a second trap, although "hello" does not show it: what is `(unsigned long)*text` for a negative `char`? The result should not depend on the sign of `char`.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t check_number(const char *text)
{
    uint32_t hash = UINT32_C(2166136261);

    while (*text != '\0') {
        hash ^= (unsigned char)*text;
        hash *= UINT32_C(16777619);
        text++;
    }
    return hash;
}

int main(void)
{
    printf("check: %" PRIu32 "\n", check_number("hello"));
    return 0;
}
```

```output for=ex3.c
check: 1335831723
```

This well-known calculation is called FNV-1a. The cast to `unsigned char` makes the result independent of whether `char` is signed. With "hello", nobody would have noticed this second mistake.
:::
:::

::: exercise 4 From an empty file
You write for a chip without `printf`. Write a function that turns a number into text, with nothing but freestanding headers:

`size_t number_to_text(int32_t number, char *out, size_t size)`

It writes the number with its end mark into `out`, and returns the length without the end mark. If there is not enough room, it writes an empty text (if `size` is at least 1), and returns 0.

The function belongs into `ex4.c`, together with a `main` for testing on the PC. `main` may use the whole library. It reads pairs from the standard input, a number and a size (1 to 20), and prints for each the length and the text in quotes:

| Input | Output |
|---|---|
| `42 20` | `2 "42"` |
| `-7 3` | `2 "-7"` |
| `-7 2` | `0 ""` |
| `-2147483648 20` | `11 "-2147483648"` |

Because the function should also work without `<string.h>`, do not use `strlen` or `memcpy` in it.

::: hint
Take the digits from the end with `% 10`, and put them into a small array first. How many can there be at most?
:::

::: hint
`-number` overflows for the smallest `int32_t`. Calculate with `uint32_t`: `0U - (uint32_t)number` is always defined.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="42 20\n-7 3\n-7 2\n0 2\n-2147483648 20\n2147483647 10\n"
#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum { DIGITS = 10, MAX_SIZE = 20 };

/* Needs only <stddef.h> and <stdint.h>. */
static size_t number_to_text(int32_t number, char *out, size_t size)
{
    char digits[DIGITS] = "";
    uint32_t rest = number < 0 ? 0U - (uint32_t)number : (uint32_t)number;
    size_t count = 0;
    size_t used = 0;

    do {
        digits[count] = (char)('0' + rest % 10);
        count++;
        rest /= 10;
    } while (rest != 0);

    size_t needed = count + (number < 0 ? 1 : 0) + 1;

    if (needed > size) {
        if (size > 0) {
            out[0] = '\0';
        }
        return 0;
    }
    if (number < 0) {
        out[used] = '-';
        used++;
    }
    while (count > 0) {
        count--;
        out[used] = digits[count];
        used++;
    }
    out[used] = '\0';
    return used;
}

int main(void)
{
    int32_t number = 0;
    size_t size = 0;

    while (scanf("%" SCNd32 " %zu", &number, &size) == 2) {
        char text[MAX_SIZE] = "";

        if (size < 1 || size > MAX_SIZE) {
            printf("wrong size\n");
            continue;
        }

        size_t length = number_to_text(number, text, size);

        printf("%zu \"%s\"\n", length, text);
    }
    return 0;
}
```

```output for=ex4.c
42 20
2 "42"
-7 3
2 "-7"
-7 2
0 ""
0 2
1 "0"
-2147483648 20
11 "-2147483648"
2147483647 10
0 ""
```

`'0' + rest % 10` is portable: the standard promises that the digits lie next to each other in the character set. It does not promise this for letters.
:::
:::

::: challenge 5 One structure, four machines
How large is `struct { char a; long b; int c; }`? It depends. Write `ex5.c`. It reads one line from the standard input: the name of a model, and then the types of the members, all separated by spaces. It prints the offset of each member and the size of the whole structure.

| Model | short | int | long | longlong | pointer | Example |
|---|---|---|---|---|---|---|
| `IP16` | 2 | 2 | 4 | 8 | 2 | small old computers |
| `ILP32` | 2 | 4 | 4 | 8 | 4 | Cortex-M |
| `LLP64` | 2 | 4 | 4 | 8 | 8 | Windows |
| `LP64` | 2 | 4 | 8 | 8 | 8 | Linux on a PC |

A `char` always has 1 byte. For our program, the alignment of each type is its size. For `LP64 char long int`:

```
char at 0
long at 8
int at 16
size 24
```

- There are at most 20 members. For a model or a type that does not exist, print `unknown: ` and the word, and hand back 1. Then nothing else is printed.
- The rules for padding are in [Struct layout](08-06-struct-layout.md): each member begins at a multiple of its alignment, and the size is a multiple of the largest alignment.

::: hint
Put the sizes into a table: one row for each model, and one column for each type. The names of the types are a second array in the same order as the columns.
:::

::: hint
Rounding `x` up to a multiple of `a`: `(x + a - 1) / a * a`. First check all words, and then print.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="LP64 char long int\n"
#include <stdio.h>
#include <string.h>

enum { TYPES = 6, MODELS = 4, MAX_MEMBERS = 20, WORD = 20 };

static const char *const type_names[TYPES] = {
    "char", "short", "int", "long", "longlong", "pointer"
};

struct model {
    const char *name;
    int sizes[TYPES];                   /* in the order of type_names */
};

static const struct model models[MODELS] = {
    {"IP16", {1, 2, 2, 4, 8, 2}},
    {"ILP32", {1, 2, 4, 4, 8, 4}},
    {"LLP64", {1, 2, 4, 4, 8, 8}},
    {"LP64", {1, 2, 4, 8, 8, 8}}
};

/* NULL if there is no such model. */
static const struct model *find_model(const char *name)
{
    for (int i = 0; i < MODELS; i++) {
        if (strcmp(models[i].name, name) == 0) {
            return &models[i];
        }
    }
    return NULL;
}

/* -1 if there is no such type. */
static int find_type(const char *name)
{
    for (int i = 0; i < TYPES; i++) {
        if (strcmp(type_names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

static int round_up(int value, int alignment)
{
    return (value + alignment - 1) / alignment * alignment;
}

static void print_layout(const struct model *m, const int *members, int count)
{
    int offset = 0;
    int largest = 1;

    for (int i = 0; i < count; i++) {
        int size = m->sizes[members[i]];

        offset = round_up(offset, size);
        printf("%s at %d\n", type_names[members[i]], offset);
        offset += size;
        largest = size > largest ? size : largest;
    }
    printf("size %d\n", round_up(offset, largest));
}

int main(void)
{
    char word[WORD] = "";
    int members[MAX_MEMBERS] = {0};
    int count = 0;

    if (scanf("%19s", word) != 1) {
        return 1;
    }

    const struct model *m = find_model(word);

    if (m == NULL) {
        printf("unknown: %s\n", word);
        return 1;
    }
    while (count < MAX_MEMBERS && scanf("%19s", word) == 1) {
        members[count] = find_type(word);
        if (members[count] < 0) {
            printf("unknown: %s\n", word);
            return 1;
        }
        count++;
    }
    print_layout(m, members, count);
    return 0;
}
```

```output for=ex5.c
LP64 char long int
char at 0
long at 8
int at 16
size 24
```

```output for=ex5.c input="ILP32 char long int\n"
ILP32 char long int
char at 0
long at 4
int at 8
size 12
```

```output for=ex5.c input="LLP64 pointer char pointer\n"
LLP64 pointer char pointer
pointer at 0
char at 8
pointer at 16
size 24
```

```output for=ex5.c input="IP16 char longlong\n"
IP16 char longlong
char at 0
longlong at 8
size 16
```

```output for=ex5.c input="LP64 char float\n" exit=1
LP64 char float
unknown: float
```

24 bytes on Linux, and 12 on a Cortex-M, for the same three lines of C. If one of them writes this structure into a file, and the other one reads it, nothing fits. (The rule "alignment = size" is a simplification. On 32-bit Linux for PCs, for example, a `long long` in a structure is aligned to only 4 bytes.)
:::
:::

## Quiz [Core]

```quiz
Q: The order in which the arguments of a function are calculated is ...
- [ ] implementation-defined :: Then GCC would have to describe it in its manual. It does not.
- [x] unspecified :: Yes. It can even be different for two calls in the same program.
- [ ] undefined :: The program is all right. It must only not depend on the order.
why: The compiler may choose, and need not tell you.

Q: What does `-std=c17` *without* `-Wpedantic` do with `case 1 ... 5:`?
- [ ] It ends with an error :: Only `-pedantic-errors` does that.
- [ ] It warns :: That is what `-Wpedantic` is for.
- [x] It translates it, without a word :: Yes. This mode only switches off extensions that would disturb correct programs.
why: `-std` chooses the version. `-Wpedantic` points out what does not belong to it.

Q: Which of these headers does every freestanding implementation of C17 have?
- [x] `<stdint.h>` :: Yes. It consists only of types and constants.
- [ ] `<string.h>` :: Its functions need a library.
- [ ] `<stdio.h>` :: There is not even a screen.
why: Freestanding headers contain nothing that has to be linked.

Q: Your program needs an `int` with 32 bits. What is the best way?
- [ ] A sentence in the README :: The compiler does not read it.
- [x] `_Static_assert(sizeof(int) >= 4, "...")` :: Yes, or `int32_t` at the places where it matters.
- [ ] `#ifdef __linux__` :: This asks for the system, and not for the size.
why: An assumption that is checked cannot be forgotten.

Q: A function works on the PC with `char c; if (c < 0)`, but never on the chip. Why?
- [ ] The chip calculates wrongly :: Both follow the standard.
- [x] There, `char` is unsigned, so it is never negative :: Yes. Write `signed char` if you need the sign.
- [ ] `<` is slower there :: The speed is not the question here.
why: `char`, `signed char` and `unsigned char` are three different types.
```

## Summary [Core]

::: summary
- Defined, locale-specific, implementation-defined, unspecified, undefined: ask who decides, and whether they have to tell you.
- Undefined behaviour is always a mistake. The others are a mistake only if your program relies on one of the possibilities.
- Sizes of types, the sign of `char`, byte order and padding are the usual traps.
- Extensions are not C. Avoid them, hide them in a macro, or keep them in one file.
- For a freestanding implementation, C17 promises no library, only nine headers with types, constants and macros.
- Say what you assume, with `_Static_assert`.

| To do this | Write this |
|---|---|
| check an assumption | `_Static_assert(sizeof(int) >= 4, "text");` |
| see extensions | `-std=c17 -Wpedantic` |
| forbid them | `-pedantic-errors` |
| try the other kind of `char` | `gcc -funsigned-char ...` |
| list all macros of the compiler | `gcc -dM -E - < /dev/null` |
| translate without an operating system | `gcc -ffreestanding -c file.c` |
| ask for a property | `#if ULONG_MAX > 0xFFFFFFFF` |
:::

Four of the five words describe something that you can rely on, or at least live with. The fifth one does not. In the next chapter, you see what a compiler really does with undefined behaviour, and why the result is often stranger than a crash.
