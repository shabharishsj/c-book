# C23 new keywords

Which of these two numbers is larger? Do not count the digits, only look:

```
#define LIMIT_A 268435456
#define LIMIT_B 26843545600
```

And how many zeros does this mask have between the two groups of ones?

```
#define MASK 0b11000000000011
```

A person has to put a finger on the screen and count. For the compiler, it is easy, and that is the problem: a number with two zeros too many is still a perfectly correct number. In C23, you can write the same numbers like this:

```c
#define LIMIT_A 268'435'456
#define LIMIT_B 26'843'545'600
#define MASK    0b11'0000'0000'0011
```

```layers alt="The mask in four groups: 11 for bits 13 and 12, 0000 for bits 11 to 8, 0000 for bits 7 to 4, 0011 for bits 3 to 0."
`11` | `0000` | `0000` | `0011`
13, 12 | 11 to 8 | 7 to 4 | 3 to 0
```

Now one can see it: four zeros, four zeros and two more, so ten. And one can read off which bits are set: 13, 12, 1 and 0. C23 brings a number of small things that make programs easier to read and safer. This chapter is about the first group: words and spellings that you can learn in a few minutes, and use at once if your compiler is new enough.

::: goals
- Switch C23 on, and know which version of GCC is needed for what
- Read and write `0b1010'0101`, `nullptr`, `{}` and `static_assert`
- Know why `bool` as a keyword breaks old programs
- Write code that works in C17 and in C23
:::

## Switching to C23 [Core]

C23 is the newest finished standard of C. It was published in 2024. You switch it on with `-std=c23`:

```c file=which.c std=c23 needs="gcc>=15"
#include <stdio.h>

int main(void)
{
    printf("%ld\n", __STDC_VERSION__);
    return 0;
}
```

```output for=which.c
202311
```

The number contains a year and a month, as you know it from `201710L` for C17. (GCC 14 and older print `202000` here, because the standard was not finished when these versions were made. So in an `#if`, do not ask for exactly `202311L`, but for "larger than C17", as you will see below.)

The compilers did not learn everything at once. So it depends on the version what you can use. (You do not have to know these words yet. This chapter and the next ones explain them.)

| GCC | What was added |
|---|---|
| 9 | the option `-std=c2x`. At that time, nobody knew the final year. |
| 10 to 12 | the first attributes such as `[[deprecated]]`, then `1'000` and `#elifdef` |
| 13 | `nullptr`, `bool` and others as keywords, `{}`, `constexpr`, `auto`, `typeof`, enums with a type |
| 14 | the name `-std=c23`, `_BitInt`, `<stdckdint.h>` |
| 15 | `#embed`. C23 is now the default if you write no `-std`. |

The new functions of the *library* do not come with GCC, but with the C library of the system. They have a chapter of their own.

`gcc --version` tells you what you have. The programs in this chapter and the next ones were run with GCC 15. The older versions in the table come from the lists of changes of GCC, and were not tried out here. **The rest of the book stays with C17**, because many companies and nearly all manufacturers of chips still use it, and older versions too.

## Numbers that can be read [Core]

### Digit separators

Between two digits, there may be an apostrophe `'`. The compiler ignores it:

```c file=numbers.c std=c23 needs="gcc>=14"
#include <stdio.h>

int main(void)
{
    long long people = 8'200'000'000;
    unsigned int colour = 0xFF'80'00;
    unsigned int mask = 0b1111'0000;

    printf("%lld\n", people);
    printf("%x\n", colour);
    printf("%u\n", mask);
    printf("%b\n", mask);
    return 0;
}
```

```output for=numbers.c
8200000000
ff8000
240
11110000
```

You decide how large the groups are. The usual ones are three digits in decimal, two or four in hex, and four or eight in binary. The apostrophe works in every number, also in `3.141'592'65`. It must have a digit on both sides, so `'100` and `0x'FF` are wrong.

It exists only in the source text. `printf` does not print it, and `scanf` does not understand it.

### Binary numbers

`0b1111'0000` begins with `0b`, and then come the bits. GCC has allowed this for a long time as an extension, but only since C23 is it a part of the language. The counterpart for printing is `%b`. (It belongs to the library, not to the compiler. On Linux, it has been there since version 2.35 of the C library, which is in Ubuntu 22.04 and newer. `%#b` puts `0b` in front.)

::: fun-fact Six years for one character
Commas between groups of digits are an old idea: 7,237,498,123. Why did programming languages not have that for so long? Because the characters were already taken.

In May 2007, Lawrence Crowl proposed separators to the C++ committee. He wanted the underscore: `7_237_498_123`. Many other languages do it that way today. But C++ was just getting another new feature: one could put an ending of one's own directly behind a number, to say what it means, for example `5_km` for kilometres. And in a hex number, letters are digits. So what is `0xdead_beef_db`? A number with separators, or a number with the ending `_db`? Nobody could say.

Other papers followed, with other solutions: a double point as a marker, spaces, a backslash. The comma was impossible, because `f(10,000)` already means "two arguments". In 2013, the committee agreed on the apostrophe, which Daveed Vandevoorde had suggested. It has no meaning in the middle of a number, so nothing could be confused. He said that one can see it as an "upper comma". It came into C++14, and ten years later into C23, in the same form. So numbers in common headers can be read by both languages.
:::

## bool, true and false [Core]

In C17, `bool` came from the header `<stdbool.h>`. Now it is a word of the language, and the header is not necessary any more:

```c file=words.c std=c23 needs="gcc>=14"
#include <stdio.h>

static bool is_even(int number)
{
    return number % 2 == 0;
}

int main(void)
{
    bool found = false;

    if (is_even(10)) {
        found = true;
    }
    printf("%d\n", found);
    return 0;
}
```

```output for=words.c
1
```

The old `#include <stdbool.h>` still works. It does nothing any more. So good C17 programs are not disturbed.

But there are programs from the time before `stdbool.h`, or from people who did not know it. They made a `bool` of their own:

```c file=own-bool.c std=c23 should-fail needs="gcc>=14"
#include <stdio.h>

typedef int bool;

int main(void)
{
    bool ready = 1;

    printf("%d\n", ready);
    return 0;
}
```

```output for=own-bool.c tool=compiler
own-bool.c:3:13: error: ‘bool’ cannot be defined via ‘typedef’
    3 | typedef int bool;
      |             ^~~~
own-bool.c:3:13: note: ‘bool’ is a keyword with ‘-std=c23’ onwards
own-bool.c:3:1: warning: useless type name in empty declaration
    3 | typedef int bool;
      | ^~~~~~~
```

This is one of the two reasons why many old programs could not be compiled any more when GCC 15 made C23 the default. (You know the other one: a prototype such as `int add();` with nothing in the brackets now means "no parameters". Both are in the story in [GCC: stages and warnings](11-01-gcc-stages-and-warnings.md).)

There are two ways to repair it. If you have to compile the program quickly, take the older standard, with `-std=c17`, or with `-std=gnu17` if it also uses extensions of GCC. If you maintain it, delete the `typedef`, and include `<stdbool.h>`. Then it is right in both standards. But be careful: `int` has four bytes, and the real `bool` has one. If such a value is in a structure that is written into a file or sent to a chip, the layout changes. There, keep the `int`, and give it another name than `bool`.

## nullptr [Core]

C has always had a strange way of writing "points to nothing": the number 0, or `NULL`. And `NULL` is a macro. In one library it is `((void *)0)`, and in another one simply `0`. Both are allowed.

Mostly this makes no difference. But sometimes the *type* counts. You know `_Generic`, which chooses by the type:

```c file=show.c std=c23 needs="gcc>=14"
#include <stddef.h>
#include <stdio.h>

static void show_int(int number)
{
    printf("the number %d\n", number);
}

static void show_address(const int *p)
{
    printf("%s\n", p == nullptr ? "no address" : "an address");
}

static void show_nothing(nullptr_t)
{
    printf("nothing\n");
}

#define show(x) _Generic((x),    \
        int: show_int,           \
        int *: show_address,     \
        nullptr_t: show_nothing)(x)

int main(void)
{
    int value = 7;
    int *p = nullptr;

    show(value);
    show(&value);
    show(p);
    show(0);
    show(nullptr);
    return 0;
}
```

```output for=show.c
the number 7
an address
no address
the number 0
nothing
```

Look at the last two lines. `0` is an `int` first of all, even if you meant an address. `nullptr` is never a number. It has a type of its own, `nullptr_t` from `<stddef.h>`, and it is converted into every type of pointer.

(One more thing from C23 is in this program: the parameter of `show_nothing` has no name, because it is not used. This is allowed now in a definition.)

A second place is functions with `...`. Imagine a function `print_all("a", "b", NULL)` that prints texts until it finds a null pointer as the end mark. For the arguments behind the dots, the compiler does not know which type is expected. If `NULL` is the plain number `0` in a library, an `int` with 4 bytes is handed over. But the function fetches an address with `va_arg`, so 8 bytes. `nullptr` always has the right size.

And if you confuse numbers and addresses, the compiler now stops you:

```c file=no-number.c std=c23 should-fail needs="gcc>=14"
int main(void)
{
    int count = nullptr;

    return count;
}
```

```output for=no-number.c tool=compiler
no-number.c: In function ‘main’:
no-number.c:3:17: error: incompatible types when initializing type ‘int’ using type ‘typeof (nullptr)’
    3 |     int count = nullptr;
      |                 ^~~~~~~
```

With `NULL`, this would have been a warning in one library, and nothing at all in another one.

`NULL` is not forbidden and not out of date. In new code for C23, take `nullptr`. In C17 code, stay with `NULL`.

```quiz
Q: What is `nullptr`?
- [ ] a macro for `0` :: That is one of the permitted forms of `NULL`.
- [ ] a variable in `<stddef.h>` :: The header contains only the *type* `nullptr_t`. The word itself is a part of the language.
- [x] a constant with a type of its own that fits every pointer :: Yes. And it does not fit an `int`.
why: The type is the whole purpose. `0` is a number first, and `nullptr` never is one.
```

## Shorter spellings [Core]

C11 added several words that began with an underscore and a capital letter, so that they could not collide with names in existing programs. Headers then defined nicer names for them. In C23, the nicer names are the real ones:

| C11 and C17 | C23 | Meaning |
|---|---|---|
| `_Bool` | `bool` | true or false |
| `_Static_assert(x, "text")` | `static_assert(x)` | check while compiling. The text may be left out. |
| `_Alignas(16)` | `alignas(16)` | place at an address that is divisible by 16 |
| `_Alignof(int)` | `alignof(int)` | which alignment does the type need? |
| `_Thread_local` | `thread_local` | each thread has its own variable |

The old spellings still work. All of them together:

```c file=short-forms.c std=c23 needs="gcc>=14"
#include <stdint.h>
#include <stdio.h>

struct message {
    uint8_t kind;
    uint8_t length;
    uint16_t value;
};

static_assert(sizeof(struct message) == 4);
static_assert(sizeof(int) >= 4, "this program calculates with 32 bits");

static thread_local int errors = 0;

int main(void)
{
    alignas(16) unsigned char buffer[20] = {};

    printf("%zu\n", alignof(uint16_t));
    printf("%d\n", (int)((uintptr_t)buffer % 16));
    printf("%d %d\n", errors, buffer[19]);
    return 0;
}
```

```output for=short-forms.c
2
0
0 0
```

No header is needed for these words. If a check fails, the message without a text looks like this:

```c file=check-fails.c std=c23 should-fail needs="gcc>=14"
#include <stdint.h>

struct message {
    uint8_t kind;
    uint32_t value;
};

static_assert(sizeof(struct message) == 5);

int main(void)
{
    return 0;
}
```

```output for=check-fails.c tool=compiler
check-fails.c:8:1: error: static assertion failed
    8 | static_assert(sizeof(struct message) == 5);
      | ^~~~~~~~~~~~~
```

GCC shows the line with the condition. (The real size is 8, because of the padding bytes.) So the text is only needed if the *reason* is not clear from the condition.

::: mental-model A word that moves into the house
Think of the language as a house and of the headers as a garden shed. For twelve years, `static_assert` lived in the shed `<assert.h>`. Whoever needed it had to go out and fetch it (`#include`). Now it has a room in the house. The shed is still standing, with a note on the door: "has moved in".

**Where this breaks down:** a word in the shed bothers nobody who does not go there. A word in the house takes away a name from *everybody*. That is why your own variable can no longer be called `bool`, `true` or `nullptr`.
:::

## Empty braces [Core]

`= {}` sets everything to zero. In C17, at least one value had to stand between the braces, so people wrote `{0}`. In the program above, you saw it with an array. It works for everything:

```c file=empty.c std=c23 needs="gcc>=14"
#include <stdio.h>

struct point {
    int x;
    int y;
};

struct drawing {
    struct point corner;
    const char *title;
    double scale;
};

int main(void)
{
    struct drawing d = {};
    int count = 0;

    if (scanf("%d", &count) != 1 || count < 1 || count > 100) {
        return 1;
    }

    int values[count] = {};

    printf("%d %d %.1f\n", d.corner.x, d.corner.y, d.scale);
    printf("%s\n", d.title == nullptr ? "no title" : d.title);
    printf("%d\n", values[count - 1]);
    d = (struct drawing){.title = "map"};
    printf("%s %d\n", d.title, d.corner.x);
    return 0;
}
```

```output for=empty.c input="12\n"
12
0 0 0.0
no title
0
map 0
```

What is new compared to `{0}`?

- You do not have to think about the first member. With `{0}`, GCC sometimes warns, for example with `-Wmissing-braces`, if this member is a structure itself.
- It works for arrays with a variable length, such as `values[count]`. These could not have a start value at all before. (Only the empty braces are allowed there, no values.)
- For a union, all bytes are set to zero, also those that do not belong to the first member.

## One program for both standards [Core]

Libraries are compiled by many people with many compilers. They can ask for the version, and offer a replacement:

```c file=both.c
#include <stddef.h>
#include <stdio.h>

#if __STDC_VERSION__ <= 201710L
#include <assert.h>
#include <stdbool.h>
#define nullptr NULL
#endif

static_assert(sizeof(int) >= 4, "needs 32 bits");

static bool is_set(const int *p)
{
    return p != nullptr;
}

int main(void)
{
    int value = 3;

    printf("%d %d\n", is_set(&value), is_set(nullptr));
    return 0;
}
```

```output for=both.c
1 0
```

`201710L` is C17, so the replacements are only defined for C17 and older. The output above was made with `-std=c17`. With C23, the result is the same:

```console needs="gcc>=14"
$ gcc -std=c23 -Wall -Wextra -Wpedantic both.c -o both && ./both
1 0
```

It is a bridge with limits. For `nullptr`, `NULL` is a good replacement in most cases, but `_Generic` will see the difference. For `1'000`, there is no replacement at all, because a macro cannot change how a number is written. So the simplest way for a project is: decide on *one* standard, write it into the build file, and keep to it.

And if you want to know which places in a C17 program will be trouble in C23, ask GCC. Compile it once with `gcc -std=c23 -Wall -Wextra -fsyntax-only file.c`. With `-fsyntax-only`, GCC only looks for errors and does not make a file. In the other direction, `-Wc11-c23-compat` warns in a C23 program about everything that C17 does not have.

::: in-firmware Registers that look like the data sheet
In the data sheet of a chip, a register is drawn as a row of bits in groups. With C23, the code can look the same:

```c
#define MODE_MASK   0b0000'0011
#define SPEED_FAST  0b0000'1100
#define BAUD_RATE   115'200
#define CLOCK_HZ    72'000'000
```

A missing zero in `72000000` is hard to see, and then the serial interface runs at the wrong speed. In `72'000'000`, it is easy to see. But first check whether the compiler of the manufacturer can do it. Many are based on older versions of GCC. `0b` mostly works all the same, as an extension.
:::

## Mistakes everyone makes [Core]

::: mistake An own name that is now a keyword
```c
int true = 1;                   /* BROKEN in C23 - do not copy */
struct settings { char *nullptr; };
```

**What you see:** `expected identifier`, and often further messages that make no sense.

**Why:** eleven ordinary words are now keywords: `alignas`, `alignof`, `bool`, `constexpr`, `false`, `nullptr`, `static_assert`, `thread_local`, `true`, `typeof` and `typeof_unqual`.

**How to avoid it:** do not use these names in new C17 programs either.
:::

::: mistake The apostrophe in the wrong place
```c file=apostrophe.c std=c23 should-fail needs="gcc>=14"
int main(void)
{
    int limit = 1''000;

    return limit;
}
```

```output for=apostrophe.c tool=compiler
apostrophe.c: In function ‘main’:
apostrophe.c:3:17: error: adjacent digit separators
    3 |     int limit = 1''000;
      |                 ^
```

**Why:** two apostrophes one after the other are not allowed, and neither is one at the beginning or at the end. Exactly one between two digits.

**How to avoid it:** if a message speaks of "digit separators" or of a "missing terminating ' character", look at your numbers.
:::

Some shorter ones:

- **Compiling without `-std=c23`.** With `-std=c17`, `1'000` is a strange error, because `'000'` looks like a character constant.
- **Zeros in front for a neat column.** `0'755` is still octal, so 493. The apostrophe does not change that.
- **`true` in `#if`.** In C23, `#if true` is right. In C17, without `stdbool.h`, `true` is an unknown name there, and becomes 0.

::: wondering
**Why did they not make `bool` a keyword at once, in 1999?** Because thousands of programs had their own `bool`, and all of them would have been broken. So C99 chose `_Bool`, a name that nobody had used, and put `bool` into a header. After more than twenty years, the committee thought that few of these programs were left.

**Do I have to rewrite my C17 programs?** No. Nearly all good C17 programs are also valid in C23. The places where it is different are the subject of the last chapter about C23.

**Is a program faster with C23?** No. This is about writing and checking. The machine code is the same.
:::

## The exact rules [Expert]

- `true` and `false` have the type `bool` in C23. In C17, the macros were plain `int` constants. In calculations, they are converted to `int` as before, so `true + true` is 2.
- `nullptr` can be compared with pointers and converted to `bool` (it gives `false`). `sizeof(nullptr_t)` is that of a `char *`, and all bits have the same meaning as those of a `(void *)0`.
- `= {}` initialises like a variable with static storage duration: arithmetic types to zero, pointers to null pointers, for a union the first member, and all remaining bits of it to zero. The padding is set to zero as well. For `{0}`, the standard does not promise that.
- `thread_local` and `static` may stand together, as above. A `thread_local` variable inside a function also needs `static` or `extern`.
- `_Noreturn` is out of date in C23. The new form is `[[noreturn]]`, in the chapter about attributes.
- `static_assert` may also stand inside of a structure, as before.
- The old headers `<stdbool.h>`, `<stdalign.h>` and `<threads.h>` still exist. The first two are nearly empty.

## Exercises [Core]

Save your answers in `my-work/13-18/`, and check them from there with
`python3 ../../tools/try.py 13-18 1`. The script compiles them with `-std=c23`, so you need GCC 14 or newer.

::: exercise 1 Predict, then print in binary
What does this program print?

```c file=ex1-start.c std=c23 needs="gcc>=14"
#include <stdio.h>

int main(void)
{
    int a = 0b1010;
    int b = 1'0;
    int c[4] = {};

    printf("%d %d %d\n", a, a + b, c[3]);
    return 0;
}
```

```output for=ex1-start.c predict
10 20 0
```

Change it so that it prints the sum of `a` and `b` in binary, and nothing else: `10100`. Save it as `ex1.c`.

::: hint
There is a new conversion for `printf`. It expects an `unsigned int`.
:::

::: solution
```c file=ex1.c std=c23 needs="gcc>=14" flags="-Wshadow -Wconversion"
#include <stdio.h>

int main(void)
{
    unsigned int a = 0b1010;
    unsigned int b = 1'0;

    printf("%b\n", a + b);
    return 0;
}
```

```output for=ex1.c
10100
```

`1'0` looks odd, but it is only a 10. So the sum is 20, and in binary this is 16 + 4.
:::
:::

::: exercise 2 Complete the header of a message
Complete the program with C23. Each comment says what has to stand there. Use an apostrophe, `0b`, `nullptr`, `{}` and `static_assert` at least once each. Save it as `ex2.c`.

```c file=ex2-starter.c std=c23 needs="gcc>=14" starter
#include <stdint.h>
#include <stdio.h>

struct message {
    uint8_t flags;
    uint8_t length;
    uint16_t number;
};

/* 1. check while compiling: the structure has 4 bytes */

/* 2. a mask with the two highest of 8 bits, in binary */
#define URGENT 0

/* 3. ninety-six thousand, easy to read */
#define SPEED 0

int main(void)
{
    struct message m = {.flags = 0xFF, .length = 9, .number = 77};
    const char *text = "old";

    /* 4. set m completely to zero, with one assignment */
    /* 5. text should point to nothing */

    m.flags |= URGENT;
    printf("%d %d %d\n", m.flags, m.length, m.number);
    printf("%d\n", SPEED);
    printf("%s\n", text ? text : "no text");
    return 0;
}
```

It should print

```
192 0 0
96000
no text
```

::: hint
An assignment of a whole structure needs a compound literal, `(struct message){ ... }`.
:::

::: solution
```c file=ex2.c std=c23 needs="gcc>=14" flags="-Wshadow"
#include <stdint.h>
#include <stdio.h>

struct message {
    uint8_t flags;
    uint8_t length;
    uint16_t number;
};

static_assert(sizeof(struct message) == 4);

#define URGENT 0b1100'0000
#define SPEED 96'000

int main(void)
{
    struct message m = {.flags = 0xFF, .length = 9, .number = 77};
    const char *text = "old";

    m = (struct message){};
    text = nullptr;

    m.flags |= URGENT;
    printf("%d %d %d\n", m.flags, m.length, m.number);
    printf("%d\n", SPEED);
    printf("%s\n", text ? text : "no text");
    return 0;
}
```

```output for=ex2.c
192 0 0
96000
no text
```

:::
:::

::: exercise 3 An old program
This program is from 1995. With `-std=c17`, it works. With `-std=c23`, it does not compile. Repair it so that it compiles without a warning with *both*, and prints the same. Do not simply rename things: use what the language offers. Save it as `ex3.c`.

```c file=ex3-starter.c std=c23 needs="gcc>=14" starter
#include <stdio.h>

typedef enum { false, true } bool;

static bool is_leap(int year)
{
    if (year % 400 == 0) {
        return true;
    }
    return year % 4 == 0 && year % 100 != 0;
}

int main(void)
{
    printf("%d %d %d\n", is_leap(1900), is_leap(2000), is_leap(2024));
    return 0;
}
```

It should print `0 1 1`. The script checks it with C23. For C17, compile it yourself:

```console not-tested="uses the file that you write"
$ gcc -std=c17 -Wall -Wextra -Wpedantic ex3.c -o ex3 && ./ex3
```

::: hint
Which header gives you these three words in C17, and does no harm in C23?
:::

::: solution
```c file=ex3.c std=c23 needs="gcc>=14" flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

static bool is_leap(int year)
{
    if (year % 400 == 0) {
        return true;
    }
    return year % 4 == 0 && year % 100 != 0;
}

int main(void)
{
    printf("%d %d %d\n", is_leap(1900), is_leap(2000), is_leap(2024));
    return 0;
}
```

```output for=ex3.c
0 1 1
```

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic ex3.c -o ex3 && ./ex3
0 1 1
```

One line is replaced by another one. Without the header, it would be right only in C23.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`. It reads one number of the type `unsigned int` and prints it twice in the form in which one can write it in C23: in decimal with groups of three, and in binary with groups of four. The first group may be shorter. For `1234567`, it prints

```
1'234'567
0b1'0010'1101'0110'1000'0111
```

and for `0`, it prints `0` and `0b0`. If the input is not a number, end with 1.

::: hint
A number has its digits from right to left if you take `% 10` again and again. In binary, take `% 2`. So one function is enough for both.
:::

::: hint
Fill an array from its end towards the front. An apostrophe comes before each digit whose place (counted from the right, beginning with 0) is divisible by the size of the group, except for place 0.
:::

::: solution
```c file=ex4.c std=c23 needs="gcc>=14" flags="-Wshadow -Wconversion" input="1234567\n"
#include <stdio.h>

static void print_grouped(unsigned int number, unsigned int base, int group)
{
    char text[50] = {};                 /* 32 digits, 7 apostrophes, and a 0 at the end */
    char *p = &text[sizeof text - 1];
    int place = 0;

    do {
        if (place > 0 && place % group == 0) {
            *--p = '\'';
        }
        *--p = (char)('0' + number % base);
        number /= base;
        place++;
    } while (number > 0);
    printf("%s\n", p);
}

int main(void)
{
    unsigned int number = 0;

    if (scanf("%u", &number) != 1) {
        return 1;
    }
    print_grouped(number, 10, 3);
    printf("0b");
    print_grouped(number, 2, 4);
    return 0;
}
```

```output for=ex4.c
1234567
1'234'567
0b1'0010'1101'0110'1000'0111
```

```output for=ex4.c input="0\n"
0
0
0b0
```

```output for=ex4.c input="4294967295\n"
4294967295
4'294'967'295
0b1111'1111'1111'1111'1111'1111'1111'1111
```

The `do ... while` runs at least once, so the 0 is printed, too.
:::
:::

::: challenge 5 Read numbers as C23 does
Write `ex5.c`. It reads lines, each with one whole number as it can stand in a C23 program, and prints its value in decimal. If it is not a correct number, it prints `wrong`. Allowed are:

- decimal numbers, hex numbers with `0x`, binary numbers with `0b`, octal numbers with a `0` in front,
- between two digits, one apostrophe.

There are no signs, no spaces, and no endings such as `U`. The value has to fit into an `unsigned long long`, and otherwise it is `wrong` as well. Lines have at most 98 characters. For the input

```
1'000'000
0b1111'0000
0xDEAD'BEEF
0'17
1''000
'5
0x'FF
12'
0b102
18446744073709551616
```

it prints 1000000, 240, 3735928559, 15, and then six times `wrong`.

::: hint
First find out the base, and move the pointer past `0x` or `0b`. After that, only digits and apostrophes may come.
:::

::: hint
Remember whether the last character was a digit. An apostrophe is only allowed after a digit, and at the end, the last one must have been a digit. For octal numbers, the `0` in front counts as a digit.
:::

::: hint
Before `value * base + digit`, check whether it still fits, as in [Undefined behaviour in depth](13-02-undefined-behaviour-in-depth.md). Here the type is unsigned, so nothing is undefined, but the result would be wrong.
:::

::: solution
```c file=ex5.c std=c23 needs="gcc>=14" flags="-Wshadow -Wconversion" input="1'000'000\n0b1111'0000\n0xDEAD'BEEF\n0'17\n1''000\n'5\n0x'FF\n12'\n0b102\n18446744073709551616\n"
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

/* The value of a digit, or 99 if it is none. */
static unsigned int digit_value(char c)
{
    if (isdigit((unsigned char)c)) {
        return (unsigned int)(c - '0');
    }
    if (isxdigit((unsigned char)c)) {
        return (unsigned int)(tolower((unsigned char)c) - 'a') + 10;
    }
    return 99;
}

static bool read_number(const char *text, unsigned long long *result)
{
    unsigned int base = 10;
    bool after_digit = false;
    unsigned long long value = 0;

    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        base = 16;
        text += 2;
    } else if (text[0] == '0' && (text[1] == 'b' || text[1] == 'B')) {
        base = 2;
        text += 2;
    } else if (text[0] == '0') {
        base = 8;
    }

    for (; *text != '\0'; text++) {
        if (*text == '\'') {
            if (!after_digit) {
                return false;
            }
            after_digit = false;
            continue;
        }

        unsigned int digit = digit_value(*text);

        if (digit >= base || value > (ULLONG_MAX - digit) / base) {
            return false;
        }
        value = value * base + digit;
        after_digit = true;
    }
    *result = value;
    return after_digit;
}

int main(void)
{
    char line[100] = {};

    while (fgets(line, sizeof line, stdin) != nullptr) {
        unsigned long long value = 0;

        line[strcspn(line, "\n")] = '\0';
        if (read_number(line, &value)) {
            printf("%llu\n", value);
        } else {
            printf("wrong\n");
        }
    }
    return 0;
}
```

```output for=ex5.c
1'000'000
1000000
0b1111'0000
240
0xDEAD'BEEF
3735928559
0'17
15
1''000
wrong
'5
wrong
0x'FF
wrong
12'
wrong
0b102
wrong
18446744073709551616
wrong
```

`isxdigit` accepts only `a` to `f`, and in the encodings used today, these stand one behind the other. So the subtraction is right.
:::
:::

## Quiz [Core]

```quiz
Q: Your computer has GCC 13. How do you switch C23 on?
- [ ] `-std=c23` :: This name exists only since GCC 14.
- [x] `-std=c2x` :: Yes. This is the working name from the time before the standard was finished. Not everything is there yet.
- [ ] It is the default :: Only since GCC 15.
why: The year was not known yet when these versions appeared.

Q: What is the value of `0b1'0000'0000`?
- [x] 256 :: Yes. A 1 with eight zeros is 2 to the power of 8. The apostrophes do not count.
- [ ] 100000000 :: This would be so without `0b`.
- [ ] It is an error :: Each apostrophe stands between two digits, so all is well.
why: The compiler ignores the separators, and `0b` says that these are bits.

Q: Which line gives an error in C23?
- [ ] `#include <stdbool.h>` :: The header still exists. It is only not needed any more.
- [ ] `int *p = NULL;` :: `NULL` is still allowed.
- [x] `typedef int bool;` :: Yes. `bool` is a keyword now, so you cannot give this name to something else.
why: Whoever used the header has no trouble. Whoever made their own `bool` has.

Q: `f(int)` and `f` for `int *` are chosen by a `_Generic`. What happens with `f(0)`, if you mean "no address"?
- [ ] It takes the pointer version :: A `0` is only converted into a pointer where a pointer is expected. `_Generic` looks at the type before that.
- [x] It takes the `int` version :: Yes. That is one of the reasons for `nullptr`.
- [ ] The compiler reports an error :: `0` is a perfectly good `int`.
why: `0` is a number first of all.

Q: What does `struct drawing d = {};` do?
- [ ] It leaves all members without a value :: That would be `struct drawing d;`.
- [ ] It sets only the first member to zero :: Even `{0}` sets all the others to zero as well.
- [x] It sets all members to zero or to a null pointer :: Yes. In C17, one needs at least `{0}` for that.
why: The empty braces mean "nothing special, so everything zero".
```

## Summary [Core]

::: summary
- `-std=c23` needs GCC 14. With GCC 9 to 13, it is `-std=c2x`, with only a part of the new things.
- `'` between digits and `0b` make numbers readable. `%b` prints in binary.
- `bool`, `true` and `false` are keywords. A `bool` of your own is an error now.
- `nullptr` is never a number. `NULL` may be one.
- `static_assert`, `alignas`, `alignof` and `thread_local` need no header and no underscore.
- `{}` sets everything to zero, also arrays with a variable length.

| C17 | C23 |
|---|---|
| `#include <stdbool.h>` | not needed |
| `NULL` | `nullptr` |
| `_Static_assert(x, "text")` | `static_assert(x)` |
| `_Alignas(16)`, `_Thread_local` | `alignas(16)`, `thread_local` |
| `= {0}` | `= {}` |
| `1000000`, `0xF0` | `1'000'000`, `0b1111'0000` |
| ask for the version | `#if __STDC_VERSION__ > 201710L` |
:::

These were new spellings for things that already existed. The next chapter is about types: constants that are real constants, variables whose type the compiler finds out by itself, and whole numbers with exactly 12 or 256 bits.
