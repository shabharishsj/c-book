# Conditional compilation

Three lines of this program are nonsense. It is compiled without a single complaint:

```c file=nonsense.c
#include <stdio.h>

int main(void)
{
    printf("Everything is fine.\n");
#if 0
    This is not C at all.
    printf("42 is " + half of 84);
    }}}}
#endif
    return 0;
}
```

```output for=nonsense.c
Everything is fine.
```

The compiler has never seen these three lines. The preprocessor has cut them out, before the actual work began. They have not been skipped *while running*, as with `if (0)`. They are simply *not there*, neither for the compiler nor in the finished program.

`#if` works like a pair of scissors. With it, one source text can become many different programs: one for Linux and one for Windows, one with checks and one without, one for the large device and one for the small one.

::: goals
- Leave out parts of a program while translating, and choose between variants
- Ask the compiler where and with what the program is being translated
- Know what `-std=c17` hides, and how to get it back
- Keep `#if` under control, before it takes over the program
:::

## Cutting out and choosing [Core]

| Directive | Meaning |
|---|---|
| `#if expression` | keep what follows, up to the next `#elif`, `#else` or `#endif`, if the expression is not 0 |
| `#ifdef NAME` | ... if there is a macro `NAME`, no matter with which content |
| `#ifndef NAME` | ... if there is none |
| `#elif expression` | otherwise, if ... |
| `#else` | otherwise |
| `#endif` | end. Each `#if`, `#ifdef` and `#ifndef` needs one. |

In the expression of `#if`, only whole numbers, operators and macros are allowed, and also `defined(NAME)`, which is 1 or 0. The preprocessor does not know any C. It does not understand `sizeof`, and reports an error. And it does not know your variables and `enum` constants. Every name that is not a macro simply counts as **0**, without any message!

The most common use is a **switch**. This program prints additional information, but only if one wants it:

```c file=debug.c
#include <stdio.h>

#ifdef DEBUG
#define TRACE(...) printf(__VA_ARGS__)
#else
#define TRACE(...) ((void)0)
#endif

static int sum_to(int n)
{
    int sum = 0;

    for (int i = 1; i <= n; i++) {
        sum += i;
        TRACE("  i %d, sum %d\n", i, sum);
    }
    return sum;
}

int main(void)
{
    printf("%d\n", sum_to(3));
    return 0;
}
```

```output for=debug.c
6
```

```console
$ gcc -std=c17 debug.c -o debug && ./debug
6
$ gcc -std=c17 -DDEBUG debug.c -o debug && ./debug
  i 1, sum 1
  i 2, sum 3
  i 3, sum 6
6
```

**`-DNAME`** on the command line works like `#define NAME 1` in the first line, and `-DNAME=5` like `#define NAME 5`. So one needs to change nothing in the source text. Without the option, `TRACE` becomes `((void)0)`, an expression that does nothing. In the finished program, there is no trace of it left, not even the texts. (With `#ifdef`, only the *existence* of `DEBUG` counts. Even `-DDEBUG=0` would switch it on here. Rule 3 below shows a better form.)

`assert` works in exactly this way, with the switch `NDEBUG`.

::: mental-model A coat with a pattern for two
A dressmaker's pattern often has several lines on the same paper: a solid one for the long coat, and a dashed one for the short one. You decide *before cutting*. After that, there is only one coat. Nobody can see from it that there was another possibility.

An `if` in the program is different: this is a coat with a zip, which you can shorten every day anew. But you also carry the zip and the lower part around with you every day.

**Where this breaks down:** on a paper pattern, one always sees both lines. With `#if`, the compiler only sees one. If there is a mistake in the other one, nobody notices it until somebody cuts it out one day.
:::

## Where am I, and who is translating? [Core]

Every compiler defines a few macros by itself. With them, a program can find out for what it is being translated:

```c file=where.c
#include <stdio.h>

int main(void)
{
#if defined(_WIN32)
    printf("Windows\n");
#elif defined(__APPLE__)
    printf("macOS\n");
#elif defined(__linux__)
    printf("Linux\n");
#else
    printf("something else\n");
#endif

    printf("C standard: %ld\n", __STDC_VERSION__);
#ifdef __GNUC__
    printf("a compiler that understands the extensions of GCC\n");
#endif
    return 0;
}
```

```output for=where.c
Linux
C standard: 201710
a compiler that understands the extensions of GCC
```

The most important ones:

| Macro | Meaning |
|---|---|
| `__STDC_VERSION__` | the C standard: `201112L` (C11), `201710L` (C17), `202311L` (C23) |
| `__linux__`, `_WIN32`, `__APPLE__` | the operating system |
| `__x86_64__`, `__aarch64__`, `__arm__` | the processor |
| `__GNUC__`, `__clang__`, `_MSC_VER` | the compiler (Clang also defines `__GNUC__`) |
| `__FILE__`, `__LINE__`, `__DATE__`, `__TIME__` | place and time of the translation |
| `__SIZEOF_POINTER__`, `__BYTE_ORDER__` | properties of the target (GCC and Clang) |

GCC knows hundreds of them. `echo | gcc -std=c17 -dM -E -` prints them all. (`-dM` prints the macros in place of the text, and the single `-` means "read from the keyboard or the pipe". `echo |` delivers an empty program.) Here, `wc -l` counts the lines, and `grep -E` picks out three. In the quotation marks, `|` means "or":

```console continue
$ echo | gcc -std=c17 -dM -E - | wc -l
411
$ echo | gcc -std=c17 -dM -E - | grep -E '__linux__|__SIZEOF_POINTER__|__x86_64__'
#define __SIZEOF_POINTER__ 8
#define __x86_64__ 1
#define __linux__ 1
```

If something does not fit, one can stop the translation with a message of one's own:

```c file=too-old.c should-fail
#if __STDC_VERSION__ < 209901L
#error "This program needs a compiler from the future."
#endif

int main(void)
{
    return 0;
}
```

```output for=too-old.c tool=compiler
too-old.c:2:2: error: #error "This program needs a compiler from the future."
    2 | #error "This program needs a compiler from the future."
      |  ^~~~~
```

**`#error`** is much better than a program that is translated and then calculates wrongly. Whoever builds your program sees at once what is missing. For conditions with `sizeof` or `enum`, for which `#if` is not suitable, take `_Static_assert(condition, "message");`.

```quiz
Q: What is the difference between `#if 0` and `if (0)`?
- [ ] None, both leave the code out :: The result is similar, but not what the compiler sees.
- [x] With `#if 0`, the compiler does not see the content at all, so it need not even be C :: Yes. In `if (0)`, everything must be right.
- [ ] `#if 0` is decided when the program runs :: This is `if`. The preprocessor works before the translation.
why: Cut out before, or not entered later.
```

## What -std=c17 hides [Core]

`strdup` makes a copy of a text in memory from `malloc`. On many pages about Linux, you will find programs that use it like this:

```c file=hidden.c should-fail
#include <stdio.h>
#include <string.h>

int main(void)
{
    char *copy = strdup("Hello");

    if (copy != NULL) {
        printf("%s\n", copy);
    }
    return 0;
}
```

```output for=hidden.c tool=compiler lines=1-3
hidden.c: In function ‘main’:
hidden.c:6:18: error: implicit declaration of function ‘strdup’; did you mean ‘strcmp’? [-Wimplicit-function-declaration]
    6 |     char *copy = strdup("Hello");
[...]
```

`strdup` is in `string.h`, that is certain. Why does the compiler not find it?

Because `strdup` is not a part of C17. (It comes from POSIX. This is a standard for operating systems such as Linux and macOS, with many more functions than C has. `strdup` got into C only with C23.) With `-std=c17`, you have said: "I want *exactly* this standard." So the header files keep everything else to themselves. This is done with `#if`, in the middle of `string.h`.

With a **feature test macro**, you say what else you would like to have. It must stand *before the first* `#include`. (The number `200809L` is a date, September 2008: "the POSIX standard of that year". `free` gives back the memory of the copy.)

```c file=visible.c
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char *copy = strdup("Hello");

    if (copy != NULL) {
        printf("%s\n", copy);
    }
    free(copy);
    return 0;
}
```

```output for=visible.c
Hello
```

There are these ways:

| You write | You get |
|---|---|
| `-std=c17` | only standard C |
| `#define _POSIX_C_SOURCE 200809L` | additionally POSIX 2008: `strdup`, `getline`, `nanosleep`, ... |
| `#define _DEFAULT_SOURCE` | additionally other functions that are usual on Unix systems |
| `#define _GNU_SOURCE` | everything that the C library of Linux has |
| `-std=gnu17` | C17 with the extensions of GCC, and `_DEFAULT_SOURCE` with it |

How do you know which one a function needs? It is in its manual page. Type `man strdup`, look for "Feature Test Macro Requirements", and leave with the key `q`.

And why not simply always `-std=gnu17`? You can do that. But with `-std=c17`, you notice at once when you use something that is not in the C standard. Such a program may not work on another system, for example on Windows. This book does it this way on purpose. In Part 15, which is about Linux, you will need POSIX all the time.

## Keep it under control [Core]

`#if` is easy to write, and hard to live with. Each switch can be on or off. So three switches already mean 2 × 2 × 2 = 8 different programs. Who tests all eight? With twenty switches, there are a million of them.

And a function with five `#ifdef` in it is very hard to read. So here are four rules that help:

**1. Not in the middle of functions.** Put the differences into functions or files of their own. Suppose that a program must wait for 10 milliseconds. On Windows, one calls the function `Sleep` for this, and on Linux `nanosleep`. (How they work does not matter here.) In place of this:

```c part
void wait_a_bit(void)
{
#ifdef _WIN32
    Sleep(10);
#else
    nanosleep(&(struct timespec){.tv_nsec = 10000000}, NULL);
#endif
}
```

write two files, `wait_linux.c` and `wait_windows.c`. Each contains a function `wait_a_bit`, one with `nanosleep` and one with `Sleep`. Both have the same header file `wait.h`, with the prototype. On Linux, one builds with `gcc main.c wait_linux.c`, and on Windows with `gcc main.c wait_windows.c`. The rest of the program knows nothing of any difference.

**2. A normal `if` where it is possible.** If both variants are valid C, write a constant:

```c part
enum { VERBOSE = 0 };

if (VERBOSE) {
    printf("...");
}
```

With `-O2`, the compiler removes the `printf` from the finished program here as well. But it has *read* the line before, and has reported any mistake in it.

**3. `#if NAME` in place of `#ifdef NAME`**, and always define the switch, with 0 or 1. An unknown name in `#if` is simply 0, without any message. But with the option `-Wundef`, GCC reports it, and so you find spelling mistakes.

**4. A comment behind the `#endif`** if its `#if` is so far above that one cannot see both at once: `#endif /* DEBUG */`.

And if the difference is only small, for example another name for the same function? Then a header file is the right place, as with `TRACE` above: one `#if` there, with a macro for each case. The rest of the program only uses the macro.

```flow alt="Two variants are needed. Can both be decided at run time without a disadvantage? Then a normal if. If not: are they whole functions? Then a file for each variant. Otherwise a small macro or #if in one header file."
Is a normal `if` enough? -yes-> Use `if`: then the compiler checks both variants [good]
Is a normal `if` enough? -no-> Are whole functions different? -yes-> Write one file for each variant
Are whole functions different? -no-> Use `#if` in one place, in a header file
```

::: in-firmware One source text, ten devices
A manufacturer sells the same thermostat with and without a display, with two different sensors, for 230 and 110 volts. It is *one* source text. A file `config.h` contains the switches, for example `#define HAS_DISPLAY 1` and `#define HAS_BUZZER 0`. The code for a display that is not there is cut out, and does not take up a single byte in the small memory of the chip. Combinations that make no sense are stopped with `#error`, for example a touch screen without a display. But every variant must be built and tested by the automatic build each night. Otherwise, the rarest one is broken without anybody noticing.
:::

## Mistakes everyone makes [Core]

::: mistake A switch with a spelling mistake
```c file=typo.c broken
#include <stdio.h>

#define SAFETY_CHECK 1

int main(void)
{
    int pressure = 900;

#if SAFTEY_CHECK
    if (pressure > 500) {
        printf("Valve open!\n");
        return 1;
    }
#endif
    printf("Running at %d.\n", pressure);
    return 0;
}
```

```output for=typo.c
Running at 900.
```

```console continue
$ gcc -std=c17 -Wall -Wextra -Wundef typo.c -o typo
typo.c: In function ‘main’:
typo.c:9:5: warning: ‘SAFTEY_CHECK’ is not defined, evaluates to ‘0’ [-Wundef]
    9 | #if SAFTEY_CHECK
      |     ^~~~~~~~~~~~
```

**What you see:** the safety check is switched on, and yet it is not there. No warning with `-Wall -Wextra`.

**Why:** `SAFTEY_CHECK` does not exist. In an `#if`, every unknown name counts as 0. With `#ifdef`, it would be the same.

**Fixed:** correct the name.

**How to avoid it:** always compile with `-Wundef`. It works only with `#if`, and not with `#ifdef`. So use `#if`, and always define the switch, as 1 or as 0.
:::

::: mistake The other variant is broken
```c file=other-side.c
#include <stdio.h>

#define USE_METRIC 1

int main(void)
{
    double km = 10.0;

#if USE_METRIC
    printf("%.1f km\n", km);
#else
    printf("%.1f miles\n", kilometres * 0.621);
#endif
    return 0;
}
```

```output for=other-side.c
10.0 km
```

```console continue
$ sed 's/USE_METRIC 1/USE_METRIC 0/' other-side.c > miles.c
$ gcc -std=c17 miles.c -o miles 2>&1 | head -n 2
miles.c: In function ‘main’:
miles.c:12:28: error: ‘kilometres’ undeclared (first use in this function)
```

**What you see:** everything works, for months. Then somebody sets the switch to 0.

**Why:** the variable was renamed once, and the compiler could not report the place in the `#else` branch, because it never saw it.

**Fixed:** `km` there as well.

**How to avoid it:** translate all variants regularly, or use a normal `if`. In parts that are never compiled, mistakes collect.
:::

Some shorter ones:

- **`#define DEBUG 0` and `#ifdef DEBUG`.** The macro *exists*, so the branch is active. `#if DEBUG` asks for the value.
- **`#if SIZE == LARGE`, if both names come from an `enum`.** The preprocessor does not know them, and both are 0. So the condition is always true!
- **`_POSIX_C_SOURCE` after the first `#include`.** Too late. The header files have already decided.
- **Commenting out large pieces with `/* */`.** If there is already a comment in this piece, the new comment ends at its `*/`, and so too early. `#if 0` does not have this problem. (Best is to delete it: the version control remembers it.)

::: wondering
**Can I ask with `#if` whether a header file exists?** Since C23, and with GCC already before that: `#if __has_include(<threads.h>)`.

**What is the `L` in `201710L`?** The number is of type `long`. In an `#if`, it does not matter, because everything is calculated there in the largest integer type.

**Does `#if` make the program faster?** Hardly. The test is not in the program any more. But an `if` with a constant disappears just as well with `-O2`.
:::

::: tip Print your configuration
If a program has many switches, let it say how it was built. A command `version` that prints the version, the date and all switches answers the first question in every bug report: "What exactly are you running?" SQLite, for example, can list all its compile options.
:::

::: bug-story CPU_HOTPLUG and HOTPLUG_CPU
The Linux kernel can be adapted to nearly every computer in the world, from the watch to the supercomputer. For that, it has more than ten thousand switches, all with names such as `CONFIG_SMP`. In the source text, there are tens of thousands of `#ifdef` lines that ask for them.

One of these switches says whether processors may be added and removed while the computer is running. It is called `CONFIG_HOTPLUG_CPU`.

Each time a processor is added, one part of the kernel needs a piece of memory for it. When the processor is removed, this memory must be given back. The lines for this were there. They stood in the middle of a function, in a `switch`, and there was an `#ifdef` around them: `#ifdef CONFIG_CPU_HOTPLUG`.

Look closely. Two words are swapped. A switch of this name does not exist, so the preprocessor cut out the lines on every computer. The rest of the function was still valid C, and so there was no message and no warning. The kernel worked. But if a certain other setting was switched on as well, a bit of memory was lost each time a processor was removed. In 2009, a developer noticed it, and swapped the two words.

How many more such places are there? Nobody can check tens of thousands of lines by hand. So researchers at the university of Erlangen wrote a program that compares all `#ifdef` lines with the list of the switches that really exist. They published it in 2011 and called it "undertaker", because it searches for dead code. It finds parts that can *never* be compiled, and parts that are always compiled although they were meant to be optional.
:::

## Talking to the compiler: #pragma and #line [Deeper]

**`#pragma`** hands an instruction over to the compiler. The standard hardly says anything about its content: what a compiler does not know, it ignores. You have already met `#pragma once`. A second useful one switches off a warning at *one* place. In this example, it is the warning `-Wformat-nonliteral`, which one can switch on additionally. It complains if the format of `printf` is not written directly in the call:

```c file=pragma.c
#include <stdio.h>

int main(void)
{
    const char *format = "%d items\n";

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
    printf(format, 3);
#pragma GCC diagnostic pop
    return 0;
}
```

```output for=pragma.c
3 items
```

`push` remembers the state, and `pop` restores it. In this way, the exception is limited to a single line, and does not hold for the whole file.

A `#pragma` cannot stand in a macro, because the result of a macro is never treated as a directive. For this, there is the form **`_Pragma("...")`**, which is allowed everywhere: `_Pragma("GCC diagnostic push")`.

**`#line`** changes what the compiler takes for the line and the file: `#line 100 "recipe.txt"`. After that, all messages speak of `recipe.txt`, line 100 and following. This is for programs that *produce* C code out of something else. The user then sees the place in *their* file. You have seen the lines that `gcc -E` puts in. They are nothing else.

```c file=line-demo.c
#include <stdio.h>

int main(void)
{
    printf("%s:%d\n", __FILE__, __LINE__);
#line 500 "recipe.txt"
    printf("%s:%d\n", __FILE__, __LINE__);
    return 0;
}
```

```output for=line-demo.c
line-demo.c:5
recipe.txt:500
```

## The exact rules [Expert]

- In `#if`, first all macros are replaced (not those behind `defined`). After that, every remaining name becomes 0, even names that are keywords of C. (In C23, `true` is an exception.) Then it is calculated with the largest integer types.
- The parts that are left out are still cut into words (tokens), because the preprocessor has to find the `#endif`. That is why GCC warns if there is a single apostrophe in them, as in `don't`: it looks like the beginning of a character constant.
- C23 has introduced `#elifdef`, `#elifndef` and `#warning`. GCC knew the last one long before.
- `__DATE__` and `__TIME__` cause each build to give a different file. Some projects want the same source text to give exactly the same file each time, so that everybody can check it. They avoid these two macros.
- Names such as `_GNU_SOURCE` begin with an underscore and a capital letter, and normally you must not define such names. Feature test macros are the exception, because the documentation of the library asks for it.
- The standard itself fixes only three pragmas: `#pragma STDC FP_CONTRACT`, `FENV_ACCESS` and `CX_LIMITED_RANGE`. All three are about calculating with floating-point numbers.
- An unknown pragma is ignored, and `-Wall` warns about it. What a known pragma does is implementation-defined, so each compiler decides it.

## Exercises [Core]

Save your answers in `my-work/09-12/`, and check them from there with
`python3 ../../tools/try.py 09-12 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

#define LEVEL 2
#define COLOUR 0

int main(void)
{
#ifdef COLOUR
    printf("A");
#endif
#if COLOUR
    printf("B");
#endif
#if LEVEL > 1 && defined(LEVEL)
    printf("C");
#elif LEVEL == 2
    printf("D");
#else
    printf("E");
#endif
#if UNKNOWN == 0
    printf("F");
#endif
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
ACF
```

Save it as `ex1.c`. Change two numbers so that it prints `ABEF`. And think about this: is there any value of `LEVEL` for which the `D` is printed?

::: hint
`#ifdef` asks for existence, and `#if` for the value.
:::

::: hint
For D, the first condition must be false and the second one true: `LEVEL > 1` false, and `LEVEL == 2` true. Can that be?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

#define LEVEL 0
#define COLOUR 1

int main(void)
{
#ifdef COLOUR
    printf("A");
#endif
#if COLOUR
    printf("B");
#endif
#if LEVEL > 1 && defined(LEVEL)
    printf("C");
#elif LEVEL == 2
    printf("D");
#else
    printf("E");
#endif
#if UNKNOWN == 0
    printf("F");
#endif
    printf("\n");
    return 0;
}
```

```output for=ex1.c
ABEF
```

`D` is never printed, no matter what `LEVEL` is. It is dead code, as in the story about the kernel. 
:::
:::

::: exercise 2 Complete the configuration
Complete `config.h` for a device. The switches can be set with `-D`. If they are not, the default values hold. Make a folder `ex2`. Save the program below there as `main.c`, and change its line to `#include "config.h"`. Then write `config.h` beside it. (The names with `ex2` are only needed in this book.)

- `HAS_DISPLAY`, default 1
- `LINES`, default 2
- With a display, `LINES` must be from 1 to 4. Otherwise, the translation stops with `LINES must be from 1 to 4`.
- Without a display, `LINES` is always 0, no matter what was set.

```c file=ex2.c
#include <stdio.h>
#include "ex2-config.h"

int main(void)
{
    printf("display %d, lines %d\n", HAS_DISPLAY, LINES);
    return 0;
}
```

```output for=ex2.c
display 1, lines 2
```

Try it with `gcc -DLINES=4 main.c`, `gcc -DLINES=9 main.c` and `gcc -DHAS_DISPLAY=0 main.c`.

::: hint
A default value: `#ifndef NAME`, `#define NAME ...`, `#endif`.
:::

::: hint
To give `LINES` a new value, first `#undef LINES`.
:::

::: solution
```c file=ex2-config.h
#ifndef CONFIG_H
#define CONFIG_H

#ifndef HAS_DISPLAY
#define HAS_DISPLAY 1
#endif

#ifndef LINES
#define LINES 2
#endif

#if HAS_DISPLAY
#if LINES < 1 || LINES > 4
#error "LINES must be from 1 to 4"
#endif
#else
#undef LINES
#define LINES 0
#endif

#endif
```

```console continue
$ gcc -std=c17 -DLINES=4 ex2.c -o ex2 && ./ex2
display 1, lines 4
$ gcc -std=c17 -DHAS_DISPLAY=0 ex2.c -o ex2 && ./ex2
display 0, lines 0
$ gcc -std=c17 -DLINES=9 ex2.c -o ex2 2>&1 | grep error
ex2-config.h:14:2: error: #error "LINES must be from 1 to 4"
   14 | #error "LINES must be from 1 to 4"
```
:::
:::

::: exercise 3 Repair the switches
The program should print `release, 64 bits, 3 retries`. With `-DDEBUG=1`, it should print `debug` in place of `release`. There are four mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

#ifndef DEBUG
#define DEBUG 0
#endif

enum { RETRIES = 3 };

int main(void)
{
#ifdef DEBUG
    printf("debug, ");
#else
    printf("release, ");
#endif

#if sizeof(void *) == 8
    printf("64 bits, ");
#else
    printf("32 bits, ");
#endif

#if RETRIES > 0
    printf("%d retries\n", RETRIES);
#else
    printf("no retries\n");
    return 0;
}
```

::: hint
`#ifdef` or `#if`? And what does the preprocessor know about `sizeof` and `enum`?
:::

::: hint
For the size of a pointer, there is a predefined macro in the table of this chapter. For `RETRIES`, a normal `if` is enough.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

#ifndef DEBUG
#define DEBUG 0
#endif

enum { RETRIES = 3 };

int main(void)
{
#if DEBUG
    printf("debug, ");
#else
    printf("release, ");
#endif

#if __SIZEOF_POINTER__ == 8
    printf("64 bits, ");
#else
    printf("32 bits, ");
#endif

    if (RETRIES > 0) {
        printf("%d retries\n", RETRIES);
    } else {
        printf("no retries\n");
    }
    return 0;
}
```

```output for=ex3.c
release, 64 bits, 3 retries
```

The four: `#ifdef` in place of `#if`, `sizeof` in the preprocessor, an `enum` constant in the preprocessor (always 0), and the missing `#endif`.
:::
:::

::: exercise 4 From an empty file
Write a header file `trace.h` for messages with levels, and a `main.c` that uses it. Work in the folder `ex4`.

- There are three macros, `TRACE_ERROR(...)`, `TRACE_INFO(...)` and `TRACE_DEBUG(...)`, which are used like `printf`. Each puts `[E] `, `[I] ` or `[D] ` in front of the text, and a new line behind it.
- `TRACE_LEVEL` decides which ones are translated at all: 0 nothing, 1 only errors, 2 also info, 3 everything. The default is 2. It can be set with `-DTRACE_LEVEL=3`.
- What is switched off must behave like an empty statement, also between `if` and `else`.
- Values outside of 0 to 3 stop the translation.

`main` prints one of each kind:

```
[E] sensor 3 is missing
[I] started
```

::: hint
Write one macro that does the work: `TRACE_PRINT(letter, ...)`. The other three use it or are empty.
:::

::: hint
The empty form: `((void)0)`. And string literals next to each other are joined: `"[" letter "] "`. For the front, the text and the new line, use three calls of `printf` in a `do { ... } while (0)`.
:::

::: solution
`trace.h`:

```c file=ex4-trace.h
#ifndef TRACE_H
#define TRACE_H

#include <stdio.h>

/* 0 nothing, 1 errors, 2 also info, 3 everything */
#ifndef TRACE_LEVEL
#define TRACE_LEVEL 2
#endif

#if TRACE_LEVEL < 0 || TRACE_LEVEL > 3
#error "TRACE_LEVEL must be from 0 to 3"
#endif

#define TRACE_PRINT(letter, ...)   \
    do {                           \
        printf("[" letter "] ");   \
        printf(__VA_ARGS__);       \
        printf("\n");              \
    } while (0)

#if TRACE_LEVEL >= 1
#define TRACE_ERROR(...) TRACE_PRINT("E", __VA_ARGS__)
#else
#define TRACE_ERROR(...) ((void)0)
#endif

#if TRACE_LEVEL >= 2
#define TRACE_INFO(...) TRACE_PRINT("I", __VA_ARGS__)
#else
#define TRACE_INFO(...) ((void)0)
#endif

#if TRACE_LEVEL >= 3
#define TRACE_DEBUG(...) TRACE_PRINT("D", __VA_ARGS__)
#else
#define TRACE_DEBUG(...) ((void)0)
#endif

#endif /* TRACE_H */
```

`main.c`:

```c file=ex4.c
#include "ex4-trace.h"

int main(void)
{
    int missing = 3;

    if (missing > 0)
        TRACE_ERROR("sensor %d is missing", missing);
    else
        TRACE_DEBUG("all sensors found");
    TRACE_INFO("started");
    TRACE_DEBUG("loop begins");
    return 0;
}
```

```output for=ex4.c
[E] sensor 3 is missing
[I] started
```

```console continue
$ gcc -std=c17 -DTRACE_LEVEL=3 ex4.c -o ex4 && ./ex4
[E] sensor 3 is missing
[I] started
[D] loop begins
$ gcc -std=c17 -DTRACE_LEVEL=0 ex4.c -o ex4 && ./ex4 | wc -l
0
```

One disadvantage: if a variable is only needed in a message that is switched off, GCC warns that it is unused. That is why some projects write `if (TRACE_LEVEL >= 3) printf(...)` in place of `#if`. Then the compiler still sees the variable.
:::
:::

::: challenge 5 The cutter
Write the part of the preprocessor that cuts. The program reads a text from the standard input, and prints only the lines that remain, without the directives themselves. It knows:

- `#define NAME` and `#undef NAME`, which forgets it again (only the existence counts)
- `#ifdef NAME`, `#ifndef NAME`, `#else`, `#endif`, also nested

Names can additionally be given as arguments: `./ex5 DEBUG LINUX`. For the text

```
start
#ifdef DEBUG
debug on
#ifndef LINUX
not linux
#else
linux
#endif
#endif
end
```

`./ex5 DEBUG LINUX` prints

```
start
debug on
linux
end
```

The `#` is always the first character of the line, and there are no other directives. A `#define` in a part that is left out must not have any effect. For an `#else` or `#endif` without a beginning, or if an `#endif` is missing at the end, print `unbalanced` and return 1. At most 20 levels, and 50 names of at most 31 characters.

::: hint
A stack with a structure for each open `#ifdef`: is this branch active, was the surrounding text active at all, and was the condition behind `#ifdef` true?
:::

::: hint
A line is printed if the topmost level is active, or if there is none. For a new `#ifdef`: `active = parent_active && condition`. The condition is "the name exists", and for `#ifndef` "it does not exist". For `#else`: `active = parent_active && !condition`.
:::

::: solution
```c file=ex5.c args="DEBUG LINUX" input="start\n#ifdef DEBUG\ndebug on\n#ifndef LINUX\nnot linux\n#else\nlinux\n#endif\n#endif\nend\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LEVELS = 20, NAMES = 50, NAME = 32, LINE = 256 };

struct level {
    bool parent_active;
    bool condition;             /* was the #ifdef or #ifndef true? */
    bool active;
};

static struct level levels[LEVELS];
static int depth;
static char names[NAMES][NAME];     /* an empty one is free */

static int find(const char *name)
{
    for (int i = 0; i < NAMES; i++) {
        if (names[i][0] != '\0' && strcmp(names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

static void define(const char *name)
{
    if (find(name) >= 0) {
        return;
    }
    for (int i = 0; i < NAMES; i++) {
        if (names[i][0] == '\0') {
            snprintf(names[i], NAME, "%s", name);
            return;
        }
    }
}

static bool is_active(void)
{
    return depth == 0 || levels[depth - 1].active;
}

static bool open_level(bool condition)
{
    if (depth == LEVELS) {
        return false;
    }

    bool parent = is_active();

    levels[depth] = (struct level){parent, condition, parent && condition};
    depth++;
    return true;
}

/* Hands back false if the directives do not match. */
static bool process(const char *line)
{
    char word[16] = "";
    char name[NAME] = "";
    int parts = sscanf(line, "#%15s %31s", word, name);

    if (parts < 1) {
        if (is_active()) {
            fputs(line, stdout);
        }
        return true;
    }
    if (strcmp(word, "ifdef") == 0) {
        return open_level(find(name) >= 0);
    }
    if (strcmp(word, "ifndef") == 0) {
        return open_level(find(name) < 0);
    }
    if (strcmp(word, "else") == 0 || strcmp(word, "endif") == 0) {
        if (depth == 0) {
            return false;
        }
        if (word[1] == 'n') {
            depth--;
        } else {
            struct level *top = &levels[depth - 1];

            top->active = top->parent_active && !top->condition;
        }
        return true;
    }
    if (is_active() && parts == 2 && strcmp(word, "define") == 0) {
        define(name);
    } else if (is_active() && parts == 2 && strcmp(word, "undef") == 0) {
        int i = find(name);

        if (i >= 0) {
            names[i][0] = '\0';
        }
    }
    return true;
}

int main(int argc, char *argv[])
{
    char line[LINE] = "";
    bool ok = true;

    for (int i = 1; i < argc; i++) {
        define(argv[i]);
    }
    while (ok && fgets(line, sizeof line, stdin) != NULL) {
        ok = process(line);
    }
    if (!ok || depth != 0) {
        printf("unbalanced\n");
        return 1;
    }
    return 0;
}
```

```output for=ex5.c
start
start
#ifdef DEBUG
debug on
debug on
#ifndef LINUX
not linux
#else
linux
linux
#endif
#endif
end
end
```

```output for=ex5.c args="" input="#ifdef A\n#define B\n#endif\n#ifdef B\nwrong\n#else\nright\n#endif\n"
#ifdef A
#define B
#endif
#ifdef B
wrong
#else
right
right
#endif
```

```output for=ex5.c args="" input="#ifdef A\nx\n" exit=1
#ifdef A
x
unbalanced
```

Together with the comments from [How the build works](09-03-how-the-build-works.md) and the replacing of names, you have now written nearly a whole preprocessor yourself.
:::
:::

## Quiz [Core]

```quiz
Q: `#define FAST 0`, and later `#ifdef FAST`. Is the part translated?
- [x] Yes, because the macro exists :: Yes. The value does not matter for `#ifdef`.
- [ ] No, because the value is 0 :: This would be so with `#if FAST`.
- [ ] It is an error :: It is allowed, and a popular trap.
why: `#ifdef` asks "is there one?", and `#if` "what is it worth?".

Q: Why does `gcc -std=c17` not find the function `strdup`?
- [ ] The library is not installed :: `strdup` is in the normal C library.
- [ ] `-lstring` is missing :: There is no such library.
- [x] It does not belong to C17, and so `string.h` hides it :: Yes. A feature test macro makes it visible.
why: "Exactly this standard" means exactly that.

Q: What does the preprocessor do with an unknown name in `#if`?
- [x] It takes 0 for it :: Yes. That is why spelling mistakes remain undiscovered for so long.
- [ ] It reports an error :: Unfortunately not. Only `-Wundef` warns.
- [ ] It asks the compiler for a variable of this name :: The compiler has not even begun yet.
why: A swapped word, and a check is gone.

Q: When is a normal `if` better than `#if`?
- [x] If both variants are valid C on this system :: Yes. Then the compiler checks both of them each time.
- [ ] Never, `#if` is faster :: With a constant, the compiler removes the `if` as well.
- [ ] If one variant needs a header file that does not exist here :: Then only `#if` helps.
why: What is compiled each time cannot be broken without a message.
```

## Summary [Core]

::: summary
- `#if`, `#ifdef`, `#elif`, `#else` and `#endif` cut parts out of the text before the compiler sees it.
- `-DNAME=value` sets a macro from outside.
- Predefined macros name the standard, the system, the processor and the compiler.
- `#error` stops the translation with a clear message.
- `-std=c17` shows only standard C. `_POSIX_C_SOURCE` or `_GNU_SOURCE` before the first `#include` shows more.
- Few switches, in few places. Better a file for each variant, or a normal `if`.
- Unknown names in `#if` are 0. `-Wundef` reports them.

| To do this | Write this |
|---|---|
| switch from outside | `gcc -DDEBUG=1 ...` |
| default value | `#ifndef X`, `#define X 5`, `#endif` |
| stop with a message | `#error "text"` |
| POSIX functions | `#define _POSIX_C_SOURCE 200809L` |
| all predefined macros | `echo \| gcc -dM -E -` |
| silence one warning | `#pragma GCC diagnostic ignored "-W..."` |
:::

You now know all the tools with which a program is spread over several files: header files, linkage, macros, variants. Now comes the question that no compiler can answer: *where* should one cut? What makes a good module, and what a bad one? The next chapter is about design.
