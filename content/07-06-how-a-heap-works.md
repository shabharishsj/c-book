# How a heap works

How much memory does `malloc(1)` cost? One byte, one would think. This program asks for two pieces of the same size, one after the other. Here, the heap puts them directly next to each other. So the distance between their addresses is what one piece really costs:

```c file=cost.c sanitize-off="the sanitizers use a heap of their own"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const size_t sizes[] = {1, 8, 24, 25, 40, 41, 100};

    for (size_t i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
        void *a = malloc(sizes[i]);
        void *b = malloc(sizes[i]);

        if (a == NULL || b == NULL) {
            return 1;
        }

        uintptr_t first = (uintptr_t)a;
        uintptr_t second = (uintptr_t)b;
        uintptr_t distance = second > first ? second - first : first - second;

        printf("malloc(%3zu) takes %ju\n", sizes[i], (uintmax_t)distance);
        /* not given back, so that the next pair gets fresh memory */
    }
    return 0;
}
```

```output for=cost.c
malloc(  1) takes 32
malloc(  8) takes 32
malloc( 24) takes 32
malloc( 25) takes 48
malloc( 40) takes 48
malloc( 41) takes 64
malloc(100) takes 112
```

(`%ju` prints the largest whole-number type, `uintmax_t`.) A single byte costs 32. And 24 bytes cost just as much, while 25 cost 48. Where does the rest go? Who decides that? And how does `free` know how much it gets back, if you hand over only an address?

`malloc` is not magic. It is a normal C function that manages a large area of memory. In this chapter, you write one yourself, in about 80 lines. After that, you know what it can do, and what it cannot.

::: goals
- Explain how a heap keeps track of what is free
- Write a simple `malloc` and `free` of your own
- Say what fragmentation is, and how it arises
- Give reasons why programs on which lives depend often do without a heap
:::

## The note in front of each block [Core]

The heap must know for each piece: how large is it, and is it free? The simplest solution is to write this down *directly in front of the piece*. This note is called a **header**. `malloc` hands back the address behind it:

```memory-map top="the heap begins here" bottom="the heap ends here" alt="The heap as a row of blocks. Each block consists of a header with its size and whether it is used, followed by the data. The arrow shows that malloc hands back the address behind the header."
heap | header | 24 bytes of data, used
heap | data | your 24 bytes | | malloc hands back this address
heap | header | 40 bytes of data, free
free | nobody uses this
heap | header | 16 bytes of data, used
heap | data | your 16 bytes | | malloc hands back this address
heap | header | 900 bytes of data, free
free | nobody uses this
```

If you know where a block begins and how large it is, you also know where the next one begins. So the whole heap can be walked through, from block to block, without any further list.

This answers the questions from the beginning:

- `free(p)` looks at the header directly in front of `p`. There, it finds the size.
- `malloc(1)` needs a header (in glibc, 8 bytes), and it rounds up to a multiple of 16, because all its addresses must be divisible by 16, so that every type fits there. And no block may be smaller than 32 bytes: when it is free, glibc stores its own notes in it, and they need this room.
- If you write beyond the end of your piece, you destroy the header of the *next* block. The crash comes when somebody calls `malloc` or `free` later and walks over it.

::: mental-model A row of parking spaces for buses and cars
A long parking lane without any marks. At the front of each occupied piece stands a sign: "from here, 12 metres, occupied". At the front of each gap: "from here, 7 metres, free". Somebody who looks for a place walks along from sign to sign until there is a gap that is large enough. If it is too large, the rest gets a sign of its own.

**Where this breaks down:** drivers would never park on somebody else's sign. A program that writes beyond its border does this without noticing it.
:::

## A heap of your own [Core]

Our heap does not lie in the area "heap" of the memory map. It manages a fixed array, and hands out pieces of it. The method is the same. For simplicity, we do not count in bytes, but in *words* of 8 bytes (`size_t`). A header is one word. It has to contain two things: the size of the block (here *including* the header), and whether it is used. Both fit into one number: the size is multiplied by 2, so that the lowest bit becomes free, and this bit says whether the block is used. So a used block of 4 words has the header 4 * 2 + 1 = 9:

```c file=my-heap.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { WORDS = 32 };

static size_t area[WORDS];

static size_t size_of(size_t i)
{
    return area[i] / 2;
}

static bool is_used(size_t i)
{
    return area[i] % 2 == 1;
}

static void set_header(size_t i, size_t size, bool used)
{
    area[i] = size * 2 + (used ? 1 : 0);
}

void heap_start(void)
{
    set_header(0, WORDS, false);    /* one single, large, free block */
}

void *heap_malloc(size_t bytes)
{
    size_t need = 1 + (bytes + sizeof area[0] - 1) / sizeof area[0];

    if (bytes == 0 || bytes > sizeof area) {
        return NULL;
    }
    for (size_t i = 0; i < WORDS; i += size_of(i)) {
        if (is_used(i) || size_of(i) < need) {
            continue;
        }

        size_t rest = size_of(i) - need;

        if (rest >= 2) {
            set_header(i + need, rest, false);    /* the rest stays free */
        } else {
            need += rest;                         /* too small for a block */
        }
        set_header(i, need, true);
        return &area[i + 1];
    }
    return NULL;
}

void heap_free(void *p)
{
    if (p == NULL) {
        return;
    }

    size_t *header = (size_t *)p - 1;
    size_t i = (size_t)(header - area);

    assert(is_used(i));
    set_header(i, size_of(i), false);

    /* join neighbours that are both free */
    for (i = 0; i < WORDS; i += size_of(i)) {
        while (!is_used(i) && i + size_of(i) < WORDS && !is_used(i + size_of(i))) {
            set_header(i, size_of(i) + size_of(i + size_of(i)), false);
        }
    }
}

/* One character per word: H is a header, # is used, . is free. */
void heap_show(const char *when)
{
    printf("%-12s ", when);
    for (size_t i = 0; i < WORDS; i += size_of(i)) {
        printf("H");
        for (size_t k = 1; k < size_of(i); k++) {
            printf("%c", is_used(i) ? '#' : '.');
        }
    }
    printf("\n");
}

int main(void)
{
    heap_start();
    heap_show("start");

    char *a = heap_malloc(24);
    char *b = heap_malloc(40);
    char *c = heap_malloc(8);

    assert(a != NULL && b != NULL && c != NULL);
    heap_show("a, b, c");

    strcpy(a, "still here");
    heap_free(b);
    heap_show("without b");

    char *d = heap_malloc(16);

    assert(d == b);
    heap_show("d fits in");

    heap_free(a);
    heap_free(d);
    heap_free(c);
    heap_show("all free");
    return 0;
}
```

```output for=my-heap.c
start        H...............................
a, b, c      H###H#####H#H...................
without b    H###H.....H#H...................
d fits in    H###H##H..H#H...................
all free     H...............................
```

Take your time for this output. Each line is a picture of the whole memory. `H` is a header. Behind it come the words of the block, `#` for used and `.` for free.

The four steps of `heap_malloc`:

1. **Round up** to whole words, and add one for the header.
2. **Search** from the front for the first free block that is large enough (*first fit*).
3. **Split** it: what is left over becomes a free block of its own. This needs at least 2 words, one for the header and one for data. If only one word is left, it is simply given to the caller as well.
4. Mark it as used, and hand back the address *behind* the header.

And `heap_free` does two things: it marks the block as free, and then **joins** free neighbours. For this, it walks through the whole heap from the front. If a block is free, and the next one is free as well, the first one gets the size of both together. So the header in the middle no longer counts. It does this in a `while`, because behind them there may be a third free one. (The condition in the middle checks that there is a next block at all.) Without joining, the heap would soon consist of nothing but tiny pieces.

`heap_start` must be called first. It writes the first header. Without it, all headers are 0, and a loop that goes on by the size 0 never moves forward.

```quiz
Q: How does `free(p)` find out how large the piece is?
- [ ] The compiler puts in the size as a second argument :: `free` gets only the address.
- [x] It looks at the header, which lies directly in front of the address `p` :: Yes. That is why it must be exactly the address that `malloc` gave you.
- [ ] It searches the whole memory for the end mark :: End marks exist only in strings.
why: With `p + 1`, `free` would look at a wrong place and take your data for a header.
```

## Fragmentation [Core]

Now comes the weakness that no heap can avoid completely. What if there is enough memory, but not in *one* piece?

Imagine a heap with 32 words. You request eight small pieces of 3 words each, and then give back every second one. With their headers, 16 words are free again, half of the heap. But the free places lie scattered:

`H###H...H###H...H###H...H###H...`

```memory-map top="the heap begins here" bottom="the heap ends here" alt="The heap after giving back every second piece: used, 4 words free, used, 4 words free, and so on, four gaps of 4 words. A request for 8 words does not fit into any of them."
heap | used | 4 words
free | gap of 4 words | too small for 8
heap | used | 4 words
free | gap of 4 words | too small for 8
heap | used | 4 words
free | gap of 4 words | too small for 8
heap | used | 4 words
free | gap of 4 words | too small for 8
```

A request for a block of 8 words (header included) fails, although twice as many are free. No single gap is larger than 4. This is called **fragmentation**. (More exactly: *external* fragmentation. If a block is larger than what was requested, because of rounding, this is called *internal* fragmentation.)

Could one not simply push everything together? No. The program has stored the addresses in its pointers. If the heap moved a block, all these pointers would be wrong, and the heap does not know where they are.

What helps:

- **Few different sizes.** Then every gap fits for the next request. If all blocks are equally large, there is no fragmentation at all. This is the idea of the [memory pool](08-10-memory-pools.md).
- **Keep things together that live equally long.** If you request them one after the other and give them all back at the same time, one large gap remains, and not many small ones.
- **Few requests.** One array of 1000 elements is better than 1000 single pieces.

::: in-firmware The rule with no malloc
In 2006, Gerard Holzmann of NASA's Jet Propulsion Laboratory wrote down ten rules for programs on which lives or space probes depend. One of them says: after the start of the program, do not call `malloc` any more.

The reasons are those that you have just seen: how long `malloc` takes depends on how the heap looks at this moment. Whether it succeeds, depends on everything that has happened before. And nobody can say in advance what the heap of a probe will look like after three years in space. Medical devices, aeroplanes and cars have similar rules. (MISRA C, a well-known collection of rules for programs in cars and machines, forbids `malloc` and `free` altogether.)

With fixed arrays and pools, one can *prove* before the start that the memory is enough. For such programs, that is worth more than being able to change the sizes later.
:::

```flow alt="Does this program need a heap? Are all largest sizes known, and must it run for months without failure? Then fixed arrays or pools. If sizes are open and a failure is bearable, malloc."
Do you know in advance how much you need at most? -yes-> Fixed arrays, or a pool
Do you know in advance how much you need at most? -no-> May a request for memory fail? -yes-> `malloc`, with a plan for `NULL`
May a request for memory fail? -no-> Set an upper limit yourself, and refuse larger input
```

## Mistakes everyone makes [Core]

::: mistake Many tiny pieces
```c file=tiny.c sanitize-off="the sanitizers use a heap of their own"
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t useful = 0;
    size_t real = 0;

    for (int i = 0; i < 1000; i++) {
        char *p = malloc(2);

        if (p == NULL) {
            return 1;
        }
        p[0] = 'x';
        useful += 2;
        real += malloc_usable_size(p) + 8;
        free(p);
    }
    printf("useful %zu, real %zu\n", useful, real);
    return 0;
}
```

```output for=tiny.c
useful 2000, real 32000
```

**What you see:** if a program kept 1000 such pieces at the same time, it would need 32,000 bytes for 2000 bytes of data. (Here, each one is given back at once. We only add up their sizes.) (`malloc_usable_size` is a function of glibc and says how much room a block really has. The 8 are for the header.)

**Why:** each piece needs a header and is rounded up.

**Better:** one large piece for all.

**How to avoid it:** do not request single characters or numbers. Request whole arrays.
:::

::: mistake Expecting free to make the program smaller
You look at a program in the task manager. It has requested 500 MB and given everything back, and still it occupies 500 MB.

**Why:** the heap keeps freed memory for the next request, because asking the system is slow. In addition, it can mostly give back only the end of the heap. If one single used block lies near the end, everything in front of it has to stay.

**How to recognise a real leak:** the memory grows *again and again*, with every repetition of the same work. If it grows once and then stays, that is mostly normal.
:::

Some shorter ones:

- **Writing a heap of your own for a normal program.** The one of the system is better: faster, tested for decades, and with protection against mistakes.
- **Relying on the address.** That `d == b` in our example says something about *our* heap. With another one, it can be different.
- **Measuring the speed with a fresh heap.** After an hour with a million blocks, a search can take much longer. So measure with a program that has already been running for some time.

::: wondering
**Where does the heap itself get its memory from?** From the operating system. On Linux, there are two ways: `sbrk` moves the end of the heap upwards, and `mmap` provides new areas. `malloc` fetches large portions and divides them.

**How does glibc search so quickly?** It keeps additional lists of free blocks, sorted by size. The addresses for these lists are stored in the free blocks themselves, where nobody needs the room. For a request of 24 bytes, it takes the first one from the list "32", without any search.

**Is first fit the best way?** There is also *best fit*, the smallest gap that is large enough. It sounds better, but it leaves many tiny leftovers. No rule is the best one for all programs.
:::

::: tip Think in lifetimes
Before you call `malloc` a hundred times, ask: when will all these things be given back? If the answer is "all together at the end", you need only *one* large piece, from which you cut off slices from the front. Then a request only has to add a number to an address, and at the end, a single `free` is enough. This is called an *arena*, and you will build it in challenge 5.
:::

::: fun-fact A heap in a famous book
In 1978, the book "The C Programming Language" was published, by Brian Kernighan and Dennis Ritchie. Towards the end, there is a complete heap, very similar to ours, with an explanation of a few pages. For many people, it was the moment in which they understood that there is no magic in C. The functions of the library are written in the same language as your own programs.

A well-known later heap was written by Doug Lea, who began it in 1987 and let everybody use it for free. The heap of glibc, which your programs use, is derived from it.
:::

## Looking inside glibc [Deeper]

With `malloc_usable_size`, you can see how glibc rounds up. The rule on 64-bit systems: add 8 bytes for the header, round up to a multiple of 16, but at least 32. That explains the table at the beginning:

| Requested | + 8 | rounded up |
|---|---|---|
| 1 | 9 | 32 (the minimum) |
| 24 | 32 | 32 |
| 25 | 33 | 48 |
| 40 | 48 | 48 |
| 41 | 49 | 64 |

So for 24 bytes, you pay for 32, and for 25, you pay for 48.

Large requests, from about 128 KB on, go directly to the system with `mmap`. They get an area of their own, and with `free`, it really goes back at once.

There are other heaps, for example *jemalloc*, *tcmalloc* and *mimalloc*. One can put them in the place of the one from glibc without changing the program. Large servers use such a heap because it is faster if many things happen at once.

## What our heap lacks [Expert]

- **Alignment.** Our addresses are divisible by 8. A real `malloc` must be suitable for *every* basic type, and on a 64-bit PC, that means 16. The next chapter explains it.
- **Types.** Our heap is good for texts, because every piece of memory may be used as single `char`s. For other types, it is not quite legal: by the strict rules of C, one must not store a `double` in an array that was declared as `size_t`. ([Strict aliasing](13-04-strict-aliasing.md)) Those who write a real heap get their memory from the system, and not from an array.
- **Speed.** From a block, we can only get to the *next* one, because we know its size. How large the block *before* it is, we do not know. That is why our `heap_free` walks through everything from the front. If each block has a copy of its size at its *end* as well (*boundary tag*), one can look directly in front of the own header and find the previous block at once.
- **Protection.** Modern heaps have lists of their free blocks. They check whether these lists still make sense, and store the addresses in them in a changed form, so that an attacker cannot easily forge them (*safe linking*). The message "double free detected" comes from such a check.
- **Several things at once.** A program can have several parts that run at the same time (*threads*, in [Part 13](13-11-threads.md)). If two of them called our `heap_malloc` at the same moment, both could get the same block. glibc makes sure that only one at a time changes the lists.
- The time of a call has no fixed upper limit with first fit. There are heaps with a guaranteed time, for example TLSF ("two-level segregated fit"), for systems that have to react in time.

## Exercises [Core]

Save your answers in `my-work/07-06/`, and check them from there with
`python3 ../../tools/try.py 07-06 1`.

::: exercise 1 Predict, then change
This program calculates how many words our heap uses for a request. What does it print?

```c file=ex1-start.c
#include <stdio.h>

size_t words_for(size_t bytes)
{
    return 1 + (bytes + 7) / 8;
}

int main(void)
{
    printf("%zu %zu %zu %zu\n", words_for(1), words_for(8), words_for(9), words_for(100));
    return 0;
}
```

```output for=ex1-start.c predict
2 2 3 14
```

Save it as `ex1.c`, and change the function so that it calculates the *bytes* that glibc needs (keep its name, although it does not fit any more): add 8, round up to a multiple of 16, at least 32. For the same four requests, the result is `32 32 32 112`.

::: hint
Rounding up to a multiple of 16: `(n + 15) / 16 * 16`.
:::

::: hint
For 100: 108, rounded up 112. For the small ones, the minimum counts.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

size_t words_for(size_t bytes)
{
    size_t size = (bytes + 8 + 15) / 16 * 16;

    return size < 32 ? 32 : size;
}

int main(void)
{
    printf("%zu %zu %zu %zu\n", words_for(1), words_for(8), words_for(9), words_for(100));
    return 0;
}
```

```output for=ex1.c
32 32 32 112
```

(In a real program, you would now give it a better name, `bytes_for`, for example.)
:::
:::

::: exercise 2 Complete the statistics
For a heap in the form of our example, two numbers are interesting: how many words are free altogether, and how large is the largest free block? Complete `heap_statistics`. Headers of free blocks count as free, too. Save the program as `ex2.c`. It should print `free 20, largest 12`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>

enum { WORDS = 32 };

static size_t size_of(size_t header)
{
    return header / 2;
}

static bool is_used(size_t header)
{
    return header % 2 == 1;
}

void heap_statistics(const size_t area[], size_t *all_free, size_t *largest)
{
    *all_free = 0;
    *largest = 0;
}

int main(void)
{
    size_t area[WORDS] = {0};
    size_t all_free = 0;
    size_t largest = 0;

    area[0] = 4 * 2 + 1;      /* 4 words, used */
    area[4] = 8 * 2;          /* 8 words, free */
    area[12] = 8 * 2 + 1;     /* 8 words, used */
    area[20] = 12 * 2;        /* 12 words, free */

    heap_statistics(area, &all_free, &largest);
    printf("free %zu, largest %zu\n", all_free, largest);
    return 0;
}
```

::: hint
Walk from header to header, as in `heap_show`. Here, `size_of` and `is_used` get the header itself and not its place, so: `i += size_of(area[i])`.
:::

::: hint
Two patterns at once: a sum and a maximum, but only for blocks that are free.
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdio.h>

enum { WORDS = 32 };

static size_t size_of(size_t header)
{
    return header / 2;
}

static bool is_used(size_t header)
{
    return header % 2 == 1;
}

void heap_statistics(const size_t area[], size_t *all_free, size_t *largest)
{
    *all_free = 0;
    *largest = 0;
    for (size_t i = 0; i < WORDS; i += size_of(area[i])) {
        if (is_used(area[i])) {
            continue;
        }
        *all_free += size_of(area[i]);
        if (size_of(area[i]) > *largest) {
            *largest = size_of(area[i]);
        }
    }
}

int main(void)
{
    size_t area[WORDS] = {0};
    size_t all_free = 0;
    size_t largest = 0;

    area[0] = 4 * 2 + 1;      /* 4 words, used */
    area[4] = 8 * 2;          /* 8 words, free */
    area[12] = 8 * 2 + 1;     /* 8 words, used */
    area[20] = 12 * 2;        /* 12 words, free */

    heap_statistics(area, &all_free, &largest);
    printf("free %zu, largest %zu\n", all_free, largest);
    return 0;
}
```

```output for=ex2.c
free 20, largest 12
```

If the two numbers are far apart, the heap is fragmented. On devices, exactly these two are watched.
:::
:::

::: exercise 3 Repair the joining
In this small heap, only the joining of neighbours is of interest. After giving back all three blocks, there should be *one* free block again, and the program should print `1 block of 16`. It prints something else, or never ends. There are three mistakes, one in `release` and two in `join_all`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>

enum { WORDS = 16 };

static size_t area[WORDS];

static size_t size_of(size_t i) { return area[i] / 2; }
static bool is_used(size_t i) { return area[i] % 2 == 1; }

static void release(size_t i)
{
    area[i] = area[i] + 1;
}

static void join_all(void)
{
    for (size_t i = 0; i < WORDS; i += size_of(i)) {
        size_t next = i + size_of(i);

        if (!is_used(i) && !is_used(next)) {
            area[i] = (size_of(i) + size_of(next)) * 2;
        }
    }
}

int main(void)
{
    size_t blocks = 0;

    area[0] = 4 * 2 + 1;
    area[4] = 4 * 2 + 1;
    area[8] = 8 * 2 + 1;

    release(0);
    release(4);
    release(8);
    join_all();

    for (size_t i = 0; i < WORDS; i += size_of(i)) {
        blocks++;
    }
    printf("%zu block of %zu\n", blocks, size_of(0));
    return 0;
}
```

::: hint
What does the lowest bit have to be after giving back? And what happens to the size if you *add* 1?
:::

::: hint
If the last block is looked at, where does `next` point? And if three free blocks lie next to each other, is one joining per block enough?
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stdio.h>

enum { WORDS = 16 };

static size_t area[WORDS];

static size_t size_of(size_t i) { return area[i] / 2; }
static bool is_used(size_t i) { return area[i] % 2 == 1; }

static void release(size_t i)
{
    area[i] = size_of(i) * 2;
}

static void join_all(void)
{
    for (size_t i = 0; i < WORDS; i += size_of(i)) {
        size_t next = i + size_of(i);

        while (!is_used(i) && next < WORDS && !is_used(next)) {
            area[i] = (size_of(i) + size_of(next)) * 2;
            next = i + size_of(i);
        }
    }
}

int main(void)
{
    size_t blocks = 0;

    area[0] = 4 * 2 + 1;
    area[4] = 4 * 2 + 1;
    area[8] = 8 * 2 + 1;

    release(0);
    release(4);
    release(8);
    join_all();

    for (size_t i = 0; i < WORDS; i += size_of(i)) {
        blocks++;
    }
    printf("%zu block of %zu\n", blocks, size_of(0));
    return 0;
}
```

```output for=ex3.c
1 block of 16
```
:::
:::

::: exercise 4 From an empty file
Show fragmentation with a model that is even simpler. The memory is a text of 24 characters, all `.` at the beginning. Write two functions:

- `int take(char *memory, char name, int size)` looks from the front for the first gap with at least `size` points in a row, writes the letter `name` there `size` times, and hands back the place, or -1.
- `void give(char *memory, char name)` turns all letters `name` back into points.

The program takes A to F with 4 places each, gives back A, C and E, and then tries to take G with 6 places. After each of the three steps, it prints the memory, and at the end the result:

```
AAAABBBBCCCCDDDDEEEEFFFF
....BBBB....DDDD....FFFF
....BBBB....DDDD....FFFF
G: -1, but 12 are free
```

Save it as `ex4.c`.

::: hint
For `take`: count how many points have come in a row. A letter sets the counter back to 0. If it reaches `size` at the place `i`, the gap begins at `i - size + 1`.
:::

::: hint
For the last line, count the points in the memory.
:::

::: solution
```c file=ex4.c
#include <stdio.h>
#include <string.h>

int take(char *memory, char name, int size)
{
    int gap = 0;

    for (int i = 0; memory[i] != '\0'; i++) {
        gap = memory[i] == '.' ? gap + 1 : 0;
        if (gap == size) {
            int place = i - size + 1;

            memset(memory + place, name, (size_t)size);
            return place;
        }
    }
    return -1;
}

void give(char *memory, char name)
{
    for (int i = 0; memory[i] != '\0'; i++) {
        if (memory[i] == name) {
            memory[i] = '.';
        }
    }
}

int main(void)
{
    char memory[25] = "........................";
    int free_places = 0;

    for (char name = 'A'; name <= 'F'; name++) {
        take(memory, name, 4);
    }
    printf("%s\n", memory);
    give(memory, 'A');
    give(memory, 'C');
    give(memory, 'E');
    printf("%s\n", memory);

    int place = take(memory, 'G', 6);

    printf("%s\n", memory);
    for (int i = 0; memory[i] != '\0'; i++) {
        free_places += memory[i] == '.' ? 1 : 0;
    }
    printf("G: %d, but %d are free\n", place, free_places);
    return 0;
}
```

```output for=ex4.c
AAAABBBBCCCCDDDDEEEEFFFF
....BBBB....DDDD....FFFF
....BBBB....DDDD....FFFF
G: -1, but 12 are free
```
:::
:::

::: challenge 5 An arena
Build the simplest and fastest memory manager that there is. An *arena* is one large piece. Requesting means: cut off a slice from the front. Single pieces cannot be given back, only everything at once.

- `bool arena_start(size_t size)` requests the large piece with `malloc`.
- `void *arena_take(size_t bytes)` rounds up to a multiple of 16, and hands back the next slice, or `NULL` if there is no room.
- `void arena_reset(void)` makes everything free again, without `free`.
- `void arena_end(void)` gives the large piece back.
- `char *arena_text(const char *text)` copies a text into the arena.

The state may be `static` at the top of the file. Use it to read lines until the end of the input (`fgets` hands back `NULL`, after Ctrl+D), and to print them in reverse order. Store the addresses of the lines in an array with 100 places. If there is no room left in the arena (4096 bytes) or in the array, stop reading. Then print how many bytes of the arena were used:

```
one
two
three
three
two
one
48 bytes
```

(The first three lines are typed.) How many calls of `free` does your program need?

::: hint
The state consists of three things: the beginning, the size, and how much is used. `arena_take` is then only a check, the address `start + used`, and an addition to `used`. `start` must be an `unsigned char *`, so that `+` counts in bytes.
:::

::: hint
Two checks are needed. First refuse everything that is larger than the whole arena, so that the rounding cannot overflow. Then round up, and compare the *rounded* number with the room that is left.
:::

::: solution
```c file=ex5.c input="one\ntwo\nthree\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { STEP = 16, MAX_LINES = 100 };

static unsigned char *start = NULL;
static size_t capacity = 0;
static size_t used = 0;

bool arena_start(size_t size)
{
    start = malloc(size);
    capacity = start != NULL ? size : 0;
    used = 0;
    return start != NULL;
}

void *arena_take(size_t bytes)
{
    if (bytes > capacity) {
        return NULL;
    }

    size_t rounded = (bytes + STEP - 1) / STEP * STEP;

    if (rounded > capacity - used) {
        return NULL;
    }

    void *slice = start + used;

    used += rounded;
    return slice;
}

void arena_reset(void)
{
    used = 0;
}

void arena_end(void)
{
    free(start);
    start = NULL;
    capacity = 0;
    used = 0;
}

char *arena_text(const char *text)
{
    size_t size = strlen(text) + 1;
    char *copy = arena_take(size);

    if (copy != NULL) {
        memcpy(copy, text, size);
    }
    return copy;
}

int main(void)
{
    const char *lines[MAX_LINES] = {NULL};
    size_t count = 0;
    char buffer[200] = "";

    if (!arena_start(4096)) {
        return 1;
    }
    while (count < MAX_LINES && fgets(buffer, sizeof buffer, stdin) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
        lines[count] = arena_text(buffer);
        if (lines[count] == NULL) {
            break;
        }
        count++;
    }
    for (size_t i = count; i > 0; i--) {
        printf("%s\n", lines[i - 1]);
    }
    printf("%zu bytes\n", used);
    arena_reset();
    arena_end();
    return 0;
}
```

```output for=ex5.c
one
two
three
three
two
one
48 bytes
```

One single `free`, no matter how many lines there are. Compilers, web servers and games work with arenas: everything for one request, or for one picture, goes into it, and then away with it at one stroke.
:::
:::

## Quiz [Core]

```quiz
Q: Why does `malloc(1)` use up more than one byte?
- [x] Because of the header, and because it is rounded up so that every type fits at the address :: Yes.
- [ ] Because a `char` has several bytes :: It has exactly one.
- [ ] Because the rest is reserved for `realloc` :: This is only a side effect.
why: Bookkeeping needs room, too.

Q: A heap has 10 KB free, but `malloc(4000)` fails. What is the reason?
- [x] The free memory lies scattered in pieces that are too small :: Yes, fragmentation.
- [ ] `malloc` counts wrongly :: The sum is right.
- [ ] 4000 is not a multiple of 16 :: It would be rounded up.
why: A request needs one piece without a gap.

Q: Why can a heap in C not push the used blocks together?
- [ ] Because copying is not allowed in C :: `memmove` can do it.
- [x] Because the program has stored the addresses, and the heap does not know where :: Yes. After moving, all these pointers would be wrong.
- [ ] Because it would take too much memory :: It needs hardly any.
why: In languages in which the system knows all references, it is possible, and it is done.

Q: Why do safety-critical programs often request memory only at the start?
- [ ] Because `malloc` does not exist on chips :: Many libraries for chips have it.
- [x] Because afterwards, a request could fail or take too long, and one cannot prove that it never happens :: Yes.
- [ ] Because the start takes less time then :: It is not about the speed of starting.
why: What can be proven before the start need not be feared afterwards.
```

## Summary [Core]

::: summary
- A heap is a large area in which each block has a header with its size and state.
- `malloc` looks for a gap, splits it, and hands back the address behind the header.
- `free` marks the block as free and joins it with free neighbours.
- Fragmentation: enough free memory, but not in one piece. Few sizes and equal lifetimes help.
- For programs that must never fail: fixed arrays, pools, or everything at the start.

| Situation | Better than many `malloc`s |
|---|---|
| many small things of equal size | a pool |
| many things that end together | an arena |
| the largest number is known | a fixed array |
| a row of numbers | one piece for the whole row |
:::

"Divisible by 16, so that every type fits there": you have read sentences like this several times now. What does it matter to an `int` at which address it lies? For your PC, not much. For many other processors, very much. The next chapter explains it.
