# Alignment

A sensor sends 5 bytes: one byte with its number, and then a whole number of 4 bytes. This program takes the number out of the packet:

```c file=packet.c broken
#include <stdio.h>

int main(void)
{
    unsigned char packet[5] = {7, 0x10, 0x27, 0, 0};
    int *value = (int *)(packet + 1);

    printf("%d\n", *value);
    return 0;
}
```

```output for=packet.c
10000
```

On your PC, the right result comes out: 10,000. On many small chips, the same program stops at `*value`, with an error of the processor. There are even some on which it goes on, and prints a *wrong* number.

What is wrong? The bytes are right. But the number lies at the wrong *address*. An `int` wants to lie at an address that can be divided by 4. `packet + 1` may be such an address, or it may not.

::: goals
- Say what alignment is, and why processors care about it
- Ask for it with `_Alignof`, and demand it with `_Alignas`
- Read numbers safely out of a row of bytes
- Request memory with a special alignment
:::

## What the processor wants [Core]

Memory looks like a row of single bytes. In truth, a processor fetches it in groups. How large they are differs. Let us take a simple processor with groups of 4 bytes. They begin at 0, 4, 8, 12 and so on. If an `int` lies exactly on such a group, one access is enough. If it lies across the border, *two* are needed, and the pieces have to be put together:

```layers alt="Memory in groups of four bytes. An int at address 4 fills one group. An int at address 9 lies in two groups, so two accesses are needed."
Group | addresses | what lies there | to read it
1 | 0 to 3 | . . . . | 
2 | 4 to 7 | A A A A | A at address 4: one access, group 2
3 | 8 to 11 | . B B B | B at address 9: two accesses, group 3 ...
4 | 12 to 15 | B . . . | ... and group 4
```

This rule is called **alignment**: an object of a certain type may lie only at addresses that are divisible by a certain number. For the simple types, this number is mostly equal to their size:

| Type | Size | Alignment (on a 64-bit PC) |
|---|---|---|
| `char` | 1 | 1: it may lie anywhere |
| `short` | 2 | 2 |
| `int`, `float` | 4 | 4 |
| `double`, `long`, pointers | 8 | 8 |

What happens if the rule is broken? For C, the answer is short: **undefined behaviour**. In practice:

- A PC does it nevertheless, a little slower.
- Many chips report an error (*bus error*, *hard fault*), and the program stops.
- Some older ones silently ignore the last bits of the address, and deliver something else.
- With `-O2`, the compiler can assume that the rule is kept, and choose instructions that fail otherwise, also on a PC.

(There is even a second rule that the first program breaks. You know it from [Void pointers](06-09-void-pointers.md): the compiler may assume that an `int *` leads only to real `int`s, and not to an array of `unsigned char`. So the program would be wrong even at a suitable address. Both problems have the same solution.)

Normally, you do not have to do anything. The compiler places every variable correctly, `malloc` gives suitable addresses, and in an array, each element follows the rule by itself. You can break it only if you *turn an address into another type yourself*. The sanitizer sees it. (The address in its message ends with `1`, so it cannot be divisible by 4.)

```output for=packet.c tool=sanitizer match="misaligned address" lines=1-1
packet.c:8:5: runtime error: load of misaligned address 0x6d9fbb8f0021 for type 'int', which requires 4 byte alignment
[...]
```

::: mental-model Eggs in a box
In the supermarket, eggs come in boxes of six, and the packing machine can grip only whole boxes. If your six eggs lie exactly in one box, one grip is enough. If they are spread over the end of one box and the beginning of the next one, the machine must grip twice, and sort them out. And some machines simply say: "I do not do that."

**Where this breaks down:** eggs from two boxes are still eggs, and the customer notices nothing. In C, such an access is not only slow. It is undefined behaviour, and the program can do anything.
:::

## Reading numbers out of bytes [Core]

So how do you do it right with the packet? There are two safe ways.

**1. Copy the bytes with `memcpy` into a real variable.** This variable lies at a suitable address, because the compiler has placed it:

```c file=copy-out.c
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const uint8_t packet[5] = {7, 0x10, 0x27, 0, 0};
    int32_t value = 0;

    memcpy(&value, packet + 1, sizeof value);
    printf("sensor %d: %d\n", packet[0], (int)value);
    return 0;
}
```

```output for=copy-out.c
sensor 7: 10000
```

And reading from `packet + 1`? That is allowed, because `memcpy` treats both sides as rows of single *bytes*, and bytes may lie anywhere.

That looks like a detour. But the compiler knows `memcpy`, and on a PC, it makes one single instruction out of it. You lose nothing.

**2. Put the number together from its bytes, with shifts:**

```c file=shift-out.c
#include <stdint.h>
#include <stdio.h>

uint32_t read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8
           | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

int main(void)
{
    const uint8_t packet[5] = {7, 0x10, 0x27, 0, 0};

    printf("%u\n", (unsigned int)read_u32(packet + 1));
    return 0;
}
```

```output for=shift-out.c
10000
```

The second way has an advantage: it says explicitly *which* byte comes first. With `memcpy`, the result depends on whether your processor puts the lowest byte first, as in the packet. The version with the shifts gives the same result on every machine. For data from outside, it is therefore the better one.

```quiz
Q: Why is `memcpy(&value, packet + 1, 4)` allowed, but not `*(int *)(packet + 1)`?
- [x] `memcpy` works byte by byte as far as the rules are concerned, and bytes may lie anywhere :: Yes. And `value` itself is placed correctly.
- [ ] `memcpy` moves the packet to a suitable address first :: The packet stays where it is.
- [ ] Both are allowed :: The second one breaks the rule of alignment, and another one about types as well.
why: The alignment of `char` is 1.
```

## Asking and demanding [Core]

The compiler tells you the alignment of a type with `_Alignof`. With `_Alignas`, you can demand *more* for a variable than its type needs. The header `stdalign.h` gives both of them nicer names, `alignof` and `alignas`:

```c file=ask.c
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    alignas(64) unsigned char buffer[100] = {0};

    printf("char %zu, int %zu, double %zu\n", alignof(char), alignof(int), alignof(double));
    printf("largest normal one: %zu\n", alignof(max_align_t));
    printf("buffer divisible by 64: %d\n", (uintptr_t)buffer % 64 == 0);
    return 0;
}
```

```output for=ask.c
char 1, int 4, double 8
largest normal one: 16
buffer divisible by 64: 1
```

`max_align_t` from `stddef.h` is a type with the largest alignment that the basic types of C need. On a 64-bit PC, it is 16, because of `long double`. Now you know where the 16 of the last chapter comes from: `malloc` does not know what you want to store. So it gives every address an alignment that is enough for *all* normal types.

What does one need more for?

- **Special instructions** that process 16, 32 or 64 bytes at once often want to have their data aligned in this way.
- **Hardware** that reads and writes memory by itself, without the processor (*DMA*, "direct memory access"). The manual of the chip then says which alignment it needs.
- **Speed**: the processor of a PC fetches memory in pieces of 64 bytes. Sometimes it is worth having a table begin exactly at such a border. ([The next chapter](07-08-virtual-memory-and-cache.md) explains these pieces.)

### On the heap

`malloc` gives 16. If you need more, there is `aligned_alloc(alignment, size)`:

```c file=heap.c
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    float *samples = aligned_alloc(64, 256 * sizeof *samples);

    if (samples == NULL) {
        return 1;
    }
    printf("divisible by 64: %d\n", (uintptr_t)samples % 64 == 0);
    free(samples);
    return 0;
}
```

```output for=heap.c
divisible by 64: 1
```

The alignment must be a power of two that the system supports. Choose a size that is a multiple of the alignment, so here 64, 128, 192 and so on. (The first version of C11 demanded this. Later versions allow other sizes as well, but not every library does.) You give the memory back with the normal `free`. On Windows, this function does not exist. The last section names the replacement.

```flow alt="Do you have an address and want to read a number of a certain type there? Does it come from a variable, an array or malloc of this type? Then read directly. If it comes from a row of bytes, copy with memcpy or put it together with shifts."
You want to read an `int` at the address `p` -> Has a real `int` been stored there, in a variable, an array of `int` or memory from `malloc`? -yes-> `*p` is fine [good]
Has a real `int` been stored there, in a variable, an array of `int` or memory from `malloc`? -no, only a row of bytes-> Copy it with `memcpy`, or put it together with shifts
```

::: in-firmware The hard fault after the update
A device receives messages by radio. The program reads the length from the message with `*(uint16_t *)(message + 2)`. `message` begins at an even address, so this one is even, too, and everything works for years. Then the message gets one more byte at the beginning. The programmer changes the line to `message + 3`. Now the number lies at an odd address, and the processor, a small Cortex-M0, stops with a *hard fault*.

Larger processors of the same family, such as the Cortex-M4, can read a single number from an odd address. But they also have instructions that load two or more numbers at once, and these stop there as well. Which instruction is used, the compiler decides.

That is why one often reads in coding rules for firmware: never turn a pointer to bytes into a pointer to something larger.
:::

## Mistakes everyone makes [Core]

::: mistake Silencing the warning with a cast
```c file=silence.c broken
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[] = "xABCD";
    void *p = line + 1;
    int *n = p;

    printf("%d\n", *n == 0x44434241);
    return 0;
}
```

```output for=silence.c
1
```

```output for=silence.c tool=sanitizer match="misaligned address" lines=1-1
silence.c:10:20: runtime error: load of misaligned address 0x6f46e54f0021 for type 'int', which requires 4 byte alignment
[...]
```

GCC has a warning for a cast from bytes to `int *` at a wrong address, `-Wcast-align=strict`. Here, somebody has got rid of it with a detour.

**What you see:** it "works", and there is no warning. (Whether the sanitizer reports something depends on where `line` happens to lie.)

**Why:** through the `void *`, the compiler no longer sees that bytes are being turned into an `int`.

**Fixed:** `int n; memcpy(&n, line + 1, sizeof n);`

**How to avoid it:** compile with `-Wcast-align=strict`, and do not work around the warning. Against the detour through `void *`, only attention helps, and the sanitizer.
:::

::: mistake Aligning only the beginning
You request a buffer with `aligned_alloc(16, 160)` and divide it into parts yourself: the first one with 10 bytes, and behind it an `int`.

**What you see:** the `int` lies at address + 10, so it is wrong again.

**Why:** the alignment of the buffer says something about its *beginning*, and nothing about the places in it.

**Fixed:** round up each place. If `place` is the first free place and `a` the alignment, take `(place + a - 1) / a * a`. The division drops the remainder. For the place 10 and the alignment 4: 10 + 3 is 13, 13 / 4 is 3, and 3 * 4 is 12. So the `int` goes to place 12.

**How to avoid it:** whoever divides memory by hand must take care of the alignment for each piece. The arena from [How a heap works](07-06-how-a-heap-works.md) did that by rounding everything up to 16.
:::

Some shorter ones:

- **`alignas(3)`.** Only powers of two are allowed.
- **`alignas(1) int n;`.** One can only demand more, and never less than the type needs.
- **`realloc` with memory from `aligned_alloc`.** It is allowed, but the new piece has only the normal alignment.
- **"It works on my PC."** A PC hides most mistakes with alignment. On another processor, the same program can stop.

::: wondering
**How do I see whether an address fits?** Turn it into a `uintptr_t`, and look at the remainder: `(uintptr_t)p % 4 == 0`.

**Why are the sizes of types always multiples of their alignment?** So that arrays work. If an element with alignment 4 had the size 5, the second one would already lie wrong.

**Does this also apply to structures?** Yes, and there it has a visible consequence: the compiler leaves *gaps* between the members. This is an important topic of [Part 8](08-06-struct-layout.md).
:::

::: tip One function per number format
Write small functions such as `read_u16`, `read_u32` and `write_u32`, and use only these for data from outside. Then the alignment and the order of the bytes are taken care of in *one* place. You will need them again and again, for files, networks and sensors.
:::

::: bug-story The PC that was no longer patient
"On a PC, it works nevertheless, only a little slower." The developers of the database MariaDB thought so, too. In their program, there were loops that wrote 16-bit numbers one after the other, beginning at an odd address. For years, that did no harm.

In 2013, they compiled it with a newer GCC, and the program crashed. The compiler had learned to combine simple loops: in place of eight numbers one after the other, it wrote all eight at one stroke, with an instruction for 16 bytes. And *this* instruction demands an address that is divisible by 16, also on a PC. Normally, a compiler can prepare for that: it lets the loop write single numbers first, until it comes to such an address, and only then uses the large instruction. From an even address, one always gets there in steps of 2. From an odd one, *never*. The compiler had relied on the rule being kept, and the large instruction was used at a wrong address.

They reported it to the developers of GCC as a bug. The answer was: this is not a bug. The rule had been broken all the time. It had only not been noticed.
:::

## Rounding with bit masks [Deeper]

Since alignments are always powers of two, one can round up with bit operations, without any division:

```c file=round.c
#include <stdint.h>
#include <stdio.h>

/* a must be a power of two. */
uintptr_t round_up(uintptr_t n, uintptr_t a)
{
    return (n + a - 1) & ~(a - 1);
}

int main(void)
{
    for (uintptr_t n = 14; n <= 18; n++) {
        printf("%ju -> %ju\n", (uintmax_t)n, (uintmax_t)round_up(n, 16));
    }
    return 0;
}
```

```output for=round.c
14 -> 16
15 -> 16
16 -> 16
17 -> 32
18 -> 32
```

For `a` = 16, `a - 1` is `1111` in binary. `~(a - 1)` therefore has zeros in the last four places, and the `&` [clears](04-12-bitwise-basics.md) them. What remains is divisible by 16. Without the addition, the number would be rounded *down*. By adding 15 first, one gets the next multiple of 16 above it. (And 16 itself stays 16.) You will meet this line in almost every program that manages memory. In the same way, `((uintptr_t)p & (a - 1)) == 0` asks whether the address `p` is aligned.

## The exact rules [Expert]

- Already the *conversion* `(int *)p` is undefined if the address is not suitably aligned, even if nobody uses the star.
- The example at the beginning breaks a second rule as well: an array of `unsigned char` must not be read as an `int` (*strict aliasing*). `memcpy` solves both problems.
- `_Alignof` and `_Alignas` are in C since C11. In C23, `alignof` and `alignas` are keywords, and `stdalign.h` is empty.
- An alignment above that of `max_align_t` is called *extended*. Whether it is supported is implementation-defined. GCC supports it for static variables, for local ones and for `aligned_alloc`.
- `aligned_alloc` is not available on Windows. There, it is called `_aligned_malloc`, and needs `_aligned_free`. On older Unix systems, there is `posix_memalign`.
- GCC has an addition, `__attribute__((packed))`, with which one can give data the alignment 1. It comes in [Struct layout](08-06-struct-layout.md).
- `long double` has the alignment 16 on 64-bit PCs. On 32-bit x86 Linux, `double` in a structure has only the alignment 4. So these numbers belong to the system, and not to the type.

## Exercises [Core]

Save your answers in `my-work/07-07/`, and check them from there with
`python3 ../../tools/try.py 07-07 1`.

::: exercise 1 Predict, then change
Which of these addresses are suitable for an `int` with the alignment 4, and which for a `double` with 8?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    const unsigned int addresses[] = {1000, 1002, 1004, 1008};

    for (int i = 0; i < 4; i++) {
        printf("%u: int %d, double %d\n", addresses[i],
               addresses[i] % 4 == 0, addresses[i] % 8 == 0);
    }
    return 0;
}
```

```output for=ex1-start.c predict
1000: int 1, double 1
1002: int 0, double 0
1004: int 1, double 0
1008: int 1, double 1
```

Save it as `ex1.c`, and change the four addresses, so that the pairs `1 0`, `0 0`, `1 1` and `1 0` come out, in this order. All four must lie between 2000 and 2012, each one must be larger than the one before, and the second one must be odd and as small as possible.

::: hint
Divisible by 8 always means divisible by 4 as well. Divisible by 4 but not by 8 are 2004 and 2012.
:::

::: hint
2000 and 2008 are divisible by 8.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    const unsigned int addresses[] = {2004, 2005, 2008, 2012};

    for (int i = 0; i < 4; i++) {
        printf("%u: int %d, double %d\n", addresses[i],
               addresses[i] % 4 == 0, addresses[i] % 8 == 0);
    }
    return 0;
}
```

```output for=ex1.c
2004: int 1, double 0
2005: int 0, double 0
2008: int 1, double 1
2012: int 1, double 0
```

:::
:::

::: exercise 2 Complete the reading of the message
A message consists of: 1 byte type, 2 bytes length, 4 bytes serial number. The lowest byte always comes first. Complete `read_u16` and `read_u32`, and use them in `main`. The program should print `type 3, length 258, serial 1000000`. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdint.h>
#include <stdio.h>

uint16_t read_u16(const uint8_t *p)
{
    return 0;
}

uint32_t read_u32(const uint8_t *p)
{
    return 0;
}

int main(void)
{
    const uint8_t message[7] = {3, 0x02, 0x01, 0x40, 0x42, 0x0F, 0x00};

    printf("type %u, length %u, serial %u\n", (unsigned int)message[0], 0U, 0U);
    return 0;
}
```

::: hint
At which place in the message does the length begin, and at which the serial number?
:::

::: hint
`(uint16_t)(p[0] | p[1] << 8)`. For the large one, convert each byte to `uint32_t` before you shift it.
:::

::: solution
```c file=ex2.c
#include <stdint.h>
#include <stdio.h>

uint16_t read_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

uint32_t read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8
           | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

int main(void)
{
    const uint8_t message[7] = {3, 0x02, 0x01, 0x40, 0x42, 0x0F, 0x00};

    printf("type %u, length %u, serial %u\n", (unsigned int)message[0],
           (unsigned int)read_u16(message + 1), (unsigned int)read_u32(message + 3));
    return 0;
}
```

```output for=ex2.c
type 3, length 258, serial 1000000
```
:::
:::

::: exercise 3 Repair the measurement
Three measurements of the type `float` have been written into a row of bytes, directly behind the 5 characters `temp:`. The program should print `temp: 20.1 21.0 19.5`. It has three mistakes. Save it as `ex3.c`, and compile it with the sanitizers.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <string.h>

int main(void)
{
    const float values[3] = {20.1F, 21.0F, 19.5F};
    unsigned char packet[32] = {0};

    memcpy(packet, "temp:", 5);
    memcpy(packet + 5, values, 3);

    float *back = (float *)(packet + 5);

    printf("%s", (char *)packet);
    for (int i = 0; i < 3; i++) {
        printf(" %.1f", back[i]);
    }
    printf("\n");
    return 0;
}
```

::: hint
How many bytes are 3 `float`s? And does the text in the packet have an end mark?
:::

::: hint
For the text, use `%.5s`. It prints at most 5 characters, and then it needs no end mark. For the numbers, copy them *back* into a real array of `float`.
:::

::: solution
```c file=ex3.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    const float values[3] = {20.1F, 21.0F, 19.5F};
    unsigned char packet[32] = {0};
    float back[3] = {0.0F};

    memcpy(packet, "temp:", 5);
    memcpy(packet + 5, values, sizeof values);

    memcpy(back, packet + 5, sizeof back);

    printf("%.5s", (char *)packet);
    for (int i = 0; i < 3; i++) {
        printf(" %.1f", back[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
temp: 20.1 21.0 19.5
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with a function `size_t place_for(size_t *used, size_t size, size_t alignment)`. Imagine a buffer that begins at a suitable address. You do not need to create it, only to calculate. A *place* is a number of bytes, counted from its beginning, and `*used` says how many bytes are already in use. The function hands back the next suitable place for something with this size and alignment, and makes `*used` larger accordingly. With it, place the following things one after the other: a `char`, a `double`, another `char`, an `int`, a `short`. Print each place, and at the end how many bytes are used, and how many of them are gaps:

```
char   at 0
double at 8
char   at 16
int    at 20
short  at 24
26 bytes used, 10 of them gaps
```

Then answer in your head: in which order would there be the smallest gaps?

::: hint
First round `*used` up to a multiple of the alignment. This is the place. Then add the size.
:::

::: hint
The gaps are the used bytes minus the sum of all sizes. The sum is 1 + 8 + 1 + 4 + 2 = 16, and 26 - 16 = 10.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

size_t place_for(size_t *used, size_t size, size_t alignment)
{
    size_t place = (*used + alignment - 1) / alignment * alignment;

    *used = place + size;
    return place;
}

int main(void)
{
    const char *names[] = {"char", "double", "char", "int", "short"};
    const size_t sizes[] = {1, 8, 1, 4, 2};
    size_t used = 0;
    size_t sum = 0;

    for (int i = 0; i < 5; i++) {
        /* for these types, the alignment is equal to the size */
        printf("%-6s at %zu\n", names[i], place_for(&used, sizes[i], sizes[i]));
        sum += sizes[i];
    }
    printf("%zu bytes used, %zu of them gaps\n", used, used - sum);
    return 0;
}
```

```output for=ex4.c
char   at 0
double at 8
char   at 16
int    at 20
short  at 24
26 bytes used, 10 of them gaps
```

From the largest to the smallest (`double`, `int`, `short`, `char`, `char`), there would be no gap at all: 16 bytes. The compiler works in the same way with structures, but it must not change your order. So this knowledge will save you memory in [Struct layout](08-06-struct-layout.md).
:::
:::

::: challenge 5 Your own aligned_alloc
Write `void *my_aligned_alloc(size_t alignment, size_t size)` and `void my_aligned_free(void *p)`, only with `malloc` and `free`. `alignment` is a power of two and at least 8, the alignment of a pointer. (You will store one there.) If `malloc` fails, the function hands back `NULL`, too.

The idea: request more than necessary, and look for the next suitable address in it. But `free` needs the *original* address later. So store it directly in front of the address that you hand back.

Test it with the alignments 16, 64, 256 and 4096, five times each, with a size of 100. Check with `assert` that the address is right, and fill the 100 bytes completely. Check with the sanitizers and Valgrind that nothing is written outside and nothing is lost. At the end, print `20 pieces, all aligned.`

::: hint
You need `size + alignment - 1` bytes, so that there is always a suitable place, plus `sizeof(void *)` for the original address.
:::

::: hint
Let `unsigned char *raw` be the address from `malloc`. Three steps: calculate `(uintptr_t)raw + sizeof(void *)` and round it up. Subtract `(uintptr_t)raw` from it. This is the distance from the beginning. Your result is `raw + distance`, because a pointer should always be formed from the piece to which it belongs. (See [Where an address comes from](06-09-void-pointers.md).) Store the address with `memcpy`.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* alignment: a power of two, at least 8. Free with my_aligned_free. */
void *my_aligned_alloc(size_t alignment, size_t size)
{
    size_t extra = alignment - 1 + sizeof(void *);

    if (size > SIZE_MAX - extra) {
        return NULL;
    }

    unsigned char *raw = malloc(size + extra);

    if (raw == NULL) {
        return NULL;
    }

    uintptr_t first = (uintptr_t)raw + sizeof(void *);
    uintptr_t aligned = (first + alignment - 1) & ~((uintptr_t)alignment - 1);
    unsigned char *result = raw + (aligned - (uintptr_t)raw);

    memcpy(result - sizeof(void *), &raw, sizeof(void *));
    return result;
}

void my_aligned_free(void *p)
{
    unsigned char *raw = NULL;

    if (p == NULL) {
        return;
    }
    memcpy(&raw, (unsigned char *)p - sizeof(void *), sizeof raw);
    free(raw);
}

int main(void)
{
    const size_t alignments[] = {16, 64, 256, 4096};
    int pieces = 0;

    for (int k = 0; k < 4; k++) {
        for (int i = 0; i < 5; i++) {
            unsigned char *p = my_aligned_alloc(alignments[k], 100);

            if (p == NULL) {
                return 1;
            }
            assert((uintptr_t)p % alignments[k] == 0);
            memset(p, i, 100);
            assert(p[0] == i && p[99] == i);
            my_aligned_free(p);
            pieces++;
        }
    }
    printf("%d pieces, all aligned.\n", pieces);
    return 0;
}
```

```output for=ex5.c
20 pieces, all aligned.
```
:::
:::

## Quiz [Core]

```quiz
Q: What does it mean that a type has the alignment 4?
- [ ] It is 4 bytes large :: Often, that is the case, too, but it is a different property.
- [x] Its objects may lie only at addresses that are divisible by 4 :: Yes.
- [ ] There can be only 4 of them :: The number has nothing to do with it.
why: Alignment is about the address, and size about the length.

Q: A program reads an `int` at an odd address. What can you expect?
- [ ] That it always crashes :: On a PC, it mostly works. That is why the mistake survives there.
- [ ] That it always works, only slower :: This holds for some processors, and not for all of them.
- [x] Nothing, because the behaviour is undefined :: Yes. It depends on the processor and the compiler.
why: On the PC, one does not notice it. On the chip, the device stands still.

Q: Which address does `malloc` hand back on a 64-bit PC?
- [x] One that is divisible by 16, and so is suitable for all normal types :: Yes, for `max_align_t`.
- [ ] One that is suitable for the type of the pointer on the left :: `malloc` does not see this pointer.
- [ ] Any address :: Then one could not store a `double` there safely.
why: It does not know the type, so it takes the strictest one.

Q: You have a row of bytes from a network. How do you get a 32-bit number out of it?
- [ ] `*(uint32_t *)p` :: The address may be wrong for it, and the order of the bytes, too.
- [x] With shifts, byte by byte :: Yes. This is right on every processor.
- [ ] `atoi((char *)p)` :: This reads digits from a text. Here, they are raw bytes.
why: Bytes may lie anywhere, and the shifts determine their order.
```

## Summary [Core]

::: summary
- Each type has an alignment: its address must be divisible by it.
- The compiler and `malloc` take care of it. You break it only with casts from bytes to larger types.
- Read numbers from rows of bytes with `memcpy` or with shifts.
- `alignof(type)` asks, `alignas(n)` demands more, and `aligned_alloc(n, size)` does it on the heap.
- Compile with `-Wcast-align=strict`, and test with the sanitizer `undefined`.

| To do this | Write this |
|---|---|
| is it aligned? | `(uintptr_t)p % 8 == 0` |
| round up | `(n + a - 1) / a * a` |
| 32 bits out of bytes | `p[0] \| p[1] << 8 \| ...`, with `uint32_t` casts |
| buffer for special hardware | `alignas(64) uint8_t buffer[512];` |
| the same on the heap | `aligned_alloc(64, 512)` |
:::

"The processor fetches memory in groups": that was only half of the truth. Between it and the memory, there are several more stations, and the addresses that you see are not even the real ones. In the last chapter of this part, you look at the way of a single number, from the memory chip into the processor.
