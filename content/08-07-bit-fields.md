# Bit-fields

There is one 1 in this program. The computer claims that it is not a 1:

```c file=not-one.c broken
#include <stdio.h>

struct options {
    int visible : 1;
    int locked : 1;
};

int main(void)
{
    struct options o = {0};

    o.visible = 1;
    if (o.visible == 1) {
        printf("visible\n");
    } else {
        printf("not visible: %d\n", o.visible);
    }
    return 0;
}
```

```output for=not-one.c
not visible: -1
```

```output for=not-one.c tool=compiler
not-one.c: In function ‘main’:
not-one.c:12:17: warning: overflow in conversion from ‘int’ to ‘signed char:1’ changes value from ‘1’ to ‘-1’ [-Woverflow]
   12 |     o.visible = 1;
      |                 ^
not-one.c:13:19: warning: comparison is always false due to limited range of data type [-Wtype-limits]
   13 |     if (o.visible == 1) {
      |                   ^~
```

The new thing is the `: 1` behind the member. It says: "give this member only *one bit*". What a nice idea: two yes-no answers in two bits, without `|=` and `&= ~`. But look at the type: `int` has a sign. In [two's complement](04-07-how-integers-are-stored.md), the highest bit counts negative. With 8 bits, it counts -128, and with one single bit, it counts -1. So this member can only be 0 or -1. If you store a 1, the bit is set, and reading gives -1.

This is typical for bit-fields. They are easy to write and pleasant to read, and every few lines there is a surprise. This chapter shows both.

::: goals
- Declare members with a width in bits, and use them
- Know the values that fit into them
- Know what the standard leaves open here
- Decide between bit-fields and flags
:::

## Members with a width [Core]

```c file=date.c
#include <stdio.h>

struct date {
    unsigned int day : 5;       /* 0 to 31 */
    unsigned int month : 4;     /* 0 to 15 */
    unsigned int year : 12;     /* 0 to 4095 */
};

int main(void)
{
    struct date d = {.day = 24, .month = 12, .year = 2026};

    d.day++;
    printf("%d-%02d-%02d in %zu bytes\n", d.year, d.month, d.day, sizeof d);
    return 0;
}
```

```output for=date.c
2026-12-25 in 4 bytes
```

A complete date in 4 bytes. With three normal `unsigned int`, it would be 12. Together, the three need 21 bits, and the compiler packs them into one `unsigned int`. (The piece of memory into which it packs, here 4 bytes, is called the *unit*.) With GCC on the PC, it looks like this:

```layers alt="The 32 bits of the unit. Bits 0 to 4 are the day, bits 5 to 8 the month, bits 9 to 20 the year, and bits 21 to 31 are not used."
Bits | 0 to 4 | 5 to 8 | 9 to 20 | 21 to 31
Member | `day` | `month` | `year` | not used
Width | 5 | 4 | 12 | 11
```

The compiler does the shifting and masking for you. You read and write the members as usual, with the dot.

How many bits does one need? With `n` bits without a sign, you get the numbers from 0 to 2ⁿ − 1:

| Width | Largest value | Good for |
|---|---|---|
| 1 | 1 | yes or no |
| 3 | 7 | day of the week |
| 4 | 15 | month, hexadecimal digit |
| 5 | 31 | day of the month, hour |
| 6 | 63 | minute, second |
| 7 | 127 | percent |

(In its warning above, GCC calls the member `signed char:1`. This is only its internal name for "a signed number with 1 bit".)

**Always write a type without a sign: `unsigned int`, or `bool` for yes and no.** With `int`, one bit is used for the sign, and with a width of 1, only the 0 and the -1 from the beginning are left.

If a value is too large, the upper bits are cut off:

```c file=too-large.c broken
#include <stdio.h>

struct time {
    unsigned int hour : 5;
    unsigned int minute : 6;
};

int main(void)
{
    struct time t = {.hour = 23, .minute = 59};

    for (int i = 0; i < 6; i++) {
        t.minute++;
    }
    printf("%d:%02d\n", t.hour, t.minute);
    return 0;
}
```

```output for=too-large.c
23:01
```

59, 60, 61, 62, 63, and then 0, 1. The minute turns over at 64 and not at 60. Bit-fields limit the *memory*, and not the meaning. (For `unsigned`, this is well-defined, just as with [normal unsigned numbers](04-07-how-integers-are-stored.md).)

::: mental-model A pill box
A normal structure is a cupboard with drawers. Even the smallest drawer is one byte wide, and often there is only one thing in it that could be the size of a pill.

A bit-field is a pill box with small compartments of exactly the right size. It is tiny. But in order to exchange one pill, you have to take the *whole box* into your hand. And if two people want to change two different pills at the same time, they get in each other's way.

**Where this breaks down:** with a pill box, you see in which order the compartments lie. With bit-fields, every manufacturer of a compiler can arrange them differently, and it does not say so on the box.
:::

```quiz
Q: `struct s { unsigned int level : 3; } x;` What is `x.level` after `x.level = 9;`?
- [ ] 9 :: With 3 bits, 7 is the largest number.
- [ ] 7 :: It is not limited, but cut off.
- [x] 1 :: Yes. 9 is `1001` in binary, and only the lower three bits remain: `001`.
why: The same as `9 % 8`.
```

## What they cannot do [Core]

**No address.** Memory is numbered in bytes. A member that begins at bit 5 has no address:

```c file=no-address.c should-fail
#include <stdio.h>

struct time {
    unsigned int hour : 5;
    unsigned int minute : 6;
};

int main(void)
{
    struct time t = {0};

    if (scanf("%u", &t.hour) == 1) {
        printf("%d\n", t.hour);
    }
    return 0;
}
```

```output for=no-address.c tool=compiler
no-address.c: In function ‘main’:
no-address.c:12:21: error: cannot take address of bit-field ‘hour’
   12 |     if (scanf("%u", &t.hour) == 1) {
      |                     ^
```

So read into a normal variable, check the value, and assign it after that. For the same reason, there is no `offsetof` and no `sizeof` for a bit-field, and there are no arrays of bit-fields.

**No fixed arrangement.** *Where* the bits lie is not fixed by the standard. More about it in the next section. So a bit-field is something for the inside of your program. It is not suitable for data that come from outside or go there, such as files.

**Not faster.** For each access, the program has to shift and mask. This saves memory, but it costs some instructions. With three such structures in the program, you gain nothing at all.

## What is not fixed [Core]

C is quite generous to the makers of compilers here. All of this is **implementation-defined**, so a compiler can decide it as it likes, but must document it:

- **The order:** does the first member lie in the lowest or in the highest bits? GCC on the PC begins at the bottom. For other processors, GCC begins at the top.
- **At the end of a unit:** if a member no longer fits completely into the bits that are left in a unit, does it begin in the next unit, or is it cut in two?
- **Which types are allowed:** only `int`, `unsigned int` and `bool` are certain. Nearly all compilers also accept `uint8_t` and the like. With `uint8_t`, the unit has only one byte, which is useful for very small structures. Some programs in this chapter use this. It works with GCC and Clang, but the standard does not promise it.
- **Whether a plain `int` has a sign here.** This is a peculiarity of bit-fields. With GCC, it has one. Another compiler can treat `int x : 3` as unsigned.

And how large the unit is into which the compiler packs the bits is even **unspecified**: the compiler can choose it, and need not document it.

Here you can see what GCC does on the PC:

```c file=arrangement.c varying-output
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct parts {
    unsigned int a : 4;
    unsigned int b : 4;
    unsigned int c : 8;
};

int main(void)
{
    struct parts p = {.a = 0x1, .b = 0x2, .c = 0x34};
    uint8_t bytes[sizeof p];

    memcpy(bytes, &p, sizeof p);
    printf("%02x %02x\n", bytes[0], bytes[1]);
    return 0;
}
```

```output for=arrangement.c
21 34
```

`a` is the first member in the declaration, and it lies in the *lower* half of the first byte. On a different processor, it could be `12 34`.

## Bit-fields or flags? [Core]

You now know two ways to put several small values into one number:

| | Bit-fields | Flags and masks |
|---|---|---|
| set one | `o.visible = true;` | `flags \|= VISIBLE;` |
| test one | `if (o.visible)` | `if (flags & VISIBLE)` |
| set or test several with one operation | not possible | `flags \|= A \| B;`, `if (flags & (A \| B))` |
| arrangement | up to the compiler | you decide |
| pass all to a function | the whole structure | one number |
| files, network, hardware | no | yes |

```flow alt="Is it important which bit is where, because of a file, a network or hardware? Then masks. If not: are there very many of these structures or is memory scarce? Then bit-fields. Otherwise normal members."
Does it matter which bit is where, for a file, a network or hardware? -yes-> Flags and masks
Does it matter which bit is where, for a file, a network or hardware? -no-> Are there very many of them, or is there very little memory? -yes-> Bit-fields
Are there very many of them, or is there very little memory? -no-> Normal members, such as a few `bool`
```

And the last answer in the picture is the most common one: a few `bool` members are simple, fast and completely sufficient.

::: in-firmware The tempting register
The parts of a chip are controlled through *registers*, special places in memory. Each one contains a number in which groups of bits have different meanings. For example, bit 0 switches a clock on, and bits 4 to 6 choose its speed. That looks as though bit-fields had been invented for it. And indeed, some manufacturers offer such structures. Then one can write something like `clock->control.speed = 5;`.

But consider what really happens: the processor reads the whole register, changes three bits and writes everything back. So the other bits are written as well, and in some registers, this alone has an effect. For example, writing a 1 to a certain bit can mean "delete this message". And which bit lies where is decided by the compiler. That is why many teams forbid bit-fields for registers, and use masks. You will see it in detail in [Part 16](16-04-register-hazards.md).
:::

## Mistakes everyone makes [Core]

::: mistake An enum that does not fit
```c file=enum-too-large.c broken
#include <stdio.h>

enum colour { COLOUR_RED, COLOUR_GREEN, COLOUR_BLUE, COLOUR_WHITE, COLOUR_BLACK };

struct pixel {
    unsigned int colour : 2;
    unsigned int bright : 1;
};

int main(void)
{
    struct pixel p = {0};
    enum colour wanted = COLOUR_BLACK;

    p.colour = wanted;
    printf("%s\n", p.colour == COLOUR_RED ? "red" : "not red");
    return 0;
}
```

```output for=enum-too-large.c
red
```

**What you see:** black turns into red.

**Why:** four colours fit into two bits. Somebody has added a fifth one, with the value 4, so `100` in binary. The upper bit is cut off. If the value is a constant, GCC warns. Here, it is a variable, so it does not.

**Fixed:** `unsigned int colour : 3;`

**How to avoid it:** let the compiler check it. Put a `COLOUR_COUNT` at the end of the enum, as in [Enums and flags](08-04-enums-and-flags.md). It is the number of colours. With 3 bits, there is room for 8, so write below it: `_Static_assert(COLOUR_COUNT <= 8, "colour needs more bits");`. When somebody adds the ninth colour, the program can no longer be compiled.
:::

::: mistake Reading bytes from outside with a bit-field
```c file=foreign-bytes.c broken
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* The documentation: "The upper four bits are the version, the lower four the length." */
struct header {
    uint8_t version : 4;
    uint8_t length : 4;
};

int main(void)
{
    const uint8_t received = 0x45;
    struct header h = {0};

    memcpy(&h, &received, sizeof h);
    printf("version %d, length %d\n", h.version, h.length);
    return 0;
}
```

```output for=foreign-bytes.c
version 5, length 4
```

**What you see:** version 5 and length 4. According to the documentation, it should be the other way round.

**Why:** "first" in the documentation means the upper bits. For GCC on the PC, the first member lies in the lower ones.

**Fixed:** do without the structure, and use two normal variables: `int version = received >> 4;` and `int length = received & 0x0f;`

**How to avoid it:** read formats from outside with shifts and masks. This is only two lines, and it is right with every compiler. (The number was not chosen by accident. Everything on the internet travels in small packets, and most of them begin with exactly this byte.)
:::

Some shorter ones:

- **`int flag : 1`**, as at the beginning. Take `unsigned int` or `bool`.
- **A bit-field wider than its type**: `unsigned int x : 40;` is an error.
- **Counting on the saving.** Three small bit-fields and one normal `int` need 8 bytes: 4 for the unit, and 4 for the `int`. With three normal `uint8_t` members in place of the bit-fields, it is also 8: three bytes, one of padding, and 4 for the `int`. So look at `sizeof`.
- **Changing two neighbouring bit-fields at the same time.** Large programs can have several parts that really run at the same time ([Part 13](13-11-threads.md)). Suppose that two of them change two different bit-fields in the same unit. Each one reads the whole unit, changes its bits and writes everything back. The one that writes last also writes the old value of the other bit-field, and that change is lost. The story below is about a relative of this mistake.

::: wondering
**Can I leave out bits?** Yes, with a member without a name: `unsigned int : 3;` skips three bits. And `unsigned int : 0;` begins a new unit.

**May I use `bool x : 1`?** Yes, and this is the best form for yes-no answers. Everything that is not 0 becomes 1.

**Can one print a bit-field with `%d`?** Yes. If the width is smaller than that of an `int`, the value becomes an `int` when it is handed over. (For a width of 32 bits, it would be `%u`.)
:::

::: tip Calculate the profit first
Before you take bit-fields, multiply: how many of these structures will there be, and how many bytes does each one save? A million times 8 bytes is worthwhile. Ten times 8 bytes is not worth a single line of explanation.
:::

::: bug-story Betrayed by a bit-field
A processor today consists of several *cores*, and each of them can run a part of the program at the same time. If two of them want to change the same data, they need a *lock*. This is a variable that says "free" or "somebody is working". Whoever finds it free sets it to "somebody is working", does the work, and sets it to free again.

At the beginning of 2012, Linux developers were looking for a mistake in the part of the kernel that stores files on the disk. It only appeared on certain large computers with a processor named Itanium. Such a lock had a wrong value. But no line in the source code had changed it at this time.

The solution was in its neighbourhood. In the structure, directly beside the lock, was a bit-field of one single bit. This is what happened:

1. One core wanted to change this single bit. A single bit cannot be written, only whole bytes. This processor works fastest with 8 bytes at once, and so the compiler had made this out of it: fetch *eight* bytes, change one bit, and write all eight back.
2. Four of these eight bytes were the lock!
3. Between fetching and writing back, another core found the lock free, and set it to "somebody is working".
4. Then the first core wrote its eight bytes back, with the *old* state of the lock in them. The lock was free again, although somebody was working.

The website LWN called its report "Betrayed by a bitfield". There was a long discussion about who was to blame. The C standard on which the compiler was based said nothing about several things running at the same time. So some people said that the compiler had not broken any rule. But the new standard, C11, had just been published, and it forbids a compiler to do this: if a program changes a bit-field, the *normal* member beside it must not be touched. With a compiler that follows this standard, the lock is safe. Only for two *bit-fields* next to each other, there is still no protection.
:::

## Borders and units [Deeper]

```c file=units.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct one {
    unsigned int a : 20;
    unsigned int b : 10;
};

struct two {
    unsigned int a : 20;
    unsigned int b : 20;
};

struct bytes {
    uint8_t a : 5;
    uint8_t b : 5;
};

struct closed {
    unsigned int a : 3;
    unsigned int : 0;
    unsigned int b : 3;
};

struct mixed {
    bool active : 1;
    bool visible : 1;
    uint8_t level : 6;
    uint8_t name_length;
};

int main(void)
{
    printf("%zu %zu %zu %zu %zu\n", sizeof(struct one), sizeof(struct two),
           sizeof(struct bytes), sizeof(struct closed), sizeof(struct mixed));
    return 0;
}
```

```output for=units.c
4 8 2 8 2
```

With GCC on Linux:

- 20 + 10 bits fit into one `unsigned int`: 4 bytes.
- 20 + 20 do not fit. GCC does not cut `b` in two, but begins with the next unit: 8 bytes. So 24 bits are wasted.
- With `uint8_t`, the unit has 8 bits. 5 + 5 do not fit: 2 bytes.
- `: 0` closes the unit: 8 bytes, although only 6 bits are used.
- In `struct mixed`, there are two `bool` with 1 bit each and a `uint8_t` with 6 bits. Together, these are 8 bits, and GCC puts them into one byte, although the types are different. `name_length` is the second byte. (With Microsoft's compiler, different types share a unit only if they have the same size. Otherwise, a new unit begins.)

## The exact rules [Expert]

- Allowed types: `_Bool`, `signed int`, `unsigned int`, and others that the implementation offers. The width must be a constant expression, not negative, and not larger than the width of the type.
- When you calculate with a bit-field, it is first converted to `int` if all its values fit into an `int`, and otherwise to `unsigned int`. So if `x.a` is 2 and `x.b` is 5, both with 4 bits and without a sign, `x.a - x.b` is -3. With two normal `unsigned int`, it would be a gigantic number.
- If a value that does not fit is assigned to a *signed* bit-field, the result is implementation-defined, as with every conversion into a signed type.
- `&`, `sizeof`, `_Alignof` and `offsetof` are not allowed on bit-fields. A bit-field may not be an array and may not have `_Alignas`.
- Since C11, the standard says exactly what two parts of a program may change at the same time without a lock: two different normal members, yes. Two bit-fields that follow each other directly, no, because they count as one place. A normal member between them, or a `: 0`, separates them.
- One can put a structure with bit-fields into a union with a `uint32_t`, write the whole number, and read the single fields. The files that manufacturers deliver for their chips often do this. It is allowed, but which bit belongs to which field is still up to the compiler.

## Exercises [Core]

Save your answers in `my-work/08-07/`, and check them from there with
`python3 ../../tools/try.py 08-07 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

struct small {
    unsigned int a : 2;
    unsigned int b : 4;
};

int main(void)
{
    struct small s = {.a = 3, .b = 3};

    s.a++;
    s.b++;
    printf("%d %d\n", s.a, s.b);
    s.b = s.b * 5;
    printf("%d\n", s.b);
    return 0;
}
```

```output for=ex1-start.c predict
0 4
4
```

Save it as `ex1.c`. Change only the two widths, so that the output is `4 4` and `20`.

::: hint
What is the largest value with 2 bits, and with 4 bits?
:::

::: hint
How many bits does 20 need?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

struct small {
    unsigned int a : 3;
    unsigned int b : 5;
};

int main(void)
{
    struct small s = {.a = 3, .b = 3};

    s.a++;
    s.b++;
    printf("%d %d\n", s.a, s.b);
    s.b = s.b * 5;
    printf("%d\n", s.b);
    return 0;
}
```

```output for=ex1.c
4 4
20
```
:::
:::

::: exercise 2 Complete the time stamp
Complete the structure so that it has exactly 4 bytes: `day` (1 to 31), `hour` (0 to 23), `minute` and `second` (0 to 59 each), and the flag `summer`. And complete the function: it stores the values only if all of them are valid. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

struct stamp {
    /* your code here */
};

/* Returns false, and changes nothing, if a value is not valid. */
static bool stamp_set(struct stamp *s, int day, int hour, int minute, int second)
{
    /* your code here */
}

int main(void)
{
    struct stamp s = {0};

    assert(sizeof s == 4);
    assert(stamp_set(&s, 31, 23, 59, 58));
    s.summer = true;
    assert(!stamp_set(&s, 32, 0, 0, 0));
    assert(!stamp_set(&s, 1, 24, 0, 0));
    assert(!stamp_set(&s, 1, 0, 0, -1));
    printf("%d. %d:%d:%d %s\n", s.day, s.hour, s.minute, s.second,
           s.summer ? "summer" : "winter");
    return 0;
}
```

::: hint
5 + 5 + 6 + 6 + 1 bits.
:::

::: hint
Check the `int` values *before* you assign them. Afterwards, it is too late: 32 has become 0. After that, `s->day = (unsigned int)day;` is enough. (The solution writes `(unsigned int)day & 31u`. The result is the same. But GCC has an option `-Wconversion`, which warns when a value may be too large for its target. The mask shows it that the value certainly fits.)
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

struct stamp {
    unsigned int day : 5;
    unsigned int hour : 5;
    unsigned int minute : 6;
    unsigned int second : 6;
    unsigned int summer : 1;
};

/* Returns false, and changes nothing, if a value is not valid. */
static bool stamp_set(struct stamp *s, int day, int hour, int minute, int second)
{
    if (day < 1 || day > 31 || hour < 0 || hour > 23
        || minute < 0 || minute > 59 || second < 0 || second > 59) {
        return false;
    }
    s->day = (unsigned int)day & 31u;
    s->hour = (unsigned int)hour & 31u;
    s->minute = (unsigned int)minute & 63u;
    s->second = (unsigned int)second & 63u;
    return true;
}

int main(void)
{
    struct stamp s = {0};

    assert(sizeof s == 4);
    assert(stamp_set(&s, 31, 23, 59, 58));
    s.summer = true;
    assert(!stamp_set(&s, 32, 0, 0, 0));
    assert(!stamp_set(&s, 1, 24, 0, 0));
    assert(!stamp_set(&s, 1, 0, 0, -1));
    printf("%d. %d:%d:%d %s\n", s.day, s.hour, s.minute, s.second,
           s.summer ? "summer" : "winter");
    return 0;
}
```

```output for=ex2.c
31. 23:59:58 summer
```
:::
:::

::: exercise 3 Repair the lamp
The program should print `on, level 9`. It has three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

struct lamp {
    int on : 1;
    unsigned int level : 3;
};

static void set_level(unsigned int *level, unsigned int value)
{
    *level = value;
}

int main(void)
{
    struct lamp lamp = {0};

    lamp.on = 1;
    set_level(&lamp.level, 9);
    printf("%s, level %d\n", lamp.on == 1 ? "on" : "off", lamp.level);
    return 0;
}
```

::: hint
Which values does an `int` with one bit know?
:::

::: hint
Hand over the address of the *structure*, and not that of the member. And how many bits does a 9 need?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

struct lamp {
    unsigned int on : 1;
    unsigned int level : 4;
};

static void set_level(struct lamp *lamp, unsigned int value)
{
    lamp->level = value & 15u;
}

int main(void)
{
    struct lamp lamp = {0};

    lamp.on = 1;
    set_level(&lamp, 9);
    printf("%s, level %d\n", lamp.on == 1 ? "on" : "off", lamp.level);
    return 0;
}
```

```output for=ex3.c
on, level 9
```
:::
:::

::: exercise 4 From an empty file
A colour for small displays has 16 bits: 5 for red, 6 for green, 5 for blue. (The eye sees green best.) In the format RGB565, red lies in the *highest* bits, and blue in the lowest.

Write a program `ex4.c` with two functions that do *not* depend on the compiler:

- `uint16_t rgb565_pack(struct colour c)`; `struct colour` has three normal `uint8_t` members from 0 to 255. From each of them, the upper 5, 6 or 5 bits are used.
- `struct colour rgb565_unpack(uint16_t packed)`; the missing lower bits become 0.

For the colour 255, 128, 64, print the packed number in hex and the colour that comes out again. Test with `assert` as well that white gives `0xffff` and black 0.

```
fc08
248 128 64
```

::: hint
Red: `c.red >> 3` leaves the upper 5 bits. It then has to be shifted to bit 11.
:::

::: hint
Back: `(packed >> 11 & 0x1f) << 3`.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

struct colour {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

static uint16_t rgb565_pack(struct colour c)
{
    return (uint16_t)((c.red >> 3) << 11 | (c.green >> 2) << 5 | c.blue >> 3);
}

static struct colour rgb565_unpack(uint16_t packed)
{
    return (struct colour){
        .red = (uint8_t)((packed >> 11 & 0x1f) << 3),
        .green = (uint8_t)((packed >> 5 & 0x3f) << 2),
        .blue = (uint8_t)((packed & 0x1f) << 3)
    };
}

int main(void)
{
    assert(rgb565_pack((struct colour){255, 255, 255}) == 0xffff);
    assert(rgb565_pack((struct colour){0, 0, 0}) == 0);

    uint16_t packed = rgb565_pack((struct colour){255, 128, 64});
    struct colour c = rgb565_unpack(packed);

    printf("%04x\n", packed);
    printf("%d %d %d\n", c.red, c.green, c.blue);
    return 0;
}
```

```output for=ex4.c
fc08
248 128 64
```

With a bit-field, it would be shorter. But a display understands only this one arrangement, and so the arrangement has to be in *your* hand.
:::
:::

::: challenge 5 A chessboard in little space
A chess program remembers millions of positions. Each of the 64 squares contains a piece: nothing, pawn, knight, bishop, rook, queen or king, and one of two colours. Take this type for the pieces:

`enum piece { EMPTY, PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING, PIECE_COUNT };`

Write the type `struct board` that stores a whole board in 32 bytes, so 4 bits per square, and:

- `void board_set(struct board *b, int square, enum piece piece, bool white)`
- `enum piece board_piece(const struct board *b, int square)`
- `bool board_white(const struct board *b, int square)`

First consider: why does an array of bit-fields not work? Try with a structure for *two* squares, and an array of 32 of them.

Set up the first row for white (rook, knight, bishop, queen, king, bishop, knight, rook on the squares 0 to 7) and a black king on square 60. Print all 64 squares: capital letters for white, small ones for black, `.` for empty. The knight is `N`, and the king `K`.

```
R N B Q K B N R
. . . . . . . .
. . . . . . . .
. . . . . . . .
. . . . . . . .
. . . . . . . .
. . . . . . . .
. . . . k . . .
32 bytes
```

(There is a space after each square, also after the last one in a row.)

::: hint
`struct pair { uint8_t piece0 : 3; uint8_t white0 : 1; uint8_t piece1 : 3; uint8_t white1 : 1; };` The square `s` lies in the pair `s / 2`, and `s % 2` says in which half.
:::

::: hint
Letters: `".PNBRQK"[piece]` takes the letter with this index out of the text. For black, `tolower` from `ctype.h` makes a small letter out of it.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum piece { EMPTY, PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING, PIECE_COUNT };

enum { SQUARES = 64 };

/* two squares in one byte */
struct pair {
    uint8_t piece0 : 3;
    uint8_t white0 : 1;
    uint8_t piece1 : 3;
    uint8_t white1 : 1;
};

struct board {
    struct pair pairs[SQUARES / 2];
};

_Static_assert(PIECE_COUNT <= 8, "a piece needs more than 3 bits");
_Static_assert(sizeof(struct board) == 32, "the board is too large");

static void board_set(struct board *b, int square, enum piece piece, bool white)
{
    struct pair *pair = &b->pairs[square / 2];

    if (square % 2 == 0) {
        pair->piece0 = piece & 7u;
        pair->white0 = white;
    } else {
        pair->piece1 = piece & 7u;
        pair->white1 = white;
    }
}

static enum piece board_piece(const struct board *b, int square)
{
    const struct pair *pair = &b->pairs[square / 2];

    return square % 2 == 0 ? pair->piece0 : pair->piece1;
}

static bool board_white(const struct board *b, int square)
{
    const struct pair *pair = &b->pairs[square / 2];

    return square % 2 == 0 ? pair->white0 : pair->white1;
}

int main(void)
{
    static const enum piece row[8] = {
        ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK
    };
    struct board board = {0};

    for (int i = 0; i < 8; i++) {
        board_set(&board, i, row[i], true);
    }
    board_set(&board, 60, KING, false);

    assert(board_piece(&board, 3) == QUEEN && board_white(&board, 3));
    assert(board_piece(&board, 60) == KING && !board_white(&board, 60));

    for (int s = 0; s < SQUARES; s++) {
        char letter = ".PNBRQK"[board_piece(&board, s)];

        if (!board_white(&board, s)) {
            letter = (char)tolower((unsigned char)letter);
        }
        printf("%c%s", letter, s % 8 == 7 ? " \n" : " ");
    }
    printf("%zu bytes\n", sizeof board);
    return 0;
}
```

```output for=ex5.c
R N B Q K B N R
. . . . . . . .
. . . . . . . .
. . . . . . . .
. . . . . . . .
. . . . . . . .
. . . . . . . .
. . . . k . . .
32 bytes
```

An array of bit-fields is not possible, because `a[i]` means `*(a + i)`, and for this, each element needs an address. With masks, it would work without the two halves: `b->bytes[s / 2] >> (s % 2 * 4) & 0xf`.
:::
:::

## Quiz [Core]

```quiz
Q: Why should a yes-no member not be `int flag : 1`?
- [ ] One bit is too little for yes and no :: One bit is just enough.
- [x] With a sign, one bit can represent only 0 and -1 :: Yes. Then `flag == 1` is never true.
- [ ] `int` is not allowed for bit-fields :: It is allowed, but not a good idea here.
why: Take `unsigned int` or `bool`.

Q: Which of these works with a bit-field?
- [ ] `&s.level` :: A bit-field has no address of its own.
- [ ] `sizeof s.level` :: Sizes are counted in bytes.
- [x] `s.level++` :: Yes. Reading, writing and calculating work as usual.
why: Everything that needs an address or a size in bytes is not possible.

Q: The documentation of a network packet says exactly which bit means what. What do you use?
- [ ] A structure with bit-fields :: The compiler decides about the arrangement.
- [x] Shifts and masks :: Yes. There, you decide yourself where the bits are.
- [ ] A structure with `packed` and bit-fields :: This removes the gaps, but does not fix the order of the bits.
why: What must look the same everywhere must not depend on the compiler.

Q: When are bit-fields a good choice?
- [x] When there are very many small structures that never leave the program :: Yes, such as the squares of a million chessboards.
- [ ] Always, because they save memory :: With few structures, you gain nothing, and accesses become more complicated.
- [ ] For registers of the hardware :: There, they are risky.
why: Much memory saved, and the arrangement does not matter to anybody.
```

## Summary [Core]

::: summary
- `unsigned int x : 5;` is a member with 5 bits. It is read and written like every other one.
- Without a sign, `n` bits can hold 0 to 2ⁿ − 1. Too large values are cut off, without a message.
- Never `int` with a width of 1. Take `unsigned int` or `bool`.
- Bit-fields have no address, no `sizeof` and no `offsetof`.
- The order of the bits, what happens at the end of a unit, and the sign of a plain `int` are implementation-defined.
- For files, networks and registers: shifts and masks. For a few yes-no answers: normal `bool` members.

| To do this | Write this |
|---|---|
| 5 bits without a sign | `unsigned int day : 5;` |
| yes or no | `bool active : 1;` |
| leave out 3 bits | `unsigned int : 3;` |
| begin a new unit | `unsigned int : 0;` |
| secure the width | `_Static_assert(COUNT <= 8, "...");` |
:::

In this part, everybody who uses a structure has always seen all of its members, and could change them. For a program of your own, this is convenient. In a program on which twenty people work, it is a nightmare: nobody can change anything any more without breaking something for somebody else. How does one hide the inside of a structure? With a trick in which you leave something out.
