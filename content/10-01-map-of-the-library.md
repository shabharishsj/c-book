# Map of the library

This small program needs four lines of work, and somebody else has written every one of them:

```c file=borrowed.c
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char word[] = "library";

    word[0] = (char)toupper((unsigned char)word[0]);
    printf("%s has %zu letters\n", word, strlen(word));
    printf("-7 without its sign: %d\n", abs(-7));
    return EXIT_SUCCESS;
}
```

```output for=borrowed.c
Library has 7 letters
-7 without its sign: 7
```

`toupper`, `strlen`, `abs`, `printf`: you have written most of these yourself at some point in this book, to understand how they work. From now on, you may use the finished ones. They have been tested by millions of programs.

But which finished ones are there? The standard library of C17 has 29 header files. Nobody knows all of it by heart. Good programmers know something else: *what kind of thing exists*, *where it is*, and *how to read its description*. This chapter gives you the map. The rest of Part 10 visits the most important places.

::: goals
- Say which header is responsible for which kind of task
- Read the description of a function that you have never seen
- Use `assert.h`, `limits.h`, `stdint.h` and `stddef.h` on purpose
- Find your way through `stdlib.h`, the drawer for everything else
:::

## The map [Core]

These are all the headers of C17, sorted by what you want to do. Do not learn the table. Read it once, so that you know what exists, and come back when you need something.

| You want to work with ... | Header | What is in it | In this book |
|---|---|---|---|
| input, output, files | `stdio.h` | `printf`, `scanf`, `fopen`, `fgets` | [09-16](09-16-reading-and-writing-files.md) |
| text | `string.h` | `strlen`, `strcmp`, `memcpy` | [06-10](06-10-string-functions.md) |
| | `ctype.h` | `isdigit`, `toupper` | [10-02](10-02-testing-characters-and-text.md) |
| text in all languages | `wchar.h`, `wctype.h`, `uchar.h` | wide characters | [06-15](06-15-wide-characters.md) |
| | `locale.h` | habits of a language or country | [10-09](10-09-locale-and-wide-text.md) |
| numbers | `math.h` | `sqrt`, `sin`, `round` | [10-04](10-04-math.md) |
| | `limits.h`, `float.h` | the limits of the types | below, [04-14](04-14-strange-floating-point-values.md) |
| | `stdint.h`, `inttypes.h` | types with a fixed size, and how to print them | below, [10-03](10-03-numbers-from-text.md) |
| | `complex.h`, `tgmath.h`, `fenv.h` | rare tools for calculations | [10-11](10-11-rare-numeric-headers.md) |
| memory, and the program itself | `stdlib.h` | `malloc`, `exit`, `strtol`, `qsort` | below |
| time | `time.h` | date, clock | [10-07](10-07-time.md) |
| errors | `errno.h` | `errno` and its names | [09-15](09-15-errno-and-reporting-errors.md) |
| | `assert.h` | `assert`, `static_assert` | below |
| the language itself | `stddef.h` | `size_t`, `NULL`, `offsetof` | below |
| | `stdbool.h` | `bool`, `true`, `false` | [02-07](02-07-true-false-and-comparing.md) |
| | `stdarg.h` | functions such as `printf`, with any number of arguments | [10-10](10-10-variadic-functions.md) |
| | `stdalign.h`, `stdnoreturn.h`, `iso646.h` | other spellings for keywords and operators | [07-07](07-07-alignment.md) |
| interruptions and jumps | `signal.h`, `setjmp.h` | reacting to a signal, jumping out of nested calls | Part 13 |
| several things at once | `threads.h`, `stdatomic.h` | threads and shared variables | Part 13 |

The third column shows only examples. But the list of *headers* is complete. If a function needs any other header, for example `unistd.h`, it does not belong to standard C. And even some functions in these headers are additions: `strdup` in `string.h` and `setenv` in `stdlib.h` come from POSIX, the standard for systems such as Linux and macOS. They are not worse for that. But you should know it, because a program with them does not run everywhere. (C23 has taken over a few of them, `strdup` for example.)

::: mental-model A public library
The header files are the catalogue cards. On each card, it says what a book is called and how you order it, but the card is not the book. The books themselves are in the store room: that is the finished machine code in the library file `libc`. The linker fetches them.

So `#include <math.h>` gives you the *card* for `sqrt`. If the store room for it is a separate one, you must also name it, with `-lm`.

```flow alt="Your source file and the header go to the compiler, which makes an object file. The object file and the library go to the linker, which makes the program."
your .c file -> compiler
math.h (only the cards) -> compiler
compiler -> object file -> linker -> program
libm (the machine code) -> linker
```

**Where this breaks down:** in a public library, you can take a book off the shelf and look at it. For C, too, the source text exists (glibc is open source), but your computer normally only has the machine code.
:::

::: fun-fact The library came later
In the beginning, C had no input and output at all, and it still has none in the language itself. `printf` is not a keyword. It is a function like yours.

Dennis Ritchie, who developed C, describes in his history of the language how the library came about. Around 1973, the C compiler was carried over to other machines. The language could not live there in isolation, he writes. So Mike Lesk wrote a "portable I/O package": the same functions for input and output on every machine. It was later reworked, and became the *standard I/O* routines. This is the name that is still in your first line: `stdio.h`.

So the library was not planned on a drawing board. It is a collection of what people really needed when their programs moved from one computer to another. This explains why some names are so short, and why some things are found in surprising places.
:::

## Reading a description [Core]

You find `abs` in somebody's program, and want to know exactly what it does. On Linux, the descriptions are already on your computer. In the terminal:

```console match="abs"
$ man 3 abs | head -n 14
abs(3)                      Library Functions Manual                     abs(3)

NAME
       abs,  labs,  llabs,  imaxabs, uabs, ulabs, ullabs, umaxabs - compute the
       absolute value of an integer

LIBRARY
       Standard C library (libc, -lc)

SYNOPSIS
       #include <stdlib.h>

       int abs(int j);
       long labs(long j);
```

(`3` is the section for functions of the library. If the page is missing, `sudo apt install manpages-dev` brings it. You leave `man` with `q`.) On the internet, cppreference.com describes the whole library of C and C++, with a short example for nearly every function. Make sure that you are on the pages for C.

Such pages are dense. You do not need to read everything. Five questions are enough:

1. **Which header?** It is in the first lines, under SYNOPSIS.
2. **What goes in, and what comes out?** The prototype says it. `const char *` means "I only read". A `char *` without `const` means "I write here", and then the next question is: how much?
3. **How does it report an error?** This is under RETURN VALUE. Is there an error at all? Is `errno` set?
4. **What must I not do?** Look for words such as *undefined*, *must not*, *overlap*, *null*.
5. **Where does it belong?** STANDARDS says whether it is C, POSIX, or only GNU.

Here are the answers for three functions that you know:

| | `strtol` | `malloc` | `strcpy` |
|---|---|---|---|
| Header | `stdlib.h` | `stdlib.h` | `string.h` |
| In | a text, a place for the end, the base | a number of bytes | a target, a source |
| Out | the number | an address | the target |
| Error | `end`, and `errno` for too large numbers | `NULL` | none |
| Forbidden | a base such as 1 | using more than you asked for | a target that is too small, overlapping |

The most interesting box is "Error: none" for `strcpy`. A function that cannot report anything wants you to have checked everything beforehand.

::: tip Test one unknown function at a time
When you use a function for the first time, write a program of ten lines that does nothing else. Try the normal case, and then the edges: zero, an empty text, the largest number. This takes three minutes, and it is much shorter than searching for a misunderstanding in a large program.
:::

## assert.h: what must be true [Core]

You have known `assert` since [Small functions and assert](04-04-small-functions-and-assert.md). The header has only two things in it, one for the running time and one for the time of translation:

```c file=checks.c
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static_assert(CHAR_BIT == 8, "this program needs bytes with 8 bits");
static_assert(sizeof(int) >= 4, "int is too small for the calculation below");

/* The average of a list. count must not be 0. */
static int average(const int *list, int count)
{
    long long sum = 0;

    assert(list != NULL && count > 0);
    for (int i = 0; i < count; i++) {
        sum += list[i];
    }
    return (int)(sum / count);
}

int main(void)
{
    const int list[] = {4, 8, 9};

    printf("%d\n", average(list, 3));
    return 0;
}
```

```output for=checks.c
7
```

| | `assert(...)` | `static_assert(..., "text")` |
|---|---|---|
| is checked | each time the program comes by | once, by the compiler |
| may contain | anything | only constants |
| if it is wrong | message, and the program is aborted | the program is not translated |
| costs | a little time, or nothing with `-DNDEBUG` | nothing |

`static_assert` is another spelling of `_Static_assert`, which you know from [Values and constants](04-11-values-and-constants.md). The spelling without the underscore comes from `assert.h`.

Remember the border: `assert` is for mistakes of the *programmer*. Wrong input, a missing file or too little memory are not mistakes in the program. For them, you need an `if` and a proper message.

## limits.h and stdint.h: how large is it? [Core]

The two headers answer the same question from opposite sides. `limits.h` says: "You have an `int`. This is what fits into it, *here*." `stdint.h` says: "You need 32 bits. This is the type for it, *everywhere*."

```c file=sizes.c
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    printf("INT_MAX    %d\n", INT_MAX);
    printf("LONG_MAX   %ld\n", LONG_MAX);
    printf("CHAR_MIN   %d\n", CHAR_MIN);
    printf("INT16_MAX  %d\n", INT16_MAX);
    printf("UINT32_MAX %lu\n", (unsigned long)UINT32_MAX);
    printf("SIZE_MAX   %zu\n", SIZE_MAX);
    return 0;
}
```

```output for=sizes.c
INT_MAX    2147483647
LONG_MAX   9223372036854775807
CHAR_MIN   -128
INT16_MAX  32767
UINT32_MAX 4294967295
SIZE_MAX   18446744073709551615
```

The first three values belong to *this* system. On Windows, `LONG_MAX` is 2147483647, and on many Arm systems, `CHAR_MIN` is 0, because `char` has no sign there. The values for `INT16_MAX` and `UINT32_MAX` are the same everywhere.

`stdint.h` has three families. You nearly always want the first one:

| Family | Example | Promise |
|---|---|---|
| exact | `uint16_t` | exactly 16 bits. Does not exist on very unusual machines |
| at least | `uint_least16_t` | the smallest type with 16 bits or more. Always exists |
| fast | `uint_fast16_t` | a type with 16 bits or more that is quick here |

What do you take when? For counting and calculating in normal programs: `int`. For sizes and indexes in memory: `size_t`. For files, for data sent over a network, and for the hardware of a chip, where each bit has its place: `uint8_t` to `uint64_t`.

::: in-firmware Where the size really matters
On the small AVR chips of the first Arduino boards, an `int` has 16 bits, and on a Cortex-M chip, it has 32. A counter for milliseconds in an `int` overflows on the AVR after 32 seconds. That is why firmware is written nearly entirely with the types from `stdint.h`. The header is even available if there is no operating system and no library: it belongs to the small group of headers that every compiler has to bring along.
:::

```quiz
Q: Which of these checks needs no running program?
- [ ] `assert(count > 0)` :: `count` is only known while the program runs.
- [x] `static_assert(sizeof(long) == 8, "...")` :: Yes. The compiler knows the size.
- [ ] `if (value > INT_MAX)` :: An `if` is always decided at running time.
why: `static_assert` works with constants, and the compiler checks it once.
```

## stdlib.h: the drawer for everything else [Core]

Every kitchen has a drawer for things that fit nowhere else. In C, it is called `stdlib.h`. It has six compartments:

| Compartment | Functions | More about it |
|---|---|---|
| memory | `malloc`, `calloc`, `realloc`, `free`, `aligned_alloc` | [07-02](07-02-dynamic-memory.md) |
| text to number | `strtol`, `strtoul`, `strtod` and relatives; `atoi` | [10-03](10-03-numbers-from-text.md) |
| random numbers | `rand`, `srand` | [10-05](10-05-random-numbers.md) |
| sorting, searching | `qsort`, `bsearch` | [10-06](10-06-sorting-and-searching-with-the-library.md) |
| the program and its surroundings | `exit`, `atexit`, `abort`, `getenv`, `system` | [10-08](10-08-ending-a-program.md), [09-20](09-20-arguments-and-environment.md) |
| whole numbers | `abs`, `labs`, `llabs`, `div`, `ldiv`, `lldiv` | here |

Only the last one is new. `abs` hands back a number without its sign. `div` divides, and gives the result *and* the remainder, in a structure:

```c file=whole.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    div_t time = div(135, 60);

    printf("135 minutes are %d h %d min\n", time.quot, time.rem);
    printf("distance from 3 to 10: %d\n", abs(3 - 10));
    return 0;
}
```

```output for=whole.c
135 minutes are 2 h 15 min
distance from 3 to 10: 7
```

`quot` stands for *quotient*, the result of a division, and `rem` for *remainder*. You could just as well write `135 / 60` and `135 % 60`. That is not slower: with optimisation, the compiler normally makes one single division out of the two. `div` is only convenient if you want to hand back both together.

The letters in front follow a pattern that you will meet everywhere in the library: nothing for `int`, `l` for `long`, `ll` for `long long`. In `math.h`, it is nothing for `double`, `f` for `float` and `l` for `long double`, at the end of the name: `sqrt`, `sqrtf`, `sqrtl`.

`stdlib.h` also has the constants `EXIT_SUCCESS` and `EXIT_FAILURE` for the end of `main`.

## stddef.h: a few basic terms [Core]

The smallest useful header contains no function at all, only names: `size_t`, `ptrdiff_t` (the distance between two pointers), `NULL`, `offsetof`, `max_align_t` (the type with the strictest alignment) and `wchar_t`.

You have rarely included it, and `size_t` still worked. The reason is that `stdio.h`, `stdlib.h` and `string.h` also define `size_t` and `NULL`. If a header file of *your own* needs only `size_t`, then `stddef.h` is the right one: it brings along nothing else.

## Mistakes everyone makes [Core]

::: mistake The right name for the wrong type
```c file=wrong-abs.c broken drop="-Wextra"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    double difference = 19.4 - 20.0;

    printf("%.1f degrees away from the target\n", (double)abs(difference));
    return 0;
}
```

```output for=wrong-abs.c
0.0 degrees away from the target
```

**What you see:** the distance is 0, although it should be 0.6. Without `-Wextra`, the compiler does not say anything.

**Why:** `abs` belongs to `stdlib.h`, and takes an `int`. The value -0.6 is converted into an `int` first, and this cuts off everything after the point.

**Fixed:** `fabs(difference)` from `math.h`.

**How to avoid it:** always translate with `-Wextra`. Then GCC says exactly what is wrong:

```console match="Wabsolute-value"
$ gcc -std=c17 -Wall -Wextra -c wrong-abs.c 2>&1 | grep warning
wrong-abs.c:8:59: warning: using integer absolute value function ‘abs’ when argument is of floating-point type ‘double’ [-Wabsolute-value]
```

And look at the prototype before you use a function for the first time.
:::

::: mistake Forgetting the header
```c file=no-header.c should-fail
#include <stdio.h>

int main(void)
{
    printf("%zu\n", strlen("map"));
    return 0;
}
```

```output for=no-header.c tool=compiler match="implicit declaration of function .strlen."
no-header.c: In function ‘main’:
no-header.c:5:21: error: implicit declaration of function ‘strlen’ [-Wimplicit-function-declaration]
    5 |     printf("%zu\n", strlen("map"));
      |                     ^~~~~~
no-header.c:2:1: note: include ‘<string.h>’ or provide a declaration of ‘strlen’
    1 | #include <stdio.h>
  +++ |+#include <string.h>
    2 |
no-header.c:5:21: warning: incompatible implicit declaration of built-in function ‘strlen’ [-Wbuiltin-declaration-mismatch]
    5 |     printf("%zu\n", strlen("map"));
      |                     ^~~~~~
no-header.c:5:21: note: include ‘<string.h>’ or provide a declaration of ‘strlen’
```

**What you see:** `implicit declaration of function` means "you are using this function, but I have never heard of it". GCC even names the header that is missing. With older versions of GCC (before 14), this is only a warning, and the program may calculate nonsense.

**Why:** the function exists in the library, but its catalogue card is missing. Without a prototype, the compiler knows neither the types of the arguments nor that of the result.

**Fixed:** `#include <string.h>` at the top.

**How to avoid it:** include the right header for each function yourself. Do not rely on another header bringing it along by chance: on the next system, it may not.
:::

Some shorter ones:

- **A function of your own with a name from the library**, such as `round` or `remove`. If you include the header that declares it, the compiler reports an error. Without the header, a function that is not `static` may take the place of the real one in the whole program, and that is undefined behaviour. Choose another name. Names that begin with `str`, `mem`, `is` or `to` and a small letter are also reserved for future functions of the library. `is_empty` with an underscore is fine.
- **`abs(INT_MIN)`.** There is no positive counterpart to the smallest `int`. The behaviour is undefined.
- **`#include "stdio.h"`** with quotes works, but first looks in your own folder. For the library, use `< >`.
- **Trusting an example from the internet that includes `conio.h`, `windows.h` or `bits/stdc++.h`.** These do not belong to standard C.

::: wondering
**Does each `#include` make my program larger?** No. A header contains nearly only declarations, and they create no machine code. With normal, dynamic linking, the functions themselves are not even in your program, but in the shared library.

**Why do I need `-lm` for `math.h`, but nothing for the others?** For historical reasons, the functions for mathematics are in a library of their own, `libm`. All others are in `libc`, which GCC always adds. The standard knows nothing of this, and some systems do without the separation.

**Should I use a library function even if my own would be three lines long?** Mostly yes. Whoever reads `strlen` knows at once what happens. With your own version, they have to check it. The exception is a function whose behaviour does not fit, and you will meet some of these in this part.
:::

## What C23 adds [Deeper]

C23 has two more headers. `stdbit.h` counts and searches bits, and `stdckdint.h` calculates with a check for overflow. At the same time, some headers have become unnecessary, because `bool`, `true`, `false`, `alignas` and `static_assert` are now keywords. The old headers are still there, so that existing programs work. You will find the details in Part 13.

You can ask the compiler whether a header exists. In C23, `__has_include` is standard, and GCC knows it in all modes:

```c file=has.c
#include <stdio.h>

int main(void)
{
#if __has_include(<stdckdint.h>)
    printf("stdckdint.h is there\n");
#else
    printf("stdckdint.h is missing\n");
#endif
    return 0;
}
```

```output for=has.c
stdckdint.h is there
```

## Without an operating system [Deeper]

The standard knows two kinds of surroundings. In a **hosted** one, such as your PC, the whole library exists. In a **freestanding** one, for example on a chip without an operating system, a C17 compiler only has to bring these headers along: `float.h`, `iso646.h`, `limits.h`, `stdalign.h`, `stdarg.h`, `stdbool.h`, `stddef.h`, `stdint.h` and `stdnoreturn.h`.

Look at what they have in common: not one of them needs a function that has to be linked. They are only types, constants and macros. Everything else, even `memcpy`, comes from a library that somebody has to supply. In practice, firmware projects mostly use a small library such as newlib. More about it in Part 16.

## The exact rules [Expert]

- Standard headers may be included in any order and as often as you like. The only exception is `assert.h`: its effect depends on whether `NDEBUG` is defined at the moment of the `#include`, and it may change from one time to the next.
- Every function of the library may *also* exist as a macro. The macro must calculate each argument exactly once, except where the description says otherwise (`getc` and `putc`, for example). If you want the function for sure, put the name in brackets: `(toupper)(c)`, or write `#undef toupper`.
- Names that begin with an underscore and a capital letter, or with two underscores, are always reserved. Other names with an underscore at the beginning are reserved outside of functions. So `_count` is allowed as a local variable, but not as a function or a global variable.
- If you call a function of the library with an invalid value, such as a null pointer or an address outside of an object, the behaviour is undefined, unless its description expressly allows it. This holds even if the size is 0: `memcpy(NULL, NULL, 0)` is undefined in C17. (The next version of the standard after C23 is meant to allow this case.)
- `errno` may be changed by any function of the library, also by a successful one, unless its description says otherwise.

## Exercises [Core]

Save your answers in `my-work/10-01/`, and check them from there with
`python3 ../../tools/try.py 10-01 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    div_t a = div(200, 60);
    div_t b = div(a.rem, 7);

    printf("%d %d\n", a.quot, a.rem);
    printf("%d %d\n", b.quot, b.rem);
    printf("%d\n", abs(b.rem - a.rem));
    return 0;
}
```

```output for=ex1-start.c predict
3 20
2 6
14
```

Save it as `ex1.c`. Change it so that it splits 3725 seconds into hours, minutes and seconds, with two calls of `div`:

```
1 h 2 min 5 s
```

::: hint
First divide by 3600. What is left over goes into the second division.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    div_t hours = div(3725, 3600);
    div_t minutes = div(hours.rem, 60);

    printf("%d h %d min %d s\n", hours.quot, minutes.quot, minutes.rem);
    return 0;
}
```

```output for=ex1.c
1 h 2 min 5 s
```
:::
:::

::: exercise 2 Complete the safe addition
`add` should add two `int`s. If the result does not fit, it stops at the limit: `INT_MAX` or `INT_MIN`. (This is called *saturating*.) Find the right constants, and never let the addition itself overflow. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static_assert(sizeof(int) == 4, "the tests below are for 32 bits");

/* a + b, but never beyond the limits of int. */
static int add(int a, int b)
{
    /* your code here: the two cases in which it does not fit */
    return a + b;
}

int main(void)
{
    assert(add(2, 3) == 5);
    assert(add(INT_MAX, 0) == INT_MAX);
    assert(add(INT_MAX, 1) == INT_MAX);
    assert(add(INT_MAX - 5, 100) == INT_MAX);
    assert(add(INT_MIN, -1) == INT_MIN);
    assert(add(INT_MIN, INT_MIN) == INT_MIN);
    assert(add(INT_MIN, INT_MAX) == -1);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Only if `b` is positive can the sum become too large. Then the question is: is `a` larger than `INT_MAX - b`?
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static_assert(sizeof(int) == 4, "the tests below are for 32 bits");

/* a + b, but never beyond the limits of int. */
static int add(int a, int b)
{
    if (b > 0 && a > INT_MAX - b) {
        return INT_MAX;
    }
    if (b < 0 && a < INT_MIN - b) {
        return INT_MIN;
    }
    return a + b;
}

int main(void)
{
    assert(add(2, 3) == 5);
    assert(add(INT_MAX, 0) == INT_MAX);
    assert(add(INT_MAX, 1) == INT_MAX);
    assert(add(INT_MAX - 5, 100) == INT_MAX);
    assert(add(INT_MIN, -1) == INT_MIN);
    assert(add(INT_MIN, INT_MIN) == INT_MIN);
    assert(add(INT_MIN, INT_MAX) == -1);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the catalogue cards
This program should print the length of a word, the distance between two temperatures, and whether a letter is a capital one. There are three mistakes that have to do with headers. In addition, one function is written by hand although the library has it: use the finished one. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <math.h>

static int isupper(int c)
{
    return c >= 'A' && c <= 'Z';
}

int main(void)
{
    const char *word = "Header";
    double inside = 20.5;
    double outside = 23.0;

    printf("%zu letters\n", strlen(word));
    printf("%.1f degrees\n", (double)abs(inside - outside));
    printf("capital letter: %s\n", isupper((unsigned char)word[0]) != 0 ? "yes" : "no");
    return EXIT_SUCCESS;
}
```

The output should be:

```
6 letters
2.5 degrees
capital letter: yes
```

::: hint
Two headers are missing completely. For which names?
:::

::: hint
One function takes the wrong type. And which header has a finished `isupper`? If you include it, your own version must go.
:::

::: solution
```c file=ex3.c flags="-lm"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *word = "Header";
    double inside = 20.5;
    double outside = 23.0;

    printf("%zu letters\n", strlen(word));
    printf("%.1f degrees\n", fabs(inside - outside));
    printf("capital letter: %s\n", isupper((unsigned char)word[0]) != 0 ? "yes" : "no");
    return EXIT_SUCCESS;
}
```

```output for=ex3.c
6 letters
2.5 degrees
capital letter: yes
```

The three: no `string.h` for `strlen`, no `stdlib.h` for `EXIT_SUCCESS` and `abs`, and `abs` in place of `fabs`. The hand-made `isupper` was allowed, as long as `ctype.h` was not included. But it is one more function that somebody has to check.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, a program that shows how many bits and which limits some types have on your computer. Use `sizeof`, `CHAR_BIT` and the constants from `limits.h` and `stdint.h`. Do not write any limit as a number.

```
char       8 bits, up to 127
short     16 bits, up to 32767
int       32 bits, up to 2147483647
int64_t   64 bits, up to 9223372036854775807
```

- One function `print_type(const char *name, size_t bytes, long long largest)` prints one line. The name is 8 characters wide, and the number of bits 3.
- At the top, a `static_assert` makes sure that `long long` has at least 64 bits.

::: hint
`%-8s` puts a text to the left in 8 places. For a `size_t`, there is `%zu`, so `%3zu`.
:::

::: hint
All four limits fit into a `long long`. The constant for the last one is `INT64_MAX`.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static_assert(sizeof(long long) * CHAR_BIT >= 64, "long long is too small");

static void print_type(const char *name, size_t bytes, long long largest)
{
    printf("%-8s %3zu bits, up to %lld\n", name, bytes * CHAR_BIT, largest);
}

int main(void)
{
    print_type("char", sizeof(char), CHAR_MAX);
    print_type("short", sizeof(short), SHRT_MAX);
    print_type("int", sizeof(int), INT_MAX);
    print_type("int64_t", sizeof(int64_t), INT64_MAX);
    return 0;
}
```

```output for=ex4.c
char       8 bits, up to 127
short     16 bits, up to 32767
int       32 bits, up to 2147483647
int64_t   64 bits, up to 9223372036854775807
```
:::
:::

::: challenge 5 Which headers do I need?
Write `ex5.c`, a program that gets names from the library as arguments, and prints the `#include` lines for them:

```
./ex5 strlen printf memcpy malloc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
```

- Put the names into a table. These are enough: `printf`, `fopen`, `strlen`, `memcpy`, `malloc`, `exit`, `isdigit`, `sqrt`, `INT_MAX`, `uint8_t`, `size_t` (take `stddef.h`), `assert`.
- Each header is printed only once, in alphabetical order.
- For an unknown name, print `unknown: ` and the name on `stderr`. The others are still printed, but the program returns 1.
- Without an argument, print exactly `Usage: headers NAME...` on `stderr`, and return 2.

::: hint
Make two tables: one of the headers in alphabetical order, and one of the names, each with the *number* of its header. An enum gives the headers names.
:::

::: hint
Then you need no sorting and no search for duplicates: an array `bool needed[HEADERS]` is enough.
:::

::: solution
```c file=ex5.c args="strlen printf memcpy malloc"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* In alphabetical order: they are printed like this. */
enum header { ASSERT, CTYPE, LIMITS, MATH, STDDEF, STDINT, STDIO, STDLIB, STRING, HEADERS };

static const char *const header_names[HEADERS] = {
    [ASSERT] = "assert.h", [CTYPE] = "ctype.h", [LIMITS] = "limits.h",
    [MATH] = "math.h", [STDDEF] = "stddef.h", [STDINT] = "stdint.h",
    [STDIO] = "stdio.h", [STDLIB] = "stdlib.h", [STRING] = "string.h"
};

static const struct {
    const char *name;
    enum header header;
} entries[] = {
    {"printf", STDIO}, {"fopen", STDIO}, {"strlen", STRING}, {"memcpy", STRING},
    {"malloc", STDLIB}, {"exit", STDLIB}, {"isdigit", CTYPE}, {"sqrt", MATH},
    {"INT_MAX", LIMITS}, {"uint8_t", STDINT}, {"size_t", STDDEF}, {"assert", ASSERT}
};

enum { ENTRIES = sizeof entries / sizeof entries[0] };

static bool find_header(const char *name, enum header *header)
{
    for (int i = 0; i < ENTRIES; i++) {
        if (strcmp(entries[i].name, name) == 0) {
            *header = entries[i].header;
            return true;
        }
    }
    return false;
}

int main(int argc, char *argv[])
{
    bool needed[HEADERS] = {false};
    int result = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: headers NAME...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        enum header header = ASSERT;

        if (find_header(argv[i], &header)) {
            needed[header] = true;
        } else {
            fprintf(stderr, "unknown: %s\n", argv[i]);
            result = 1;
        }
    }
    for (int i = 0; i < HEADERS; i++) {
        if (needed[i]) {
            printf("#include <%s>\n", header_names[i]);
        }
    }
    return result;
}
```

```output for=ex5.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
```

```output for=ex5.c args="sqrt strdup assert" exit=1
unknown: strdup
#include <assert.h>
#include <math.h>
```

```output for=ex5.c args="" exit=2
Usage: headers NAME...
```
:::
:::

## Quiz [Core]

```quiz
Q: What does `#include <math.h>` do?
- [ ] It adds the machine code of `sqrt` to the program :: That is the task of the linker.
- [ ] It installs the library :: It is already there, or it is missing.
- [x] It tells the compiler which functions exist and which types they have :: Yes. Only the declarations.
why: The header is the catalogue card, and not the book.

Q: `abs(-0.6)` gives 0. Why?
- [x] `abs` takes an `int`, and the conversion cuts off the part after the point :: Yes. For `double`, there is `fabs`.
- [ ] `abs` rounds to the next whole number :: Rounding would give 1.
- [ ] A negative number is not allowed :: That is exactly what the function is for.
why: Look at the prototype: `int abs(int)`.

Q: For which check is `assert` right?
- [ ] The user has typed a letter in place of a number :: That is normal, and needs a message.
- [x] A function of your own gets a length of 0, although its comment forbids it :: Yes. A mistake in the program.
- [ ] `fopen` hands back `NULL` :: That can happen in every correct program.
why: `assert` finds mistakes of the programmer, and may be switched off in the finished program.

Q: You write a file format. Which type do you take for a counter with 32 bits?
- [ ] `long`, because it has 32 bits :: On Linux with 64 bits, it has 64.
- [ ] `int`, because it always has 32 bits :: On small chips, it has 16.
- [x] `uint32_t` from `stdint.h` :: Yes. The size is part of the promise.
why: What travels needs fixed sizes.

Q: `man` says for a function: "RETURN VALUE: none. Overlapping areas: undefined." What does it mean for you?
- [x] You must make sure yourself, before the call, that the areas do not overlap :: Yes.
- [ ] The function checks it and does nothing in this case :: It says nothing about a check.
- [ ] You ask `errno` afterwards :: Nothing is said about `errno` either.
why: What the function does not report, you have to check beforehand.
```

## Summary [Core]

::: summary
- The library of C17 has 29 headers. You need to know what kinds of things exist, and where to look them up.
- A header contains declarations. The machine code comes from the library, through the linker.
- For an unknown function, ask five things: header, in and out, errors, what is forbidden, which standard.
- `assert` for mistakes in the program, `static_assert` for assumptions about types, `if` for everything that can go wrong in normal use.
- `limits.h` tells the limits of the types on this computer. `stdint.h` has types with the same size everywhere.
- `stdlib.h` is the drawer for memory, conversion, random numbers, sorting, the end of the program and whole numbers.

| To do this | Write this |
|---|---|
| read a description | `man 3 strtol` |
| check at translation time | `static_assert(CHAR_BIT == 8, "text");` |
| largest `int`, largest size | `INT_MAX`, `SIZE_MAX` |
| without a sign | `abs(i)`, `labs(l)`, `fabs(d)` |
| result and remainder | `div_t r = div(a, b);` then `r.quot`, `r.rem` |
| end of `main` | `return EXIT_SUCCESS;` or `EXIT_FAILURE` |
:::

With this map, you can go on a journey. The next stop is the two headers that you use most with text: `ctype.h`, this time in full, and a few functions from `string.h` that do half the work of taking a line apart.
