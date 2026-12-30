# Map of the library

This small program does its work with four functions, and you did not have to write a single one of them:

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

`toupper` makes a capital letter, `strlen` counts the letters, `abs` removes the sign, and `printf` prints. They are finished functions from the standard library. In this book, you have sometimes written such a function yourself, for example your own `strlen`, in order to understand how it works. From now on, take the finished ones. Millions of programs use them, so mistakes in them have been found long ago.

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
| | `locale.h` | how numbers and dates are written in different countries | [10-09](10-09-locale-and-wide-text.md) |
| numbers | `math.h` | `sqrt`, `sin`, `round` | [10-04](10-04-math.md) |
| | `limits.h`, `float.h` | the limits of the types | below, [04-14](04-14-strange-floating-point-values.md) |
| | `stdint.h`, `inttypes.h` | types with a fixed size, and how to print them | below, [10-03](10-03-numbers-from-text.md) |
| | `complex.h`, `tgmath.h`, `fenv.h` | special calculations that you rarely need | [10-11](10-11-rare-numeric-headers.md) |
| memory, and the program itself | `stdlib.h` | `malloc`, `exit`, `strtol`, `qsort` | below |
| time | `time.h` | date, clock | [10-07](10-07-time.md) |
| errors | `errno.h` | `errno` and its names | [09-15](09-15-errno-and-reporting-errors.md) |
| | `assert.h` | `assert`, `static_assert` | below |
| the language itself | `stddef.h` | `size_t`, `NULL`, `offsetof` | below |
| | `stdbool.h` | `bool`, `true`, `false` | [02-07](02-07-true-false-and-comparing.md) |
| | `stdarg.h` | functions such as `printf`, with any number of arguments | [10-10](10-10-variadic-functions.md) |
| | `stdalign.h`, `stdnoreturn.h`, `iso646.h` | friendlier spellings for some keywords, such as `alignas` | [07-07](07-07-alignment.md) |
| interruptions and jumps | `signal.h`, `setjmp.h` | reacting when somebody presses Ctrl+C, for example | Part 13 |
| several things at once | `threads.h`, `stdatomic.h` | parts of a program that run at the same time | Part 13 |

The third column shows only examples. But the list of *headers* is complete. If a function needs any other header, for example `unistd.h`, it does not belong to standard C. And even in these headers, your computer offers some functions that are *not* in the C standard. Two examples are `strdup` in `string.h` and `setenv` in `stdlib.h`. They come from POSIX, the standard for systems such as Linux and macOS. You may use them. But a program that uses them does not run on every system. (C23 has added a few of them to the C standard, for example `strdup`.)

::: mental-model A public library
In an old public library, the books are in a store room that you cannot enter. At the front desk, there is a box with small cards. On each card, you read the title of a book, and how to order it. This box is the catalogue. A card is not the book.

The header files are such cards. In `string.h`, you read that there is a function `strlen`, what it takes, and what it hands back. But the function itself, its finished machine code, is not there. It is in the store room: in a library file with the name `libc`. The linker makes the connection between your program and this file.

The functions for mathematics are in a store room of their own, a file with the name `libm`. So `#include <math.h>` gives you the *card* for `sqrt`, and with `-lm`, you tell the linker about the second store room.

```flow alt="Your source file and the header go to the compiler, which makes an object file. The object file and the library go to the linker, which makes the program."
Your `.c` file -> The compiler -> An object file -> The linker -> The program
`math.h`: only the cards, the prototypes -> The compiler
`libc` and `libm`: the machine code -> The linker
```

**Where this breaks down:** in a public library, you can take a book off the shelf and look at it. For C, too, the source text exists (glibc is open source), but your computer normally only has the machine code.
:::

::: fun-fact The library came later
In the beginning, C had no input and output at all, and it still has none in the language itself. `printf` is not a keyword. It is a function like yours.

Dennis Ritchie, who developed C, tells in his history of the language how the library came about. At first, C ran only on one kind of computer, with the operating system Unix. A program that wanted to print something asked Unix directly.

Around 1973, Ritchie's colleagues made C compilers for other computers as well, which did not have Unix. Now there was a problem: a program could be compiled there, but it could not print anything, because there was no Unix that it could ask. So Mike Lesk, a colleague, wrote a collection of functions for input and output that a program could call in the same way on every computer. Inside, they were different for each computer. It was later improved, and was then called the *standard input/output* functions. This name is still in the first line of your programs: `stdio.h`.

So the library was not designed as a whole, on one day, by one person. It grew. People added what they needed for their own programs. That is why it is not always tidy. For example, `stdlib.h` contains functions for memory, for random numbers, for sorting and for ending a program, all in one header.
:::

## Reading a description [Core]

You find `abs` in somebody's program, and want to know exactly what it does. On Linux, the descriptions are already on your computer. The command `man 3 abs` shows the one for `abs`. (The `3` stands for the chapter about functions of the library.) The page is long. Here, `| head -n 14` lets only the first 14 lines through. Leave it out to see the whole page:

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

The page describes several related functions together. `labs` is the version for `long`, for example. You move through it with the arrow keys, and leave it with `q`. If the page is missing on your computer, install it with `sudo apt install manpages-dev`.

On the internet, cppreference.com describes the whole library of C and C++, with a short example for nearly every function. Make sure that you are on the pages for C.

Such pages are dense. You do not need to read everything. Five questions are enough:

1. **Which header?** It is in the first lines, under SYNOPSIS.
2. **What goes in, and what comes out?** The prototype says it. `const char *` means "I only read". A `char *` without `const` means "I write here", and then the next question is: how much?
3. **How does it report an error?** Further down on the page, there is a part with the title RETURN VALUE. Is there an error at all? Is `errno` set?
4. **What must I not do?** Look for words such as *undefined*, *must not*, *overlap*, *null*.
5. **Where does it belong?** The part with the title STANDARDS says whether the function is in the C standard, only in POSIX, or only in glibc (then it says GNU).

Here are the answers for three functions that you know:

| | `strtol` | `malloc` | `strcpy` |
|---|---|---|---|
| Header | `stdlib.h` | `stdlib.h` | `string.h` |
| In | a text, a place for the end, the base | a number of bytes | a target, a source |
| Out | the number | an address | the target |
| Error | no number: `end` is the start of the text. Too large: `errno` | `NULL` | none |
| Forbidden | a base other than 0 or 2 to 36 | writing behind the end of the memory that you get | a target that is too small, or that overlaps with the source |

The most interesting box is "Error: none" for `strcpy`. A function that cannot report anything wants you to have checked everything beforehand.

::: tip Test one unknown function at a time
When you use a function for the first time, write a program of ten lines that does nothing else. Try the normal case, and then the edges: zero, an empty text, the largest number. This takes three minutes, and it is much shorter than searching for a misunderstanding in a large program.
:::

## assert.h: what must be true [Core]

You have known `assert` since [Small functions and assert](04-04-small-functions-and-assert.md). The header has only two things in it. `assert` checks something while the program is running. `static_assert` checks something while the program is being compiled:

```c file=checks.c
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static_assert(CHAR_BIT == 8, "this program needs bytes with 8 bits");
static_assert(sizeof(long long) > sizeof(int), "the sum below could overflow");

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
| is checked | each time the program reaches this line | once, by the compiler |
| may contain | anything | only constants |
| if it is wrong | a message, and the program ends | an error message, and no program is made |
| costs | a little time, or nothing with `-DNDEBUG` | nothing |

`static_assert` is another spelling of `_Static_assert`, which you know from [Values and constants](04-11-values-and-constants.md). The spelling without the underscore comes from `assert.h`.

Remember the border: `assert` is for mistakes of the *programmer*. Wrong input, a missing file or too little memory are not mistakes in the program. For them, you need an `if` and a proper message.

## limits.h and stdint.h: how large is it? [Core]

Both headers are about the sizes of types, but they help with different questions:

- You have an `int`, and want to know: what is the largest number that fits into it on this computer? The answer is in `limits.h`: `INT_MAX`.
- You need a type with exactly 32 bits, and want to know: what is it called? The answer is in `stdint.h`: `int32_t`. This name is right on every computer.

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

(`UINT32_MAX` can have different types on different computers. So the program converts it to `unsigned long`, and `%lu` always fits.)

The first three values belong to *this* system. On Windows, `LONG_MAX` is 2147483647, and on many Arm systems, `CHAR_MIN` is 0, because `char` has no sign there. The values for `INT16_MAX` and `UINT32_MAX` are the same everywhere.

`stdint.h` has three families. You nearly always want the first one:

| Family | Example | Promise |
|---|---|---|
| exact | `uint16_t` | exactly 16 bits. Does not exist on very unusual machines |
| at least | `uint_least16_t` | the smallest type with 16 bits or more. Always exists |
| fast | `uint_fast16_t` | a type with 16 bits or more that is quick here |

What do you take when? For counting and calculating in normal programs: `int`. For sizes and indexes in memory: `size_t`. For files, for data sent over a network, and for the hardware of a chip, where each bit has its place: `uint8_t` to `uint64_t`.

::: in-firmware Where the size really matters
On the small AVR chips of the first Arduino boards, an `int` has 16 bits, and on a Cortex-M chip, it has 32. Suppose a program counts milliseconds in an `int`. The largest `int` with 16 bits is 32767. So on the AVR, the counter overflows after 32767 milliseconds, that is about 33 seconds. On the Cortex-M, the same program runs for 24 days without this problem.

That is why firmware is written nearly entirely with the types from `stdint.h`. With `uint32_t`, the counter behaves in the same way on both chips.
:::

```quiz
Q: Which of these checks needs no running program?
- [ ] `assert(count > 0)` :: `count` is only known while the program runs.
- [x] `static_assert(sizeof(long) == 8, "...")` :: Yes. The compiler knows the size.
- [ ] `if (count == 0)` :: This is also decided only while the program runs.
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

You have already used some of these functions. The others have chapters of their own, so only the last compartment is explained here. `abs` hands back a number without its sign. `div` divides, and gives the result *and* the remainder, in a structure:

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

`quot` stands for *quotient*, the result of a division, and `rem` for *remainder*. You could just as well write `135 / 60` and `135 % 60`. Two calculations are not slower than one call of `div`: with `-O2`, the compiler notices that both belong to the same division, and normally divides only once. `div` is convenient if a function should hand back both numbers together.

Many functions exist in several versions, for different types. You recognise the type by a letter in the name. But there are two different systems, and this is confusing at first:

| | Where is the letter? | Versions |
|---|---|---|
| whole numbers, `stdlib.h` | in front of the name | `abs` for `int`, `labs` for `long`, `llabs` for `long long` |
| numbers with a point, `math.h` | at the end of the name | `sqrt` for `double`, `sqrtf` for `float`, `sqrtl` for `long double` |

And one name is an exception that you should simply remember. To remove the sign of a `double`, the function is called `fabs`. The `f` in front stands for *floating point*. So `abs` is only for `int`.

`stdlib.h` also has the constants `EXIT_SUCCESS` and `EXIT_FAILURE` for the end of `main`.

## stddef.h: a few basic terms [Core]

The smallest useful header contains no function at all, only names: `size_t`, `ptrdiff_t` (the distance between two pointers), `NULL`, `offsetof`, `max_align_t` (from the chapter about [Alignment](07-07-alignment.md)) and `wchar_t` (from the one about [Wide characters](06-15-wide-characters.md)).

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

**How to avoid it:** always translate with `-Wextra`. Then GCC says exactly what is wrong. (The end of the command, `2>&1 | grep warning`, only shortens the output: it shows only the lines with the word `warning`.)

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

**What you see:** `implicit declaration of function` means "you are using this function, but I have never heard of it". GCC even names the header that is missing. (The lines with `+++` and `+#include` show what you should add to your file. You can ignore the message about the "built-in function": it is a consequence of the same mistake.) With older versions of GCC (before 14), this is only a warning, and the program may calculate nonsense.

**Why:** the function exists in the library, but its catalogue card is missing. Without a prototype, the compiler knows neither the types of the arguments nor that of the result.

**Fixed:** `#include <string.h>` at the top.

**How to avoid it:** include the right header for each function yourself. Do not rely on another header bringing it along by chance: on the next system, it may not.
:::

Some shorter ones:

- **A function of your own with a name from the library**, such as `round` or `remove`. If you include the header that declares it, the compiler reports an error. If you do not include it, there may be no message at all, and this is worse. Your program then contains two functions with the name `remove`. If a function of the library itself wants to call `remove`, it may get *yours*. The behaviour is undefined. So choose another name, such as `remove_entry`.
- **A name that the library might need later.** The standard keeps some beginnings free for future functions: `str`, `mem`, `is` and `to`, if a small letter follows. So do not call a function `isempty` or `total`, for example. `is_empty` is fine, because an underscore follows. (This is for functions. A local variable `total` is no problem.)
- **`abs(INT_MIN)`.** There is no positive counterpart to the smallest `int`. The behaviour is undefined.
- **`#include "stdio.h"`** with quotes works, but first looks in your own folder. For the library, use `< >`.
- **Trusting an example from the internet that includes `conio.h` or `windows.h`.** They exist only on Windows.

::: wondering
**Does each `#include` make my program larger?** No. A header contains nearly only declarations, and they create no machine code. And the functions? On Linux, the program normally only contains a note: "I need `strlen` from `libc`". The function itself stays in the library file, and is connected when the program starts, as you know from [Loading a program](09-05-loading-a-program.md).

**Why do I need `-lm` for `math.h`, but nothing for the others?** For historical reasons, the functions for mathematics are in a library of their own, `libm`. All others are in `libc`, which GCC always adds. On some other systems, both are in one file, and `-lm` is not necessary.

**Should I use a library function even if my own would be three lines long?** Mostly yes. Whoever reads `strlen` knows at once what happens. With your own version, they have to check it. The exception is a function whose behaviour does not fit, and you will meet some of these in this part.
:::

## What C23 adds [Deeper]

C23 has two more headers. `stdbit.h` counts and searches bits, and `stdckdint.h` calculates with a check for overflow. At the same time, some headers have become unnecessary, because `bool`, `true`, `false`, `alignas` and `static_assert` are now keywords. The old headers are still there, so that existing programs work. You will find the details in Part 13.

You can ask the compiler whether a header exists. `__has_include` belongs to the standard since C23. GCC also understands it with `-std=c17`, as here. (The header `stdckdint.h` has been there since GCC 14.)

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

- Standard headers may be included in any order and as often as you like. The only exception is `assert.h`: you may include it several times in one file. Each time, it looks again whether `NDEBUG` is defined at this place, and switches `assert` on or off from there on.
- A header may define a function of the library *in addition* as a macro, for more speed. Normally, you do not notice it, because the macro must calculate each argument exactly once. (There are exceptions such as `getc` and `putc`. Their descriptions say so.) If you want to be sure that the real function is called, write `(toupper)(c)`. A macro with parameters is replaced only if the bracket follows directly behind its name. Here, there is a `)` in between.
- Names such as `_Name` (an underscore and a capital letter) and `__name` (two underscores) belong to the compiler and the library. Never use them. A name such as `_name` (an underscore and a small letter) is allowed for a local variable, but not for a function or a global variable. The simplest rule: do not begin any name with an underscore.
- If you call a function of the library with an invalid value, such as a null pointer or an address outside of an object, the behaviour is undefined, unless its description expressly allows it. This holds even if the size is 0: `memcpy(NULL, NULL, 0)` is undefined in C17. (The next version of the standard after C23 is meant to allow this case.)
- `errno` may be changed by any function of the library, also by a successful one, unless its description says otherwise. So if you need its value, copy it into a variable at once, before you call anything else, even `printf`.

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
If `b` is positive, the sum can become too large. Then the question is: is `a` larger than `INT_MAX - b`? If `b` is negative, the sum can become too small. The question for this case is the mirror image, with `INT_MIN`.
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
This program should print the length of a word, the distance between two temperatures, and whether a letter is a capital one. It does not compile: some headers are missing, and one function has the wrong type. In addition, `isupper` is written by hand, although the library has it: use the finished one. Save it as `ex3.c`.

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
Go through the program, and look for each name that is not from `stdio.h`: `strlen`, `abs`, `EXIT_SUCCESS`, `isupper`. In which header is it?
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

What was wrong: there was no `string.h` for `strlen`, and no `stdlib.h` for `EXIT_SUCCESS` and `abs`. And `abs` is for `int`, so the 2.5 would have become 2. The hand-made `isupper` was replaced by the one from `ctype.h`. It is one function less that somebody has to check.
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
- Without an argument, print exactly `Usage: headers NAME...` on `stderr`, and return 2. (`headers` is what the finished tool would be called.)

::: hint
Make two arrays. The first contains the names of the headers, in alphabetical order. The second contains one structure for each name: the name itself, and at which index of the first array its header stands. So that you do not have to write numbers, give these indexes names with an `enum`: `ASSERT`, `CTYPE` and so on.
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
| check while compiling | `static_assert(CHAR_BIT == 8, "text");` |
| largest `int`, largest size | `INT_MAX`, `SIZE_MAX` |
| without a sign | `abs(i)`, `labs(l)`, `fabs(d)` |
| result and remainder | `div_t r = div(a, b);` then `r.quot`, `r.rem` |
| end of `main` | `return EXIT_SUCCESS;` or `EXIT_FAILURE` |
:::

With this map, you can go on a journey. The next stop is the two headers that you use most with text: `ctype.h`, this time in full, and a few functions from `string.h` that do half the work of taking a line apart.
