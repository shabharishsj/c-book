# Header files

This is a file with the name `poem.txt`. It is not C:

```text file=poem.txt
"Roses are red,\n"
"violets are blue,\n"
"include copies text,\n"
"and nothing more, too.\n"
```

And here is a program that uses it:

```c file=poem.c
#include <stdio.h>

static const char poem[] =
#include "poem.txt"
;

int main(void)
{
    fputs(poem, stdout);
    return 0;
}
```

```output for=poem.c
Roses are red,
violets are blue,
include copies text,
and nothing more, too.
```

An `#include` in the middle of a declaration, with a text file? Yes. The preprocessor does not care what is in the file, or where the line stands. It copies the content to this place, letter by letter. (And you know that several strings one after another become one. That is why the four lines of the poem are one text.)

That is *all* that `#include` can do. Other languages have an "import" that understands what it brings in. Here, there is only copy and paste.

If you have understood this, you have understood nearly everything about header files. The rest is good manners. And these are what this chapter is about.

::: goals
- Say what belongs into a `.h` file and what into a `.c` file
- Split a program into three files, step by step
- Protect a header file against being included twice
- Know where the compiler looks for header files
:::

## What are they good for? [Core]

A program from several files has a problem: each file is translated by itself. If `main.c` wants to call a function from `tank.c`, the compiler needs its prototype. One could write it by hand in `main.c`. And in `display.c`. And in `alarm.c`. And if the function gets one more parameter, one must change it in all of them. If one forgets a place, nobody reports it. You have seen in [Symbols and linking](09-04-symbols-and-linking.md) how badly that ends.

So one writes the declarations into *one* file, and lets the preprocessor copy it into each file that needs it. This is a **header file**. The header file and its `.c` file together are called a **module**.

- **`tank.h`** says *what* there is: the types and the prototypes. It is the shop window.
- **`tank.c`** says *how* it works: the functions with their content. It is the workshop.

Whoever uses the tank only reads the shop window.

| Belongs into the `.h` file | Belongs into the `.c` file |
|---|---|
| prototypes of the public functions (those that other files may call) | the functions themselves |
| types that users need: `struct`, `enum`, `typedef` | types that only the inside needs |
| constants for users: `enum`, `#define` | constants of the inside |
| declarations of shared variables, with `extern` (rarely; see [the chapter after next](09-09-sharing-names-between-files.md)) | the definitions of variables, mostly `static` |
| tiny `static inline` functions | helper functions, with `static` |
| comments: how does one use it? | comments: why does it work like this? |

The rule behind it: **a header file must not contain anything that takes up memory in the finished program.** It may be included a hundred times, and that must make no difference. (The tiny `static inline` functions are the one exception. Each file that uses one gets its own private copy, and so the linker does not complain.) Types, prototypes and constants take up no memory. They only tell the compiler something.

## Three files, step by step [Core]

We begin with a program in a single file. It counts litres:

```c file=all-in-one.c
#include <stdbool.h>
#include <stdio.h>

struct tank {
    int litres;
    int capacity;
};

static bool tank_fill(struct tank *t, int litres)
{
    if (litres < 0 || litres > t->capacity - t->litres) {
        return false;
    }
    t->litres += litres;
    return true;
}

static int tank_percent(const struct tank *t)
{
    return t->litres * 100 / t->capacity;
}

int main(void)
{
    struct tank t = {.litres = 10, .capacity = 50};

    if (!tank_fill(&t, 30)) {
        printf("too much\n");
    }
    printf("%d %%\n", tank_percent(&t));
    return 0;
}
```

```output for=all-in-one.c
80 %
```

**Step 1: draw the line.** What belongs to the tank, and what to the use of it? The structure and the two functions are the tank. `main` is the user.

**Step 2: `tank.h`.** What does the user have to know? The type and two prototypes:

```c file=tank.h
#ifndef TANK_H
#define TANK_H

#include <stdbool.h>

struct tank {
    int litres;
    int capacity;
};

/* Adds litres. Returns false, and changes nothing, if there is not enough room. */
bool tank_fill(struct tank *t, int litres);

/* How full is it, from 0 to 100? */
int tank_percent(const struct tank *t);

#endif
```

(The three lines with `#ifndef`, `#define` and `#endif` are explained in the next section.)

**Step 3: `tank.c`.** The functions, now *without* `static`, because others are to use them. And as the very first line: its own header file.

```c file=tank.c part
#include "tank.h"

bool tank_fill(struct tank *t, int litres)
{
    if (litres < 0 || litres > t->capacity - t->litres) {
        return false;
    }
    t->litres += litres;
    return true;
}

int tank_percent(const struct tank *t)
{
    return t->litres * 100 / t->capacity;
}
```

**Step 4: `main.c`** only includes what it uses:

```c file=main.c with="tank.c"
#include <stdio.h>
#include "tank.h"

int main(void)
{
    struct tank t = {.litres = 10, .capacity = 50};

    if (!tank_fill(&t, 30)) {
        printf("too much\n");
    }
    printf("%d %%\n", tank_percent(&t));
    return 0;
}
```

```output for=main.c
80 %
```

**Step 5: translate.** Only the `.c` files are in the command:

```console
$ gcc -std=c17 -Wall -Wextra main.c tank.c -o tank
$ ./tank
80 %
```

Why does `tank.c` include its own header? First, because it needs `struct tank` and `bool`. But there is a second reason, and it would hold even if the file needed no type. Only in this way does the compiler see the prototype *and* the function at the same time, and can report if they contradict each other. This is the most important `#include` of all.

```flow alt="tank.h is included by main.c and by tank.c. Both are translated by themselves, and the linker joins them."
`main.c` includes `tank.h` -> The compiler makes `main.o` -> The linker joins both -> The program
`tank.c` includes `tank.h`, too, and becomes `tank.o` -> The linker joins both
```

::: mental-model The shop window and the workshop
A header file is the shop window of a watchmaker. It stands towards the street, everybody may look at it, and it says what one can get here. The `.c` file is the workshop behind it. How the work is done there is nobody's business. If the watchmaker buys a new tool, the shop window stays the same.

If "repairs in one hour" is written in the window, and nobody in the workshop can do it, then there is trouble as soon as a customer comes (undefined reference). That is why the watchmaker should look at the own window every morning (`#include "tank.h"` in `tank.c`).

**Where this breaks down:** a shop window is looked at. A header file is *copied* into every file that includes it. If it changes, all copies must be made anew.
:::

```quiz
Q: What does the compiler see when it translates `main.c` with `#include "tank.h"`?
- [ ] `main.c` and a reference to `tank.h` :: The preprocessor has already replaced the line.
- [ ] `main.c`, `tank.h` and `tank.c` :: It never sees `tank.c` while translating `main.c`.
- [x] One long text, in which the content of `tank.h` stands in place of the `#include` line :: Yes.
why: Copy and paste, before the compiler begins.
```

## Protection against twice [Core]

Header files include other header files. Suppose that there is a `display.h` with functions that show a tank. It needs `struct tank`, and so includes `tank.h`. If your `main.c` includes both, then the content of `tank.h` arrives *twice*. What happens without protection? A small example shows it, with a header file that is simply included twice:

```c file=point.h
struct point {
    int x;
    int y;
};
```

```c file=twice.c should-fail
#include "point.h"
#include "point.h"

int main(void)
{
    struct point p = {1, 2};

    return p.x;
}
```

```output for=twice.c tool=compiler
In file included from twice.c:2:
point.h:1:8: error: redefinition of ‘struct point’
    1 | struct point {
      |        ^~~~~
In file included from twice.c:1:
point.h:1:8: note: originally defined here
    1 | struct point {
      |        ^~~~~
```

A structure may be described only once in a translation unit. So one builds a barrier into each header file, an **include guard**:

```c part
#ifndef TANK_H
#define TANK_H

/* ... everything ... */

#endif
```

Read it like this: "If the preprocessor does *not* know the name `TANK_H` yet: remember it, and take everything up to `#endif`." (`#define` without a value only says: "this name exists now".) The first time, this is so. The second time, the name is already known, and the preprocessor skips everything.

The name must be unique in the whole project. The name of the file in capital letters is usual, in larger projects with the name of the project in front: `WEATHER_TANK_H`. Do not begin with an underscore: such names belong to the system.

There is a shorter form as well, a single line at the beginning:

```c part
#pragma once
```

Nearly every compiler knows it, but it is not part of the standard. Both are fine. This book takes the guard, because it is guaranteed to work everywhere. Whatever you choose: **every header file needs one of them, without exception.**

## Where does the compiler look? [Core]

There are two forms:

- **`#include "tank.h"`**: first look in the folder of the file in which this line stands, and then as for the other form.
- **`#include <stdio.h>`**: only look in a list of folders that GCC knows.

So: quotation marks for your own files, and angle brackets for foreign ones. The list can be shown. (`echo |` hands GCC an empty program, the single `-` says "read it from there", `-v` makes GCC tell what it does, and `sed` picks out the interesting lines.)

```console continue
$ echo | gcc -E -v - 2>&1 | sed -n '/search starts/,/End of/p'
#include "..." search starts here:
#include <...> search starts here:
 /usr/lib/gcc/x86_64-linux-gnu/15/include
 /usr/local/include
 /usr/include/x86_64-linux-gnu
 /usr/include
End of search list.
```

(Below the first line, there is nothing. The folder of your own file is always searched first for quotation marks, and GCC does not print it.)

With **`-Ifolder`**, you add a folder that is searched before this list. In larger projects, all public header files are often in a folder `include`. Then one writes `gcc -Iinclude ...`, and in the source text simply `#include "tank.h"`.

If the preprocessor does not find anything:

```c file=missing.c should-fail
#include "weather.h"

int main(void)
{
    return 0;
}
```

```output for=missing.c tool=compiler
missing.c:1:10: fatal error: weather.h: No such file or directory
    1 | #include "weather.h"
      |          ^~~~~~~~~~~
compilation terminated.
```

There are three usual reasons: a spelling mistake (Linux distinguishes between `Tank.h` and `tank.h`, and Windows does not), a missing `-I`, or a library whose header files are not installed. On Ubuntu, they are often in a package of their own, with `-dev` at the end of its name. For the library zlib, for example, one installs `zlib1g-dev`.

::: in-firmware The largest header files in the world
A microcontroller is a small computer in one chip, for example in a washing machine. A program controls its hardware by writing numbers to special addresses, and each bit there has a meaning, such as "motor on". For each of these chips, there is a header file from its manufacturer, for example `stm32f4xx.h`, which gives names to all these addresses and bits. Such files often have more than ten thousand lines. Nobody reads them from beginning to end. But in them, there is not a single byte of program: only structures, `#define` lines and `static inline` functions. That is why one can include them everywhere without the program becoming larger. More in [Part 16](16-05-register-structs-and-vendor-headers.md).
:::

## Mistakes everyone makes [Core]

::: mistake A definition in the header file
```c file=counter.h
#ifndef COUNTER_H
#define COUNTER_H

int count_calls(void)
{
    static int n = 0;

    n++;
    return n;
}

#endif
```

```c file=user.c part
#include "counter.h"

int main(void)
{
    return count_calls();
}
```

```c file=other.c part
#include "counter.h"

int other(void)
{
    return count_calls();
}
```

```console continue
$ gcc -std=c17 user.c other.c -o counter
/usr/bin/x86_64-linux-gnu-ld.bfd: /tmp/ccuwce7s.o: in function `count_calls':
other.c:(.text+0x0): multiple definition of `count_calls'; /tmp/cchcaJdD.o:user.c:(.text+0x0): first defined here
collect2: error: ld returned 1 exit status
```

**What you see:** "multiple definition of `count_calls`". But there is an include guard!

**Why:** the guard only helps within *one* translation unit. `user.c` and `other.c` are two of them. In each, `COUNTER_H` is not defined at the beginning. So each gets the function.

**Fixed:** `counter.h` contains only the prototype `int count_calls(void);` between the lines of the guard. The function goes into a new file `counter.c`, which includes `counter.h`. And the command becomes `gcc -std=c17 user.c other.c counter.c -o counter`.

**How to avoid it:** keep the two things apart. The guard protects you if *one* `.c` file gets the header twice. If *two* `.c` files get it, only the rule helps: no normal functions and no variables in a header file.
:::

::: mistake Two guards with the same name
```c file=lamp.h
#ifndef DEVICE_H
#define DEVICE_H

int lamp_on(void);

#endif
```

```c file=fan.h
#ifndef DEVICE_H
#define DEVICE_H

int fan_on(void);

#endif
```

```c file=both.c should-fail
#include "lamp.h"
#include "fan.h"

int main(void)
{
    return lamp_on() + fan_on();
}
```

```output for=both.c tool=compiler
both.c: In function ‘main’:
both.c:6:24: error: implicit declaration of function ‘fan_on’ [-Wimplicit-function-declaration]
    6 |     return lamp_on() + fan_on();
      |                        ^~~~~~
```

**What you see:** `fan_on` is unknown, although `fan.h` is included.

**Why:** somebody has copied `lamp.h` and forgotten to change the name in the guard. So `fan.h` is skipped completely.

**Fixed:** `FAN_H`.

**How to avoid it:** the name of the guard is always the name of the file. Look at this first if something "is there and yet is not there".
:::

Some shorter ones:

- **Forgetting the `#endif`.** The message is "unterminated `#ifndef`", and names the line with `#ifndef`.
- **Naming `.h` files in the `gcc` command.** They come along by themselves.
- **A header file that includes everything**, `everything.h`. Then every file depends on every other one, and each change costs the translation of the whole program.
- **Relying on another header to include something.** Your `main.c` uses `bool`, and it only works because `tank.h` happens to include `stdbool.h`. Include yourself what you use yourself. (There is one usual exception: `tank.c` may rely on its own `tank.h`, because the two belong together.)
- **A forgotten semicolon after the last prototype or structure of the header file.** The message then appears in the *including* file, in a line in which everything is right.

::: wondering
**Must `tank.h` and `tank.c` have the same name?** The language does not demand it. But everybody expects it. One pair for one topic.

**In which order should one include?** There are different habits. A good one: in `tank.c`, first the own `tank.h`. Then one notices at once if something is missing in it. After that the system, and after that the rest of the project.

**Does a large header file make the program slower?** No. It only makes the *translating* slower.
:::

::: tip Write the header file first
Before you program a module, write its header file: the types, the prototypes, and for each function one sentence on what it does. If you cannot explain a function in one sentence, it probably does too many things. In the header file, changing this costs a minute, and later a day.
:::

::: bug-story 11,500 lines of shop window
Who does a declaration belong to? Judges in the USA had to think about this for more than ten years.

Google had built the system Android for telephones. So that programmers who knew the language Java could get started quickly, Google had taken over the *declarations* of a large part of the Java library: names, parameters, and how everything is sorted. That was about 11,500 lines. The *content* of the functions, however, was written anew by Google's own people. In the language of C: they had copied the header files, and written the `.c` files themselves.

In 2010, Oracle, to whom Java belonged, went to court and later demanded billions of dollars. Whoever writes a novel has the *copyright*: nobody else may copy it without permission. Is a list of prototypes a work like a novel? Or is it more like the arrangement of the keys on a keyboard, which everybody may use? The courts decided first one way, and then the other.

On 5 April 2021, the Supreme Court of the USA ended the dispute with six votes to two: in this case, copying was permitted, as "fair use". This is a rule in the law of the USA: some kinds of copying are allowed even without permission. So Google had won. Whether there is a copyright on declarations at all, the court left open on purpose. For many programmers, it was a relief all the same. Because a large part of all software consists of somebody building a new workshop behind a well-known shop window.
:::

## Looking at what arrives [Deeper]

If you want to know which files a source file brings in, `-H` shows them, with one dot for each level. (`-fsyntax-only` says "only check, produce nothing". There are more than thirty files, so `grep` picks out three.)

```console continue varying-output match="tank\.h"
$ gcc -std=c17 -H -fsyntax-only main.c 2>&1 | grep -E '(stdio|tank|stdbool)\.h$'
. /usr/include/stdio.h
. tank.h
.. /usr/lib/gcc/x86_64-linux-gnu/15/include/stdbool.h
```

And with `-E`, you see the final text, as in [How the build works](09-03-how-the-build-works.md). If a message speaks of a strange redefinition, look there for the name: `gcc -E main.c | grep -n 'struct tank'`.

Between the guard and `#pragma once`, there is a subtle difference. The guard goes by a *name* that you have chosen, and `#pragma once` by the *file*. If two people choose the same name, the guard fails. If there are two copies of the same file in different folders, `#pragma once` can fail. Both are rare.

GCC is clever, by the way: if it recognises that a whole file is surrounded by a guard, it does not even open it the second time.

## The exact rules [Expert]

- `#include "name"` is searched for in an implementation-defined way. If that fails, it is treated like `#include <name>`. How the places are chosen is implementation-defined as well. So the order above is that of GCC.
- The name in an `#include` may also come from a `#define`: `#define FILE_NAME "a.h"`, `#include FILE_NAME`.
- Standard header files may be included as often as one likes and in any order (`assert.h` is an exception: each time, it looks anew whether `NDEBUG` is defined, and switches `assert` on or off).
- At least 15 levels of nested header files must be possible.
- In a `#include <...>`, the standard header need not even be a file.
- Repeated declarations of the same function are allowed as long as they are compatible. So a header file with nothing but prototypes would also work without a guard. Put one in all the same: tomorrow, somebody adds a structure. (For `struct` and `enum` with content, C23 allows the repetition as well.)
- C23 has `#embed` for including binary data, such as a picture, in an array.

## Exercises [Core]

Save your answers in `my-work/09-07/`, and check them from there with
`python3 ../../tools/try.py 09-07 1`.

::: exercise 1 Predict, then change
What does this program print?

```text file=list.inc
1, 2, 3,
```

```c file=ex1-start.c
#include <stdio.h>

static const int numbers[] = {
#include "list.inc"
#include "list.inc"
    10
};

int main(void)
{
    int sum = 0;
    int count = (int)(sizeof numbers / sizeof numbers[0]);

    for (int i = 0; i < count; i++) {
        sum += numbers[i];
    }
    printf("%d %d\n", count, sum);
    return 0;
}
```

```output for=ex1-start.c predict
7 22
```

Save it as `ex1.c`, and create the file `list.inc` beside it. Change only `ex1.c`, so that the output is `4 16`.

::: hint
Write down the array as it looks after the preprocessor.
:::

::: hint
Which line is too many?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

static const int numbers[] = {
#include "list.inc"
    10
};

int main(void)
{
    int sum = 0;
    int count = (int)(sizeof numbers / sizeof numbers[0]);

    for (int i = 0; i < count; i++) {
        sum += numbers[i];
    }
    printf("%d %d\n", count, sum);
    return 0;
}
```

```output for=ex1.c
4 16
```

This technique really is used: large tables that another program has calculated are included in this way.
:::
:::

::: exercise 2 Complete the header file
`main.c` and `temperature.c` are finished. Write `temperature.h` so that both can be translated without a warning. Make a folder `ex2` in `my-work/09-07`. In it, save the two files below as `main.c` and `temperature.c`. In both, change the line `#include "ex2-temperature.h"` to `#include "temperature.h"`. (The names with `ex2-` are only needed in this book.)

`main.c`:

```c file=ex2.c with="ex2-temperature.c"
#include <stdio.h>
#include "ex2-temperature.h"

int main(void)
{
    struct reading r = {.place = PLACE_KITCHEN, .tenths = 215};

    reading_print(&r);
    r.tenths = reading_warmer(&r, 10);
    reading_print(&r);
    printf("%s\n", place_name(PLACE_GARDEN));
    return 0;
}
```

`temperature.c`:

```c file=ex2-temperature.c part
#include <stdio.h>
#include "ex2-temperature.h"

static const char *const names[PLACE_COUNT] = {
    [PLACE_KITCHEN] = "kitchen", [PLACE_GARDEN] = "garden"
};

const char *place_name(enum place place)
{
    return names[place];
}

int reading_warmer(const struct reading *r, int tenths)
{
    return r->tenths + tenths;
}

void reading_print(const struct reading *r)
{
    printf("%s %d.%d\n", place_name(r->place), r->tenths / 10, r->tenths % 10);
}
```

```output for=ex2.c
kitchen 21.5
kitchen 22.5
garden
```

::: hint
Two types and three prototypes. Does the array `names` belong in it as well?
:::

::: hint
Do not forget the guard. And the types must stand *before* the prototypes that use them.
:::

::: solution
```c file=ex2-temperature.h
#ifndef TEMPERATURE_H
#define TEMPERATURE_H

enum place { PLACE_KITCHEN, PLACE_GARDEN, PLACE_COUNT };

struct reading {
    enum place place;
    int tenths;                 /* tenths of a degree */
};

const char *place_name(enum place place);

/* The temperature of r plus tenths. Does not change r. */
int reading_warmer(const struct reading *r, int tenths);

void reading_print(const struct reading *r);

#endif
```

The array `names` stays inside: it is `static`, and no user needs it.
:::
:::

::: exercise 3 Repair the clock
Three files, four mistakes. The program should print `08:05`, then `09:10`. Make a folder `ex3`, and save them there as `main.c`, `clock.h` and `clock.c`. In the `#include` lines, write `"clock.h"` in place of the long name.

```c file=ex3-starter.c starter with="ex3-clock-starter.c"
#include <stdio.h>
#include "ex3-clock-starter.h"
#include "ex3-clock-starter.h"

int main(void)
{
    struct clock c = {8, 5};

    clock_print(&c);
    clock_forward(&c, 65);
    clock_print(&c);
    return 0;
}
```

```c file=ex3-clock-starter.h
struct clock {
    int hour;
    int minute;
};

int minutes_per_day = 24 * 60;

void clock_forward(struct clock *c, int minutes);
void clock_print(const struct clock c);
```

```c file=ex3-clock-starter.c part
#include "ex3-clock-starter.h"

void clock_forward(struct clock *c, int minutes)
{
    int total = (c->hour * 60 + c->minute + minutes) % minutes_per_day;

    c->hour = total / 60;
    c->minute = total % 60;
}

void clock_print(const struct clock *c)
{
    printf("%02d:%02d\n", c->hour, c->minute);
}
```

(The first file includes the header twice on purpose. This must not be a problem. Leave both lines there.)

::: hint
What does each header file need, without exception?
:::

::: hint
Which line in the header takes up memory in the finished program? What is different in the prototype of `clock_print`? And what does `clock.c` use without including it?
:::

::: solution
`clock.h`:

```c file=ex3-clock.h
#ifndef CLOCK_H
#define CLOCK_H

struct clock {
    int hour;
    int minute;
};

void clock_forward(struct clock *c, int minutes);
void clock_print(const struct clock *c);

#endif
```

`main.c`:

```c file=ex3.c with="ex3-clock.c"
#include <stdio.h>
#include "ex3-clock.h"
#include "ex3-clock.h"

int main(void)
{
    struct clock c = {8, 5};

    clock_print(&c);
    clock_forward(&c, 65);
    clock_print(&c);
    return 0;
}
```

`clock.c`:

```c file=ex3-clock.c part
#include "ex3-clock.h"

#include <stdio.h>

enum { MINUTES_PER_DAY = 24 * 60 };

void clock_forward(struct clock *c, int minutes)
{
    int total = (c->hour * 60 + c->minute + minutes) % MINUTES_PER_DAY;

    c->hour = total / 60;
    c->minute = total % 60;
}

void clock_print(const struct clock *c)
{
    printf("%02d:%02d\n", c->hour, c->minute);
}
```

```output for=ex3.c
08:05
09:10
```

The four: no guard, a variable in the header, a wrong prototype, and the missing `#include <stdio.h>` in `clock.c`.
:::
:::

::: exercise 4 From an empty file
Take the growing list of `int` values from [Structs in functions](08-02-structs-in-functions.md), and make a module of it. So: `int_list.h` and `int_list.c`, and a `main.c` that uses it. Work in the folder `ex4`. The module has:

- `struct int_list` with `int *items`, `size_t count` and `size_t capacity`
- `bool int_list_add(struct int_list *list, int value)`
- `long int_list_sum(const struct int_list *list)`
- `void int_list_free(struct int_list *list)`

The function that makes the memory larger is a helper function of its own, `grow`, and nobody from outside may see it. `main` reads numbers until the end of the input, and prints how many there were, and their sum:

```
3 4 5 10
4 numbers, sum 22
```

(The first line is typed.)

::: hint
Which header files does `int_list.h` need itself? Only those for `bool` (`stdbool.h`) and `size_t` (`stddef.h`).
:::

::: hint
Check at the end with `nm int_list.o`: `grow` must have a small `t`.
:::

::: solution
`int_list.h`:

```c file=ex4-int_list.h
#ifndef INT_LIST_H
#define INT_LIST_H

#include <stdbool.h>
#include <stddef.h>

/* A list that grows as needed. Begin with {0}, and end with int_list_free. */
struct int_list {
    int *items;
    size_t count;
    size_t capacity;
};

/* Returns false, and changes nothing, if there is not enough memory. */
bool int_list_add(struct int_list *list, int value);

long int_list_sum(const struct int_list *list);

/* Afterwards, the list is empty and can be used again. */
void int_list_free(struct int_list *list);

#endif
```

`int_list.c`:

```c file=ex4-int_list.c part
#include "ex4-int_list.h"

#include <stdint.h>
#include <stdlib.h>

static bool grow(struct int_list *list)
{
    size_t capacity = list->capacity == 0 ? 8 : list->capacity * 2;

    if (capacity > SIZE_MAX / sizeof *list->items) {
        return false;
    }

    int *larger = realloc(list->items, capacity * sizeof *larger);

    if (larger == NULL) {
        return false;
    }
    list->items = larger;
    list->capacity = capacity;
    return true;
}

bool int_list_add(struct int_list *list, int value)
{
    if (list->count == list->capacity && !grow(list)) {
        return false;
    }
    list->items[list->count] = value;
    list->count++;
    return true;
}

long int_list_sum(const struct int_list *list)
{
    long sum = 0;

    for (size_t i = 0; i < list->count; i++) {
        sum += list->items[i];
    }
    return sum;
}

void int_list_free(struct int_list *list)
{
    free(list->items);
    *list = (struct int_list){0};
}
```

`main.c`:

```c file=ex4.c with="ex4-int_list.c" input="3 4 5 10\n"
#include <stdio.h>
#include "ex4-int_list.h"

int main(void)
{
    struct int_list list = {0};
    int value = 0;

    while (scanf("%d", &value) == 1) {
        if (!int_list_add(&list, value)) {
            fprintf(stderr, "Not enough memory.\n");
            int_list_free(&list);
            return 1;
        }
    }
    printf("%zu numbers, sum %ld\n", list.count, int_list_sum(&list));
    int_list_free(&list);
    return 0;
}
```

```output for=ex4.c
3 4 5 10
4 numbers, sum 22
```

```output for=ex4.c input=""
0 numbers, sum 0
```

You will be able to use this module in your next program without changing a single character of it. That is the whole point.
:::
:::

::: challenge 5 A guard checker
Write a program that reads a header file from the standard input and checks its include guard. As an argument, it gets the name of the file, so one starts it with `./ex5 ring-buffer.h < ring-buffer.h`. Rules:

1. The first line that is neither empty nor a comment (`/*` at the beginning up to `*/` in the same line, or `//`) must be `#ifndef NAME`.
2. The next line that is not empty must be `#define NAME`, with the same name.
3. The last line that is not empty must begin with `#endif`.
4. `NAME` must fit the file name: capital letters, and everything that is not a letter or a digit becomes `_`. So `ring-buffer.h` gives `RING_BUFFER_H`.

It prints `ok`, or the first problem: `no #ifndef`, `no matching #define`, `no #endif`, or `the name should be RING_BUFFER_H`. For a problem, it returns 1. (The problem with the name is checked last.) Lines are at most 200 characters long.

::: hint
Comments over several lines, and lines with spaces at the beginning, need no special treatment. They count as normal lines.
:::

::: hint
Store three things while reading: the first and the second line that count, and the last one that is not empty.
:::

::: hint
`sscanf(line, "#ifndef %127s", name) == 1` reads the name. `isalnum` from `ctype.h` says whether a character is a letter or a digit, and `toupper` makes a capital letter.
:::

::: solution
```c file=ex5.c args="ring-buffer.h" input="/* a ring */\n#ifndef RING_BUFFER_H\n#define RING_BUFFER_H\n\nint ring_count(void);\n\n#endif\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LINE = 202, NAME = 128 };

struct header {
    char first[LINE];
    char second[LINE];
    char last[LINE];
};

static bool is_empty(const char *line)
{
    return line[strspn(line, " \t")] == '\0';
}

static bool is_comment(const char *line)
{
    size_t length = strlen(line);

    return strncmp(line, "//", 2) == 0
           || (strncmp(line, "/*", 2) == 0 && length >= 4
               && strcmp(line + length - 2, "*/") == 0);
}

static void read_header(struct header *h)
{
    char line[LINE] = "";
    int counted = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (is_empty(line)) {
            continue;
        }
        strcpy(h->last, line);
        if (counted == 0 && is_comment(line)) {
            continue;
        }
        if (counted == 0) {
            strcpy(h->first, line);
        } else if (counted == 1) {
            strcpy(h->second, line);
        }
        counted++;
    }
}

/* ring-buffer.h becomes RING_BUFFER_H */
static void guard_name(const char *file, char name[NAME])
{
    size_t i = 0;

    for (; file[i] != '\0' && i < NAME - 1; i++) {
        unsigned char c = (unsigned char)file[i];

        name[i] = isalnum(c) ? (char)toupper(c) : '_';
    }
    name[i] = '\0';
}

int main(int argc, char *argv[])
{
    static struct header h;
    char found[NAME] = "";
    char defined[NAME] = "";
    char wanted[NAME] = "";

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 file.h < file.h\n");
        return 1;
    }
    read_header(&h);
    guard_name(argv[1], wanted);

    if (sscanf(h.first, "#ifndef %127s", found) != 1) {
        printf("no #ifndef\n");
    } else if (sscanf(h.second, "#define %127s", defined) != 1
               || strcmp(found, defined) != 0) {
        printf("no matching #define\n");
    } else if (strncmp(h.last, "#endif", 6) != 0) {
        printf("no #endif\n");
    } else if (strcmp(found, wanted) != 0) {
        printf("the name should be %s\n", wanted);
    } else {
        printf("ok\n");
        return 0;
    }
    return 1;
}
```

```output for=ex5.c
/* a ring */
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

int ring_count(void);

#endif
ok
```

```output for=ex5.c args="fan.h" input="#ifndef DEVICE_H\n#define DEVICE_H\nint fan_on(void);\n#endif\n" exit=1
#ifndef DEVICE_H
#define DEVICE_H
int fan_on(void);
#endif
the name should be FAN_H
```

```output for=ex5.c args="a.h" input="#ifndef A_H\n#define B_H\n#endif\n" exit=1
#ifndef A_H
#define B_H
#endif
no matching #define
```

```output for=ex5.c args="a.h" input="int x;\n" exit=1
int x;
no #ifndef
```

Let it run over all your header files. It finds exactly the second mistake from this chapter.
:::
:::

## Quiz [Core]

```quiz
Q: What does `#include` do?
- [x] It copies the text of a file to this place :: Yes, no matter what is in it.
- [ ] It adds the machine code of a library :: This is done by the linker.
- [ ] It tells the compiler to translate the `.c` file with the same name as well :: It knows nothing of that file.
why: Copy and paste, by machine.

Q: Which line belongs into a header file?
- [ ] `int fuel = 0;` :: This is a definition. Two files that include it: "multiple definition".
- [x] `int fuel_level(void);` :: Yes, a declaration.
- [ ] `static int fuel;` :: Then each file gets a variable of its own.
why: Nothing that takes up memory.

Q: What does the include guard protect against?
- [x] That the content arrives twice in the same translation unit :: Yes, for example by way of another header file.
- [ ] That two `.c` files include the same header :: This is allowed and quite normal.
- [ ] That somebody changes the file :: It protects only against repetition.
why: Within one file, the second time is skipped.

Q: Why should `tank.c` include `tank.h`?
- [x] So that the compiler can compare the prototypes with the real functions :: Yes.
- [ ] Otherwise, the linker does not find it :: The linker does not know header files.
- [ ] Otherwise, `main.c` cannot use it :: `main.c` includes the header itself.
why: Both together in one translation unit: only then is a contradiction noticed.
```

## Summary [Core]

::: summary
- `#include` copies text. A header file is the place for declarations that several files need.
- `.h`: types, prototypes, constants, tiny inline functions. `.c`: everything that takes up memory.
- Every header file has an include guard with its own name.
- A `.c` file includes its own header file first.
- Quotation marks for your own files, angle brackets for foreign ones. `-I` adds a folder.
- Include yourself what you use yourself.

| Part | Form |
|---|---|
| guard | `#ifndef TANK_H`, `#define TANK_H`, ..., `#endif` |
| own header | `#include "tank.h"` |
| foreign header | `#include <stdio.h>` |
| further folder | `gcc -Iinclude ...` |
| which files arrive? | `gcc -H -fsyntax-only main.c` |
:::

With three files, everything is still easy to overlook. With thirty, new questions appear: what if `a.h` needs `b.h`, and `b.h` needs `a.h`? How does one keep the translation fast? And why does `math.h` alone not bring `sqrt` with it? The next chapter is about header files in larger programs.
