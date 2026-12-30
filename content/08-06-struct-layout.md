# Struct layout

A weather station has collected a million measurements, and they need 24 MB of memory. Somebody moves *one line* in the source code, the one with `degrees`. The program does the same as before, and now needs 16 MB. (1 MB is a million bytes here. That is why the program divides by 1000000 at the end.)

```c file=two-orders.c
#include <stdint.h>
#include <stdio.h>

struct before {
    uint8_t station;
    double degrees;
    uint8_t humidity;
};

struct after {
    double degrees;
    uint8_t station;
    uint8_t humidity;
};

int main(void)
{
    printf("before: %zu bytes, a million: %zu MB\n",
           sizeof(struct before), sizeof(struct before) * 1000000 / 1000000);
    printf("after:  %zu bytes, a million: %zu MB\n",
           sizeof(struct after), sizeof(struct after) * 1000000 / 1000000);
    return 0;
}
```

```output for=two-orders.c
before: 24 bytes, a million: 24 MB
after:  16 bytes, a million: 16 MB
```

The members are the same: 1 + 8 + 1 = 10 bytes. So neither 24 nor 16 is what one expects. The rest are bytes that nobody uses. In this chapter, you learn where they come from, how to see them, and when it is worth the trouble to get rid of them.

::: goals
- Work out the size of a structure on paper
- Find the place of a member with `offsetof`
- Put the members into an order that saves memory
- Know why one should not simply write structures into files or send them
:::

## Where the gaps come from [Core]

You know the reason from [Alignment](07-07-alignment.md): an `int` wants to lie at an address that can be divided by 4, a `double` at one that can be divided by 8, and a `char` anywhere. The members lie in the order in which you wrote them. If a member does not fit at the next free place, the compiler leaves some bytes empty. These are called **padding**.

There are three rules, and with them, you can calculate every structure on the PC by hand:

1. The first member begins at 0.
2. Each further one begins at the next place that can be divided by *its* alignment.
3. After the last member, the whole size is rounded up to a multiple of the *largest* alignment among all members.

For `struct before`:

| Member | Size | Alignment | Next free place | Begins at |
|---|---|---|---|---|
| `station` | 1 | 1 | 0 | 0 |
| `degrees` | 8 | 8 | 1 | 8 (7 bytes of padding before it) |
| `humidity` | 1 | 1 | 16 | 16 |
| end | | 8 | 17 | 24 (7 bytes of padding behind it) |

Here are both structures side by side:

```layers alt="struct before: station at 0, padding from 1 to 7, degrees from 8 to 15, humidity at 16, padding from 17 to 23. struct after: degrees from 0 to 7, station at 8, humidity at 9, padding from 10 to 15."
Bytes | 0 to 7 | 8 to 15 | 16 to 23
`struct before` | `station`, 7 empty | `degrees` | `humidity`, 7 empty
`struct after` | `degrees` | `station`, `humidity`, 6 empty | not needed
```

Why the padding at the *end*? Because of arrays. In `struct before a[2]`, the second element comes directly after the first one. If the size were 17, the second element would begin at 17. Its member `degrees` lies 8 bytes further, so at 17 + 8 = 25, and this cannot be divided by 8. With 24, it lies at 24 + 8 = 32, and every further element is right as well.

::: mental-model Suitcases in a train
The members are suitcases that you put on a long shelf. A large suitcase may stand only at certain marks, every 80 centimetres. A small bag may stand anywhere. If you put bag, suitcase, bag, suitcase onto the shelf, there is a gap after each bag. If you put the large ones first and the small ones after them, everything stands close together.

**Where this breaks down:** a traveller would see the gaps and put the bags somewhere else. The C compiler never does this. It leaves the members in *your* order, even if it is a bad one.
:::

## Look at it: offsetof [Core]

You need not calculate everything in your head. `offsetof(type, member)` from `stddef.h` says at which place a member begins, in bytes from the beginning of the structure. It is not a normal function, because you hand over the name of a type and the name of a member. The compiler puts in the number, as with `sizeof`:

```c file=offsets.c
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct record {
    char kind;
    int id;
    char name[6];
    short points;
    double value;
};

int main(void)
{
    printf("kind   at %2zu, size %zu\n", offsetof(struct record, kind), sizeof(char));
    printf("id     at %2zu, size %zu\n", offsetof(struct record, id), sizeof(int));
    printf("name   at %2zu, size %zu\n", offsetof(struct record, name), sizeof(char[6]));
    printf("points at %2zu, size %zu\n", offsetof(struct record, points), sizeof(short));
    printf("value  at %2zu, size %zu\n", offsetof(struct record, value), sizeof(double));
    printf("all       %zu\n", sizeof(struct record));
    return 0;
}
```

```output for=offsets.c
kind   at  0, size 1
id     at  4, size 4
name   at  8, size 6
points at 14, size 2
value  at 16, size 8
all       24
```

Only one gap here: three bytes between `kind` and `id`. The array `name` begins at 8, because an array has the alignment of its *elements*, and for `char`, this is 1. `points` at 14 is divisible by 2, and `value` at 16 by 8.

This is the picture of it, with one letter for each byte (`.` is padding):

```layers alt="Bytes 0 to 3: kind and three bytes of padding. Bytes 4 to 7: id. Bytes 8 to 11: name. Bytes 12 to 15: the rest of name and points. Bytes 16 to 23: value."
Bytes | 0 to 3 | 4 to 7 | 8 to 11 | 12 to 15 | 16 to 19 | 20 to 23
Contents | k . . . | i i i i | n n n n | n n p p | v v v v | v v v v
```

Do you want to be warned? GCC has `-Wpadded` for this. It reports every gap, and in a normal program, this is far too much. For a single structure, it is interesting.

```quiz
Q: How large is `struct { char a; short b; char c; }` on a PC? (`short` has 2 bytes and the alignment 2.)
- [x] 6 :: Yes: `a` at 0, `b` at 2, `c` at 4, and at the end one byte of padding.
- [ ] 4 :: This is the sum of the sizes, without gaps.
- [ ] 5 :: `b` begins at 2, `c` at 4, so 5 bytes are used. But the size is rounded up in the end.
why: Rule 2 for the gap before `b`, and rule 3 for the one at the end.
```

## The right order [Core]

The rule of thumb is simple: **put the members in the order of their alignment, the largest first.** So pointers, `double` and `int64_t` first, then `int` and `float`, then `short`, and the single bytes last. Then there are no gaps in the middle, and at most a few bytes at the end.

```c file=ordered.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct wild {
    bool active;
    const char *name;
    uint8_t level;
    uint32_t id;
    bool locked;
    uint64_t created;
    uint16_t port;
};

struct tidy {
    const char *name;
    uint64_t created;
    uint32_t id;
    uint16_t port;
    uint8_t level;
    bool active;
    bool locked;
};

int main(void)
{
    printf("%zu %zu\n", sizeof(struct wild), sizeof(struct tidy));
    return 0;
}
```

```output for=ordered.c
48 32
```

But do not overdo it. **When does it pay off?**

- With *many* pieces: arrays with thousands of elements, nodes of a tree, entries of a cache. Smaller elements also mean that more of them fit into one [cache line](07-08-virtual-memory-and-cache.md).
- With little memory, so in firmware.

And when not? If a structure exists three times in the program, then the most important thing is that a person understands it. Then put next to each other what belongs together, for example the smallest and the largest value that are allowed, and the name at the top. A few bytes are not worth a confusing order.

```flow alt="Are there thousands of them, or is the memory small? If no, order the members by meaning. If yes, order them by alignment, largest first, and check the result with sizeof."
Are there thousands of them, or is there very little memory? -yes-> Put the members with the largest alignment first -> Check the result with `sizeof`
Are there thousands of them, or is there very little memory? -no-> Order the members by their meaning
```

## A structure is not a file format [Core]

Suppose that you want to store a structure in a file, or send it to another computer. There are functions that write any row of bytes at once, given an address and a size. So it is tempting to hand over the address and the `sizeof` of the whole structure. If the same program on the same computer reads the bytes again, it even works. But how these bytes look depends on

- the compiler and its options,
- the processor: on some chips, a `double` has the alignment 4, and pointers have 4 bytes in place of 8,
- the order of the bytes within each number.

If a different computer reads them, it looks for the members in other places. And the content of the gaps goes with it, whatever was there.

The safe way: write each member *by itself*, into fixed places, with a fixed byte order. You know this for reading from [Alignment](07-07-alignment.md): `read_u16` and `read_u32` put a number together with shifts. Writing is the same thing backwards: cut the number into bytes. (`s->time >> 8 & 0xff` first shifts to the right by 8 bits, and then keeps only the lowest 8. This program writes the lowest byte first.)

```c file=serialise.c
#include <stdint.h>
#include <stdio.h>

struct sample {
    uint8_t channel;
    uint32_t time;
    uint16_t value;
};

enum { SAMPLE_BYTES = 7 };

static void sample_write(const struct sample *s, uint8_t out[SAMPLE_BYTES])
{
    out[0] = s->channel;
    out[1] = (uint8_t)(s->time & 0xff);
    out[2] = (uint8_t)(s->time >> 8 & 0xff);
    out[3] = (uint8_t)(s->time >> 16 & 0xff);
    out[4] = (uint8_t)(s->time >> 24 & 0xff);
    out[5] = (uint8_t)(s->value & 0xff);
    out[6] = (uint8_t)(s->value >> 8 & 0xff);
}

int main(void)
{
    const struct sample s = {.channel = 3, .time = 1000, .value = 0x1234};
    uint8_t bytes[SAMPLE_BYTES] = {0};

    sample_write(&s, bytes);
    printf("in memory: %zu bytes, sent: %d bytes\n", sizeof s, SAMPLE_BYTES);
    for (int i = 0; i < SAMPLE_BYTES; i++) {
        printf("%02x ", bytes[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=serialise.c
in memory: 12 bytes, sent: 7 bytes
03 e8 03 00 00 34 12
```

It is more to write, but it gives the same seven bytes on every computer in the world.

::: in-firmware Where the layout must be right
There is one place at which a structure must have *exactly* a certain layout: when it describes the hardware. The parts of a chip are controlled through special places in memory, called *registers*. The manual says, for example, about the part that sends data: "It begins at the address 0x40011000. The control register is at 0 from there, the status register at 4, the data register at 8." So one writes a structure `struct serial_port` with three members of the type `uint32_t`, `control`, `status` and `data`, and uses a pointer to it with this address. By the three rules, it has exactly this layout, without gaps. In addition, good projects make sure of it with a line such as `_Static_assert(offsetof(struct serial_port, data) == 8, "layout");`. If somebody inserts a member later, the program can no longer be compiled. You will do this yourself in [Part 16](16-05-register-structs-and-vendor-headers.md).
:::

## Mistakes everyone makes [Core]

::: mistake Comparing structures with memcmp
```c file=compare-gaps.c broken varying-output
#include <stdio.h>
#include <string.h>

struct pair {
    char letter;
    int number;
};

int main(void)
{
    struct pair a;
    struct pair b;

    memset(&a, 0xff, sizeof a);
    memset(&b, 0x00, sizeof b);
    a.letter = 'x';
    a.number = 5;
    b.letter = 'x';
    b.number = 5;
    printf("%s\n", memcmp(&a, &b, sizeof a) == 0 ? "equal" : "different");
    return 0;
}
```

```output for=compare-gaps.c
different
```

**What you see:** all members are equal, and yet the two are "different".

**Why:** `memcmp` also compares the three bytes of padding, and there, some old rubbish is lying around. (Here, `memset` makes this visible. In real programs, it is whatever was in the memory before.)

**Fixed:** `a.letter == b.letter && a.number == b.number`

**How to avoid it:** never use `memcmp` for structures. The danger is that it often works in the test, because fresh memory is frequently 0.
:::

::: mistake Counting offsets by hand
```c file=by-hand.c broken
#include <stddef.h>
#include <stdio.h>
#include <string.h>

struct packet {
    char kind;
    int length;
};

int main(void)
{
    unsigned char buffer[sizeof(struct packet)];
    struct packet p = {'A', 1000};
    int length = 0;

    memset(buffer, 0, sizeof buffer);
    memcpy(buffer, &p.kind, sizeof p.kind);
    memcpy(buffer + offsetof(struct packet, length), &p.length, sizeof p.length);

    memcpy(&length, buffer + 1, sizeof length);
    printf("%d\n", length);
    return 0;
}
```

```output for=by-hand.c
-402653184
```

**What you see:** a length that nobody has written there.

**Why:** "`kind` has one byte, so `length` begins at 1." But it begins at 4. So the program reads three bytes of padding and the first byte of the number. The padding is `00 00 00` here, and the first byte of 1000 is `e8`. The last byte counts most on a PC, so these four give the number `e8000000` in hex. Its highest bit is set, and so it is negative.

**Fixed:** use `offsetof(struct packet, length)` for reading, too.

**How to avoid it:** as soon as you add up sizes of members in order to get a place, stop and take `offsetof`, or simply the member itself.
:::

Some shorter ones:

- **`malloc(sizeof(int) + sizeof(char))`** for a structure with these two members. These are 5 bytes, but with its padding, the structure has 8. Always write `struct thing *p = malloc(sizeof *p);`.
- **Silently relying on a size**, for example by writing the number 16 in place of `sizeof(struct book)`. On another computer, the structure can have 12 bytes. If you rely on it, write it down as a `_Static_assert`. Then the compiler reports it there, and not a user.
- **Reordering a structure whose bytes are already stored in files or used by other programs.** Then all old files are unreadable.
- **Sending padding out.** Old memory content can contain passwords. So write the members one by one. (Setting the structure to 0 with `memset` first helps in practice, but the standard does not promise that the gaps stay 0.)

::: wondering
**Why does the compiler not sort the members itself?** The standard says that later members have higher addresses. Many programs rely on it, for example for hardware or for formats. Other languages, such as Rust, do sort them.

**Is it slow if a structure has gaps?** For a single one: no. On the contrary, the gaps are there so that every access is fast. For an array of a million: a little, because fewer elements fit into a cache line.

**How large is a structure without members?** That is not allowed in standard C. In GCC, it has 0 bytes, and in C++ 1.
:::

::: tip Let a tool do it
The program `pahole` (package `dwarves` in Ubuntu) reads a program that was translated with `-g`, and prints every structure with the places, the sizes and the *holes* in it. With the option `--reorganize`, it also suggests a better order.
:::

::: bug-story Poking for holes
In 2006, Arnaldo Carvalho de Melo, a developer of the Linux kernel, wrote a small tool that looked for unused bytes in structures. He called it `pahole`, short for "poke a hole". Then he used it on the kernel itself, on which many of the best C programmers in the world had been working for fifteen years.

The structures of the kernel were full of holes. The one that describes a network card, for example, had 1664 bytes. With the same members in a different order, 1448 were enough. 216 bytes were unused. For a single network card, that hardly matters. But the kernel also has structures of which there are hundreds of thousands at the same time, for example one for each file about which it remembers something. There, every byte counts, and smaller structures also mean that more of them fit into the cache. So the developers began to look for such holes and to close them.

Nobody had done anything wrong. The structure had simply grown over the years, and everybody had added their new member where it seemed to fit.

Since then, the tool has been part of the everyday life of the kernel developers. When somebody proposes a change to an important structure today, it is quite common that they show the output of `pahole` along with it.
:::

## Packed structures [Deeper]

GCC and Clang can leave out all padding. This is an addition that does not belong to standard C. One writes `__attribute__((packed))` between the word `struct` and the tag. (The tag is `tight` here.)

```c file=packed.c
#include <stdint.h>
#include <stdio.h>

struct normal {
    uint8_t kind;
    uint32_t length;
};

struct __attribute__((packed)) tight {
    uint8_t kind;
    uint32_t length;
};

int main(void)
{
    struct tight p = {.kind = 1, .length = 1000};

    printf("%zu %zu\n", sizeof(struct normal), sizeof(struct tight));
    p.length++;
    printf("%u\n", (unsigned int)p.length);
    return 0;
}
```

```output for=packed.c
8 5
1001
```

That looks like the solution for network packets, and you will see it in much code. But there is a trap in it: `length` now lies at place 1, so it is *not aligned*. As long as you write `p.length`, the compiler knows this, and reads the number carefully, byte by byte if necessary. But look at `uint32_t *q = &p.length;`. A `uint32_t *` always promises that a properly aligned number lies at this address. Here, that is not true, so reading `*q` is undefined. GCC warns about it (`-Waddress-of-packed-member`).

So the rule is: `p.length` is fine, `&p.length` is not. Many teams go one step further: they use a packed structure only for a moment, when bytes arrive or are sent, and copy the members into a normal one at once. The byte order remains your job in any case. The way with single bytes from above needs no extension, and has none of these problems.

## Structures and the cache [Deeper]

If a loop needs only *one* member of a large structure, the cache still loads complete lines with all the others. Think of a game with a thousand players. Each one is a structure of 200 bytes, and a loop needs only its member `x`. Then nearly everything that is loaded into the cache is useless.

Two remedies are known. The first: put the members that are used together next to each other, and at the beginning. The second: in place of an *array of structures*, take a *structure of arrays*:

```c part
struct players {
    float x[1000];
    float y[1000];
    char name[1000][32];
};
```

The two forms are known under the abbreviations AoS (*array of structures*) and SoA (*structure of arrays*). The second form contradicts everything that I said in [the first chapter](08-01-structs.md) of this part: what belongs together falls apart again. So take it only if you have *measured* that it is worthwhile. In games and in calculations with large amounts of data, it often is.

## The exact rules [Expert]

- The standard only fixes this: the first member lies at 0, the addresses increase, and there may be unnamed padding between the members and at the end, but not at the beginning. *How much* is implementation-defined. The three rules above come from the agreements for each platform (the ABI, *application binary interface*: the rules by which separately translated parts fit together). Practically all of them use these rules.
- If a structure is assigned or a member is written, the padding bytes take on unspecified values. So even `memset` in advance is no guarantee that they stay 0.
- `offsetof(type, member)` is a constant expression of the type `size_t`. It is not allowed for bit-fields, the topic of the next chapter.
- `_Alignas` can raise the alignment of a member: `_Alignas(64) int counter;` puts it at the beginning of a cache line. The whole structure then also gets the alignment 64.
- `__attribute__((packed))` is not part of any C standard. Other compilers have the line `#pragma pack(1)` for the same purpose, and GCC knows it, too.
- The alignment of a structure is the largest one among its members. A nested structure therefore begins at a place that suits its own largest member.

## Exercises [Core]

Save your answers in `my-work/08-06/`, and check them from there with
`python3 ../../tools/try.py 08-06 1`.

::: exercise 1 Predict, then change
Calculate with pencil and paper. What does this program print?

```c file=ex1-start.c
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct a {
    uint8_t x;
    uint16_t y;
    uint32_t z;
};

struct b {
    uint8_t x;
    uint32_t z;
    uint16_t y;
};

int main(void)
{
    printf("%zu %zu\n", sizeof(struct a), offsetof(struct a, z));
    printf("%zu %zu\n", sizeof(struct b), offsetof(struct b, y));
    return 0;
}
```

```output for=ex1-start.c predict
8 4
12 8
```

Save it as `ex1.c`. Add one member of the type `uint8_t` to `struct a`, but without the output changing.

::: hint
Draw a row of boxes, one for each byte, and enter the members one after the other.
:::

::: hint
Where is there a byte in `struct a` that belongs to nobody?
:::

::: solution
```c file=ex1.c
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct a {
    uint8_t x;
    uint8_t extra;
    uint16_t y;
    uint32_t z;
};

struct b {
    uint8_t x;
    uint32_t z;
    uint16_t y;
};

int main(void)
{
    printf("%zu %zu\n", sizeof(struct a), offsetof(struct a, z));
    printf("%zu %zu\n", sizeof(struct b), offsetof(struct b, y));
    return 0;
}
```

```output for=ex1.c
8 4
12 8
```

The new member lies in the old gap. It costs nothing.
:::
:::

::: exercise 2 Complete the calculator
Complete the function. It calculates the size of a structure from the sizes of its members. For simplicity, the alignment of each member is equal to its size (1, 2, 4 or 8). Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static size_t struct_size(const size_t *members, size_t count)
{
    /* your code here */
}

int main(void)
{
    struct test { uint8_t a; double b; uint8_t c; uint16_t d; uint32_t e; };
    const size_t first[] = {1, 8, 1, 2, 4};
    const size_t second[] = {1, 1, 1};

    assert(struct_size(first, 5) == sizeof(struct test));
    assert(struct_size(second, 3) == 3);
    assert(struct_size(second, 0) == 0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Rounding up `place` to a multiple of `n`: `(place + n - 1) / n * n`.
:::

::: hint
Remember the largest member. In the end, the whole size is rounded up to it as well. With 0 members, begin with 1 as the largest, so that you do not divide by 0.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static size_t round_up(size_t place, size_t n)
{
    return (place + n - 1) / n * n;
}

static size_t struct_size(const size_t *members, size_t count)
{
    size_t place = 0;
    size_t largest = 1;

    for (size_t i = 0; i < count; i++) {
        place = round_up(place, members[i]) + members[i];
        if (members[i] > largest) {
            largest = members[i];
        }
    }
    return round_up(place, largest);
}

int main(void)
{
    struct test { uint8_t a; double b; uint8_t c; uint16_t d; uint32_t e; };
    const size_t first[] = {1, 8, 1, 2, 4};
    const size_t second[] = {1, 1, 1};

    assert(struct_size(first, 5) == sizeof(struct test));
    assert(struct_size(second, 3) == 3);
    assert(struct_size(second, 0) == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

The compiler does the same thing each time it reads a structure. (The first test holds for platforms on which `double` has the alignment 8, such as 64-bit Linux.)
:::
:::

::: exercise 3 Repair the search
The program looks for a book in a list. It should print `found at 1`. It has two mistakes in thinking, and it wastes memory as well: the structure should have at most 24 bytes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct book {
    bool lent;
    const char *title;
    short year;
    double price;
};

int main(void)
{
    size_t bytes = sizeof(bool) + sizeof(char *) + sizeof(short) + sizeof(double);
    struct book *books = malloc(2 * bytes);

    if (books == NULL) {
        return 1;
    }
    books[0] = (struct book){false, "Emma", 1815, 9.5};
    books[1] = (struct book){true, "Dracula", 1897, 12.0};

    struct book wanted = {true, "Dracula", 1897, 12.0};

    for (int i = 0; i < 2; i++) {
        if (memcmp(&books[i], &wanted, sizeof wanted) == 0) {
            printf("found at %d\n", i);
        }
    }
    free(books);
    return 0;
}
```

::: hint
How large is a structure really? And what is in the gaps?
:::

::: hint
Write a function `same_book` that compares the members, and the titles with `strcmp`. Use designated initialisers, so that the order of the members can be changed without trouble.
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct book {
    const char *title;
    double price;
    short year;
    bool lent;
};

_Static_assert(sizeof(struct book) <= 24, "a book has become too large");

static bool same_book(const struct book *a, const struct book *b)
{
    return strcmp(a->title, b->title) == 0 && a->year == b->year
           && a->lent == b->lent && !(a->price < b->price) && !(a->price > b->price);
}

int main(void)
{
    struct book *books = malloc(2 * sizeof *books);

    if (books == NULL) {
        return 1;
    }
    books[0] = (struct book){.title = "Emma", .year = 1815, .price = 9.5};
    books[1] = (struct book){
        .title = "Dracula", .year = 1897, .price = 12.0, .lent = true
    };

    struct book wanted = {.title = "Dracula", .year = 1897, .price = 12.0, .lent = true};

    for (int i = 0; i < 2; i++) {
        if (same_book(&books[i], &wanted)) {
            printf("found at %d\n", i);
        }
    }
    free(books);
    return 0;
}
```

```output for=ex3.c
found at 1
```

`a->price == b->price` is fine as well: here, both really were given the same number. In a real program, prices should be whole cents.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that draws the layout of a structure, one character per byte. Take this structure:

```c part
struct message {
    char kind;
    int length;
    short port;
    char flag;
    double time;
};
```

Create a second structure for the entries of a table, `struct member { char letter; size_t place; size_t size; };`, and a table with one entry for each member of `struct message`. The place comes from `offsetof`. A function `void draw(const struct member *members, size_t count, size_t size)` fills an array of characters with `.`, enters the letters, and prints it, with a space after every 8 bytes.

```
k...llll ppf..... tttttttt
24 bytes, 8 unused
```

::: hint
For the size of a member, create a variable `struct message m = {0};`, and take `sizeof m.length`.
:::

::: hint
Use a buffer of 64 characters, and check that `size` is not larger. Count the `.` that are left in the end.
:::

::: solution
```c file=ex4.c
#include <stddef.h>
#include <stdio.h>
#include <string.h>

struct message {
    char kind;
    int length;
    short port;
    char flag;
    double time;
};

struct member {
    char letter;
    size_t place;
    size_t size;
};

enum { LARGEST = 64 };

static void draw(const struct member *members, size_t count, size_t size)
{
    char picture[LARGEST];
    size_t unused = 0;

    if (size > LARGEST) {
        printf("too large\n");
        return;
    }
    memset(picture, '.', sizeof picture);
    for (size_t i = 0; i < count; i++) {
        memset(picture + members[i].place, members[i].letter, members[i].size);
    }
    for (size_t i = 0; i < size; i++) {
        if (i > 0 && i % 8 == 0) {
            putchar(' ');
        }
        putchar(picture[i]);
        if (picture[i] == '.') {
            unused++;
        }
    }
    printf("\n%zu bytes, %zu unused\n", size, unused);
}

int main(void)
{
    struct message m = {0};
    const struct member members[] = {
        {'k', offsetof(struct message, kind), sizeof m.kind},
        {'l', offsetof(struct message, length), sizeof m.length},
        {'p', offsetof(struct message, port), sizeof m.port},
        {'f', offsetof(struct message, flag), sizeof m.flag},
        {'t', offsetof(struct message, time), sizeof m.time}
    };

    draw(members, sizeof members / sizeof members[0], sizeof m);
    return 0;
}
```

```output for=ex4.c
k...llll ppf..... tttttttt
24 bytes, 8 unused
```

Now move `flag` behind `kind` in the structure, and look at the picture again.
:::
:::

::: challenge 5 Pack and unpack
Extend `serialise.c` to a pair of functions. A `struct sample` has the channel (0 to 255), the time (32 bits), the value (*signed*, 16 bits) and a flag `valid`.

- `size_t sample_pack(const struct sample *s, uint8_t *out, size_t size)` writes 8 bytes: channel, time, value (both with the *highest* byte first, so the other way round than in `serialise.c`), and `valid` as 0 or 1. It returns 8, or 0 if there is not enough room.
- `bool sample_unpack(struct sample *s, const uint8_t *in, size_t size)` reads them again. It returns `false` if there are fewer than 8 bytes, or if the last byte is neither 0 nor 1.

Test with `assert`: the value -2 must survive the way there and back, and the bytes for channel 1, time 0x01020304, value -2 and valid must be exactly `01 01 02 03 04 ff fe 01`. Then the program prints these bytes.

::: hint
Convert the signed value into a `uint16_t` first. For negative numbers, this is well-defined.
:::

::: hint
On the way back, converting a `uint16_t` above 32767 into an `int16_t` is implementation-defined in C17. With GCC, it does what you want. If you want to avoid it: from 0x8000 on, subtract 65536 in an `int32_t`.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum { SAMPLE_BYTES = 8 };

struct sample {
    uint32_t time;
    int16_t value;
    uint8_t channel;
    bool valid;
};

static size_t sample_pack(const struct sample *s, uint8_t *out, size_t size)
{
    if (size < SAMPLE_BYTES) {
        return 0;
    }

    uint16_t value = (uint16_t)s->value;

    out[0] = s->channel;
    out[1] = (uint8_t)(s->time >> 24 & 0xff);
    out[2] = (uint8_t)(s->time >> 16 & 0xff);
    out[3] = (uint8_t)(s->time >> 8 & 0xff);
    out[4] = (uint8_t)(s->time & 0xff);
    out[5] = (uint8_t)(value >> 8);
    out[6] = (uint8_t)(value & 0xff);
    out[7] = s->valid ? 1 : 0;
    return SAMPLE_BYTES;
}

static bool sample_unpack(struct sample *s, const uint8_t *in, size_t size)
{
    if (size < SAMPLE_BYTES || in[7] > 1) {
        return false;
    }

    int32_t value = in[5] * 256 + in[6];

    if (value >= 0x8000) {
        value -= 0x10000;
    }
    *s = (struct sample){
        .channel = in[0],
        .time = (uint32_t)in[1] << 24 | (uint32_t)in[2] << 16
                | (uint32_t)in[3] << 8 | in[4],
        .value = (int16_t)value,
        .valid = in[7] == 1
    };
    return true;
}

int main(void)
{
    static const uint8_t expected[SAMPLE_BYTES] = {
        0x01, 0x01, 0x02, 0x03, 0x04, 0xff, 0xfe, 0x01
    };
    const struct sample s = {
        .channel = 1, .time = 0x01020304, .value = -2, .valid = true
    };
    struct sample back = {0};
    uint8_t bytes[SAMPLE_BYTES] = {0};

    assert(sample_pack(&s, bytes, 7) == 0);
    assert(sample_pack(&s, bytes, sizeof bytes) == SAMPLE_BYTES);
    for (int i = 0; i < SAMPLE_BYTES; i++) {
        assert(bytes[i] == expected[i]);
        printf("%02x ", bytes[i]);
    }
    printf("\n");

    assert(sample_unpack(&back, bytes, sizeof bytes));
    assert(back.channel == s.channel && back.time == s.time);
    assert(back.value == s.value && back.valid == s.valid);
    assert(!sample_unpack(&back, bytes, 7));
    bytes[7] = 2;
    assert(!sample_unpack(&back, bytes, sizeof bytes));
    return 0;
}
```

```output for=ex5.c
01 01 02 03 04 ff fe 01
```

By the way, the structure in memory also has exactly 8 bytes in this order of the members. But the bytes lie in a different order, and nobody promises that it will stay like that.
:::
:::

## Quiz [Core]

```quiz
Q: Why does a structure often have padding at the end?
- [x] So that in an array, the next element is also aligned properly :: Yes. The size must be a multiple of the largest alignment.
- [ ] So that new members can be added later :: This is not planned by the compiler.
- [ ] As protection against writing beyond the end :: The padding does not protect anything.
why: `sizeof` is the distance from one element to the next.

Q: Which order wastes the least memory?
- [ ] Alphabetical :: The compiler does not care about names.
- [ ] The smallest members first :: Then gaps appear in front of the larger ones.
- [x] The largest alignment first :: Yes. After it, everything smaller fits without gaps.
why: After an 8-byte member, you are at a place that suits all others as well.

Q: What does `offsetof(struct s, m)` give you?
- [ ] The address of `m` in memory :: For that, you would need a variable and `&`.
- [ ] The size of `m` :: This is the job of `sizeof`.
- [x] The distance in bytes from the beginning of the structure to the member `m` :: Yes.
why: It is a property of the type, and it is fixed when translating.

Q: Why should you not send a structure with one single copy through a network?
- [ ] Because it takes too long :: On the contrary, it is the fastest way.
- [ ] Because structures cannot be copied :: They can.
- [x] Because the other side may have different gaps, sizes and a different byte order :: Yes. So write each member by itself.
why: The layout in memory is a private matter of your compiler.
```

## Summary [Core]

::: summary
- Members lie in your order. Each one begins at a multiple of its alignment, and the whole size is a multiple of the largest one.
- The gaps are called padding, and they contain anything at all. So no `memcmp`, and do not send them out.
- Largest alignment first saves memory. It is worthwhile with many elements or little memory.
- `offsetof` gives the place of a member. `_Static_assert` secures a layout.
- For files and networks: write each member by itself, with a fixed byte order.
- `packed` is an extension with a trap: never take the address of a member.

| To do this | Write this |
|---|---|
| place of a member | `offsetof(struct s, m)` from `stddef.h` |
| secure the size | `_Static_assert(sizeof(struct s) == 8, "size");` |
| save memory | sort by alignment, largest first |
| find gaps | `-Wpadded` or `pahole` |
| compare | a function, member by member |
:::

Up to now, the smallest member of a structure had one byte. But a `bool` needs only one bit, a day of the week three, and a month four. In a structure, one can also ask for members that are only a few *bits* wide. It looks elegant, and it has more small print than nearly everything else in C. More in the next chapter.
