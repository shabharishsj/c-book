# Memory pools

A small device beside a hospital bed counts drops. It has run for 200 days, and every second it fetches a bit of memory for a message and gives it back. On day 201, `malloc` says `NULL`: there is still enough free memory, but it lies scattered in small pieces. What should the device do now? Show a message "Out of memory, please restart"?

Nobody wants to answer this question at the bedside. So one plans it differently. At most 16 messages can exist at the same time: this number was calculated beforehand, from what the device does. So it gets room for exactly 16 messages, from the first second on. Fetching one always takes equally long, no matter whether it is the first day or the thousandth. And nothing can become fragmented: all places have the same size, so every free one is right for every message.

This is a **memory pool**. It is surprisingly small: ten lines are enough for the core.

::: goals
- Write a pool of equal blocks that fetches and gives back in one step
- Understand how the free blocks remember each other, without additional memory
- Decide between a pool, `malloc` and a fixed array
- Find mistakes with pools that no sanitizer finds by itself
:::

## Equal blocks in an array [Core]

The simplest pool is an array with a note at each place that says whether it is in use:

```c file=simple.c
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

enum { SLOTS = 4 };

struct message {
    int from;
    char text[28];
};

static struct {
    bool used;
    struct message message;
} slots[SLOTS];

static struct message *message_get(void)
{
    for (int i = 0; i < SLOTS; i++) {
        if (!slots[i].used) {
            slots[i].used = true;
            return &slots[i].message;
        }
    }
    return NULL;
}

static void message_put(struct message *m)
{
    for (int i = 0; i < SLOTS; i++) {
        if (&slots[i].message == m) {
            slots[i].used = false;
        }
    }
}

int main(void)
{
    struct message *m[SLOTS + 1] = {NULL};

    for (int i = 0; i <= SLOTS; i++) {
        m[i] = message_get();
        printf("%s ", m[i] != NULL ? "ok" : "full");
    }
    printf("\n");
    message_put(m[2]);
    printf("same place again: %s\n", message_get() == m[2] ? "yes" : "no");
    return 0;
}
```

```output for=simple.c
ok ok ok ok full
same place again: yes
```

For four places, this is completely fine. No heap, no fragmentation, and the largest number is known from the start. If all are in use, `message_get` says so with `NULL`, just as `malloc` does.

But with a thousand places, it searches up to a thousand times. And how long it takes depends on how full it is. This can be done better.

## The free list [Core]

The idea is one of the most beautiful in this book. The places that are *free* have nothing to do. Their bytes lie idle. So we use exactly these bytes to write down **where the next free place is**:

```c file=pool.c
#include <stddef.h>
#include <stdio.h>
#include <string.h>

enum { SLOTS = 4 };

struct message {
    int from;
    char text[28];
};

union slot {
    union slot *next;           /* valid while the slot is free */
    struct message message;     /* valid while it is in use */
};

struct pool {
    union slot slots[SLOTS];
    union slot *first;          /* the first free one, NULL: full */
};

static void pool_init(struct pool *p)
{
    p->first = NULL;
    for (int i = SLOTS - 1; i >= 0; i--) {
        p->slots[i].next = p->first;
        p->first = &p->slots[i];
    }
}

static struct message *pool_get(struct pool *p)
{
    union slot *s = p->first;

    if (s == NULL) {
        return NULL;
    }
    p->first = s->next;
    return &s->message;
}

static void pool_put(struct pool *p, struct message *m)
{
    union slot *s = (union slot *)m;

    s->next = p->first;
    p->first = s;
}

int main(void)
{
    static struct pool pool;

    pool_init(&pool);

    struct message *a = pool_get(&pool);
    struct message *b = pool_get(&pool);

    if (a == NULL || b == NULL) {
        return 1;
    }
    a->from = 1;
    strcpy(a->text, "Pump started");
    b->from = 2;
    strcpy(b->text, "Drop counted");
    printf("%d: %s\n%d: %s\n", a->from, a->text, b->from, b->text);

    pool_put(&pool, a);
    printf("a's place comes next: %s\n", pool_get(&pool) == a ? "yes" : "no");
    return 0;
}
```

```output for=pool.c
1: Pump started
2: Drop counted
a's place comes next: yes
```

Read `pool_get` and `pool_put` slowly. There is no loop any more. Fetching: take the first one from the list. Giving back: put it at the front of the list. You know this from [linked lists](08-08-hiding-the-details.md): giving back is the function `list_push`, and fetching takes the first element off again.

Three things from this part come together here:

- the **linked list**, whose elements are the free places,
- the **union**, because a place is *either* free and contains a `next`, *or* it is in use and contains a message,
- the **address of a union**, which is the same as that of its members. That is why the cast in `pool_put` is right.

```memory-diagram title="After fetching a and b"
# Slots 0 and 1 are in use, 2 and 3 are free
[pool]
slot 0 | 1000 | message: Pump started
slot 1 | 1032 | message: Drop counted
slot 2 (next) | 1064 | 1096 -> slot 3 (next)
slot 3 (next) | 1096 | NULL
first | 1128 | 1064 -> slot 2 (next)
```

In the first version, each place had a member `used`. Here, there is none. The pool knows only the free places. It does not know which ones are in use, and so it cannot notice if somebody gives a place back twice. To avoid that is the job of whoever uses the pool.

::: mental-model Trays in the canteen
At the entrance to the canteen, there is a stack of trays. Whoever comes in takes the top one. Whoever leaves puts theirs on top again. Nobody searches, and nobody cares *which* tray they get, because all are the same.

If the stack is empty, there is none, and one has to wait. But the canteen never has to buy trays during lunch.

**Where this breaks down:** in the canteen, one sees at once if somebody puts back a tray on which there is still soup. With a pool, the soup is simply still there: the next one gets the memory with old content.
:::

```quiz
Q: Where does the pool store which places are free?
- [ ] In a separate array of `bool` :: This was the first, simple version.
- [ ] Not at all, it tries them out :: It takes the first one from the list, without trying.
- [x] In the free places themselves :: Yes. Each free place contains the address of the next one.
why: Memory that nobody is using can do the bookkeeping.
```

## A pool for any size [Core]

The union fits one type. If one wants *one* pair of functions for all types, the pool has to remember the size, and work with bytes:

```c file=any-pool.c
#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

struct free_block {
    struct free_block *next;
};

struct pool {
    struct free_block *first;
    size_t block_size;
    size_t free_count;
};

/* memory must be aligned for the blocks, and block_size a multiple of the alignment. */
static bool pool_init(struct pool *p, void *memory, size_t block_size, size_t count)
{
    unsigned char *bytes = memory;

    if (block_size < sizeof(struct free_block)
        || block_size % alignof(struct free_block) != 0) {
        return false;
    }
    p->first = NULL;
    p->block_size = block_size;
    p->free_count = count;
    for (size_t i = count; i > 0; i--) {
        struct free_block *b = (struct free_block *)(void *)(bytes + (i - 1) * block_size);

        b->next = p->first;
        p->first = b;
    }
    return true;
}

static void *pool_get(struct pool *p)
{
    struct free_block *b = p->first;

    if (b != NULL) {
        p->first = b->next;
        p->free_count--;
    }
    return b;
}

static void pool_put(struct pool *p, void *block)
{
    struct free_block *b = block;

    if (b != NULL) {
        b->next = p->first;
        p->first = b;
        p->free_count++;
    }
}

struct event {
    double time;
    int kind;
};

int main(void)
{
    static alignas(max_align_t) unsigned char memory[10 * sizeof(struct event)];
    struct pool pool;

    if (!pool_init(&pool, memory, sizeof(struct event), 10)) {
        return 1;
    }

    struct event *e = pool_get(&pool);

    if (e == NULL) {
        return 1;
    }
    *e = (struct event){.time = 1.5, .kind = 3};
    printf("%.1f %d, %zu free\n", e->time, e->kind, pool.free_count);
    pool_put(&pool, e);
    printf("%zu free\n", pool.free_count);
    return 0;
}
```

```output for=any-pool.c
1.5 3, 9 free
10 free
```

Two new conditions appear here, because the pool does not know the type:

- **Size:** a block must be large enough for a pointer. For blocks of 4 bytes, it does not work on a PC.
- **Alignment:** each block contains sometimes your data, and sometimes a pointer. So its address must be suitable for both. The memory must begin at such an address, and the block size must be a multiple of both alignments. For your own structure, `sizeof` always fulfils this, as you know from [Struct layout](08-06-struct-layout.md). For the pointer, `pool_init` checks it. (`alignof(type)` is the alignment of a type.) A structure of three `float`s, for example, has 12 bytes. This is no multiple of 8, so `pool_init` refuses it, and you would have to take blocks of 16 bytes.

(The two casts in `pool_init`, first to `void *` and then to `struct free_block *`, only prevent a warning about alignment. We have checked it ourselves.)

The memory comes from outside: a `static` array as here, or a large piece from `malloc`. So the pool itself does not need to know where it comes from.

Is this right according to the standard? With memory from `malloc`: yes, without any doubt. With an array of `unsigned char`, it is the same grey area as in [Hiding the details](08-08-hiding-the-details.md): it is common, and compilers translate it as expected, but the standard does not promise it.

## Pool, malloc, or array? [Core]

| | `malloc` | Pool | Normal array whose elements are all needed all the time |
|---|---|---|---|
| sizes | any | only one | only one |
| time for fetching | varies | always the same, a few steps | nothing to fetch |
| fragmentation | possible | none | none |
| extra bytes per block | 8 to 16 | 0 | 0 |
| maximum | open | fixed | fixed |
| can a sanitizer find mistakes? | yes | not by itself | yes, an index that is too large |

A pool is suitable if **many things of the same type come and go in any order**: messages, connections, nodes of a tree, bullets in a game. If they do not come and go, an array is enough. If you do not know how many or how large, `malloc` is the right thing.

And then there is a relative of it, the *arena* from [How a heap works](07-06-how-a-heap-works.md): any sizes, but giving back only everything at once.

Is a pool faster? Here is a measurement. 1000 pieces are in use all the time. Ten million times, one of them is given back, and a new one is fetched. (`i * 7 % LIVE` chooses each time a different one, so that it is not simply one after the other. To keep the program short, the pool has no `pool_init`: the loop that calls `pool_put` for every slot puts all of them into the free list. And `pool_get` does not check for `NULL`, because here, there is always one free.)

```c file=race.c varying-output timeout=60
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { LIVE = 1000, ROUNDS = 10000000 };

union slot {
    union slot *next;
    unsigned char bytes[64];
};

static union slot slots[LIVE];
static union slot *first;

static void *pool_get(void)
{
    union slot *s = first;

    first = s->next;
    return s;
}

static void pool_put(void *block)
{
    union slot *s = block;

    s->next = first;
    first = s;
}

static double seconds_since(clock_t start)
{
    return (double)(clock() - start) / CLOCKS_PER_SEC;
}

int main(void)
{
    static unsigned char *live[LIVE];
    clock_t start = clock();

    for (int i = 0; i < ROUNDS; i++) {
        int k = i * 7 % LIVE;

        free(live[k]);
        live[k] = malloc(64);
        if (live[k] == NULL) {
            return 1;
        }
        live[k][0] = 1;
    }
    printf("malloc: %.3f s\n", seconds_since(start));
    for (int k = 0; k < LIVE; k++) {
        free(live[k]);
    }

    for (int i = 0; i < LIVE; i++) {
        pool_put(&slots[i]);
    }
    for (int k = 0; k < LIVE; k++) {
        live[k] = pool_get();
    }
    start = clock();
    for (int i = 0; i < ROUNDS; i++) {
        int k = i * 7 % LIVE;

        pool_put(live[k]);
        live[k] = pool_get();
        live[k][0] = 1;
    }
    printf("pool:   %.3f s\n", seconds_since(start));
    return 0;
}
```

```output for=race.c
malloc: 0.068 s
pool:   0.048 s
```

(Compiled without optimising. `i * 7` stays below the limit of `int` here.) On my computer, the pool is ahead, but `malloc` is by no means slow. Divide by ten million: both need only a few nanoseconds per step. (With `-O2`, the option with which the compiler makes programs faster, the pool is about seven times as fast as `malloc`, because the compiler can put its few lines directly in the place of the calls.)

The reason why `malloc` keeps up so well is a compliment for pools. The `malloc` of Linux keeps short lists of blocks of equal size that have just been given back, and serves you from them. So here, a pool competes against something like a pool! Only when such a list is empty does the longer search from [How a heap works](07-06-how-a-heap-works.md) begin.

So do not take a pool mainly for its speed. Take it because it is *predictable*: it has no slow case. And the `malloc` for small chips is often much simpler, without such lists. It searches each time.

```flow alt="Are all blocks of the same size and is there a known maximum? If no, malloc. If yes: do they come and go in any order? Then a pool. Otherwise a fixed array."
Do all blocks have the same size, and do you know the largest number of them? -no-> `malloc`
Do all blocks have the same size, and do you know the largest number of them? -yes-> Do they come and go in any order? -yes-> A pool
Do they come and go in any order? -no-> A fixed array
```

::: in-firmware The standard solution
In firmware, pools are everywhere. All common small operating systems bring them along: they are called *memory pools*, *memory slabs* or *fixed blocks*. Network software for microcontrollers, such as lwIP, takes its packets from pools. The program is the easy part. The difficult question is: how many blocks are enough? One measures the *lowest* number of free blocks during long tests (a low-water mark), and adds a reserve. And one decides beforehand what happens if none is left: throw away the new message, or the oldest one? "It will not happen" is not an answer.
:::

## Mistakes everyone makes [Core]

::: mistake Giving back twice
```c file=twice.c broken
#include <stdio.h>

union slot {
    union slot *next;
    int value;
};

static union slot slots[3];
static union slot *first;

static int *get(void)
{
    union slot *s = first;

    if (s == NULL) {
        return NULL;
    }
    first = s->next;
    return &s->value;
}

static void put(int *value)
{
    union slot *s = (union slot *)value;

    s->next = first;
    first = s;
}

int main(void)
{
    for (int i = 0; i < 3; i++) {
        put(&slots[i].value);
    }

    int *a = get();

    put(a);
    put(a);

    int *b = get();
    int *c = get();

    *b = 10;
    *c = 20;
    printf("%d %d\n", *b, *c);
    return 0;
}
```

```output for=twice.c
20 20
```

**What you see:** `b` and `c` should be 10 and 20. But both are 20.

**Why:** look at what happens to the list, step by step. The place of `a` is number 2:

```layers alt="At the start, first leads to place 2, then 1, then 0. After get, first leads to 1, then 0. After the first put, 2, 1, 0 again. After the second put, the next of place 2 is place 2 itself, so the list is 2, 2, 2 without an end."
After | the list of free places
the start | 2, then 1, then 0
`a = get()` | 1, then 0
first `put(a)` | 2, then 1, then 0
second `put(a)` | 2, then 2, then 2, and so on for ever
`b = get()` and `c = get()` | both get place 2
```

After the second `put(a)`, the `next` of place 2 leads to place 2 itself. So two users get the *same* memory, and overwrite each other's values.

**Fixed:** give back only once. (Setting the pointer to `NULL` afterwards helps only if `put` ignores `NULL`, as `pool_put` in `any-pool.c` does. The simple `put` here would follow it and crash. And a second copy of the pointer would still be there.)

**How to avoid it:** the C library of Linux notices many cases of a double `free` and stops the program. Your pool must do it itself. See "Finding mistakes" below.
:::

::: mistake Still reading after giving back
```c file=after-put.c broken
#include <stdio.h>
#include <string.h>

union slot {
    union slot *next;
    char text[16];
};

static union slot slots[2];
static union slot *first = NULL;

static void put(char *text)
{
    union slot *s = (union slot *)(void *)text;

    s->next = first;
    first = s;
}

int main(void)
{
    char *name = slots[0].text;

    strcpy(name, "Ada Lovelace");
    put(name);
    printf("\"%s\"\n", name);
    return 0;
}
```

```output for=after-put.c
""
```

**What you see:** the name is gone, without any error message.

**Why:** when giving back, the pool writes its `next` over the first eight bytes. Here, it is `NULL`, so eight zeros. With other values, you would see some strange characters.

**Fixed:** first use, then give back.

**How to avoid it:** the same rules of [ownership](07-04-ownership-and-memory-bugs.md) as for `free`. But AddressSanitizer does not help you: for it, all of this is one valid `static` array.
:::

Some shorter ones:

- **Forgetting `pool_init`.** Then `first` is `NULL`, and the pool looks as if no block were free. (This state is called "empty" when one thinks of the free blocks, and "full" when one thinks of the places in use. It is the same thing.)
- **Expecting zeros.** A fetched block contains what the last user left, and in its first eight bytes the old `next`. If you need zeros, use `memset`, or assign a whole structure.
- **Giving a block back to the wrong pool.** At first, nothing happens. Later, one pool hands out memory of the other one.
- **Not checking for `NULL`** because "it is always enough". Test it with a pool of the size 1.

::: wondering
**May a pool grow?** Yes: if no block is free any more, it fetches a new large piece with `malloc` and cuts it up. Many programs on the PC do it this way. But then the maximum is open again.

**Why is the block that was given back last handed out first?** It is the simplest way. And it is good for the [cache](07-08-virtual-memory-and-cache.md): this memory has just been used, so it is probably still there.

**Can several parts of a program that run at the same time share a pool?** Not just like that. If one is interrupted in the middle of `pool_get`, the list gets mixed up. How to protect it is described in Part 15.
:::

::: tip Write the maximum down as a calculation
`enum { SLOTS = 16 };` leaves everybody wondering: why 16? Better: `enum { SENSORS = 3, PER_SENSOR = 4, RESERVE = 4, SLOTS = SENSORS * PER_SENSOR + RESERVE };`. If somebody connects a fourth sensor, the pool grows with it.
:::

::: bug-story Dead beef and bad coffee
In 1994, Jeff Bonwick of the company Sun described a new way to manage the memory in the kernel, the core, of the operating system Solaris. He had noticed something: a kernel constantly fetches the same kinds of things, and often, filling them with their first values costs more time than fetching the memory. So he gave each kind a store of its own, with blocks of equal size. And parts that are always the same at the beginning are not deleted when a block is given back, and so need not be filled in again. In one frequent case, the time fell from 33 to 5.7 millionths of a second.

He called the large pieces of memory that are cut into such blocks "slabs". The name stuck, he writes, because it was more distinctive than "object" or "cache". The idea spread to many other systems, and Linux, too, has a slab allocator today.

One detail makes programmers smile to this day. There is a special mode for finding mistakes, which is slower. In this mode, nothing is kept. Blocks that have been given back are filled with the pattern `0xdeadbeef`, and freshly fetched ones with `0xbaddcafe`. Both are normal hexadecimal numbers, but the digits a to f happen to form words: "dead beef" and "bad cafe". If you see one of them in a debugger at three o'clock in the morning, then you know at once what has happened: somebody is using dead memory, or memory that nobody has filled yet.
:::

## Finding mistakes [Deeper]

A pool can check itself. That makes it slower, so one uses such a version only while testing. (How one switches between two versions with an option of the compiler comes in [Part 9](09-12-conditional-compilation.md).)

```c file=checked.c
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { SLOTS = 8, SLOT_BYTES = 32, PATTERN = 0xA5 };

union slot {
    union slot *next;
    unsigned char bytes[SLOT_BYTES];
};

static union slot slots[SLOTS];
static union slot *first;

static bool is_free(const union slot *s)
{
    for (const union slot *f = first; f != NULL; f = f->next) {
        if (f == s) {
            return true;
        }
    }
    return false;
}

static bool belongs_to_pool(const void *block)
{
    for (int i = 0; i < SLOTS; i++) {
        if (block == (const void *)&slots[i]) {
            return true;
        }
    }
    return false;
}

static void pool_put(void *block)
{
    assert(belongs_to_pool(block));

    union slot *s = block;

    assert(!is_free(s));                            /* given back twice? */
    memset(s->bytes, PATTERN, sizeof s->bytes);
    s->next = first;
    first = s;
}

static void *pool_get(void)
{
    union slot *s = first;

    if (s == NULL) {
        return NULL;
    }
    first = s->next;
    for (size_t i = sizeof s->next; i < sizeof s->bytes; i++) {
        assert(s->bytes[i] == PATTERN);             /* written after giving back? */
    }
    return s;
}

int main(void)
{
    for (int i = 0; i < SLOTS; i++) {
        pool_put(&slots[i]);
    }

    unsigned char *a = pool_get();

    assert(a != NULL);
    printf("a fresh block contains %02x\n", a[20]);
    pool_put(a);
    printf("all checks passed\n");
    return 0;
}
```

```output for=checked.c
a fresh block contains a5
all checks passed
```

Three checks: does the block belong to this pool, is it already free, and has somebody written into it while it was free? (The first eight bytes are not checked, because the pool itself keeps its `next` there.) The pattern has a second advantage: if you see the value `a5a5a5a5` in the debugger, you know at once that somebody is using memory that has been given back.

AddressSanitizer can also be taught to recognise pools. The header `sanitizer/asan_interface.h` has two calls for this. At the end of `pool_put`, `ASAN_POISON_MEMORY_REGION(s, sizeof *s);` marks the block as forbidden. After that, every access to it is reported, just as after `free`. At the beginning of `pool_get`, `ASAN_UNPOISON_MEMORY_REGION(s, sizeof *s);` allows it again, because the pool itself has to read the `next` in it.

## Handles with a number [Deeper]

Instead of an address, a pool can hand out a *number*: the index of the place. This is safer, because an index can be checked. And if each place also counts how many times it has been given back, its *generation*, then the pool recognises old handles. The handle contains the generation at the moment of fetching. If the place has been given back since then, the two numbers no longer match:

```c file=generation.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { SLOTS = 4 };

struct handle {
    uint16_t index;
    uint16_t generation;
};

static struct {
    uint16_t generation;
    bool used;
    int value;
} slots[SLOTS];

static bool get(struct handle *h)
{
    for (uint16_t i = 0; i < SLOTS; i++) {
        if (!slots[i].used) {
            slots[i].used = true;
            *h = (struct handle){.index = i, .generation = slots[i].generation};
            return true;
        }
    }
    return false;
}

/* NULL if the handle is no longer valid */
static int *value_of(struct handle h)
{
    if (h.index >= SLOTS || !slots[h.index].used
        || slots[h.index].generation != h.generation) {
        return NULL;
    }
    return &slots[h.index].value;
}

static bool put(struct handle h)
{
    if (value_of(h) == NULL) {
        return false;
    }
    slots[h.index].used = false;
    slots[h.index].generation++;
    return true;
}

int main(void)
{
    struct handle old = {0};
    struct handle new = {0};

    if (!get(&old) || !put(old) || !get(&new)) {
        return 1;
    }
    printf("same place: %s\n", old.index == new.index ? "yes" : "no");
    printf("old handle valid: %s\n", value_of(old) != NULL ? "yes" : "no");
    printf("new handle valid: %s\n", value_of(new) != NULL ? "yes" : "no");
    printf("put the old one again: %s\n", put(old) ? "yes" : "refused");
    return 0;
}
```

```output for=generation.c
same place: yes
old handle valid: no
new handle valid: yes
put the old one again: refused
```

Game engines work like this, because there, a rocket often still refers to a target that no longer exists. The search with `used` could be replaced with a free list of indices.

## The exact rules [Expert]

- Converting a pointer to a union into a pointer to one of its members, and back, is explicitly allowed in the standard.
- Writing to `s->next` makes `next` the valid member of the union. The bytes of the message that lie under it are overwritten, and the rest has unspecified values.
- Memory from `malloc` has no type of its own. What you write into it decides which type it contains, and you may write something else later. So a block may be a `struct free_block` at first and a `struct event` after that. An array that was declared as `unsigned char` always remains an array of `unsigned char`, and strictly speaking, one must not store other types in it. It is common all the same, and the usual compilers support it. If you want to be strict, use a union as in `pool.c`, or memory from `malloc`.
- Comparing two pointers with `<` in order to find out whether a block belongs to a pool is undefined if they do not point into the same array. `==` is always allowed. That is why `belongs_to_pool` compares for equality.
- `alignas(max_align_t)` is enough for all normal types. If a type needs more, write its alignment there, for example `alignas(64)`.

## Exercises [Core]

Save your answers in `my-work/08-10/`, and check them from there with
`python3 ../../tools/try.py 08-10 1`.

::: exercise 1 Predict, then change
The pool hands out numbers in place of addresses. `next[i]` is the number of the place that is free after place `i`, and -1 means the end. What does this program print?

```c file=ex1-start.c
#include <stdio.h>

static int next[4] = {1, 2, 3, -1};
static int first = 0;

static int get(void)
{
    int i = first;

    if (i >= 0) {
        first = next[i];
    }
    return i;
}

static void put(int i)
{
    next[i] = first;
    first = i;
}

int main(void)
{
    int a = get();
    int b = get();

    printf("%d %d\n", a, b);
    put(a);
    put(b);
    printf("%d ", get());
    printf("%d ", get());
    printf("%d\n", get());
    return 0;
}
```

```output for=ex1-start.c predict
0 1
1 0 2
```

Save it as `ex1.c`. Swap two lines so that the second line of the output is `0 1 2`.

::: hint
Which place is at the front of the list after `put(a); put(b);`?
:::

::: hint
What was given back last comes first.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

static int next[4] = {1, 2, 3, -1};
static int first = 0;

static int get(void)
{
    int i = first;

    if (i >= 0) {
        first = next[i];
    }
    return i;
}

static void put(int i)
{
    next[i] = first;
    first = i;
}

int main(void)
{
    int a = get();
    int b = get();

    printf("%d %d\n", a, b);
    put(b);
    put(a);
    printf("%d ", get());
    printf("%d ", get());
    printf("%d\n", get());
    return 0;
}
```

```output for=ex1.c
0 1
0 1 2
```

With numbers in place of addresses, a free list needs only one byte per place if there are at most 255 of them. This is popular on small chips.
:::
:::

::: exercise 2 Complete the pool
Complete `pool_init`, `pool_get` and `pool_put` for points. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stddef.h>
#include <stdio.h>

struct point {
    double x;
    double y;
};

enum { SLOTS = 3 };

union slot {
    union slot *next;
    struct point point;
};

struct pool {
    union slot slots[SLOTS];
    union slot *first;
};

static void pool_init(struct pool *p)
{
    /* your code here */
}

static struct point *pool_get(struct pool *p)
{
    /* your code here */
}

static void pool_put(struct pool *p, struct point *point)
{
    /* your code here */
}

int main(void)
{
    struct pool pool;
    struct point *p[SLOTS];

    pool_init(&pool);
    for (int i = 0; i < SLOTS; i++) {
        p[i] = pool_get(&pool);
        assert(p[i] != NULL);
        *p[i] = (struct point){i, i * 2};
    }
    assert(pool_get(&pool) == NULL);
    assert(p[0]->y == 0 && p[1]->y == 2 && p[2]->y == 4);
    pool_put(&pool, p[1]);
    assert(pool_get(&pool) == p[1]);
    assert(pool_get(&pool) == NULL);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Try to write it without looking at `pool.c`. Draw the list on paper: `first`, and an arrow from each free place to the next one.
:::

::: hint
`pool_init` can simply set `first` to `NULL`, and then call `pool_put` for each place. (Then `pool_put` must stand above it in the file.)
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stddef.h>
#include <stdio.h>

struct point {
    double x;
    double y;
};

enum { SLOTS = 3 };

union slot {
    union slot *next;
    struct point point;
};

struct pool {
    union slot slots[SLOTS];
    union slot *first;
};

static struct point *pool_get(struct pool *p)
{
    union slot *s = p->first;

    if (s == NULL) {
        return NULL;
    }
    p->first = s->next;
    return &s->point;
}

static void pool_put(struct pool *p, struct point *point)
{
    union slot *s = (union slot *)point;

    s->next = p->first;
    p->first = s;
}

static void pool_init(struct pool *p)
{
    p->first = NULL;
    for (int i = 0; i < SLOTS; i++) {
        pool_put(p, &p->slots[i].point);
    }
}

int main(void)
{
    struct pool pool;
    struct point *p[SLOTS];

    pool_init(&pool);
    for (int i = 0; i < SLOTS; i++) {
        p[i] = pool_get(&pool);
        assert(p[i] != NULL);
        *p[i] = (struct point){i, i * 2};
    }
    assert(pool_get(&pool) == NULL);
    assert(p[0]->y == 0 && p[1]->y == 2 && p[2]->y == 4);
    pool_put(&pool, p[1]);
    assert(pool_get(&pool) == p[1]);
    assert(pool_get(&pool) == NULL);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the bullets
In a game, there are at most 3 bullets. The program should print `3 shots, then empty`, and then `ok`. It has three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <stddef.h>

enum { BULLETS = 3 };

struct bullet {
    int x;
    int y;
};

union slot {
    union slot *next;
    struct bullet bullet;
};

static union slot slots[BULLETS];
static union slot *first;

static void put(struct bullet *b)
{
    union slot *s = (union slot *)b;

    first = s;
    s->next = first;
}

static struct bullet *get(void)
{
    union slot *s = first;

    first = s->next;
    if (s == NULL) {
        return NULL;
    }
    return &s->bullet;
}

int main(void)
{
    int shots = 0;

    for (int i = 0; i <= BULLETS; i++) {
        put(&slots[i].bullet);
    }
    while (shots < 10 && get() != NULL) {
        shots++;
    }
    printf("%d shots, then empty\n", shots);
    put(&slots[1].bullet);
    printf("%s\n", get() == &slots[1].bullet && get() == NULL ? "ok" : "wrong");
    return 0;
}
```

::: hint
In `put`, two lines are in the wrong order. What does `s->next` point to?
:::

::: hint
What happens in `get` if the list is empty? And how many places does the loop in `main` go through?
:::

::: solution
```c file=ex3.c
#include <stdio.h>
#include <stddef.h>

enum { BULLETS = 3 };

struct bullet {
    int x;
    int y;
};

union slot {
    union slot *next;
    struct bullet bullet;
};

static union slot slots[BULLETS];
static union slot *first;

static void put(struct bullet *b)
{
    union slot *s = (union slot *)b;

    s->next = first;
    first = s;
}

static struct bullet *get(void)
{
    union slot *s = first;

    if (s == NULL) {
        return NULL;
    }
    first = s->next;
    return &s->bullet;
}

int main(void)
{
    int shots = 0;

    for (int i = 0; i < BULLETS; i++) {
        put(&slots[i].bullet);
    }
    while (shots < 10 && get() != NULL) {
        shots++;
    }
    printf("%d shots, then empty\n", shots);
    put(&slots[1].bullet);
    printf("%s\n", get() == &slots[1].bullet && get() == NULL ? "ok" : "wrong");
    return 0;
}
```

```output for=ex3.c
3 shots, then empty
ok
```

With the wrong order in `put`, each place points to itself. Then the pool would hand out the same bullet for ever. That is why the loop has the limit 10.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with a waiting list for a doctor's practice. There are at most 5 patients. Each patient is an entry from a pool. The entries of those who are waiting form a linked list, a *queue*: new ones are added at the end, and the next one is taken from the front. So whoever came first is called first. A line of the input is either

- `+ Name` (one word, at most 15 letters): the patient comes. If there is no free entry left: `full, sorry Name`.
- `-`: the next one is called: `Name, please`. If nobody is waiting: `nobody waiting`.

At the end of the input, print how many are still waiting. Do without `malloc`.

```
+ Ada
+ Bob
-
Ada, please
+ Cleo
-
Bob, please
1 waiting
```

(The lines with `+` and `-` are typed.)

::: hint
In the entry, you need `next` in both states: for the free list and for the queue. So here, a normal structure with a `next` and a name is enough, and no union.
:::

::: hint
For the queue, remember two pointers: `head` leads to the patient who will be called first, and `tail` to the one who came last. When adding: if `tail` is `NULL`, nobody is waiting, and the new one is also the `head`. When taking the last patient away, set `tail` to `NULL` as well. Read with `scanf(" %c", &what)`, and for `+` with `scanf("%15s", name)`.
:::

::: solution
```c file=ex4.c input="+ Ada\n+ Bob\n-\n+ Cleo\n-\n"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

enum { PLACES = 5 };

struct patient {
    struct patient *next;       /* in the free list or in the queue */
    char name[16];
};

static struct patient places[PLACES];
static struct patient *first_free;
static struct patient *head;
static struct patient *tail;

static void put(struct patient *p)
{
    p->next = first_free;
    first_free = p;
}

static struct patient *get(void)
{
    struct patient *p = first_free;

    if (p != NULL) {
        first_free = p->next;
    }
    return p;
}

static void arrive(const char *name)
{
    struct patient *p = get();

    if (p == NULL) {
        printf("full, sorry %s\n", name);
        return;
    }
    strcpy(p->name, name);
    p->next = NULL;
    if (tail == NULL) {
        head = p;
    } else {
        tail->next = p;
    }
    tail = p;
}

static void call_next(void)
{
    struct patient *p = head;

    if (p == NULL) {
        printf("nobody waiting\n");
        return;
    }
    head = p->next;
    if (head == NULL) {
        tail = NULL;
    }
    printf("%s, please\n", p->name);
    put(p);
}

int main(void)
{
    char what = ' ';
    char name[16] = "";
    int waiting = 0;

    for (int i = 0; i < PLACES; i++) {
        put(&places[i]);
    }
    while (scanf(" %c", &what) == 1) {
        if (what == '-') {
            call_next();
        } else if (what == '+' && scanf("%15s", name) == 1) {
            arrive(name);
        }
    }
    for (const struct patient *p = head; p != NULL; p = p->next) {
        waiting++;
    }
    printf("%d waiting\n", waiting);
    return 0;
}
```

```output for=ex4.c
+ Ada
+ Bob
-
Ada, please
+ Cleo
-
Bob, please
1 waiting
```

```output for=ex4.c input="-\n+ A\n+ B\n+ C\n+ D\n+ E\n+ F\n-\n+ F\n"
-
nobody waiting
+ A
+ B
+ C
+ D
+ E
+ F
full, sorry F
-
A, please
+ F
5 waiting
```

`strcpy` is safe here, because `scanf` reads at most 15 letters. Each entry wanders back and forth between two lists all day long, and no memory is ever requested.
:::
:::

::: challenge 5 A pool that grows
Extend the pool for any size. If it is empty, it fetches a new *chunk* from `malloc` with space for 100 blocks, and cuts it up. The chunks hang in a list of their own, so that `pool_destroy` can give everything back.

- `bool pool_init(struct pool *p, size_t block_size)` rounds the size up to a multiple of `alignof(max_align_t)`
- `void *pool_get(struct pool *p)`, `NULL` only if `malloc` fails
- `void pool_put(struct pool *p, void *block)`
- `void pool_destroy(struct pool *p)`

Fetch 250 blocks of 24 bytes, write a number into each, check them all, give all back, fetch 250 again, and print after each round how many chunks there are. (For that, go through the list of chunks and count.) Valgrind should not find anything.

```
3 chunks
still 3 chunks
```

::: hint
A chunk is a structure with a flexible array: `struct chunk { struct chunk *next; alignas(max_align_t) unsigned char bytes[]; };`.
:::

::: hint
Only add new blocks to the free list when it is empty. For the size of a chunk: `sizeof(struct chunk) + 100 * block_size`. This multiplication can overflow, so refuse a block size that is too large in `pool_init`.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { PER_CHUNK = 100 };

struct free_block {
    struct free_block *next;
};

struct chunk {
    struct chunk *next;
    alignas(max_align_t) unsigned char bytes[];
};

struct pool {
    struct free_block *first;
    struct chunk *chunks;
    size_t block_size;
};

static bool pool_init(struct pool *p, size_t block_size)
{
    const size_t align = alignof(max_align_t);

    if (block_size == 0 || block_size > (SIZE_MAX - sizeof(struct chunk)) / PER_CHUNK - align) {
        return false;
    }
    /* a multiple of the alignment is always large enough for a pointer */
    *p = (struct pool){.block_size = (block_size + align - 1) / align * align};
    return true;
}

static void pool_put(struct pool *p, void *block)
{
    struct free_block *b = block;

    if (b != NULL) {
        b->next = p->first;
        p->first = b;
    }
}

static bool pool_grow(struct pool *p)
{
    struct chunk *c = malloc(sizeof *c + PER_CHUNK * p->block_size);

    if (c == NULL) {
        return false;
    }
    c->next = p->chunks;
    p->chunks = c;
    for (size_t i = 0; i < PER_CHUNK; i++) {
        pool_put(p, c->bytes + i * p->block_size);
    }
    return true;
}

static void *pool_get(struct pool *p)
{
    if (p->first == NULL && !pool_grow(p)) {
        return NULL;
    }

    struct free_block *b = p->first;

    p->first = b->next;
    return b;
}

static void pool_destroy(struct pool *p)
{
    while (p->chunks != NULL) {
        struct chunk *next = p->chunks->next;

        free(p->chunks);
        p->chunks = next;
    }
    p->first = NULL;
}

static int chunk_count(const struct pool *p)
{
    int count = 0;

    for (const struct chunk *c = p->chunks; c != NULL; c = c->next) {
        count++;
    }
    return count;
}

struct item {
    double value;
    int number;
    int spare;
    void *extra;
};

int main(void)
{
    enum { ITEMS = 250 };
    struct pool pool;
    struct item *items[ITEMS];

    if (!pool_init(&pool, sizeof(struct item))) {
        return 1;
    }
    for (int round = 0; round < 2; round++) {
        for (int i = 0; i < ITEMS; i++) {
            items[i] = pool_get(&pool);
            if (items[i] == NULL) {
                pool_destroy(&pool);
                return 1;
            }
            *items[i] = (struct item){.number = i};
        }
        for (int i = 0; i < ITEMS; i++) {
            assert(items[i]->number == i);
        }
        printf("%s%d chunks\n", round == 0 ? "" : "still ", chunk_count(&pool));
        for (int i = 0; i < ITEMS; i++) {
            pool_put(&pool, items[i]);
        }
    }
    pool_destroy(&pool);
    return 0;
}
```

```output for=ex5.c
3 chunks
still 3 chunks
```

This is a small version of what many large programs have in them: few large requests to `malloc`, and a fast pool of their own on top.
:::
:::

## Quiz [Core]

```quiz
Q: What does `pool_get` have to do in a pool with a free list?
- [ ] Go through all the blocks until one is free :: This is the simple version with `used`.
- [x] Take the first free block, and make its `next` the new first one :: Yes. Two steps, no matter how large the pool is.
- [ ] Ask the operating system for memory :: All the memory is there from the beginning.
why: The list contains only free blocks, so the first one always fits.

Q: Why can a pool not become fragmented?
- [ ] Because it tidies up regularly :: It never moves anything.
- [ ] Because it uses `malloc` cleverly :: It mostly does not use `malloc` at all.
- [x] Because all blocks have the same size :: Yes. Every free place fits every request.
why: Gaps are only a problem if they are too small for something.

Q: Somebody gives the same block back twice. What happens in a simple pool?
- [ ] The program is stopped, as with `free` :: Only if you have built in a check.
- [ ] Nothing, the second time is ignored :: The pool does not notice that it was already free.
- [x] Later, two users get the same memory :: Yes, and they overwrite each other's data.
why: The block is in the list twice.

Q: When is `malloc` the better choice?
- [x] If sizes and numbers are not known beforehand :: Yes. This is what it was made for.
- [ ] If the program has to run for months without interruption :: There, a pool is an advantage.
- [ ] If all blocks have the same size :: This speaks for a pool.
why: A pool is good at one thing, and `malloc` is reasonable at everything.
```

## Summary [Core]

::: summary
- A pool contains a fixed number of equal blocks. Fetching and giving back always take equally long, and nothing gets fragmented.
- The free blocks form a linked list, whose `next` lies in the free blocks themselves.
- With a union of `next` and content, this is clean: the address of the content is also that of the place.
- A block must have room for a pointer and be aligned.
- Pools do not check anything: giving back twice and using something after giving it back remain silent. Build in checks for testing.
- Decide beforehand what happens if no block is free any more.

| To do this | Write this |
|---|---|
| a place in the pool | `union slot { union slot *next; struct message message; };` |
| fetch | `s = p->first; p->first = s->next;` |
| give back | `s->next = p->first; p->first = s;` |
| recognise "full" | `p->first == NULL` |
| find accesses after giving back | fill with a pattern when giving back |
:::

With this, you have all the tools of this part: structures, enums, unions, lists, handles and pools. In the wrap-up, the thermostat gets a thorough tidy-up. Its many loose variables become a few well-named types, and you will see how much easier it is to read after that.
