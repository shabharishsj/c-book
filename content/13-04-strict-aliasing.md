# Strict aliasing

A function with three lines. What does it return?

```c file=both.c part
int both(int *count, float *price)
{
    *count = 1;
    *price = 2.0f;
    return *count;
}
```

"1, of course," one says at first. After a moment, a doubt appears. What if somebody calls it with the *same* address twice? Then the second line writes over the first one, and the result must be something else:

```c file=main.c part
#include <stdio.h>

int both(int *count, float *price);

int main(void)
{
    int n = 0;

    printf("%d\n", both(&n, (float *)&n));
    return 0;
}
```

```console
$ gcc -std=c17 -Wall -Wextra -O0 main.c both.c -o both && ./both
1073741824
$ gcc -std=c17 -Wall -Wextra -O2 main.c both.c -o both && ./both
1
```

1073741824 is `40000000` in hexadecimal, the bit pattern of 2.0. So without the optimiser, the function really looks at the memory again. With `-O2`, it returns 1, although at this moment, there is no 1 at this address any more.

By now you know that such a difference means undefined behaviour. The sanitizers say nothing about it. The rule that is broken here is called **strict aliasing**. It is one of the least known rules of C, and one of those that are broken most often.

::: goals
- Say when two pointers may lead to the same place, and when the compiler assumes that they do not
- Know the exceptions, above all `unsigned char`
- Say which type a piece of memory from `malloc` has
- Repair forbidden casts, without making the program slower
:::

## The rule [Core]

Two pointers that lead to the same place are called **aliases**: two names for one thing. For the compiler, aliases are inconvenient. If it does not know whether `count` and `price` lead to the same place, then after each write through `price`, it has to fetch `*count` from memory again.

So the standard helps it with a rule: **a piece of memory may be accessed only through its own type.** What was stored as an `int` may be read as an `int`, and not as a `float`. From this, the compiler concludes:

```flow alt="count points to an int. price points to a float. At one moment, a piece of memory is only one of the two. So writing to *price does not change *count. So *count is still 1, and need not be read again."
`count` points to an `int`, and `price` to a `float` -> At one moment, a piece of memory is only one of the two -> So writing to `*price` does not change `*count` -> So `*count` is still 1: no need to read it again
```

You can see it in the machine code. `rdi` and `rsi` contain the two addresses, and `eax` is the register for the result. The 1 is put there directly, and the memory is never read:

```console
$ gcc -std=c17 -O2 -S -masm=intel -fno-asynchronous-unwind-tables -o - both.c | grep -A4 '^both:'
both:
	endbr64
	mov	DWORD PTR [rdi], 1
	mov	eax, 1
	mov	DWORD PTR [rsi], 0x40000000
```

This saves much time in loops. In `for (i = 0; i < *n; i++) values[i] *= 2.0f;`, the compiler need not read `*n` anew in each round: a write to a `float` cannot change an `int`.

::: mental-model Drawers with labels
Each piece of memory is a drawer with a label: `int`, `float`, `struct guest`. The compiler is an assistant who works very fast, because they rely on the labels. If somebody puts something into a drawer with the label `float`, they do not look into the drawers for `int` again. Why should they?

With a cast, you have given one drawer two labels. The assistant does not notice, and works with an old value.

The only one who may open *all* drawers is the caretaker, `unsigned char`. When the caretaker was there, the assistant checks everything again.

**Where this breaks down:** real drawers have only one label, and one can see it. In memory, there are no labels at all. They exist only in the head of the compiler, while it is translating.
:::

## What is allowed? [Core]

Suppose that there is an `int` in memory. It may be accessed through:

| Type of the access | Allowed? |
|---|---|
| `int`, also `const int` | yes, it is its own type |
| `unsigned int` | yes: the same type, with or without a sign |
| a whole structure that has this `int` as a member, as in `copy = s;` | yes |
| `char`, `unsigned char`, `signed char` | yes, always, for each type |
| `float`, `short`, `long`, `struct other *` | **no** |

`long` is forbidden even where it has the same size as `int`, and `long` and `long long` are two different types as well, although both have 64 bits on your PC. It is about the *type*, and not about the size.

Notice that a **cast by itself does no harm**. `(float *)&n` is permitted, as long as the alignment is right. It is forbidden to *read or write* through this pointer. And no cast can switch the rule off. A cast silences the compiler, and changes nothing in the memory.

### In one direction only

Now comes the trap into which even experienced people fall. This is allowed (`struct reading` is any structure with an `int value`):

```c part
struct reading r = {0};
unsigned char *bytes = (unsigned char *)&r;     /* a structure, seen as bytes */
```

But the reverse is *not*:

```c part
unsigned char buffer[sizeof(struct reading)] = {0};
struct reading *r = (struct reading *)buffer;   /* bytes, seen as a structure */
int value = r->value;                           /* not allowed: this reads */
```

The memory of `buffer` has the label `unsigned char`. The caretaker may open the drawers of all others. But the others may not open the drawers of the caretaker: reading `buffer` through an `int` member is forbidden. In addition, `buffer` may have the wrong [alignment](07-07-alignment.md). So this pattern, which stands in very many programs for networks and devices, breaks two rules at once.

```quiz
Q: `double d = 1.5;` Which access is allowed?
- [ ] `*(long long *)&d` :: The size fits, but it is another type.
- [x] `((unsigned char *)&d)[7]` :: Yes. One may look at the bytes of everything.
- [ ] `*(float *)&d` :: `float` and `double` are different types as well.
why: The own type, the same with another sign, or a character type.
```

## The right way [Core]

You know the solution from the last chapter: do not put a new label on the drawer, but *copy the bytes* into a drawer with the right label.

| Wrong | Right |
|---|---|
| `u = *(uint32_t *)&f;` | `memcpy(&u, &f, sizeof u);` |
| `struct msg *m = (struct msg *)buffer;` | `struct msg m; memcpy(&m, buffer, sizeof m);` |
| `*(uint16_t *)(p + 3) = value;` | `memcpy(p + 3, &value, sizeof value);` |

And for data from outside, it is better still to put each number together from its bytes. Then the byte order is right, too.

Here is an example in which people like to use casts: exchange the two halves of a 32-bit number. The version with a cast would be `uint16_t *half = (uint16_t *)&x;`, and this is forbidden. Here are two right ones:

```c file=halves.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Copies the bytes. */
uint32_t with_memcpy(uint32_t x)
{
    uint16_t half[2] = {0};
    uint32_t result = 0;

    memcpy(half, &x, sizeof half);

    uint16_t first = half[0];

    half[0] = half[1];
    half[1] = first;
    memcpy(&result, half, sizeof result);
    return result;
}

/* Calculates with the value. This one is best. */
uint32_t with_shifts(uint32_t x)
{
    return x << 16 | x >> 16;
}

int main(void)
{
    printf("%08x\n", (unsigned int)with_memcpy(0x11112222));
    printf("%08x\n", (unsigned int)with_shifts(0x11112222));
    return 0;
}
```

```output for=halves.c
22221111
22221111
```

And what do they cost? Look:

```console
$ gcc -std=c17 -O2 -S -masm=intel -fno-asynchronous-unwind-tables -o - halves.c | sed -n '/^with_.*:/,/ret/p'
with_memcpy:
	endbr64
	movd	xmm1, edi
	pshuflw	xmm0, xmm1, 225
	movd	eax, xmm0
	ret
with_shifts:
	endbr64
	mov	eax, edi
	rol	eax, 16
	ret
```

GCC has understood that `with_shifts` moves all bits by 16 places in a circle, and there is one instruction for this, `rol`. With `memcpy`, it takes a few more instructions, but there is no call and no loop.

### One family: the same beginning

There is one more case that is allowed, and very useful. **A pointer to a structure may be converted into a pointer to its first member, and back.** So one can build families of types that begin with the same part:

```c file=family.c flags="-Wshadow -Wconversion"
#include <stdio.h>

enum kind { CIRCLE, RECTANGLE };

struct shape {
    enum kind kind;
};

struct circle {
    struct shape base;                  /* must be the first member */
    double radius;
};

struct rectangle {
    struct shape base;
    double width;
    double height;
};

static double area(const struct shape *s)
{
    switch (s->kind) {
    case CIRCLE: {
        const struct circle *c = (const struct circle *)s;

        return 3.14159 * c->radius * c->radius;
    }
    case RECTANGLE: {
        const struct rectangle *r = (const struct rectangle *)s;

        return r->width * r->height;
    }
    }
    return 0.0;
}

int main(void)
{
    struct circle c = {{CIRCLE}, 2.0};
    struct rectangle r = {{RECTANGLE}, 3.0, 4.0};

    printf("%.2f\n", area(&c.base));
    printf("%.2f\n", area(&r.base));
    return 0;
}
```

```output for=family.c
12.57
12.00
```

Why is this allowed? In the drawer of a `struct circle`, there really *is* a `struct shape`, right at the front. Both labels are true. It would be different if each structure had its own member `enum kind kind;` in front, without a common type. They would look equal, but they would be different types.

::: bug-story How Python had to change its foundation
The language Python is itself a C program. Everything in it is an object: each number, each text, each list. At the front of each of these structures stood the same two members, written there by a macro: a counter and a pointer to the type. Functions that work with *all* objects used a pointer to a general structure, `PyObject`, which had only these two.

So all these structures had an equal beginning, but no common type. The compiler was allowed to assume that a `PyObject *` never leads to a list or a text. If a function changed the counter through one pointer, and read it through the other one, it could get the old value.

Python was therefore built with the option `-fno-strict-aliasing`. That helped with GCC, but made the whole program slower, and with other compilers, nobody knew whether it would work.

In April 2007, Martin von Löwis proposed a repair, and Python 3.0 took it over. The two members are now a real member of the type `PyObject`, at the front of each structure. In memory, not a single byte has moved. Only the *label* is now true.
:::

## Which label does malloc have? [Core]

A variable has the type with which it was declared, for ever. But memory from `malloc` has no label at first. The standard speaks of the **effective type**, and the rule is simple:

- For a **declared** variable, it is the declared type.
- For memory from **`malloc`**, it is the type with which something was *last written* there. The write puts the label on.
- If `memcpy` copies into memory from `malloc`, the label is copied as well.

```c file=effective.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    void *place = malloc(8);

    if (place == NULL) {
        return EXIT_FAILURE;
    }

    int *as_int = place;
    float *as_float = place;

    *as_int = 5;                        /* now it is an int */
    printf("%d\n", *as_int);
    *as_float = 1.5f;                   /* now it is a float */
    printf("%.1f\n", (double)*as_float);
    /* printf("%d\n", *as_int);            not allowed any more */
    free(place);
    return EXIT_SUCCESS;
}
```

```output for=effective.c
5
1.5
```

So you may use a piece from the heap first for one thing, and then for another. That is why one can write a memory manager on top of `malloc`. Only with an array, such as `static unsigned char pool[1000];`, is it different. It has a declared type, `unsigned char`, and keeps it. Nobody may store an `int` in it through an `int *`. But this is just what the users of a memory manager do. So, strictly speaking, one cannot write a `malloc` of one's own in standard C on top of such an array. In practice, people do it all the same, and help themselves with the option from the next section.

## Switching the rule off [Core]

```console
$ gcc -std=c17 -O2 -fno-strict-aliasing main.c both.c -o both && ./both
1073741824
```

With **`-fno-strict-aliasing`**, GCC gives up this kind of conclusion, and `both` looks into the memory again. The Linux kernel is built in this way, and so are many large, old projects.

When is that right?

- **Old or foreign code** that is full of such casts: yes. Repairing thousands of places would be more dangerous.
- **Your own memory manager**: yes, for this one file.
- **New code**: no. `memcpy` costs nothing, and is right with every compiler.

If a project needs the option, then write it into the *build*, with a comment. A file that works only with a certain option, and says so nowhere, is a trap for the next person.

### Does anybody warn?

Hardly. `-Wall` contains `-Wstrict-aliasing`, but this warning only works together with `-O2`, and recognises only the simplest cases. For the program at the beginning, `-Wall` (which means level 3 of this warning) was silent. Level 2 looks less closely before it speaks. It finds our cast, but with other programs, it also reports harmless ones:

```console
$ gcc -std=c17 -O2 -Wstrict-aliasing=2 -c main.c 2>&1 | grep warning
main.c:9:38: warning: dereferencing type-punned pointer will break strict-aliasing rules [-Wstrict-aliasing]
```

The sanitizers of GCC do not know this rule. (New versions of Clang have a *TypeSanitizer* for it, `-fsanitize=type`. It was not tried for this book.) So the best tool is your own eye: **every cast from one pointer type to another is a place to stop and think.** Search for them:

```
grep -nE '\*\)\s*[&(a-z]' *.c
```

::: tip The question for each pointer cast
"What is stored there, and am I casting to exactly this type?" If yes, everything is fine: this is so for the `void *` in `qsort`. It is also fine to cast to `unsigned char *`, to the first member and back, and to use fresh memory from `malloc`. In all other cases, use `memcpy`.
:::

::: in-firmware Registers are something else
In firmware, you see lines such as `*(volatile uint32_t *)0x40020014 = 1;`. This is a cast from a *number* into a pointer, and it leads to a register of the hardware. There is no variable of another type at this address, so there is no conflict with the aliasing rule. (What the address means is implementation-defined.)

A real problem is the other pattern: a buffer `uint8_t rx[64]` is filled by the serial interface, and then `(struct packet *)rx` is read. On a small Cortex-M0, it can even crash because of the alignment. Take the fields out one by one.
:::

## Mistakes everyone makes [Core]

::: mistake "It is only a problem with -O2, and we use -O0"
```c file=length.h
struct header { int length; };
struct message { int length; int code; };

int lengthen(struct header *h, struct message *m);
```

```c file=lengthen.c part
#include "length.h"

int lengthen(struct header *h, struct message *m)
{
    h->length = 4;
    m->length = 10;
    return h->length;
}
```

```c file=length.c part
#include <stdio.h>

#include "length.h"

int main(void)
{
    struct message m = {0, 7};

    printf("returned %d, ", lengthen((struct header *)&m, &m));
    printf("stored %d\n", m.length);
    return 0;
}
```

```console
$ gcc -std=c17 -Wall -Wextra -O0 length.c lengthen.c -o length && ./length
returned 10, stored 10
$ gcc -std=c17 -Wall -Wextra -O2 length.c lengthen.c -o length && ./length
returned 4, stored 10
```

**What you see:** with `-O2`, the function returns 4, although 10 is stored at this place.

**Why:** both structures begin with `int length`, but they are two different types. So the compiler may assume that `h` and `m` lead to different places. "But both are an `int`!" does not help here: `h->length` means "the `int` in a `struct header`", and there is no `struct header` at this place.

**Fixed:** `struct message { struct header head; int code; };`. Then the function writes `m->head.length`, and it is called with `&m.head`. Now there really is a `struct header` at this place.

**How to avoid it:** a common beginning is a common *member*, and not the same line written twice.
:::

::: mistake A union somewhere in the program does not help
"I have a `union value { int number; float price; } u;`, so I may use pointers to both members."

**What you see:** `both(&u.number, &u.price)` still returns 1.

**Why:** unions allow reading another member only *through the union*: `u.number`, `u.price`. A function that gets only an `int *` and a `float *` knows nothing about a union.

**How to avoid it:** let the function take a `union value *`, and use `v->number` and `v->price` in it. Or copy with `memcpy`.
:::

Some shorter ones:

- **`void *` as a way round the rule.** After `void *p = &f; uint32_t *u = p;`, there is no cast to be seen, but reading `*u` is just as forbidden. What counts is the access.
- **`volatile` as a repair.** It often hides the effect. The behaviour stays undefined.
- **`(char *)` thought of as dangerous.** It is the one conversion that is always allowed.
- **`uint8_t` relied upon as a character type.** It is `unsigned char` in all usual compilers, but the standard does not promise it. For looking at foreign bytes, `unsigned char` is certain.

::: wondering
**Why does everybody write such casts, if they are forbidden?** Before about 2000, compilers hardly used the rule. Many books and examples come from this time. And today, too, it works most of the time, because the compiler does not find an opportunity.

**Is `qsort` allowed? There is a `void *` in it.** Yes. You convert the `void *` back into exactly the type that your array has.

**May I use `int *` and `const int *` for the same place?** Yes. `const`, `volatile` and the sign make no difference for this rule.

**Is `memcpy` through a `char *` of my own just as good?** Yes. A loop that copies byte by byte with `unsigned char *` is correct as well. `memcpy` is only shorter, and mostly faster.
:::

## Helping the compiler: the other direction [Deeper]

Aliasing is also possible if the types are *equal*. In `void add(int *sum, const int *a, const int *b, int n)`, all three can lead to the same place, and the compiler must respect that. It then often inserts a check whether the areas overlap, and keeps two versions of the loop.

With the keyword `restrict`, you promise that they do not overlap. You have seen it with `memcpy`. The exact rules are in [Restrict and inline rules](13-08-restrict-and-inline-rules.md).

And `unsigned char *` has a price: because it may lead to everything, the compiler must be careful after each write through it. A loop that writes into a `uint8_t` array, and reads its length through a pointer, `i < *n`, has to fetch `*n` again in each round. It helps to copy the length into a local variable first. Nobody has the address of this one, so nothing can change it.

## The exact rules [Expert]

- The rule stands in section 6.5, paragraphs 6 and 7: the effective type, and the list of permitted types for an access. The list contains the type itself (also with `const` or `volatile`), the corresponding signed or unsigned type, a structure, array or union that contains one of these types, and a character type.
- The conversion between a pointer to a structure and one to its first member is described in 6.7.2.1.
- For unions, there is the additional rule of the *common initial sequence* (see [Unions](08-05-unions.md)). GCC demands that the access is made through the union type itself.
- If a value is written into allocated memory through a character type, the effective type does not change. If it is copied with `memcpy` or `memmove`, or byte by byte, the effective type of the source is copied, if it has one.
- `__attribute__((may_alias))` is an extension of GCC for a type that, like `char`, may lead to everything. The kernel and some libraries use it for fast copying in words.

## Exercises [Core]

Save your answers in `my-work/13-04/`, and check them from there with
`python3 ../../tools/try.py 13-04 1`.

::: exercise 1 Predict, then repair
All accesses in this program are allowed. What does it print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int number = -1;
    unsigned int *u = (unsigned int *)&number;
    unsigned char *bytes = (unsigned char *)&number;

    *u = 5;
    printf("%d\n", number);
    for (size_t i = 0; i < sizeof number; i++) {
        bytes[i] = 0;
    }
    printf("%d\n", number);
    printf("%u\n", *u);
    return 0;
}
```

```output for=ex1-start.c predict
5
0
0
```

This function is *not* allowed. It should say whether a `float` is exactly 0.0, but not -0.0:

```c part
int is_plus_zero(float f)
{
    return *(unsigned int *)&f == 0;
}
```

Write `ex1.c` with a correct version, and print the results for `0.0f`, `-0.0f` and `1.0f`, one per line: 1, 0 and 0.

::: hint
`uint32_t` and `memcpy`, as in the last chapter.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int is_plus_zero(float f)
{
    uint32_t bits = 0;

    _Static_assert(sizeof bits == sizeof f, "float must have 32 bits");
    memcpy(&bits, &f, sizeof bits);
    return bits == 0;
}

int main(void)
{
    printf("%d\n", is_plus_zero(0.0f));
    printf("%d\n", is_plus_zero(-0.0f));
    printf("%d\n", is_plus_zero(1.0f));
    return 0;
}
```

```output for=ex1.c
1
0
0
```

In the first program, `unsigned int` is allowed because it is the same type with another sign, and `unsigned char` because it is always allowed.
:::
:::

::: exercise 2 Complete the message reader
A message from another program on the *same* computer (so the byte order fits) lies in an array of bytes: one byte with the kind, a `uint32_t` with the time, and a `float` with the value, without any gaps. Complete `read_message`, without any cast of a pointer. It returns `false` if the message is shorter than 9 bytes, or if the kind is not 1. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { KIND = 1, MESSAGE_SIZE = 9 };

struct message {
    uint32_t time;
    float value;
};

static bool read_message(const unsigned char *bytes, size_t size, struct message *m)
{
    /* your code here */
    return false;
}

static void show(const unsigned char *bytes, size_t size)
{
    struct message m = {0};

    if (read_message(bytes, size, &m)) {
        printf("time %u, value %.2f\n", (unsigned int)m.time, (double)m.value);
    } else {
        printf("not a message\n");
    }
}

int main(void)
{
    unsigned char bytes[MESSAGE_SIZE] = {KIND};
    uint32_t time = 1000;
    float value = 21.5f;

    memcpy(bytes + 1, &time, sizeof time);
    memcpy(bytes + 5, &value, sizeof value);
    show(bytes, sizeof bytes);
    show(bytes, 8);
    bytes[0] = 2;
    show(bytes, sizeof bytes);
    return 0;
}
```

It should print `time 1000, value 21.50`, and then twice `not a message`.

::: hint
`main` shows how the bytes were put in. Go the same way back.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { KIND = 1, MESSAGE_SIZE = 9 };

struct message {
    uint32_t time;
    float value;
};

static bool read_message(const unsigned char *bytes, size_t size, struct message *m)
{
    if (size < MESSAGE_SIZE || bytes[0] != KIND) {
        return false;
    }
    memcpy(&m->time, bytes + 1, sizeof m->time);
    memcpy(&m->value, bytes + 5, sizeof m->value);
    return true;
}

static void show(const unsigned char *bytes, size_t size)
{
    struct message m = {0};

    if (read_message(bytes, size, &m)) {
        printf("time %u, value %.2f\n", (unsigned int)m.time, (double)m.value);
    } else {
        printf("not a message\n");
    }
}

int main(void)
{
    unsigned char bytes[MESSAGE_SIZE] = {KIND};
    uint32_t time = 1000;
    float value = 21.5f;

    memcpy(bytes + 1, &time, sizeof time);
    memcpy(bytes + 5, &value, sizeof value);
    show(bytes, sizeof bytes);
    show(bytes, 8);
    bytes[0] = 2;
    show(bytes, sizeof bytes);
    return 0;
}
```

```output for=ex2.c
time 1000, value 21.50
not a message
not a message
```

The number stands at the address `bytes + 1`, so it has no alignment for a `uint32_t`. `memcpy` does not mind.
:::
:::

::: exercise 3 The check number
Many protocols add up a message in units of 16 bits. This version does it with a cast, and prints the right numbers on a PC, 16266 and 16394. But UBSan complains about it, and there is a second mistake that no sanitizer sees. Repair `sum16` so that it breaks no rule. The result must stay the same. Save the program as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct packet {
    uint32_t from;
    uint32_t to;
    float level;
};

/* Adds up size bytes in units of 16 bits. size must be even. */
static uint32_t sum16(const void *start, size_t size)
{
    const uint16_t *units = start;
    uint32_t sum = 0;

    for (size_t i = 0; i < size / 2; i++) {
        sum += units[i];
    }
    return sum;
}

int main(void)
{
    struct packet p = {.from = 0x00010002, .to = 0x00030004, .level = 1.0f};
    unsigned char frame[1 + sizeof p] = {1};    /* one byte, then the packet */

    memcpy(frame + 1, &p, sizeof p);
    printf("%u\n", (unsigned int)sum16(frame + 1, sizeof p));
    p.level = 2.0f;
    memcpy(frame + 1, &p, sizeof p);
    printf("%u\n", (unsigned int)sum16(frame + 1, sizeof p));
    return 0;
}
```

::: hint
UBSan speaks about the alignment: `frame + 1` is an odd address. And which type does the memory `frame` have?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct packet {
    uint32_t from;
    uint32_t to;
    float level;
};

/* Adds up size bytes in units of 16 bits. size must be even. */
static uint32_t sum16(const void *start, size_t size)
{
    const unsigned char *bytes = start;
    uint32_t sum = 0;

    for (size_t i = 0; i + 1 < size; i += 2) {
        uint16_t unit = 0;

        memcpy(&unit, bytes + i, sizeof unit);
        sum += unit;
    }
    return sum;
}

int main(void)
{
    struct packet p = {.from = 0x00010002, .to = 0x00030004, .level = 1.0f};
    unsigned char frame[1 + sizeof p] = {1};    /* one byte, then the packet */

    memcpy(frame + 1, &p, sizeof p);
    printf("%u\n", (unsigned int)sum16(frame + 1, sizeof p));
    p.level = 2.0f;
    memcpy(frame + 1, &p, sizeof p);
    printf("%u\n", (unsigned int)sum16(frame + 1, sizeof p));
    return 0;
}
```

```output for=ex3.c
16266
16394
```

UBSan has found the address that is not aligned. The other mistake was the type: `frame` consists of `unsigned char`, and was read as `uint16_t`. If somebody had only moved the packet to an even address, UBSan would have been silent, and the compiler could still have assumed that the bytes in `frame` have nothing to do with what `sum16` reads.
:::
:::

::: exercise 4 From an empty file
Write a small list of events for a device. There are two kinds: a key was pressed (with the letter), and a temperature was measured (in tenths of a degree). Both structures begin with the same common member. `ex4.c` reads lines from the standard input until the end, stores each event with `malloc`, and then prints all of them in *reverse* order:

```
key a
temp 215
key q
```

gives

```
key q
temperature 21.5
key a
```

- Keep the events in *one* array of pointers to the common structure, with at most 100 elements. Ignore everything after that.
- Write a function `static void event_print(const struct event *e)`, which works for both kinds.
- All temperatures are from 0 to 999 tenths. Unknown lines are not in the input.
- At the end, everything is freed.

::: hint
`struct event { enum kind kind; };`, and in both structures `struct event base;` as the *first* member. If `k` points to a new `struct key_event`, then hand out `&k->base`.
:::

::: hint
A pointer to the first member has the same address as the piece from `malloc`. So one may give it to `free`.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="key a\ntemp 215\nkey q\n"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_EVENTS = 100 };

enum kind { KEY, TEMPERATURE };

struct event {
    enum kind kind;
};

struct key_event {
    struct event base;                  /* must be the first member */
    char key;
};

struct temperature_event {
    struct event base;                  /* must be the first member */
    int tenths;
};

/* Both return NULL if there is no memory. */
static struct event *key_new(char key)
{
    struct key_event *k = malloc(sizeof *k);

    if (k == NULL) {
        return NULL;
    }
    *k = (struct key_event){{KEY}, key};
    return &k->base;
}

static struct event *temperature_new(int tenths)
{
    struct temperature_event *t = malloc(sizeof *t);

    if (t == NULL) {
        return NULL;
    }
    *t = (struct temperature_event){{TEMPERATURE}, tenths};
    return &t->base;
}

static void event_print(const struct event *e)
{
    switch (e->kind) {
    case KEY:
        printf("key %c\n", ((const struct key_event *)e)->key);
        break;
    case TEMPERATURE: {
        int tenths = ((const struct temperature_event *)e)->tenths;

        printf("temperature %d.%d\n", tenths / 10, tenths % 10);
        break;
    }
    }
}

/* Reads one line. NULL at the end, or if something went wrong. */
static struct event *event_read(void)
{
    char what[10] = "";

    if (scanf("%9s", what) != 1) {
        return NULL;
    }
    if (strcmp(what, "key") == 0) {
        char key = '\0';

        return scanf(" %c", &key) == 1 ? key_new(key) : NULL;
    }

    int tenths = 0;

    return scanf("%d", &tenths) == 1 ? temperature_new(tenths) : NULL;
}

int main(void)
{
    struct event *events[MAX_EVENTS] = {NULL};
    int count = 0;

    while (count < MAX_EVENTS) {
        struct event *e = event_read();

        if (e == NULL) {
            break;
        }
        events[count] = e;
        count++;
    }
    while (count > 0) {
        count--;
        event_print(events[count]);
        free(events[count]);
    }
    return 0;
}
```

```output for=ex4.c
key a
temp 215
key q
key q
temperature 21.5
key a
```

Many graphical interfaces are built in this way: each event begins with the same part, and only the kind says what comes after it.
:::
:::

::: challenge 5 The inspector of labels
Write `ex5.c`, a program that watches over the labels of memory. The input consists of lines like these:

| Line | Means |
|---|---|
| `var x int` | a declared variable `x` of the type `int` |
| `heap p` | `p` is a piece from `malloc`, large enough for everything |
| `write p float` | something is written into `p`, through a pointer to `float` |
| `read p int` | `p` is read through a pointer to `int` |
| `copy p x` | `memcpy` from `x` into `p` |

The types are `int`, `unsigned`, `float`, `double` and `char`. All names have one small letter, and are introduced before they are used. For each `read` and each `write`, print the number of the line, and `ok`, or what is wrong:

- `not allowed, its type is T`, with the effective type T
- `nothing stored`, if a piece from the heap is read that has no effective type yet

`copy` prints nothing. The rules are those of this chapter:

- A declared variable always keeps its type. (We assume that it has a value from the beginning.)
- For a piece from the heap, each `write` with a type other than `char` sets the effective type, and is always `ok`. A `write` with `char` is `ok`, too, and changes nothing.
- An access with `char` is always `ok` if there is an effective type. `int` and `unsigned` may access each other.
- `copy` into a piece from the heap copies the effective type, also "none". Copying into a variable does not change its type.

```
heap p
read p int
write p float
read p int
var x double
copy p x
read p double
write x float
```

gives

```
2: nothing stored
3: ok
4: not allowed, its type is float
7: ok
8: not allowed, its type is double
```

::: hint
For each letter, two things are enough: is it declared, and which effective type does it have? One of the possible types is "none".
:::

::: hint
Write a function `fits(effective, access)`, which knows the exceptions.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="heap p\nread p int\nwrite p float\nread p int\nvar x double\ncopy p x\nread p double\nwrite x float\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LETTERS = 26, WORD = 10 };

enum type { NONE, INT, UNSIGNED, FLOAT, DOUBLE, CHAR, TYPES };

static const char *const type_names[TYPES] = {
    "none", "int", "unsigned", "float", "double", "char"
};

struct place {
    bool declared;
    enum type effective;
};

static enum type find_type(const char *name)
{
    for (int i = 0; i < TYPES; i++) {
        if (strcmp(type_names[i], name) == 0) {
            return (enum type)i;
        }
    }
    return NONE;
}

/* May memory with this effective type be accessed in this way? */
static bool fits(enum type effective, enum type access)
{
    return access == effective || access == CHAR
        || (effective == INT && access == UNSIGNED)
        || (effective == UNSIGNED && access == INT);
}

static void check(int line, const struct place *p, enum type access)
{
    if (p->effective == NONE) {
        printf("%d: nothing stored\n", line);
    } else if (fits(p->effective, access)) {
        printf("%d: ok\n", line);
    } else {
        printf("%d: not allowed, its type is %s\n", line, type_names[p->effective]);
    }
}

static void do_write(int line, struct place *p, enum type access)
{
    if (p->declared) {
        check(line, p, access);
        return;
    }
    if (access != CHAR) {
        p->effective = access;
    }
    printf("%d: ok\n", line);
}

int main(void)
{
    struct place places[LETTERS] = {{false, NONE}};
    char text[60] = "";
    int line = 0;

    while (fgets(text, sizeof text, stdin) != NULL) {
        char what[WORD] = "";
        char name = 'a';
        char word[WORD] = "";

        line++;
        if (sscanf(text, "%9s %c %9s", what, &name, word) < 2
            || name < 'a' || name > 'z') {
            continue;
        }

        struct place *p = &places[name - 'a'];

        if (strcmp(what, "var") == 0) {
            *p = (struct place){true, find_type(word)};
        } else if (strcmp(what, "heap") == 0) {
            *p = (struct place){false, NONE};
        } else if (strcmp(what, "read") == 0) {
            check(line, p, find_type(word));
        } else if (strcmp(what, "write") == 0) {
            do_write(line, p, find_type(word));
        } else if (strcmp(what, "copy") == 0 && !p->declared
                   && word[0] >= 'a' && word[0] <= 'z') {
            p->effective = places[word[0] - 'a'].effective;
        }
    }
    return 0;
}
```

```output for=ex5.c
heap p
read p int
2: nothing stored
write p float
3: ok
read p int
4: not allowed, its type is float
var x double
copy p x
read p double
7: ok
write x float
8: not allowed, its type is double
```

```output for=ex5.c input="var n int\nread n unsigned\nread n char\nwrite n float\nheap p\nwrite p char\nread p char\ncopy p n\nread p float\nwrite p float\nread p float\n"
var n int
read n unsigned
2: ok
read n char
3: ok
write n float
4: not allowed, its type is int
heap p
write p char
6: ok
read p char
7: nothing stored
copy p n
read p float
9: not allowed, its type is int
write p float
10: ok
read p float
11: ok
```

This is roughly what a *TypeSanitizer* does: for each piece of memory, it remembers with which type it was written last.
:::
:::

## Quiz [Core]

```quiz
Q: Why may GCC return the constant 1 in `both`?
- [ ] Because `count` and `price` have different names :: The names do not matter.
- [x] Because in a correct program, a write through a `float *` never changes something that is afterwards read as an `int` :: Yes. So the write to `*price` cannot have changed `*count`.
- [ ] Because 2.0 is too large for an `int` :: The value does not matter either.
why: Pointers to different types are not aliases: this is the assumption.

Q: `unsigned char raw[4]` was filled with the bytes of a `float`. How do you get at it?
- [ ] `*(float *)raw` :: The memory has the type `unsigned char`, and perhaps the wrong alignment.
- [x] `memcpy(&f, raw, sizeof f)` :: Yes, if the byte order fits.
- [ ] `(float)raw[0]` :: This converts only the first byte into a number.
why: Looking at a `float` as bytes is allowed, but not the other way round.

Q: A piece from `malloc` was used as an array of `int`. Now you want to store `double`s in it. Is this allowed?
- [ ] No, the type is fixed for ever :: That is so only for declared variables.
- [x] Yes, if it is large enough. The first write makes it a `double` :: Yes. After that, one must not read the old `int`s any more.
- [ ] Only after `free` and a new `malloc` :: This works as well, but it is not necessary.
why: For memory from the heap, the last write decides the effective type.

Q: Two structures begin with the same three members. How does a function work with both, without undefined behaviour?
- [ ] With a cast into the other type, because the beginnings are equal :: They are different types. The compiler may assume that they never lie in the same place.
- [x] The three members become a structure of their own, and this is the first member of both :: Yes. A pointer to the first member is allowed.
- [ ] With `-O0` :: This only hides the mistake.
why: The common beginning must be a common type.

Q: An old project of 200,000 lines is full of such casts. What do you do?
- [x] Build it with `-fno-strict-aliasing`, write down why, and use `memcpy` in new code :: Yes. This is what many large projects do.
- [ ] Nothing, it has always worked :: The next compiler may find an opportunity that this one did not see.
- [ ] Replace everything at once with a search command :: Too dangerous: each place has to be understood.
why: The option takes away the danger, until somebody has time to repair it.
```

## Summary [Core]

::: summary
- What is stored in memory has a type. It may be accessed only through this one, the same with another sign, or a character type.
- The compiler relies on it: a write through one type does not change what is read through a different one.
- A cast of a pointer changes nothing in the memory, and does not switch off the rule.
- For memory from `malloc`, the last write determines the effective type.
- Copy bytes with `memcpy`. It costs nothing.
- The tools hardly see such mistakes. So look at every pointer cast.

| To do this | Write this |
|---|---|
| bytes as another type | `memcpy(&to, from, sizeof to);` |
| look at the bytes of anything | `const unsigned char *b = (const unsigned char *)&x;` |
| a family of structures | `struct child { struct base base; ... };`, `&c->base` |
| see more suspicious places | `gcc -O2 -Wstrict-aliasing=2` |
| switch the rule off | `gcc -fno-strict-aliasing` |
:::

When are two types "the same" for the compiler, if they are declared in two different files? And can a function find out which type it has been given? The next chapter is about compatible types, and about the only place in C where one can choose according to a type.
