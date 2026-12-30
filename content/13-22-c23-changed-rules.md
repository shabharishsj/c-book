# C23 changed rules

Here are four short pieces of C. All four are accepted by `gcc -std=c17`. What does `-std=c23` say to each of them? Decide before you read on.

```c
int twice();                            /* A */
int x = twice(4);                       /*    inside a function */

int area(w, h) int w; int h;            /* B */
{ return w * h; }

p = realloc(p, 0);                      /* C */

const char *text = "a=b";               /* D */
char *place = strchr(text, '=');
```

The answers: A is an error. B does not belong to C any more. GCC still understands it for the sake of old programs, and warns. C compiles without a word, and is undefined behaviour now. For D, there is a warning if the C library is new enough, because `place` could be used to change a text that is `const`.

The last four chapters were about things that came in addition. A program that does not use them notices nothing. This chapter is about the other side: rules that have changed, and things that are gone. There are not many, and nearly all of them make C stricter where it was dangerously generous before.

::: goals
- Know which old programs do not compile with C23, and repair them
- Never call `realloc` with the size 0
- Let a macro produce the same structure in several places
- Say what the standard now promises about negative numbers, and what it still does not
:::

## Empty brackets mean "nothing" [Core]

For about fifty years, `int twice();` meant: "There is a function `twice`. I do not say which parameters it has." So the compiler could not check any call. In C23, the brackets mean the same as `(void)`: no parameters.

```c file=brackets.c std=c23 should-fail needs="gcc>=15"
#include <stdio.h>

int twice();

int main(void)
{
    printf("%d\n", twice(4));
    return 0;
}

int twice(int x)
{
    return 2 * x;
}
```

```output for=brackets.c tool=compiler
brackets.c: In function ‘main’:
brackets.c:7:20: error: too many arguments to function ‘twice’; expected 0, have 1
    7 |     printf("%d\n", twice(4));
      |                    ^~~~~ ~
brackets.c:3:5: note: declared here
    3 | int twice();
      |     ^~~~~
brackets.c: At top level:
brackets.c:11:5: error: conflicting types for ‘twice’; have ‘int(int)’
   11 | int twice(int x)
      |     ^~~~~
brackets.c:3:5: note: previous declaration of ‘twice’ with type ‘int(void)’
    3 | int twice();
      |     ^~~~~
```

There are two errors with one cause. First, a call with one argument does not fit to "no parameters". Second, the definition at the end has one parameter, so it contradicts the first line. The repair is one word: `int twice(int x);`.

The same happens with pointers to functions. `void (*callback)()` was often used for "some function or other". Now it means "a function without parameters". So each such pointer needs its true type, for example `void (*callback)(int)`.

And in the other direction: `int main()` is now exactly the same as `int main(void)`. In code that is also compiled as C17, stay with `(void)`, because there the empty brackets still have the old meaning.

## The old way of writing functions is gone [Core]

In the first C, before 1989, a function was written like this:

```c file=old-style.c std=c23 needs="gcc>=15" broken
#include <stdio.h>

int area(width, height)
    int width;
    int height;
{
    return width * height;
}

int main(void)
{
    printf("%d\n", area(3, 4));
    return 0;
}
```

In the brackets, there are only names. The types follow below. This is called the **K&R style**, after Kernighan and Ritchie, who wrote the first book about C. Its weakness: the compiler does not check the arguments against it. It has to accept `area(3)` or `area(3.5, 4)`, and the result is nonsense.

When C89 brought the prototypes, the old form was already marked as out of date. C23 removed it. GCC still accepts it, so that old programs can be compiled, but it warns:

```output for=old-style.c tool=compiler
old-style.c: In function ‘area’:
old-style.c:3:5: warning: old-style function definition [-Wold-style-definition]
    3 | int area(width, height)
      |     ^~~~
```

The repair is always the same: move the types into the brackets. If you have a lot of old code, `-Wold-style-definition` finds all these places, also with `-std=c17`.

::: fun-fact A library that everybody has
zlib is a small library for compressing data. Mark Adler and Jean-loup Gailly published its first version in 1995. Today it is in nearly every computer, phone and browser: PNG pictures and ZIP files are packed with its method.

In 1995, there were still compilers that did not know prototypes. So zlib was written in the K&R style, so that it could be compiled everywhere. This remained so for 28 years. Nobody was disturbed by it, because all compilers accepted the old form.

On 14 April 2023, Mark Adler changed it. In his note about the change, he gave the reason: C2X (this was the name of C23 before it was finished) had removed these definitions, and well-known compilers had begun to warn about them, although the standard had not been published yet. More than twenty files were affected. In August 2023, version 1.3 appeared. The first line in its list of changes says that the K&R definitions were removed.

A change in the language had reached a library that worked perfectly. That is also a part of maintaining software: not only mistakes make work, but also the world around it.
:::

## realloc with size 0 [Core]

What should happen with `realloc(p, 0)`? "Make this memory zero bytes large." You may think of two sensible answers: free it and return `NULL`, or free it and return the address of an empty piece. The problem: there really were both. In a third group of libraries, the call could return `NULL` and do nothing at all. A paper of the C committee from 2019 lists what each system does.

Why is this dangerous? Look at the usual pattern:

```c
char *bigger = realloc(p, size);

if (bigger == NULL) {
    free(p);                    /* no memory: the old piece is still there */
    return NULL;
}
```

Suppose that `size` is 0. If the library frees `p` and returns `NULL`, this code frees `p` a *second* time. If the library does nothing and returns `NULL`, the `free` is necessary. So the same lines are wrong on one system and right on the other.

C17 had said: "Each system may do what it wants." C23 says: it is **undefined behaviour**. The compiler does not notice it:

```c file=zero-size.c std=c23 needs="gcc>=15" broken
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *p = malloc(10);

    if (p == nullptr) {
        return 1;
    }

    char *q = realloc(p, 0);            /* BROKEN - do not copy */

    printf("%s\n", q == nullptr ? "a null pointer" : "an address");
    return 0;
}
```

```output for=zero-size.c
a null pointer
```

This is what glibc does: it frees the memory. Valgrind reports the call as a mistake:

```output for=zero-size.c tool=valgrind match="realloc\(\) with size 0" lines=6-9
[...]
==1224== realloc() with size 0
==1224==    at 0x485807F: realloc (vg_replace_malloc.c:1804)
==1224==    by 0x40011C1: main (zero-size.c:12)
==1224==  Address 0x4a93040 is 0 bytes inside a block of size 10 alloc'd
[...]
```

The rule is short: **if you want to free memory, call `free`.** If the size comes from a calculation, look at it before:

```c
if (size == 0) {
    free(p);
    return nullptr;
}
```

`malloc(0)` was not changed. It is still allowed, and it is implementation-defined whether it returns a null pointer or an address that you must not use.

```quiz
Q: A list has lost its last element. The program calls `realloc(items, 0 * sizeof *items)`. What is right?
- [ ] This is the shortest way to free the memory :: On some systems. In C23, it is undefined.
- [x] It should call `free(items)` and set the pointer to a null pointer :: Yes. This is defined in every version of C.
- [ ] It should call `realloc(items, 1)` :: This works, but it keeps memory that nobody needs.
why: Freeing has a function of its own.
```

## The same structure twice [Core]

In C17, a structure may only be defined once in the same place. If you define it again, it is an error, even if every letter is the same:

```c file=same-twice.c should-fail
struct point {
    int x;
    int y;
};

struct point {
    int x;
    int y;
};

int main(void)
{
    struct point p = {1, 2};

    return p.x;
}
```

```output for=same-twice.c tool=compiler
same-twice.c:6:8: error: redefinition of ‘struct point’
    6 | struct point {
      |        ^~~~~
same-twice.c:1:8: note: originally defined here
    1 | struct point {
      |        ^~~~~
```

With C23, the same file compiles:

```console needs="gcc>=15"
$ gcc -std=c23 -Wall -Wextra -Wpedantic same-twice.c -o same-twice && echo "no complaint"
no complaint
```

The new rule: two definitions with the *same name* and the *same content* are the same type. "Same content" means the same members, with the same names and types, in the same order.

Why would anybody write a structure twice? Not by hand. But a *macro* can do it. Imagine a function that sometimes has no result. It should return a value and also say whether there is one. For an `int`, this would be a structure with a `bool` and an `int`, for a `double` another one. In C23, a macro can produce such a type wherever it is needed:

```c file=maybe.c std=c23 needs="gcc>=15"
#include <stdio.h>

#define MAYBE(type)          \
    struct maybe_##type {    \
        bool there;          \
        type value;          \
    }

static MAYBE(int) half(int number)
{
    if (number % 2 != 0) {
        return (MAYBE(int)){};
    }
    return (MAYBE(int)){.there = true, .value = number / 2};
}

static void show(MAYBE(int) result)
{
    if (result.there) {
        printf("%d\n", result.value);
    } else {
        printf("no result\n");
    }
}

int main(void)
{
    MAYBE(int) first = half(10);

    show(first);
    show(half(7));
    return 0;
}
```

```output for=maybe.c
5
no result
```

`MAYBE(int)` stands there five times, and each time it becomes a complete definition of `struct maybe_int`. In C17, each of them would be a new type, and `half(10)` would not fit to `first`. In C23, they are all the same type. So C has got a simple form of what other languages call *generic types*.

::: mental-model Two forms with the same text
In C17, a structure is like a form with a serial number. If somebody fills in a second one with exactly the same text, it is a different document all the same, because the number is different.

In C23, only the title and the text count. If both are the same, the two sheets are the same document.

**Where this breaks down:** a person would overlook a tiny difference between two forms. The compiler does not. If only one member has another name, the second definition is an error again.
:::

## Addresses that remember const [Core]

`strchr` looks for a character in a text and returns its address. In C17, its prototype has a hole:

```c
char *strchr(const char *text, int c);
```

A `const char *` goes in, and a `char *` comes out. So the function takes the `const` away, and you can write into a text that you should not change. In C23, `strchr` is a macro that looks at the type of its argument, much like your own macros with `_Generic`. For a `const char *`, the result is a `const char *`, and for a `char *`, it is a `char *`:

```c file=keeps-const.c std=c23 needs="gcc>=15" broken
#include <stdio.h>
#include <string.h>

static void cut(const char *line)
{
    char *equals = strchr(line, '=');   /* BROKEN - do not copy */

    if (equals != nullptr) {
        *equals = '\0';
    }
    printf("%s\n", line);
}

int main(void)
{
    char line[] = "speed=9";

    cut(line);
    return 0;
}
```

```output for=keeps-const.c tool=compiler
keeps-const.c: In function ‘cut’:
keeps-const.c:6:20: warning: initialization discards ‘const’ qualifier from pointer target type [-Wdiscarded-qualifiers]
    6 |     char *equals = strchr(line, '=');   /* BROKEN - do not copy */
      |                    ^~~~~~
```

`cut` promises not to change the text, and does it all the same. Up to now, no compiler said anything about it. The new rule holds for `strchr`, `strrchr`, `strstr`, `strpbrk`, `memchr` and `bsearch`, and for functions such as `wcschr` as well. In glibc, it has been there since version 2.43. With an older one, there is no message, as before.

In most cases, the repair is a `const` in front of your own variable: `const char *equals`. If you then get an error at a place that writes, you have found a real mistake.

## What is allowed now [Core]

Some changes went in the other direction. Things that were forbidden for no good reason are allowed now:

```c file=relaxed.c std=c23 needs="gcc>=15"
#include <stdio.h>

/* 1. a parameter that is not used needs no name */
static int on_key(int key, int)
{
    return key + 1;
}

/* 2. a grid that is not const fits a parameter with const */
static int first(const int grid[][3])
{
    return grid[0][0];
}

int main(void)
{
    int grid[2][3] = {{7, 8, 9}};

    for (int i = 0; i < 4; i++) {
        if (i % 2 != 0) {
            goto next;
        }
        printf("%d ", i);
next:                           /* 3. a label at the end of a block */
    }

    switch (on_key(1, 0)) {
    case 2:
        int result = first(grid);       /* 4. a declaration behind a label */

        printf("%d\n", result);
        break;
    }
    return 0;
}
```

```output for=relaxed.c
0 2 7
```

You have met all four before, with a sentence such as "in C17, this is not allowed". In C17, one needs a lone `;` for the third and a block for the fourth.

## Negative numbers: what is promised now [Core]

You learned in [How integers are stored](04-07-how-integers-are-stored.md) that today's computers store negative numbers as two's complement. C17 allowed two other ways as well, for old machines. C23 has cleaned up: **two's complement is the only way.** So some things that were always true in practice are now certain:

- A type with 8 bits goes from -128 to 127, and not perhaps only from -127.
- There is no "negative zero" among the whole numbers.
- `-1` consists of ones only, in every C23 program.

But one is easily led to conclude too much from this. The way of *storing* is fixed now. The rules for *calculating* have not changed:

| | C17 | C23 |
|---|---|---|
| store a negative number | three ways are allowed | two's complement |
| `INT_MAX + 1` | undefined | **still undefined** |
| `-1 << 3` | undefined | **still undefined** |
| `(int8_t)200` | implementation-defined | **still implementation-defined** |
| `-8 >> 1` | implementation-defined | **still implementation-defined** |

So GCC may still assume that a signed calculation never overflows. (In C++20, the last three lines of the table are defined. This is one more point where the two languages differ.)

::: tip How to bring a program to C23
Do it in two steps. First repair everything that already shows with C17:

`gcc -std=c17 -Wall -Wextra -Wstrict-prototypes -Wold-style-definition`

`-Wstrict-prototypes` finds empty brackets, and `-Wold-style-definition` finds K&R definitions. All repairs are valid in both standards. Only when this is quiet, change to `-std=c23`. What is left are mostly two things: a `const` that is missing, and names of your own that are keywords now, such as `bool`. For `bool`, `true` and `false`, delete your own definition and include `<stdbool.h>`. For a variable with the name `nullptr`, choose another name.
:::

```flow alt="Does it compile with C17 without warnings, including strict prototypes and old style definition? If no, repair these first. If yes, switch to C23. Are there errors about bool, true or nullptr? Then include stdbool.h or rename. Otherwise run the tests with sanitizers and Valgrind."
Is C17 quiet with -Wstrict-prototypes? -no-> move the types into the brackets
Is C17 quiet with -Wstrict-prototypes? -yes-> Errors with -std=c23? -yes-> mostly names: bool, true, nullptr
Errors with -std=c23? -no-> Run the tests, also with Valgrind [good]
```

::: in-firmware Do not switch in the middle of a product
A device that has been tested for months is not moved to another standard because of a few nice new words. The project says in its build file `-std=gnu17`, and it stays so. Then a new version of the compiler with a new default changes nothing.

For the *next* product, it is a good question: which compiler do we have, does the manufacturer's library support C23, and do the tools for checking the code know it? If one answer is no, wait.
:::

## Mistakes everyone makes [Core]

::: mistake Silencing the message in place of repairing it
```c
void on_signal(int number);

void (*handler)() = (void (*)())on_signal;      /* BROKEN - do not copy */
```

**What you see:** the error `incompatible pointer type` is gone.

**Why it is bad:** the cast says "I know better". `on_signal` needs an `int`. But a call through this pointer can only be `handler()`, without any argument, because `()` now means "no parameters". The function then reads a number that nobody has given it. This is undefined behaviour.

**The fixed version:** give the pointer its true type: `void (*handler)(int) = on_signal;`.

**How to avoid it:** a cast of a function pointer is nearly always a sign that a type further up is wrong.
:::

::: mistake Believing that signed overflow is defined now
```c
if (a + 1 < a) {                        /* BROKEN - do not copy */
    printf("overflow\n");
}
```

**What you see:** with `-O2`, the message never appears.

**Why:** somebody read "C23 prescribes two's complement" and concluded that the calculation wraps around. But overflow is still undefined, and GCC removes the test.

**How to avoid it:** `if (ckd_add(&b, a, 1))`, or in C17 a check before the addition.
:::

Some shorter ones:

- **Defining a structure twice by hand.** It is allowed, but do not do it. Whoever changes one of the two gets an error. If the two are in different files, there is no message at all, and the two files see different members in the same memory. A header is still the right place.
- **Two structures without a name.** `struct { int x; } a, b;` have the same type, but in two separate declarations, they are different types, also in C23.
- **Relying on GCC still accepting K&R.** Other compilers do not have to, and a later GCC may be stricter.

::: wondering
**Do old programs run differently with C23?** Nearly never. Most changes lead to a message while compiling. One exception: `strtol("0b101", NULL, 0)` gives 5 now, because it understands binary numbers. Before, it gave 0.

**Why was `realloc(p, 0)` not simply defined?** Then some libraries would have had to change, and programs that rely on their behaviour would have been broken. The committee chose to warn everybody off instead.

**What comes after C23?** The next version has the working name C2Y. Things like named loops for `break` are planned. With GCC 15, one can try some of it with `-std=c2y`. It is not finished, so do not use it in real programs.
:::

## News about floating-point numbers [Deeper]

C23 has taken over the current standard for floating-point numbers, IEEE 754 from 2019 (IEC 60559). For ordinary programs, hardly anything changes. These things are worth knowing:

- **A better maximum.** `fmax(1.0, NAN)` gives 1: it hides the missing value. The new `fmaximum(1.0, NAN)` gives NaN, so that one notices it. If you do want to ignore NaN, `fmaximum_num` says so in its name. The same exists for the minimum.
- **Names for limits.** `DBL_NORM_MAX` is the largest normal number. The macros `INFINITY` and `NAN` are now also in `<float.h>`.
- **Asking the compiler.** `__STDC_IEC_60559_BFP__` is defined if it keeps to the IEEE rules. The old name `__STDC_IEC_559__` is out of date.
- **New types** such as `_Float64`, which has exactly 64 bits by definition, are possible. They are optional.

```c file=floats.c std=c23 needs="gcc>=15" flags="-lm"
#include <float.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    double missing = NAN;

    printf("%.1f\n", fmax(1.0, missing));
    printf("%.1f\n", fabs(fmaximum(1.0, missing)));
    printf("%.1f\n", fmaximum_num(1.0, missing));
    printf("%d\n", DBL_NORM_MAX == DBL_MAX);
#ifdef __STDC_IEC_60559_BFP__
    printf("IEEE rules\n");
#endif
    return 0;
}
```

```output for=floats.c
1.0
nan
1.0
1
IEEE rules
```

The names are easily confused. `fmaximum` is the strict one, and `fmaximum_num` the forgiving one. (`fabs` is only there so that the output is not `-nan` on some systems.)

## The exact rules [Expert]

- Compatibility of structures now also counts inside of *one* file and across scopes: same tag, and members that correspond one to one, with compatible types and the same names. Between different files, C17 already had this rule, as you know from [Compatible types and _Generic](13-05-compatible-types-and-generic.md).
- For enums, all constants must have the same names and values. For unions, the order of the members does not count between different files, but it does within one.
- A `struct` without a tag is never the same type as another one in the same file.
- `()` in a definition was also in C17 a function without parameters, but calls of it were not checked.
- `...` may now stand alone: `void f(...)`. And `va_start` needs only its first argument.
- `INT_MIN` was allowed to be `-INT_MAX` in C17. In C23, it is `-INT_MAX - 1`. Trap representations for `int` are only possible with padding bits. (C23 calls them *non-value representations*.)
- Trigraphs were removed. They were turned off in `gnu` modes for a long time.
- In C23, `call_once` and `once_flag` are also in `<stdlib.h>`.

## Exercises [Core]

Save your answers in `my-work/13-22/`, and check them from there with
`python3 ../../tools/try.py 13-22 1`. The script uses `-std=c23`, so you need GCC 14 or newer. The programs were tested with GCC 15.

::: exercise 1 Predict, then use another type
What does this program print?

```c file=ex1-start.c std=c23 needs="gcc>=15"
#include <stdio.h>

#define PAIR(type) struct pair_##type { type a; type b; }

static PAIR(int) swapped(PAIR(int) p)
{
    return (PAIR(int)){p.b, p.a};
}

int main(void)
{
    PAIR(int) p = {3, 8};
    PAIR(int) q = swapped(p);

    printf("%d %d %zu\n", q.a, q.b, sizeof q);
    return 0;
}
```

```output for=ex1-start.c predict
8 3 8
```

Change the program: it should work with pairs of `double` in place of `int`, begin with 1.5 and 2.5, and print `2.5 1.5 16`. Save it as `ex1.c`.

::: hint
The macro can stay as it is. Which name does `PAIR(double)` give to the structure?
:::

::: solution
```c file=ex1.c std=c23 needs="gcc>=15" flags="-Wshadow -Wconversion"
#include <stdio.h>

#define PAIR(type) struct pair_##type { type a; type b; }

static PAIR(double) swapped(PAIR(double) p)
{
    return (PAIR(double)){p.b, p.a};
}

int main(void)
{
    PAIR(double) p = {1.5, 2.5};
    PAIR(double) q = swapped(p);

    printf("%.1f %.1f %zu\n", q.a, q.b, sizeof q);
    return 0;
}
```

```output for=ex1.c
2.5 1.5 16
```

`##` joins two pieces to one name, so it becomes `struct pair_double`. Both types can be used in the same program.
:::
:::

::: exercise 2 A search that may find nothing
Complete `find`. It returns the position of the first number that is larger than `limit`, or "nothing". Use the macro `MAYBE`. Save it as `ex2.c`.

```c file=ex2-starter.c std=c23 needs="gcc>=15" starter
#include <stdio.h>

#define MAYBE(type) struct maybe_##type { bool there; type value; }

static MAYBE(int) find([[maybe_unused]] const int *numbers,
                       [[maybe_unused]] int count,
                       [[maybe_unused]] int limit)
{
    /* your code here */
    return (MAYBE(int)){};
}

int main(void)
{
    int numbers[] = {3, 9, 4, 12};

    for (int limit = 0; limit <= 15; limit += 5) {
        auto place = find(numbers, 4, limit);

        if (place.there) {
            printf("%d: place %d\n", limit, place.value);
        } else {
            printf("%d: nothing\n", limit);
        }
    }
    return 0;
}
```

It should print

```
0: place 0
5: place 1
10: place 3
15: nothing
```

::: hint
The last line of the function is already right for "nothing". Only the loop in front of it is missing.
:::

::: solution
```c file=ex2.c std=c23 needs="gcc>=15" flags="-Wshadow -Wconversion"
#include <stdio.h>

#define MAYBE(type) struct maybe_##type { bool there; type value; }

static MAYBE(int) find(const int *numbers, int count, int limit)
{
    for (int i = 0; i < count; i++) {
        if (numbers[i] > limit) {
            return (MAYBE(int)){.there = true, .value = i};
        }
    }
    return (MAYBE(int)){};
}

int main(void)
{
    int numbers[] = {3, 9, 4, 12};

    for (int limit = 0; limit <= 15; limit += 5) {
        auto place = find(numbers, 4, limit);

        if (place.there) {
            printf("%d: place %d\n", limit, place.value);
        } else {
            printf("%d: nothing\n", limit);
        }
    }
    return 0;
}
```

```output for=ex2.c
0: place 0
5: place 1
10: place 3
15: nothing
```

The advantage over a special value such as -1: nobody can use it by mistake as a position. The advantage over a second parameter with an address: the result is one thing.
:::
:::

::: exercise 3 A program from 1988
This program was written before the first standard. Bring it to C23. It should compile without a warning, and print the same as in those days: `12 24`. Give each parameter the right type, and do not use any cast. Save it as `ex3.c`.

```c file=ex3-starter.c std=c23 needs="gcc>=15" starter
#include <stdio.h>

int apply();
int twice();

int main()
{
    printf("%d %d\n", twice(6), apply(twice, 12));
    return 0;
}

int apply(function, value)
    int (*function)();
    int value;
{
    return function(value);
}

int twice(x)
    int x;
{
    return x + x;
}
```

::: hint
Begin with `twice`, which is easier: once at the top as a prototype, and once at the definition.
:::

::: hint
The first parameter of `apply` is a pointer to a function that takes an `int` and returns an `int`.
:::

::: solution
```c file=ex3.c std=c23 needs="gcc>=15" flags="-Wshadow -Wconversion"
#include <stdio.h>

int apply(int (*function)(int), int value);
int twice(int x);

int main()
{
    printf("%d %d\n", twice(6), apply(twice, 12));
    return 0;
}

int apply(int (*function)(int), int value)
{
    return function(value);
}

int twice(int x)
{
    return x + x;
}
```

```output for=ex3.c
12 24
```

`main()` may stay, because the empty brackets are right in C23. This program is valid in C17 as well.
:::
:::

::: exercise 4 From an empty file
Write a list of whole numbers that grows and shrinks, and that never calls `realloc` with 0. The heart of `ex4.c` is this function:

```c
/* Changes the number of elements. With 0, the memory is freed.
   false if there is not enough memory: then nothing has changed. */
[[nodiscard]] static bool resize(struct list *list, size_t count);
```

`struct list` has two members, `int *items` and `size_t count`. New elements are 0. The program reads commands from the input until the end: `size N` changes the number, and `set I V` writes the value `V` to the position `I`, counted from 0. If the position does not exist, it prints `no such place`. `show` prints all elements in one line with a space behind each one, or `empty`. For the input

```
show
size 3
set 1 7
set 3 8
show
size 0
show
size 1
show
```

it prints

```
empty
no such place
0 7 0 
empty
0 
```

::: hint
In `resize`, first treat the case 0, and return. Do not forget to set `items` to a null pointer there.
:::

::: hint
With a null pointer, `realloc` works like `malloc`. So the first growing needs no special case.
:::

::: hint
Multiplying the count by the size of an `int` can overflow. There is a macro for that.
:::

::: solution
```c file=ex4.c std=c23 needs="gcc>=15" flags="-Wshadow -Wconversion" input="show\nsize 3\nset 1 7\nset 3 8\nshow\nsize 0\nshow\nsize 1\nshow\n"
#include <stdckdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct list {
    int *items;
    size_t count;
};

/* Changes the number of elements. With 0, the memory is freed.
   false if there is not enough memory: then nothing has changed. */
[[nodiscard]] static bool resize(struct list *list, size_t count)
{
    size_t bytes = 0;

    if (count == 0) {
        free(list->items);
        *list = (struct list){};
        return true;
    }
    if (ckd_mul(&bytes, count, sizeof *list->items)) {
        return false;
    }

    int *items = realloc(list->items, bytes);

    if (items == nullptr) {
        return false;
    }
    for (size_t i = list->count; i < count; i++) {
        items[i] = 0;
    }
    list->items = items;
    list->count = count;
    return true;
}

static void show(const struct list *list)
{
    if (list->count == 0) {
        printf("empty\n");
        return;
    }
    for (size_t i = 0; i < list->count; i++) {
        printf("%d ", list->items[i]);
    }
    printf("\n");
}

int main(void)
{
    struct list list = {};
    char line[80] = {};

    while (fgets(line, sizeof line, stdin) != nullptr) {
        size_t place = 0;
        int value = 0;

        if (sscanf(line, "size %zu", &place) == 1) {
            if (!resize(&list, place)) {
                printf("no memory\n");
            }
        } else if (sscanf(line, "set %zu %d", &place, &value) == 2) {
            if (place < list.count) {
                list.items[place] = value;
            } else {
                printf("no such place\n");
            }
        } else if (strncmp(line, "show", 4) == 0) {
            show(&list);
        }
    }
    free(list.items);
    return 0;
}
```

```output for=ex4.c
show
empty
size 3
set 1 7
set 3 8
no such place
show
0 7 0
size 0
show
empty
size 1
show
0
```

`free` with a null pointer does nothing, so the last line needs no check.
:::
:::

::: challenge 5 The translator for old functions
Write `ex5.c`, which turns K&R function heads into modern ones. Each line of the input contains one complete head, for example

```
int area(width, height) int width; int height;
char *copy(text, n) char *text;
void stop()
```

and the program prints

```
int area(int width, int height);
char *copy(char *text, int n);
void stop(void);
```

The rules:

- Before the first `(` stands the type of the function with its name. It is copied as it is.
- In the brackets, there are at most 8 names, separated by commas and perhaps spaces.
- Behind the brackets, there are declarations for the parameters, each with exactly one name, ending with `;`. The order may be different from that in the brackets. The name is the last word of the declaration, and there may be a `*` directly in front of it.
- A parameter may have no declaration. In old C, it was an `int` then. In the example, this is the case for `n`.
- Lines have at most 198 characters, and are always well formed.

::: hint
Go through the names in the brackets in their order. For each one, look for its declaration. If there is none, print `int name`.
:::

::: hint
How do you find the name in a declaration? Go to its end, and then backwards as long as there are letters, digits or `_`. Compare the length, too: `w` is not `width`.
:::

::: hint
`strcspn(text, ";")` gives the length up to the next semicolon. `"%.*s"` prints a piece of a text.
:::

::: solution
```c file=ex5.c std=c23 needs="gcc>=15" flags="-Wshadow -Wconversion" input="int area(width, height) int width; int height;\nchar *copy(text, n) char *text;\nvoid stop()\n"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* A piece of a text, without a '\0' at its end. */
struct piece {
    const char *start;
    int length;
};

static bool in_name(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* The next name at or behind *p. Moves *p behind it. Length 0 if there is none before ')'. */
static struct piece next_name(const char **p)
{
    while (**p == ' ' || **p == ',') {
        (*p)++;
    }

    struct piece name = {.start = *p};

    while (in_name(**p)) {
        (*p)++;
        name.length++;
    }
    return name;
}

/* The declaration that ends with this name. Length 0 if there is none. */
static struct piece find_declaration(const char *text, struct piece name)
{
    while (true) {
        text += strspn(text, " ");

        int length = (int)strcspn(text, ";");

        if (text[length] == '\0') {
            return (struct piece){};
        }

        int begin = length;

        while (begin > 0 && in_name(text[begin - 1])) {
            begin--;
        }
        if (length - begin == name.length
            && strncmp(text + begin, name.start, (size_t)name.length) == 0) {
            return (struct piece){.start = text, .length = length};
        }
        text += length + 1;
    }
}

static void translate(const char *line)
{
    const char *open = strchr(line, '(');
    const char *close = strchr(line, ')');

    if (open == nullptr || close == nullptr) {
        return;
    }

    const char *p = open + 1;
    int count = 0;

    printf("%.*s", (int)(p - line), line);
    for (auto name = next_name(&p); name.length > 0; name = next_name(&p)) {
        auto found = find_declaration(close + 1, name);

        printf("%s", count > 0 ? ", " : "");
        if (found.length > 0) {
            printf("%.*s", found.length, found.start);
        } else {
            printf("int %.*s", name.length, name.start);
        }
        count++;
    }
    printf("%s);\n", count == 0 ? "void" : "");
}

int main(void)
{
    char line[200] = {};

    while (fgets(line, sizeof line, stdin) != nullptr) {
        translate(line);
    }
    return 0;
}
```

```output for=ex5.c
int area(width, height) int width; int height;
int area(int width, int height);
char *copy(text, n) char *text;
char *copy(char *text, int n);
void stop()
void stop(void);
```

```output for=ex5.c input="long mix(w, width, c) char c; double width; unsigned long w;\n"
long mix(w, width, c) char c; double width; unsigned long w;
long mix(unsigned long w, double width, char c);
```

`strchr` keeps the `const` here, so `open` and `close` must be `const char *`. In C17, nobody would have noticed a missing one.
:::
:::

## Quiz [Core]

```quiz
Q: What does `int read_value();` mean in C23?
- [ ] a function with unknown parameters :: That was the meaning up to C17.
- [x] a function without parameters :: Yes. It is the same as `int read_value(void);`.
- [ ] It is no longer allowed :: It is allowed, and means something else than before.
why: A call with an argument is an error now.

Q: Which line is undefined behaviour in C23?
- [ ] `p = realloc(NULL, 10);` :: This is the same as `malloc(10)`.
- [ ] `free(NULL);` :: This does nothing, in every version of C.
- [x] `p = realloc(p, 0);` :: Yes. Up to C17, each library could decide. Now, there is no promise at all.
why: For freeing, there is `free`.

Q: C23 prescribes two's complement. What follows from this?
- [x] `INT_MIN` is always `-INT_MAX - 1` :: Yes. The way of storing is fixed.
- [ ] `INT_MAX + 1` is `INT_MIN` :: Overflow of signed numbers is still undefined.
- [ ] `-1 << 3` is -8 :: This is defined in C++20, but not in C23.
why: Storing and calculating are two different questions.

Q: In one file, `struct size { int w; int h; };` stands twice. What does C23 say?
- [ ] an error, as before :: Only if the content is different.
- [ ] They are two different types with the same name :: That would be confusing. They are the same type.
- [x] It is allowed, and both are the same type :: Yes. Same name and same content.
why: This makes macros such as `MAYBE(int)` possible.

Q: `const char *t = "a=b"; char *p = strchr(t, '=');` With a new library and C23, there is a warning. What is the best repair?
- [ ] `char *p = (char *)strchr(t, '=');` :: This only silences the message.
- [x] `const char *p = strchr(t, '=');` :: Yes. The text must not be changed, so its parts must not either.
- [ ] leave out the `const` of `t` :: Then the compiler would help you even less.
why: The result now has a `const` if the argument has one.
```

## Summary [Core]

::: summary
- `()` means `(void)`. Function pointers need their parameters, too.
- K&R definitions are no longer C. GCC still accepts them with a warning.
- `realloc(p, 0)` is undefined behaviour. Call `free`.
- Structures with the same name and the same content are the same type.
- `strchr` and its relatives keep the `const`.
- Two's complement is fixed for storing. Signed overflow is still undefined.

| Old | New |
|---|---|
| `int f();` for "I do not say" | `int f(int x);` |
| `int f(x) int x; { ... }` | `int f(int x) { ... }` |
| `realloc(p, 0)` | `free(p);` |
| `char *p = strchr(const_text, c);` | `const char *p = ...` |
| `label: ;` at the end of a block | `label:` |
| find old places | `-Wstrict-prototypes -Wold-style-definition` |
| a maximum that shows a missing value | `fmaximum(a, b)` |
:::

That was the last chapter about the language itself. You now know C from the first `printf` to the newest standard, with its sharp edges. In the wrap-up of this part, you use the most important tools together: you take apart messages that somebody else has sent, and whom you do not trust.
