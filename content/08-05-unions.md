# Unions

Both types have the same three members. The only real difference is the first word, `struct` or `union`. What does the program print?

```c file=one-word.c
#include <stdio.h>

struct together {
    int number;
    double value;
    char text[8];
};

union instead {
    int number;
    double value;
    char text[8];
};

int main(void)
{
    printf("struct: %zu bytes\n", sizeof(struct together));
    printf("union:  %zu bytes\n", sizeof(union instead));
    return 0;
}
```

```output for=one-word.c
struct: 24 bytes
union:  8 bytes
```

Four, eight and eight bytes, plus a gap of four: 24, as expected. But the `union` has only 8. Three members, and altogether no more room than for the largest one.

```layers alt="The 24 bytes of the structure: number in bytes 0 to 3, a gap in 4 to 7, value in 8 to 15, text in 16 to 23. The 8 bytes of the union: number in bytes 0 to 3, value in 0 to 7, text in 0 to 7."
Bytes | 0 to 7 | 8 to 15 | 16 to 23
`struct together` | `number`, and a gap | `value` | `text`
`union instead` | `number`, `value` and `text`, all three here | |
```

That works only because they all lie *in the same place*. A structure is "this **and** that". A union is "this **or** that".

::: goals
- Know what a union is and how large it is
- Store different kinds of values in one variable, and always know which one is there
- Use members without a name
- Look at the bytes of a value, and know which rules apply
:::

## Members in the same place [Core]

```c file=overlap.c varying-output
#include <stdio.h>

union value {
    int number;
    char text[8];
};

int main(void)
{
    union value v = {.number = 0};

    printf("%p %p %p\n", (void *)&v, (void *)&v.number, (void *)v.text);
    v.number = 1819043144;
    printf("%d\n", v.number);
    printf("%.4s\n", v.text);
    v.text[0] = 'J';
    printf("%d\n", v.number);
    return 0;
}
```

```output for=overlap.c
0x7ffc0043f3b0 0x7ffc0043f3b0 0x7ffc0043f3b0
1819043144
Hell
1819043146
```

All three addresses are equal. If you write to one member, you change the bytes of the others as well. The number 1819043144 was chosen on purpose: in hex, it is `6c6c6548`, and on a PC, its bytes lie in memory as `48 65 6c 6c`. As characters, these are `H`, `e`, `l` and `l`. So the number and the letters are the same four bytes, read in two different ways. (`%.4s` prints at most 4 characters. On a computer that stores numbers the other way round, one would see `lleH`.) Then the program changes the first letter from `H` to `J`, two letters further in the alphabet. This is the lowest byte of the number, so the number grows by 2.

So at any time, only **one** member holds the value that you have stored: the one written last. The others are not deleted. They are simply other ways to read the same bytes. C allows you to read them, but mostly, you get nonsense. It makes sense only if you *want* to look at the bytes, as here. More about that comes at the end of the chapter. For everything else, treat all other members as not valid.

A union is described and used like a structure: with a tag, a dot, an arrow and designated initialisers. If you give a start value without the name of a member, as in `union value v = {5};`, it goes to the *first* one.

What is it good for? If you have a thousand values, and each one is either a number *or* a text, then a structure with both members has room for a thousand things that are never used. And there is a second advantage that is more important than the memory: the type tells the reader clearly that each value is only *one* of the two, and never both.

## Always with a label [Core]

A union does not know which member is valid. If you read the wrong one, you get nonsense, without any warning. That is why it hardly ever comes alone. You put it into a structure, together with an enum that says what is inside. This is called a **tagged union**:

```c file=shapes.c
#include <stdio.h>

enum shape_kind { SHAPE_CIRCLE, SHAPE_RECT };

struct shape {
    enum shape_kind kind;       /* says which member of the union is valid */
    union {
        struct { double radius; } circle;
        struct { double width; double height; } rect;
    } as;
};

static double shape_area(const struct shape *s)
{
    switch (s->kind) {
    case SHAPE_CIRCLE:
        return 3.14159265 * s->as.circle.radius * s->as.circle.radius;
    case SHAPE_RECT:
        return s->as.rect.width * s->as.rect.height;
    }
    return 0.0;
}

int main(void)
{
    const struct shape shapes[] = {
        {.kind = SHAPE_CIRCLE, .as.circle = {.radius = 2.0}},
        {.kind = SHAPE_RECT, .as.rect = {.width = 3.0, .height = 4.0}}
    };

    for (size_t i = 0; i < sizeof shapes / sizeof shapes[0]; i++) {
        printf("%.2f\n", shape_area(&shapes[i]));
    }
    return 0;
}
```

```output for=shapes.c
12.57
12.00
```

There are three levels. On the outside is `struct shape`, with the members `kind` and `as`. `as` is a union with the members `circle` and `rect`. And each of these is a small structure without a tag, because its type is needed only here. So `s->as.rect.width` means: go to the shape, take its member `as`, in it the member `rect`, and in it the `width`. (The name `as` was chosen because one can read it aloud: "the shape, as a rectangle".) In the start values, `.as.circle = {...}` means in the same way: in the member `as`, the member `circle`.

A circle needs a radius. A rectangle needs a width and a height. The union `as` holds *either* the one *or* the other. And `kind` says which.

For a tagged union, there are three rules, without any exception:

1. **Set both together.** The safest way is to assign the whole structure at once: `s = (struct shape){.kind = ..., .as.rect = ...};`.
2. **Look at `kind` before reading.** Always, and best with a `switch` without `default`.
3. **Let functions do it** where possible. For example, `struct shape make_circle(double radius)` contains only the line `return (struct shape){.kind = SHAPE_CIRCLE, .as.circle = {radius}};`. If everybody creates circles with this function, nobody can forget the label.

If a third shape is added, `-Wall` reports every `switch` in which it is missing. You know this from [the last chapter](08-04-enums-and-flags.md).

::: mental-model A box with a label
A union is a box in which there is room for *one* thing: a cup, or a ball, or a book. It is as large as the largest of these things. From the outside, one cannot see what is in it. That is why there is a label on it.

Whoever puts something in writes the label. Whoever wants to take something out reads the label first. Without a label, sooner or later somebody expects a cup and pours coffee over a book.

**Where this breaks down:** if the label is wrong, you notice it with a real box as soon as you open it. In C, you get "a cup" that consists of the bytes of the book, and it looks quite normal.
:::

```memory-diagram title="Two variables of the type struct shape"
# Both have 24 bytes. The union begins at 8, because a double needs an address divisible by 8
[a circle]
kind | 1000 | 0 (circle)
as | 1008 | radius 2.0
(unused) | 1016 | ?
[a rectangle]
kind  | 2000 | 1 (rect)
as  | 2008 | width 3.0
as, second part | 2016 | height 4.0
```

```quiz
Q: A union has the members `char c`, `int i` and `double d`. How large is it with GCC on a PC?
- [x] 8 bytes :: Yes, as large as the largest member.
- [ ] 13 bytes :: This would be the sum. The members lie on top of each other.
- [ ] 16 bytes :: This is the size of a structure with these members.
why: There is always only one of them in it, and the largest one has to fit.
```

## Members without a name [Core]

`s->as.circle.radius` is long. If the union in the structure gets no name, its members can be reached directly, as though they belonged to the outer structure. This is called an **anonymous** union, and it has been part of the standard since C11:

```c file=anonymous.c
#include <stdio.h>

enum kind { KIND_NUMBER, KIND_TEXT };

struct value {
    enum kind kind;
    union {
        long number;
        const char *text;
    };                          /* no name here */
};

static void value_print(const struct value *v)
{
    switch (v->kind) {
    case KIND_NUMBER:
        printf("%ld\n", v->number);
        break;
    case KIND_TEXT:
        printf("\"%s\"\n", v->text);
        break;
    }
}

int main(void)
{
    struct value a = {.kind = KIND_NUMBER, .number = 42};
    struct value b = {.kind = KIND_TEXT, .text = "forty-two"};

    value_print(&a);
    value_print(&b);
    a = b;
    value_print(&a);
    return 0;
}
```

```output for=anonymous.c
42
"forty-two"
"forty-two"
```

`v->number` in place of `v->as.number`. The disadvantage: when you read `v->number`, you no longer see that it shares its place with `text`. If a union has only two or three members, that is fine. With many members, a name such as `as` is a useful reminder.

With `a = b;`, the whole union is copied, no matter which member is valid.

With this type, you have what many other languages have built in: a variable that contains sometimes a number and sometimes a text. The programming language Lua is an example. The program that runs Lua programs is written in C, and it stores the values of all their variables in exactly this way.

## Structure, union, or something else? [Core]

```flow alt="Does a thing always have all the values? Then a structure. If not: are the possibilities known and few? Then a tagged union. If other people should be able to add possibilities, a structure with function pointers is better."
Does the thing always have all of the values? -yes-> A structure
Does the thing always have all of the values? -no, only one kind at a time-> Do you know all the possible kinds now? -yes-> A tagged union
Do you know all the possible kinds now? -no, others will add some-> A structure with function pointers
```

(The last case: suppose that you write a drawing program, and other programmers should be able to add new shapes without changing your code. Then your `switch` cannot know their kinds. In place of the label, each shape contains the address of its own function, `double (*area)(const struct shape *)`, and your program simply calls `s->area(s)`. You will write a structure with a member of this kind in [the wrap-up](08-99-wrap-up.md) of this part.)

Do not take a union only to save a few bytes. If a program has five settings, a structure with one unused member is the simpler solution. A union is worth it if you store *many* such values, for example thousands of messages. And it is worth it if it says more exactly what is possible: "either a number or a text".

::: in-firmware Messages between parts of the program
In a program for a device, one part often reports events, and another part deals with them one after the other: "button 3 was pressed", "the temperature is 21.5 degrees", "a message with 12 bytes has arrived". Until then, they wait in an array. All elements of an array have the same type, but each kind of event has different data. This is the perfect place for a tagged union: `struct event` with `type` and a `union`. On a chip with 20 KB of memory, it makes a difference whether an element has room for the data of *all* kinds or only for one.
:::

## Mistakes everyone makes [Core]

::: mistake Reading the wrong member
```c file=wrong-member.c broken
#include <stdio.h>

enum kind { KIND_WHOLE, KIND_REAL };

struct value {
    enum kind kind;
    union {
        int whole;
        double real;
    };
};

int main(void)
{
    struct value price = {.kind = KIND_WHOLE, .whole = 5};

    price.real = 2.5;
    if (price.kind == KIND_WHOLE) {
        printf("%d\n", price.whole);
    } else {
        printf("%.2f\n", price.real);
    }
    return 0;
}
```

```output for=wrong-member.c
0
```

**What you see:** the price is 0.

**Why:** the value was changed, but not the label. So the program reads the first four bytes of the `double` 2.5 as an `int`. They happen to be 0. With another number, something else would be there.

**Fixed:** `price = (struct value){.kind = KIND_REAL, .real = 2.5};`

**How to avoid it:** never write to a member alone. Always assign the whole structure, with the label.
:::

::: mistake A pointer in a union that was overwritten
```c file=lost-pointer.c broken
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct value {
    int is_text;
    union {
        long number;
        char *text;     /* owned if is_text */
    };
};

static struct value make_hello(void)
{
    struct value v = {.is_text = 1};

    v.text = malloc(6);
    if (v.text != NULL) {
        strcpy(v.text, "Hello");
    }
    return v;
}

int main(void)
{
    struct value v = make_hello();

    printf("%s\n", v.text != NULL ? v.text : "(no memory)");

    v = (struct value){.is_text = 0, .number = 7};
    printf("%ld\n", v.number);
    return 0;
}
```

```output for=lost-pointer.c
Hello
7
```

```output for=lost-pointer.c tool=valgrind match="definitely lost: 6 bytes in 1 blocks" lines=11-14
[...]
==159957==   total heap usage: 2 allocs, 1 frees, 1,030 bytes allocated
==159957==
==159957== LEAK SUMMARY:
==159957==    definitely lost: 6 bytes in 1 blocks
[...]
```

**What you see:** nothing, until Valgrind reports a leak of 6 bytes. (The second request in "2 allocs" comes from `printf`, which has a buffer of its own.)

**Why:** the number was written over the pointer. The last copy of the address is gone, and the text can never be freed.

**Fixed:** before assigning, free what the old value owns. Best in a function of its own, which you call before every new assignment and at the end:

```c part
void value_clear(struct value *v)
{
    if (v->is_text) {
        free(v->text);
    }
    *v = (struct value){.is_text = 0, .number = 0};
}
```

In `main`, call `value_clear(&v);` directly before the new value is assigned.

**How to avoid it:** a union that sometimes owns something and sometimes does not needs a `clear` function from the first day on.
:::

Some shorter ones:

- **Setting two members in the initialiser**: `{.number = 1, .text = "a"}`. Only the last one counts, because both lie in the same place. `-Wextra` warns.
- **Comparing two unions.** This is not possible with `==`, just as with structures. First compare the labels, and then the valid member.
- **Counting on it that the rest becomes 0.** If you write a small member, the remaining bytes have no fixed content.

::: wondering
**Is a union a cast?** No. A cast *converts*: `(int)2.5` gives 2. A union only reads the same bytes in another way.

**Why did one invent this at all?** In the 1970s, memory was extremely scarce. Today, the main reason is a different one: a tagged union says exactly what a value can be: for example a number or a text, but never both and never none.

**Is there a way to have the label checked automatically?** Not in C. Some newer languages, such as Rust and Swift, have built exactly this check into the language. There, one cannot get to the content without having looked at the label.
:::

::: tip Label and member with the same word
Use the same word in the enum constant and in the union member: `KIND_NUMBER` belongs to `number`, and `KIND_TEXT` to `text`. Then in every `case`, one sees at one glance whether label and member match.
:::

::: bug-story What the ... ?
In 1999, the game Quake III came out. When its source code was published a few years later, programmers found a function in it that calculates one divided by the square root of a number. Games need this millions of times per second for light and reflections, and at that time, a division and a root were slow for a processor. But there was neither a division nor a root in the function.

Instead, the function takes the bytes of a `float`, regards them as a whole number, shifts them one bit to the right, and subtracts the result from the strange constant `0x5f3759df`. Then it regards the bytes as a `float` again. Out comes an amazingly good approximation. (Why? The bytes of a `float` contain its exponent. If one reads them as a whole number, this is roughly a logarithm of the value, and with logarithms, a root becomes a division by two.) The programmers seem to have been surprised as well. The comment beside this line asks, with a swear word in it, what is going on here.

Who had come up with it? People asked John Carmack, the main developer. He had not written it. He named somebody else, who had not invented it either, and so it went on. In the end, the search led back to the 1980s, to Greg Walsh, who had written it at a small computer company.

The trick depends on reading the same bytes in two ways. (Quake III did this with a cast of the pointer, and not with a union. That is undefined behaviour, as you will see in the next section.) Today, processors have an instruction of their own for this calculation, so nobody needs it any more.
:::

## Looking at the bytes of a value [Deeper]

A union can be used to see how a number is really stored. In C17, this is allowed: whoever reads another member than the one written last gets the same bytes, interpreted in the new type.

```c file=float-bits.c
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(float) == sizeof(uint32_t), "float must have 32 bits");

static uint32_t bits_with_union(float f)
{
    union { float f; uint32_t u; } both = {.f = f};

    return both.u;
}

static uint32_t bits_with_memcpy(float f)
{
    uint32_t u = 0;

    memcpy(&u, &f, sizeof u);
    return u;
}

int main(void)
{
    printf("%08x\n", bits_with_union(1.0f));
    printf("%08x\n", bits_with_memcpy(1.0f));
    printf("%08x\n", bits_with_union(-0.5f));
    return 0;
}
```

```output for=float-bits.c
3f800000
3f800000
bf000000
```

Both ways are right, and the compiler makes the same fast code out of them. I recommend `memcpy`: it is also right in C++, where reading the wrong member of a union is undefined.

A *cast of the pointer*, on the other hand, `*(uint32_t *)&f`, violates [the strict aliasing rule](07-07-alignment.md) and is undefined. That is what the original in Quake III did.

## The exact rules [Expert]

- The address of a union is also the address of each of its members. There can be unused bytes at the end so that the size matches the alignment. A union has the strictest alignment of all its members.
- If you read a member that was not written last, you get the same bytes, read as the new type. (A footnote in C17 says so explicitly.) If the new type is larger than the old one, nobody can say what is in the additional bytes.
- Some types have bytes that mean nothing. A `bool` contains 0 or 1. If the byte 7 is in it, it is neither true nor false. Such a content is called a *trap representation*, and reading it as a `bool` is undefined. With whole numbers such as `uint32_t`, this cannot happen, because every pattern of bits is a valid number.
- **Common initial sequence:** if a union contains several structures that begin with the same members, then you may write such a common member in one structure and read it in another one. For example, if both `struct circle { int kind; double radius; }` and `struct rect { int kind; double width, height; }` are in the union `u`, then `u.rect.kind` is right even if the circle was stored. This holds only in places where the declaration of the union is visible. A function that knows only the two structures, and gets a pointer to each, may assume that they lie in different places.
- If you assign to a member, the bytes that do not belong to it get unspecified values.
- Without a designated initialiser, only the first member can be given a start value. In C17, `= {0}` sets the first member to 0. It is not guaranteed that a larger member is completely 0 then. C23 has introduced `= {}` for this.
- Structures can also be anonymous. The names of the inner members must not collide with the outer ones.

## Exercises [Core]

Save your answers in `my-work/08-05/`, and check them from there with
`python3 ../../tools/try.py 08-05 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdint.h>
#include <stdio.h>

union pair {
    uint16_t whole;
    uint8_t part[2];
};

int main(void)
{
    union pair p = {.part = {1, 1}};

    printf("%zu %d\n", sizeof p, p.whole);
    p.part[0] = 0;
    p.part[1] = 0;
    printf("%d\n", p.whole);
    p.whole = 0x0505;
    printf("%d %d\n", p.part[0], p.part[1]);
    return 0;
}
```

```output for=ex1-start.c predict
2 257
0
5 5
```

Save it as `ex1.c`. Change the number `0x0505` so that the last line on your PC is `7 9`.

::: hint
`0x0101` is 256 + 1.
:::

::: hint
On a PC, the low byte comes first in memory.
:::

::: solution
```c file=ex1.c
#include <stdint.h>
#include <stdio.h>

union pair {
    uint16_t whole;
    uint8_t part[2];
};

int main(void)
{
    union pair p = {.part = {1, 1}};

    printf("%zu %d\n", sizeof p, p.whole);
    p.part[0] = 0;
    p.part[1] = 0;
    printf("%d\n", p.whole);
    p.whole = 0x0907;
    printf("%d %d\n", p.part[0], p.part[1]);
    return 0;
}
```

```output for=ex1.c
2 257
0
7 9
```

This depends on the byte order. In the program from the beginning of the exercise, all values were chosen so that it plays no role.
:::
:::

::: exercise 2 Complete the events
Complete the structure and the function `event_print`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

enum event_kind { EVENT_KEY, EVENT_MOUSE, EVENT_QUIT };

struct event {
    enum event_kind kind;
    /* your code here: an anonymous union with
       key: one character
       mouse: a structure with x and y
       (EVENT_QUIT needs no data) */
};

static void event_print(const struct event *e)
{
    /* your code here */
}

int main(void)
{
    const struct event events[] = {
        {.kind = EVENT_KEY, .key = 'x'},
        {.kind = EVENT_MOUSE, .mouse = {.x = 40, .y = 7}},
        {.kind = EVENT_QUIT}
    };

    for (size_t i = 0; i < sizeof events / sizeof events[0]; i++) {
        event_print(&events[i]);
    }
    return 0;
}
```

The output should be:

```
key x
mouse 40,7
quit
```

::: hint
`union { char key; struct { int x; int y; } mouse; };`
:::

::: hint
A `switch (e->kind)` with three cases and without a `default`.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

enum event_kind { EVENT_KEY, EVENT_MOUSE, EVENT_QUIT };

struct event {
    enum event_kind kind;
    union {
        char key;
        struct { int x; int y; } mouse;
    };
};

static void event_print(const struct event *e)
{
    switch (e->kind) {
    case EVENT_KEY:
        printf("key %c\n", e->key);
        break;
    case EVENT_MOUSE:
        printf("mouse %d,%d\n", e->mouse.x, e->mouse.y);
        break;
    case EVENT_QUIT:
        printf("quit\n");
        break;
    }
}

int main(void)
{
    const struct event events[] = {
        {.kind = EVENT_KEY, .key = 'x'},
        {.kind = EVENT_MOUSE, .mouse = {.x = 40, .y = 7}},
        {.kind = EVENT_QUIT}
    };

    for (size_t i = 0; i < sizeof events / sizeof events[0]; i++) {
        event_print(&events[i]);
    }
    return 0;
}
```

```output for=ex2.c
key x
mouse 40,7
quit
```
:::
:::

::: exercise 3 Repair the measurements
The program should print `12`, then `3.75`, then `sensor missing`. It has three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

enum kind { KIND_COUNT, KIND_VOLTS, KIND_ERROR };

struct reading {
    enum kind kind;
    union {
        int count;
        double volts;
        const char *error;
    };
};

static void reading_print(struct reading r)
{
    switch (r.kind) {
    case KIND_COUNT:
        printf("%d\n", r.count);
    case KIND_VOLTS:
        printf("%.2f\n", r.volts);
        break;
    default:
        break;
    }
}

int main(void)
{
    struct reading r = {.kind = KIND_COUNT, .count = 12};

    reading_print(r);
    r.volts = 3.75;
    reading_print(r);
    r = (struct reading){.kind = KIND_ERROR, .error = "sensor missing"};
    reading_print(r);
    return 0;
}
```

::: hint
Remove the `default` first, and compile with `-Wall -Wextra`.
:::

::: hint
Label and content have to be set together.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

enum kind { KIND_COUNT, KIND_VOLTS, KIND_ERROR };

struct reading {
    enum kind kind;
    union {
        int count;
        double volts;
        const char *error;
    };
};

static void reading_print(struct reading r)
{
    switch (r.kind) {
    case KIND_COUNT:
        printf("%d\n", r.count);
        break;
    case KIND_VOLTS:
        printf("%.2f\n", r.volts);
        break;
    case KIND_ERROR:
        printf("%s\n", r.error);
        break;
    }
}

int main(void)
{
    struct reading r = {.kind = KIND_COUNT, .count = 12};

    reading_print(r);
    r = (struct reading){.kind = KIND_VOLTS, .volts = 3.75};
    reading_print(r);
    r = (struct reading){.kind = KIND_ERROR, .error = "sensor missing"};
    reading_print(r);
    return 0;
}
```

```output for=ex3.c
12
3.75
sensor missing
```

The missing `break`, the forgotten label, and the error case that the `default` had hidden.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads words until the end of the input (at most 15 letters each). Each word becomes a `struct value` that is either a `long` or a text. If the whole word can be read as a number, store the number, and otherwise the text. (`scanf("%15s", word)` reads one word, and at the end of the input, it no longer hands back 1.) Store the values in an array, and stop reading after 10 values. Then print one line per value, and at the end the sum of all numbers.

```
12 apples 30 -2 x7
number 12
text apples
number 30
number -2
text x7
sum 40
```

(The first line is typed.)

::: hint
Texts lie directly in the union, as `char text[16];`.
:::

::: hint
`strtol` and the end pointer, as in [Safe input](06-13-safe-input.md): it is a number if something was read and the end pointer is at the end mark.
:::

::: solution
```c file=ex4.c input="12 apples 30 -2 x7\n"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX = 10 };
enum kind { KIND_NUMBER, KIND_TEXT };

struct value {
    enum kind kind;
    union {
        long number;
        char text[16];
    };
};

static struct value value_from(const char *word)
{
    struct value v = {.kind = KIND_NUMBER};
    char *end = NULL;

    errno = 0;
    v.number = strtol(word, &end, 10);
    if (end == word || *end != '\0' || errno != 0) {
        v = (struct value){.kind = KIND_TEXT};
        snprintf(v.text, sizeof v.text, "%s", word);
    }
    return v;
}

int main(void)
{
    struct value values[MAX];
    char word[16] = "";
    int count = 0;
    long sum = 0;

    while (count < MAX && scanf("%15s", word) == 1) {
        values[count] = value_from(word);
        count++;
    }
    for (int i = 0; i < count; i++) {
        switch (values[i].kind) {
        case KIND_NUMBER:
            printf("number %ld\n", values[i].number);
            sum += values[i].number;
            break;
        case KIND_TEXT:
            printf("text %s\n", values[i].text);
            break;
        }
    }
    printf("sum %ld\n", sum);
    return 0;
}
```

```output for=ex4.c
12 apples 30 -2 x7
number 12
text apples
number 30
number -2
text x7
sum 40
```
:::
:::

::: challenge 5 A tiny calculator with a stack
Write a program that reads words until the end of the input, such as `3 4 + 2 *`, and calculates with them. It remembers numbers in a *stack* of its own. (This is not the stack of the function calls, but an array with a counter, as in the exercise with the brackets in [The stack up close](07-05-the-stack-up-close.md). One always adds and removes at the end.) A number is put onto the stack. An operator (`+`, `-`, `*`) takes the last two numbers away, calculates, and puts the result there. So `3 4 +` leaves a 7, and `2 *` makes 14 out of it.

First find out what each word is. For this, turn it into a *token*, a small piece of the input with its meaning: `struct token` with a kind (`TOKEN_NUMBER`, `TOKEN_OPERATOR`, `TOKEN_BAD`) and a union of a `long` and a `char`. The function `struct token token_from(const char *word)` does only this. A second function, `bool step(struct stack *s, struct token t)`, does with the stack what the token says, and hands back `false` for an error.

```
3 4 + 2 *
14
```

(The first line is typed.) For a bad token, too few numbers, a full stack (more than 16) or something left at the end, print `error`, and return 1. You may assume that the numbers are small enough not to overflow.

::: hint
`-` alone is an operator, but `-5` is a number. So check first whether the word has exactly one character and this is an operator.
:::

::: hint
For `5 3 -`, the result must be 2. The topmost number is the *second* operand.
:::

::: solution
```c file=ex5.c input="3 4 + 2 *\n"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { DEPTH = 16 };
enum token_kind { TOKEN_NUMBER, TOKEN_OPERATOR, TOKEN_BAD };

struct token {
    enum token_kind kind;
    union {
        long number;
        char operator;
    };
};

struct stack {
    long values[DEPTH];
    int count;
};

static struct token token_from(const char *word)
{
    if (strlen(word) == 1 && strchr("+-*", word[0]) != NULL) {
        return (struct token){.kind = TOKEN_OPERATOR, .operator = word[0]};
    }

    char *end = NULL;

    errno = 0;

    long number = strtol(word, &end, 10);

    if (end == word || *end != '\0' || errno != 0) {
        return (struct token){.kind = TOKEN_BAD};
    }
    return (struct token){.kind = TOKEN_NUMBER, .number = number};
}

static bool apply(struct stack *s, char operator)
{
    if (s->count < 2) {
        return false;
    }

    long b = s->values[s->count - 1];
    long a = s->values[s->count - 2];
    long result = operator == '+' ? a + b : operator == '-' ? a - b : a * b;

    s->count--;
    s->values[s->count - 1] = result;
    return true;
}

static bool step(struct stack *s, struct token t)
{
    switch (t.kind) {
    case TOKEN_NUMBER:
        if (s->count == DEPTH) {
            return false;
        }
        s->values[s->count] = t.number;
        s->count++;
        return true;
    case TOKEN_OPERATOR:
        return apply(s, t.operator);
    case TOKEN_BAD:
        return false;
    }
    return false;
}

int main(void)
{
    struct stack stack = {0};
    char word[24] = "";

    while (scanf("%23s", word) == 1) {
        if (!step(&stack, token_from(word))) {
            printf("error\n");
            return 1;
        }
    }
    if (stack.count != 1) {
        printf("error\n");
        return 1;
    }
    printf("%ld\n", stack.values[0]);
    return 0;
}
```

```output for=ex5.c
3 4 + 2 *
14
```

```output for=ex5.c input="5 3 -\n"
5 3 -
2
```

```output for=ex5.c input="5 +\n" exit=1
5 +
error
```

```output for=ex5.c input="1 2\n" exit=1
1 2
error
```

```output for=ex5.c input="1 two +\n" exit=1
1 two +
error
```

A compiler begins its work in the same way: it cuts the source code into tokens, each with a kind and a value.
:::
:::

## Quiz [Core]

```quiz
Q: What is the difference between a structure and a union?
- [x] In a structure, the members lie one behind the other, and in a union, on top of each other :: Yes. That is why only one is valid at a time.
- [ ] A union can contain only numbers :: It can contain anything, even structures.
- [ ] A union is faster :: This is not what it is for.
why: "This and that", or "this or that".

Q: How do you know which member of a union is valid?
- [x] Not from the union itself, so you store it beside it :: Yes, mostly in an enum in the same structure.
- [ ] With `sizeof` :: The size is always the same.
- [ ] The compiler checks it when reading :: It does not check anything.
why: A box needs a label.

Q: `v` is a tagged union with the label `KIND_TEXT`. Now it should contain the number 5. What do you write?
- [ ] `v.number = 5;` :: Then the label still says "text", and somebody follows the address 5.
- [ ] `v.kind = KIND_NUMBER;` :: Now the label is right, but the content is still the old one.
- [x] `v = (struct value){.kind = KIND_NUMBER, .number = 5};` :: Yes, label and content together.
why: Never change only one of the two.

Q: What does the `switch` over the label need?
- [ ] A `default` that catches everything :: Then the compiler can no longer report a forgotten kind.
- [ ] Only the kinds that occur in the program at the moment :: Tomorrow, another one will be added.
- [x] A `case` for each kind, and no `default` :: Yes.
why: So each new kind is reported at all places at which it is still missing.
```

## Summary [Core]

::: summary
- In a union, all members lie in the same place. It is as large as the largest one.
- Only the member written last is valid. The union does not know which one it is.
- That is why there is a label beside it: a structure with an enum and a union, a tagged union.
- Always set label and content together, and look at the label before reading.
- An anonymous union saves a name in the middle.
- Reading the same bytes as another type is allowed in C with a union. `memcpy` does the same, and is also right in C++.

| To do this | Write this |
|---|---|
| either or | `union { long number; char *text; } as;` |
| with a label | `struct value { enum kind kind; union { ... }; };` |
| set | `v = (struct value){.kind = KIND_TEXT, .text = t};` |
| read | `switch (v.kind) { case KIND_TEXT: ... }` |
| bytes of a `float` | `memcpy(&u, &f, sizeof u);` |
:::

In the very first program of this chapter, 4 + 8 + 8 bytes became 24. Four bytes were simply not used. You know that alignment is the reason. But where exactly do such gaps appear, can one get rid of them, and why do two structures with the same members sometimes have different sizes? That is about the layout of structures, and it is the topic of the next chapter.
