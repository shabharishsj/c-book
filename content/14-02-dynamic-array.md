# Dynamic array

You append one million numbers to a list, one after the other. The list lies in an array on the heap. When it is full, you fetch a larger one, copy everything over, and free the old one. How much larger should the new one be? Here are three suggestions:

- **A**: ten places more each time.
- **B**: a thousand places more each time.
- **C**: twice as many as before.

How many numbers are copied altogether, until all million are in the list? Make a guess for each one. Is B a hundred times better than A? Is C the best, and by how much?

This program does not store anything. It only counts:

```c file=rules.c flags="-Wshadow -Wconversion"
#include <stdio.h>

enum { TOTAL = 1000000 };

/* new capacity = old * factor / 10 + extra, so the factor 10 means "times 1" */
static void simulate(const char *name, long long factor, long long extra)
{
    long long capacity = 10;
    long long copied = 0;
    int moves = 0;

    for (long long count = 0; count < TOTAL; count++) {
        if (count == capacity) {
            capacity = capacity * factor / 10 + extra;
            copied += count;
            moves++;
        }
    }
    printf("%-12s %6d moves, %14lld copied, %7lld places empty\n",
           name, moves, copied, capacity - TOTAL);
}

int main(void)
{
    simulate("A: + 10", 10, 10);
    simulate("B: + 1000", 10, 1000);
    simulate("C: * 2", 20, 0);
    simulate("D: * 1.5", 15, 0);
    return 0;
}
```

```output for=rules.c
A: + 10       99999 moves,    49999500000 copied,       0 places empty
B: + 1000      1000 moves,      499510000 copied,      10 places empty
C: * 2           17 moves,        1310710 copied,  310720 places empty
D: * 1.5         29 moves,        2430972 copied,  215487 places empty
```

With A, 50 *billion* numbers are copied, in order to store one million. B is a hundred times better, and still copies 500 numbers for each one that is stored. C copies only a little more than one. (D is a fourth rule, with the factor 1.5. More about it soon.) What is behind it?

::: goals
- Explain why an array must grow by a *factor*
- Write a dynamic array as a module that can be used again and again
- Know what appending, inserting and removing cost
- Make one array for every type of element
:::

## Why a factor? [Core]

Let us look at A. The array moves after 10, 20, 30, 40 ... elements, and each time, *everything* has to be copied: 10 + 20 + 30 + ... numbers. For a million, these are 100,000 moves with 500,000 numbers on average. So the work is O(n²). B does the same with larger steps. This is only a better constant factor.

Now C. The array moves after 10, 20, 40, 80 ... elements. How much is copied until 80 is reached? 10 + 20 + 40 = 70, so less than 80. This is always so: the sum of all earlier moves is smaller than the next size. And the last size was at most twice the number of elements. So altogether, there are fewer than two copies for each element that is stored. The work for a million elements is O(n), and for one element, on average, O(1).

```layers alt="Capacity 10, copied 10. Capacity 20, copied 20, 30 in total. Capacity 40, copied 40, 70 in total. Capacity 80: 70 copies for 80 places."
capacity | 10 | 20 | 40 | 80
copied when it is full | 10 | 20 | 40 | ...
copied in total | 10 | 30 | 70 | ...
```

But careful: a *single* append can be expensive. Nearly all of them cost one step, and one in a while costs a move of the whole array. If one spreads the cost of the few expensive ones over the many cheap ones, the result is constant. This is called **amortised** cost, and one says: appending is "amortised O(1)".

::: mental-model Moving house
You live in a room for 10 boxes. When it is full, you move to a flat for 20, then to one for 40. Each time, all boxes have to be carried. But after each move, you have peace for twice as long as before. If somebody moves for each ten new boxes, they carry boxes all their life.

**Where this breaks down:** when you move house, you take the key of the old flat back and tell everybody your new address. An array does not tell anybody. Whoever still has the old address stands in front of a strange door.
:::

### 2 or 1.5?

Every factor above 1 gives O(n). A larger factor means fewer moves, and more empty places. With 2, up to half of the array can be empty. With 1.5, it is up to a third, and there are more moves. Both are used in practice.

::: fun-fact Why some people do not like the 2
The C++ library of GCC doubles its arrays. Facebook published a C++ library with the name *folly*, and its array grows by 1.5, unless it is very small or very large. The authors explain why: they want the array to be able to use its own old memory again.

Suppose the heap lies in front of us like a long shelf. The array has 1 place, then 2, then 4, then 8, always behind the last one. The old pieces are freed, and together they form a gap at the beginning of the shelf. Now the array needs 16 places. The piece with 8 is still in use, because it has to be copied. So the gap has 1 + 2 + 4 = 7 places. That is not enough. And it never will be: with doubling, the gap always stays smaller than the next size. The array moves further and further along the shelf.

With 1.5, the sizes are for example 8, 12, 18, 27, 41, 62. When 62 places are needed, the piece with 41 is still in use, and the gap has 8 + 12 + 18 + 27 = 65. Now the new array fits into it. Whether this matters in practice depends on the heap. Real ones are not simple shelves, as you know from [How a heap works](07-06-how-a-heap-works.md). So measure before you change a 2 into a 1.5.
:::

## An array as a module [Core]

You have written a growing list several times. Now it becomes a proper building block, with everything that one needs from day to day:

```c file=array.h
#ifndef ARRAY_H
#define ARRAY_H

#include <stdbool.h>
#include <stddef.h>

/* A growing array of int. Begin with: struct array a = {0}; */
struct array {
    int *items;
    size_t count;               /* so many are in use */
    size_t capacity;            /* so many have room */
};

/* All functions that return bool: false if there is not enough memory,
   and then nothing has changed. */

/* Makes sure that there is room for this many. Never makes it smaller. */
bool array_reserve(struct array *a, size_t capacity);
/* Appends at the end. */
bool array_push(struct array *a, int value);
/* place may be 0 to count. With count, it appends. */
bool array_insert(struct array *a, size_t place, int value);

/* place must be below count */
void array_remove(struct array *a, size_t place);
void array_remove_fast(struct array *a, size_t place);

void array_free(struct array *a);

#endif
```

```c file=array.c part
#include "array.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { FIRST_CAPACITY = 8 };

bool array_reserve(struct array *a, size_t capacity)
{
    if (capacity <= a->capacity) {
        return true;
    }
    if (capacity > SIZE_MAX / sizeof *a->items) {
        return false;
    }

    int *items = realloc(a->items, capacity * sizeof *items);

    if (items == NULL) {
        return false;
    }
    a->items = items;
    a->capacity = capacity;
    return true;
}

/* Makes room for one more. */
static bool grow(struct array *a)
{
    if (a->count < a->capacity) {
        return true;
    }
    if (a->capacity > SIZE_MAX / 2) {
        return false;
    }
    return array_reserve(a, a->capacity == 0 ? FIRST_CAPACITY : a->capacity * 2);
}

bool array_push(struct array *a, int value)
{
    if (!grow(a)) {
        return false;
    }
    a->items[a->count] = value;
    a->count++;
    return true;
}

bool array_insert(struct array *a, size_t place, int value)
{
    assert(place <= a->count);
    if (!grow(a)) {
        return false;
    }
    memmove(&a->items[place + 1], &a->items[place],
            (a->count - place) * sizeof *a->items);
    a->items[place] = value;
    a->count++;
    return true;
}

void array_remove(struct array *a, size_t place)
{
    assert(place < a->count);
    a->count--;
    memmove(&a->items[place], &a->items[place + 1],
            (a->count - place) * sizeof *a->items);
}

void array_remove_fast(struct array *a, size_t place)
{
    assert(place < a->count);
    a->count--;
    a->items[place] = a->items[a->count];
}

void array_free(struct array *a)
{
    free(a->items);
    *a = (struct array){0};
}
```

```c file=use.c with="array.c" flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "array.h"

static void show(const struct array *a)
{
    for (size_t i = 0; i < a->count; i++) {
        printf("%d ", a->items[i]);
    }
    printf("(%zu of %zu)\n", a->count, a->capacity);
}

int main(void)
{
    struct array a = {0};

    for (int i = 1; i <= 9; i++) {
        if (!array_push(&a, i * 10)) {
            return 1;
        }
    }
    show(&a);
    if (!array_insert(&a, 2, 25)) {
        return 1;
    }
    show(&a);
    array_remove(&a, 0);
    show(&a);
    array_remove_fast(&a, 0);
    show(&a);
    array_free(&a);
    return 0;
}
```

```output for=use.c
10 20 30 40 50 60 70 80 90 (9 of 16)
10 20 25 30 40 50 60 70 80 90 (10 of 16)
20 25 30 40 50 60 70 80 90 (9 of 16)
90 25 30 40 50 60 70 80 (8 of 16)
```

Follow the four lines. After nine numbers, the capacity is 16, because 8 was not enough. In the second line, the 25 stands at place 2, and everything behind it has moved to the right. Then the first one is removed, and all the others move to the left. In the last line, `array_remove_fast` has removed the 20. But look at the beginning: the *last* number, 90, now stands in its place.

Three details in the code:

- **`realloc` with a new pointer.** If there is no memory, the old array is still there, and `a` has not changed. You know the trap from [Growing memory safely](07-03-growing-memory-safely.md).
- **`memmove`, and not `memcpy`.** Source and target overlap.
- **An empty array is `{0}`.** `realloc(NULL, n)` is like `malloc(n)`, so the beginning needs no function of its own.

## What does what cost? [Core]

| Operation | Class | Why |
|---|---|---|
| read or write `items[i]` | O(1) | calculate the address, done |
| append at the end | amortised O(1) | rarely a move |
| remove the last one | O(1) | `count--` |
| insert or remove at the front or in the middle | O(n) | everything behind it must move |
| remove, if the order does not matter | O(1) | the last one jumps into the gap |
| search for a value | O(n) | look at each one. O(log n) if it is sorted |

The last-but-one line is worth remembering. Very often, the order of the elements has no meaning at all: open connections, balls in a game, active alarms. Then `array_remove_fast` saves all the moving.

But O(n) for inserting does not mean "slow". Moving memory is one of the things that a processor does best. For a few thousand `int`, `memmove` needs less than a microsecond. So a dynamic array is the right choice much more often than one thinks. **If you do not know which way of storing to take, begin with an array.**

```quiz
Q: A game has 5000 particles in an array. In each picture, about 100 of them disappear. The order does not matter. How do you remove them?
- [ ] with `array_remove`, because it keeps the order :: Nobody needs the order, and up to 5000 elements are moved for each one.
- [x] with `array_remove_fast` :: Yes. One assignment for each.
- [ ] with a new array in each picture :: This works, but it copies all 5000 and needs new memory.
why: Keeping the order costs O(n) for each removal. If nobody needs it, do not pay for it.
```

### Removing many at once

If you go through the array and remove some elements in the same loop, two things can go wrong. `array_remove` in a loop is O(n²). And after each removal, another element stands at the current place, so `i++` skips it. (With `array_remove_fast`, this happens as well: it is the former last one.) The better way needs one pass and two places, one for reading and one for writing:

```c file=filter.c with="array.c" flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "array.h"

/* Keeps only the numbers from low to high, in their order. */
static void keep_between(struct array *a, int low, int high)
{
    size_t write = 0;

    for (size_t read = 0; read < a->count; read++) {
        int value = a->items[read];

        if (value >= low && value <= high) {
            a->items[write] = value;
            write++;
        }
    }
    a->count = write;
}

int main(void)
{
    const int readings[] = {21, 20, 85, 22, -40, 19, 20};
    struct array a = {0};

    for (size_t i = 0; i < sizeof readings / sizeof readings[0]; i++) {
        if (!array_push(&a, readings[i])) {
            return 1;
        }
    }
    keep_between(&a, 0, 40);
    for (size_t i = 0; i < a.count; i++) {
        printf("%d ", a.items[i]);
    }
    printf("\n");
    array_free(&a);
    return 0;
}
```

```output for=filter.c
21 20 22 19 20
```

`write` never overtakes `read`, so nothing is overwritten that is still needed.

## One array for every type [Core]

Our module stores `int`. For `double`, for `struct reading` and for texts, we would have to write it again each time. As with `qsort`, there is a way for all types: the array knows only *how many bytes* an element has, and hands out addresses.

```c file=vector.h
#ifndef VECTOR_H
#define VECTOR_H

#include <stdbool.h>
#include <stddef.h>

/* A growing array of elements with a fixed size. */
struct vector {
    unsigned char *bytes;
    size_t item_size;
    size_t count;
    size_t capacity;
};

struct vector vector_new(size_t item_size);
bool vector_push(struct vector *v, const void *item);   /* copies item_size bytes */
void *vector_at(const struct vector *v, size_t place);  /* valid until the next push */
void vector_free(struct vector *v);

#endif
```

```c file=vector.c part
#include "vector.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct vector vector_new(size_t item_size)
{
    assert(item_size > 0);
    return (struct vector){.item_size = item_size};
}

bool vector_push(struct vector *v, const void *item)
{
    if (v->count == v->capacity) {
        size_t capacity = v->capacity == 0 ? 8 : v->capacity * 2;

        if (v->capacity > SIZE_MAX / 2 || capacity > SIZE_MAX / v->item_size) {
            return false;
        }

        unsigned char *bytes = realloc(v->bytes, capacity * v->item_size);

        if (bytes == NULL) {
            return false;
        }
        v->bytes = bytes;
        v->capacity = capacity;
    }
    memcpy(v->bytes + v->count * v->item_size, item, v->item_size);
    v->count++;
    return true;
}

void *vector_at(const struct vector *v, size_t place)
{
    assert(place < v->count);
    return v->bytes + place * v->item_size;
}

void vector_free(struct vector *v)
{
    free(v->bytes);
    *v = (struct vector){.item_size = v->item_size};
}
```

```c file=use-vector.c with="vector.c" flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "vector.h"

struct reading {
    int sensor;
    double value;
};

int main(void)
{
    struct vector readings = vector_new(sizeof(struct reading));

    for (int i = 0; i < 20; i++) {
        struct reading r = {.sensor = i % 4, .value = 20.0 + i / 10.0};

        if (!vector_push(&readings, &r)) {
            return 1;
        }
    }

    const struct reading *last = vector_at(&readings, readings.count - 1);

    printf("%zu readings, the last: sensor %d, %.1f\n",
           readings.count, last->sensor, last->value);
    vector_free(&readings);
    return 0;
}
```

```output for=use-vector.c
20 readings, the last: sensor 3, 21.9
```

`place * item_size` is what the compiler otherwise does for you when you write `items[place]`. The memory from `realloc` is aligned for every type, so the address is right for a `struct reading`, too.

The price: the compiler cannot help any more. If you push a `double` into a vector of `int`, 4 of its 8 bytes are copied, and there is no message. That is the general disadvantage of `void *`. In the [Deeper] section, there is a way with macros that keeps the check.

::: in-firmware Fixed size, the same functions
On a small chip, an array should not grow: there is often no heap, and doubling needs the old and the new piece at the same time. But the *interface* is just as useful there. Take `struct array` with `int items[64]` in place of the pointer. `array_push` returns `false` if it is full. Then the caller has to decide what happens, exactly as when there is no memory on a PC. So the rest of the program stays the same.
:::

## Mistakes everyone makes [Core]

::: mistake Keeping an address across a push
```c file=old-address.c with="array.c" broken
#include <stdio.h>
#include "array.h"

int main(void)
{
    struct array a = {0};

    for (int i = 0; i < 8; i++) {
        if (!array_push(&a, i)) {
            return 1;
        }
    }

    int *first = &a.items[0];           /* BROKEN - do not copy */

    if (!array_push(&a, 8)) {
        return 1;
    }
    *first = 100;
    printf("%d\n", a.items[0]);
    array_free(&a);
    return 0;
}
```

```output for=old-address.c tool=sanitizer match="heap-use-after-free" lines=2-3
[...]
==843==ERROR: AddressSanitizer: heap-use-after-free on address 0x6e4dfe5e0040 at pc 0x59c0f19a85fc bp 0x7ffdea735230 sp 0x7ffdea735220
WRITE of size 4 at 0x6e4dfe5e0040 thread T0
[...]
```

**What you see:** without the sanitizer, often nothing. The program prints 0, or 100 if `realloc` happened to find room behind the old piece, or it crashes much later.

**Why:** the array was full. The push moved it to another place, and freed the old one. `first` still points there.

**The fixed version:** remember the *index*, `size_t first = 0;`, and write `a.items[first]`.

**How to avoid it:** after each function that can make the array larger, all addresses into it are invalid. Write that into the header, as in `vector.h`.
:::

::: mistake Growing by a fixed number
```c
a->capacity += 100;             /* BROKEN for many elements */
```

**What you see:** all tests are fast. With a million elements, there are 10,000 moves, and about 5 billion copies in place of one million.

**Why:** O(n²), as with rule A.

**How to avoid it:** always multiply. And if you know in advance how many there will be, call `array_reserve` once. Then there is not a single move.
:::

Some shorter ones:

- **`count` and `capacity` mixed up.** Loops go to `count`. The places behind it contain nothing sensible.
- **Copying the structure.** `struct array b = a;` copies only the pointer. Then two of them believe that the same memory is theirs, and it is freed twice.
- **Never becoming smaller.** An array that once had a million elements keeps the memory. If this matters, one needs a further function that calls `realloc` with a smaller size. But it must not do that too early (exercise 5).

::: wondering
**Why does the array begin with 8, and not with 1?** With 1, 2, 4, there would be three moves for the first few elements. Small arrays are frequent, and a few empty places do not matter.

**Is the module allowed to show its members?** One can hide them, as in [Hiding the details](08-08-hiding-the-details.md). But an array is used everywhere, and `a.items[i]` is short and fast. Many projects leave this one structure open on purpose.

**When is an array the wrong choice?** If elements must be removed at the front all the time, if other parts of the program must keep addresses of elements, or if you have to find things by a name. For each of these, there is a chapter in this part.
:::

## Arrays with types, by macro [Deeper]

A macro can write the module for each type anew. The compiler then sees ordinary functions with the right type:

```c file=typed.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define DEFINE_ARRAY(name, type)                                        \
    struct name {                                                       \
        type *items;                                                    \
        size_t count;                                                   \
        size_t capacity;                                                \
    };                                                                  \
    static bool name##_push(struct name *a, type value)                 \
    {                                                                   \
        if (a->count == a->capacity) {                                  \
            size_t capacity = a->capacity == 0 ? 8 : a->capacity * 2;   \
                                                                        \
            if (capacity > SIZE_MAX / sizeof(type)) {                   \
                return false;                                           \
            }                                                           \
                                                                        \
            type *items = realloc(a->items, capacity * sizeof(type));   \
                                                                        \
            if (items == NULL) {                                        \
                return false;                                           \
            }                                                           \
            a->items = items;                                           \
            a->capacity = capacity;                                     \
        }                                                               \
        a->items[a->count] = value;                                     \
        a->count++;                                                     \
        return true;                                                    \
    }

DEFINE_ARRAY(prices, double)
DEFINE_ARRAY(names, const char *)

int main(void)
{
    struct prices p = {0};
    struct names n = {0};

    if (!prices_push(&p, 9.99) || !prices_push(&p, 4.5) || !names_push(&n, "tea")) {
        return 1;
    }
    printf("%s %.2f %.2f\n", n.items[0], p.items[0], p.items[1]);
    free(p.items);
    free(n.items);
    return 0;
}
```

```output for=typed.c
tea 9.99 4.50
```

`name##_push` becomes `prices_push` and `names_push`. Now `prices_push(&p, "tea")` is an error at compile time. The disadvantages are those of all large macros: messages are hard to read, a debugger does not see the single lines, and each type makes the program a little larger. C++ has something of its own for this purpose. There, the compiler writes the functions for each type.

## The exact rules [Expert]

- `capacity * 2` wraps around near `SIZE_MAX`. And with the factor 1.5, `capacity * 3 / 2` stays at 1 for the capacity 1, so begin with more. In practice, `realloc` fails much earlier. But the check costs nothing.
- After `realloc`, the old pointer value itself is indeterminate, even if the new one is equal. Strictly speaking, comparing the two is already undefined behaviour.
- `realloc` with a large piece often need not copy at all: the operating system can move the pages by changing the table of virtual memory (`mremap` on Linux). So the measured cost of growing is lower than the counted one.
- Amortised O(1) is a statement about a *sequence* of operations, and not about chance. It holds in the worst case, too. "On average O(1)" is something else: a statement about typical data.

## Exercises [Core]

Save your answers in `my-work/14-02/`, and check them from there with
`python3 ../../tools/try.py 14-02 1`.

::: exercise 1 Predict, then reserve
What does this program print? An array begins with 4 places and doubles.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int capacity = 4;
    int moves = 0;
    int copied = 0;

    for (int count = 0; count < 20; count++) {
        if (count == capacity) {
            copied += count;
            capacity *= 2;
            moves++;
        }
    }
    printf("%d moves, %d copied, capacity %d\n", moves, copied, capacity);
    return 0;
}
```

```output for=ex1-start.c predict
3 moves, 28 copied, capacity 32
```

Now the factor should be 4 in place of 2. Which two numbers become smaller, and which one larger? Change it, and check your guess. Save it as `ex1.c`.

::: hint
Write down the capacities: 4, 8, 16, ... At which numbers of elements is there a move?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

int main(void)
{
    int capacity = 4;
    int moves = 0;
    int copied = 0;

    for (int count = 0; count < 20; count++) {
        if (count == capacity) {
            copied += count;
            capacity *= 4;
            moves++;
        }
    }
    printf("%d moves, %d copied, capacity %d\n", moves, copied, capacity);
    return 0;
}
```

```output for=ex1.c
2 moves, 20 copied, capacity 64
```

In the first program, there are moves at 4, 8 and 16, so 28 copies. With the factor 4, there are fewer moves and copies. But 44 of 64 places are empty in the end. That is the exchange: time for memory.
:::
:::

::: exercise 2 Complete pop and fits
Complete the two functions. `pop` takes the last element out, writes it to `*value`, and returns `true`. If the array is empty, it returns `false` and changes nothing. The array has a fixed size of 8 here, as on a chip. `fits` says whether there is room for `n` more elements. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

struct array {
    int items[8];
    size_t count;
};

static bool pop(struct array *a, int *value)
{
    /* your code here */
    (void)a;
    (void)value;
    return false;
}

static bool fits(const struct array *a, size_t n)
{
    /* your code here. Careful: n may be very large. */
    (void)a;
    (void)n;
    return false;
}

int main(void)
{
    struct array a = {.items = {5, 6, 7}, .count = 3};
    int value = 0;

    printf("%d %d %d\n", fits(&a, 5), fits(&a, 6), fits(&a, (size_t)-1));
    while (pop(&a, &value)) {
        printf("%d ", value);
    }
    printf("\n%d\n", fits(&a, 8));
    return 0;
}
```

It should print `1 0 0`, then `7 6 5 `, then `1`.

::: hint
`count + n <= 8` can wrap around if `n` is very large. Write the question in another way, as in [Integer types and limits](04-06-integer-types-and-limits.md).
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

struct array {
    int items[8];
    size_t count;
};

static bool pop(struct array *a, int *value)
{
    if (a->count == 0) {
        return false;
    }
    a->count--;
    *value = a->items[a->count];
    return true;
}

static bool fits(const struct array *a, size_t n)
{
    return n <= sizeof a->items / sizeof a->items[0] - a->count;
}

int main(void)
{
    struct array a = {.items = {5, 6, 7}, .count = 3};
    int value = 0;

    printf("%d %d %d\n", fits(&a, 5), fits(&a, 6), fits(&a, (size_t)-1));
    while (pop(&a, &value)) {
        printf("%d ", value);
    }
    printf("\n%d\n", fits(&a, 8));
    return 0;
}
```

```output for=ex2.c
1 0 0
7 6 5
1
```

The number of free places can never be negative, so this subtraction is safe.
:::
:::

::: exercise 3 The loop that forgets one
This program should remove all negative numbers. But one of them remains. Repair `remove_negative` so that it is right, keeps the order, *and* needs only one pass. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

static int remove_negative(int *numbers, int count)
{
    for (int i = 0; i < count; i++) {
        if (numbers[i] < 0) {
            for (int k = i; k < count - 1; k++) {
                numbers[k] = numbers[k + 1];
            }
            count--;
        }
    }
    return count;
}

int main(void)
{
    int numbers[] = {4, -1, -2, 7, -3, 9};
    int count = remove_negative(numbers, 6);

    for (int i = 0; i < count; i++) {
        printf("%d ", numbers[i]);
    }
    printf("\n");
    return 0;
}
```

It should print `4 7 9 `.

::: hint
After removing the -1, the -2 stands at its place. What does `i++` do then?
:::

::: hint
Two places: one for reading and one for writing.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static int remove_negative(int *numbers, int count)
{
    int write = 0;

    for (int read = 0; read < count; read++) {
        if (numbers[read] >= 0) {
            numbers[write] = numbers[read];
            write++;
        }
    }
    return write;
}

int main(void)
{
    int numbers[] = {4, -1, -2, 7, -3, 9};
    int count = remove_negative(numbers, 6);

    for (int i = 0; i < count; i++) {
        printf("%d ", numbers[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
4 7 9
```

The mistake shows only if two negative numbers stand next to each other. A test with `{4, -1, 7}` would have passed.
:::
:::

::: exercise 4 From an empty file
Write a list of tasks. `ex4.c` keeps texts in a growing array of `char *`, each one in memory of its own. It reads commands until the end of the input:

| Command | Does |
|---|---|
| `add TEXT` | appends the task |
| `first TEXT` | puts the task at the beginning |
| `done N` | removes the task with the number N, counted from 1. The others keep their order. Without such a task: `no task N` |
| `list` | prints all tasks with their numbers, or `nothing to do` |

Lines have at most 98 characters. For the input

```
add buy bread
add call Ana
first wake up
list
done 2
done 7
list
```

it prints

```
1. wake up
2. buy bread
3. call Ana
no task 7
1. wake up
2. call Ana
```

At the end, all memory must be freed.

::: hint
`first` is an insertion at place 0. So one function `insert(list, place, text)` is enough for both.
:::

::: hint
Removing: free the text first, and then move the addresses behind it.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="add buy bread\nadd call Ana\nfirst wake up\nlist\ndone 2\ndone 7\nlist\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct list {
    char **items;
    size_t count;
    size_t capacity;
};

static bool insert(struct list *list, size_t place, const char *text)
{
    if (list->count == list->capacity) {
        size_t capacity = list->capacity == 0 ? 8 : list->capacity * 2;
        char **items = realloc(list->items, capacity * sizeof *items);

        if (items == NULL) {
            return false;
        }
        list->items = items;
        list->capacity = capacity;
    }

    char *copy = malloc(strlen(text) + 1);

    if (copy == NULL) {
        return false;
    }
    strcpy(copy, text);
    memmove(&list->items[place + 1], &list->items[place],
            (list->count - place) * sizeof *list->items);
    list->items[place] = copy;
    list->count++;
    return true;
}

static void remove_at(struct list *list, size_t place)
{
    free(list->items[place]);
    list->count--;
    memmove(&list->items[place], &list->items[place + 1],
            (list->count - place) * sizeof *list->items);
}

static void show(const struct list *list)
{
    if (list->count == 0) {
        printf("nothing to do\n");
    }
    for (size_t i = 0; i < list->count; i++) {
        printf("%zu. %s\n", i + 1, list->items[i]);
    }
}

int main(void)
{
    struct list list = {0};
    char line[100] = "";
    bool ok = true;

    while (ok && fgets(line, sizeof line, stdin) != NULL) {
        int number = 0;

        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "add ", 4) == 0) {
            ok = insert(&list, list.count, line + 4);
        } else if (strncmp(line, "first ", 6) == 0) {
            ok = insert(&list, 0, line + 6);
        } else if (sscanf(line, "done %d", &number) == 1) {
            if (number >= 1 && (size_t)number <= list.count) {
                remove_at(&list, (size_t)number - 1);
            } else {
                printf("no task %d\n", number);
            }
        } else if (strcmp(line, "list") == 0) {
            show(&list);
        }
    }
    while (list.count > 0) {
        remove_at(&list, list.count - 1);
    }
    free(list.items);
    return ok ? 0 : 1;
}
```

```output for=ex4.c
add buy bread
add call Ana
first wake up
list
1. wake up
2. buy bread
3. call Ana
done 2
done 7
no task 7
list
1. wake up
2. call Ana
```

```output for=ex4.c input="list\nadd one\ndone 1\nlist\n"
list
nothing to do
add one
done 1
list
nothing to do
```

The array contains only addresses, 8 bytes each. So moving is cheap, even if the texts are long.
:::
:::

::: challenge 5 Becoming smaller, but not too early
An array should also give memory back. The obvious rule: "if it is less than half full, halve it". Write `ex5.c`, which *simulates* two rules and counts the copied elements. The array begins empty, with a capacity of 8, doubles when it is full, and never has fewer than 8 places.

- Rule H: after a removal, if `count` is less than or equal to `capacity / 2`, the capacity is halved.
- Rule Q: after a removal, if `count` is less than or equal to `capacity / 4`, the capacity is halved.

Halving copies `count` elements, and doubling, too. The input consists of pairs: a letter and a number. `+ 100` appends 100 elements one by one, `- 50` removes 50 one by one (never more than there are), and `~ 1000` does the following 1000 times: append one, remove one. At the end, the program prints for each rule the number of copied elements and the capacity. For the input `+ 64 ~ 1000`, it prints

```
H: 128056 copied, capacity 64
Q: 120 copied, capacity 128
```

::: hint
Write a structure with `count`, `capacity`, `copied` and the divisor of the rule. Then one function `append` and one function `remove_one` are enough for both rules.
:::

::: hint
Rule H, with 64 elements in 64 places: one more, and it doubles. One less, and it halves. What happens in the next round?
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="+ 64 ~ 1000\n"
#include <stdio.h>

enum { SMALLEST = 8 };

struct simulation {
    const char *name;
    long divisor;               /* shrink at capacity / divisor */
    long count;
    long capacity;
    long copied;
};

static void append(struct simulation *s)
{
    if (s->count == s->capacity) {
        s->capacity *= 2;
        s->copied += s->count;
    }
    s->count++;
}

static void remove_one(struct simulation *s)
{
    if (s->count == 0) {
        return;
    }
    s->count--;
    if (s->capacity > SMALLEST && s->count <= s->capacity / s->divisor) {
        s->capacity /= 2;
        s->copied += s->count;
    }
}

int main(void)
{
    struct simulation rules[] = {
        {.name = "H", .divisor = 2, .capacity = SMALLEST},
        {.name = "Q", .divisor = 4, .capacity = SMALLEST},
    };
    char what = ' ';
    long times = 0;

    while (scanf(" %c %ld", &what, &times) == 2) {
        for (int r = 0; r < 2; r++) {
            for (long i = 0; i < times; i++) {
                if (what == '+' || what == '~') {
                    append(&rules[r]);
                }
                if (what == '-' || what == '~') {
                    remove_one(&rules[r]);
                }
            }
        }
    }
    for (int r = 0; r < 2; r++) {
        printf("%s: %ld copied, capacity %ld\n", rules[r].name, rules[r].copied,
               rules[r].capacity);
    }
    return 0;
}
```

```output for=ex5.c
+ 64 ~ 1000
H: 128056 copied, capacity 64
Q: 120 copied, capacity 128
```

```output for=ex5.c input="+ 1000 - 990\n"
+ 1000 - 990
H: 2024 copied, capacity 16
Q: 1512 copied, capacity 32
```

With rule H, the array has no room at all after halving. So the next append doubles it again, and each round costs two complete copies. With rule Q, it is half full after halving, and there is room in both directions. Leaving a distance between switching on and switching off is called *hysteresis*. You know it from the thermostat: it, too, must not switch on and off at the same temperature.
:::
:::

## Quiz [Core]

```quiz
Q: Why does an array grow by a factor, and not by a fixed number?
- [ ] Because powers of 2 are faster for the processor :: The factor 1.5 is good as well.
- [x] Because then, all moves together cost only O(n) :: Yes. The sum of all earlier sizes is less than a small multiple of the last one.
- [ ] Because `realloc` demands it :: `realloc` takes every size.
why: With a fixed number, copying is O(n²).

Q: What does "amortised O(1)" mean for appending?
- [ ] Each single append takes the same time :: One in a while copies the whole array.
- [ ] On average over typical data, it is fast :: It holds for every sequence, not only for typical ones.
- [x] Many appends together cost only a constant amount for each one :: Yes. The few expensive ones are spread over the many cheap ones.
why: It is a statement about the total of a long sequence.

Q: `int *p = &a.items[3]; array_push(&a, 5);` What about `p`?
- [x] It may be invalid :: Yes. If the array was full, it has moved.
- [ ] It now points to element 4 :: Nothing moves inside of the array.
- [ ] It is always valid, because element 3 was not touched :: The element was copied, and the old place was freed.
why: Remember the index, and not the address.

Q: What does it cost to remove the first of n elements and keep the order?
- [ ] O(1) :: One would have to leave a gap.
- [x] O(n) :: Yes. All the others move by one place.
- [ ] O(log n) :: Nothing is halved.
why: If the order does not matter, the last one can jump into the gap, and it is O(1).

Q: You know that exactly 50,000 elements will come. What is best?
- [ ] nothing special, doubling is good enough :: It works, but 13 moves can be avoided.
- [x] `array_reserve(&a, 50000)` at the beginning :: Yes. One piece of memory, no move, and no empty places.
- [ ] a larger growth factor :: Then many places would stay empty.
why: Whoever knows the number should say it.
```

## Summary [Core]

::: summary
- An array that grows by a factor costs amortised O(1) for each append. With a fixed step, it is O(n²) altogether.
- Reading is O(1), inserting and removing in the middle O(n), and removing without order O(1).
- After growing, all addresses into the array are invalid. Remember indexes.
- For many removals, one pass with a place for reading and one for writing.
- For all types: with the size of an element and `void *`, or with a macro.
- If you do not know what to take, begin with an array.

| To do this | Write this |
|---|---|
| begin empty | `struct array a = {0};` |
| make room in advance | `array_reserve(&a, n)` |
| insert at a place | `memmove(&items[i + 1], &items[i], (count - i) * sizeof *items)` |
| remove without order | `items[i] = items[--count];` |
| size of the new array | `capacity * 2`, or `capacity * 3 / 2` |
:::

The array has one weakness: everything lies in one piece, so elements have to move, and their addresses do not stay the same. What if each element lay on its own, wherever there is room, and only knew where the next one is? This is the linked list. Many people think that it is fast. Often, it is not.
