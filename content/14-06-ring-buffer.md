# Ring buffer

This is a queue in an array with four places. `in` is the place for the next value, `out` the place of the oldest one. Both begin again at 0 after the last place:

```c file=vanished.c broken
#include <stdio.h>

enum { SIZE = 4 };

static int items[SIZE];
static int in = 0;
static int out = 0;

static void put(int value)
{
    items[in] = value;
    in = (in + 1) % SIZE;
}

int main(void)
{
    for (int i = 1; i <= 4; i++) {
        put(i * 10);
        printf("%d put in, the queue is %s\n", i, in == out ? "empty" : "not empty");
    }
    return 0;
}
```

```output for=vanished.c
1 put in, the queue is not empty
2 put in, the queue is not empty
3 put in, the queue is not empty
4 put in, the queue is empty
```

Three values are put in, and all is well. With the fourth one, the queue is suddenly *empty*. All four values are still in the array, but nobody will ever take them out.

The side that takes values out would look at `in` and `out`, believe that nothing is there, and take nothing.

Look at the condition: `in == out` is supposed to mean "empty". At the beginning, both are 0. But after four values, `in` has gone round once and is 0 again. Now the queue is full, and the two indexes look exactly the same.

This is the classic problem of the ring buffer. There are three solutions, and one of them has a wonderful property: with it, an interrupt and the main program can use the same queue without ever blocking each other.

::: goals
- Build a ring buffer that can tell full from empty
- Choose what happens when it is full
- Say why a size that is a power of two is practical
- Connect one producer and one consumer without a lock
:::

## Round and round [Core]

You built your first ring in [Part 5](05-99-wrap-up.md), for the last twelve temperatures. There, new values always replaced the oldest ones. Now the ring becomes a real queue. Its advantages over a linked list: no `malloc`, a fixed amount of memory, and everything lies in one piece.

The side that puts values in is called the **producer**, and the one that takes them out the **consumer**. In the picture, `in` and `out` are places, as in the program above:

```memory-diagram title="A ring with 4 places"
# After putting in 10, 20, 30
[ring]
items[0] | 1000 | 10
items[1] | 1004 | 20
items[2] | 1008 | 30
items[3] | 1012 | -
in | 1016 | 3
out | 1020 | 0
# 10 and 20 were taken out. The numbers are still there, but only place 2 counts
[ring]
items[0] | 1000 | 10
items[1] | 1004 | 20
items[2] | 1008 | 30
items[3] | 1012 | -
in | 1016 | 3
out | 1020 | 2
# 40 and 50 were put in: 40 at place 3, and 50 at place 0 again
[ring]
items[0] | 1000 | 50
items[1] | 1004 | 20
items[2] | 1008 | 30
items[3] | 1012 | 40
in | 1016 | 1
out | 1020 | 2
```

Nothing is ever moved. In the last stage, the queue contains 30, 40, 50, in this order: from `out` to the end of the array, and then from its beginning up to `in`.

::: mental-model The round table, now with guests
In Part 5, a cook went round a table and replaced the oldest cakes. Now, a guest goes round behind the cook, and takes one cake after the other. The cook must not overtake the guest, otherwise cakes are lost that nobody has eaten. And the guest must not overtake the cook, otherwise the guest takes an old plate.

If both stand at the same plate, one cannot see: has the guest just caught up with the cook (nothing left), or has the cook just caught up with the guest (no room left)?

**Where this breaks down:** at a table, one can look at the plate. A place in an array always contains *some* number.
:::

## Full or empty? Three solutions [Core]

| Solution | Empty | Full | Price |
|---|---|---|---|
| 1. count the values | `count == 0` | `count == SIZE` | a third variable, changed by both sides |
| 2. leave one place free | `in == out` | `(in + 1) % SIZE == out` | one place is never used |
| 3. let the indexes run on | `in == out` | `in - out == SIZE` | SIZE must be a power of two |

**Solution 1** is the easiest to understand. For a queue that is used by only one part of the program, take this one.

**Solution 2** says: stop if `in` would become equal to `out` with the next value. So a ring with 4 places holds only three values, and the case "both are equal" always means empty.

**Solution 3** is the most elegant. `in` and `out` are never set back. They are unsigned counters: how many values have *ever* been put in, and how many have ever been taken out. The difference is the number of values in the queue. Only when accessing the array is the place calculated: `in % SIZE`.

```c file=ring.h
#ifndef RING_H
#define RING_H

#include <stdbool.h>

enum { RING_SIZE = 8 };         /* must be a power of two */

_Static_assert((RING_SIZE & (RING_SIZE - 1)) == 0, "RING_SIZE must be a power of two");

/* A queue with a fixed size. Begin with: struct ring r = {0}; */
struct ring {
    int items[RING_SIZE];
    unsigned int in;            /* how many were ever put in */
    unsigned int out;           /* how many were ever taken out */
};

static inline unsigned int ring_count(const struct ring *r)
{
    return r->in - r->out;
}

/* false if it is full */
static inline bool ring_put(struct ring *r, int item)
{
    if (ring_count(r) == RING_SIZE) {
        return false;
    }
    r->items[r->in % RING_SIZE] = item;
    r->in++;
    return true;
}

/* false if it is empty */
static inline bool ring_take(struct ring *r, int *item)
{
    if (ring_count(r) == 0) {
        return false;
    }
    *item = r->items[r->out % RING_SIZE];
    r->out++;
    return true;
}

#endif
```

```c file=use-ring.c flags="-Wshadow -Wconversion"
#include <limits.h>
#include <stdio.h>
#include "ring.h"

int main(void)
{
    /* The counters begin shortly before their largest value. */
    struct ring r = {.in = UINT_MAX - 5, .out = UINT_MAX - 5};
    int item = 0;
    int refused = 0;

    for (int i = 1; i <= 10; i++) {
        if (!ring_put(&r, i)) {
            refused++;
        }
    }
    printf("in = %u, out = %u, %u in the ring, %d refused\n",
           r.in, r.out, ring_count(&r), refused);
    while (ring_take(&r, &item)) {
        printf("%d ", item);
    }
    printf("\n");
    return 0;
}
```

```output for=use-ring.c
in = 2, out = 4294967290, 8 in the ring, 2 refused
1 2 3 4 5 6 7 8
```

But what happens when a counter reaches its largest value? The program has tried just that: the counters begin 5 before the end. `in` has wrapped around and is now 2, while `out` is still enormous. And the difference `2 - 4294967290` is right all the same: 8. Unsigned numbers calculate like a clock, and between 22 o'clock and 3 o'clock, there are five hours, although 3 is smaller than 22.

### Why a power of two?

The place is `in % SIZE`. When `in` wraps from 4,294,967,295 to 0, the places must go on without a jump. With SIZE 8, this is so: 4,294,967,295 % 8 is 7, and then comes 0. With SIZE 10, it would be 5, and then 0, although 6 should follow. The ring would suddenly jump. The counter has 2³² = 4,294,967,296 different values. If SIZE divides this number without a remainder, the last value belongs to the last place, and there is no jump. This is so for every power of two, and for nothing else.

There is a second advantage. For powers of two, the remainder is a simple mask, `in & (SIZE - 1)`, and no slow division. The compiler does this by itself, because SIZE is a constant and the counter is unsigned. So you can write the clear form with `%`.

The `_Static_assert` in the header makes sure that nobody changes the size to 10 one day.

```quiz
Q: A ring according to solution 3 has 16 places. `in` is 5, and `out` is 4294967291. How many values are in it?
- [ ] That is impossible, `out` must not be larger than `in` :: `in` has wrapped around, and `out` not yet.
- [x] 10 :: Yes. From 4294967291 to the largest value there are 5 steps up to 0, and then 5 more.
- [ ] 4294967286 :: The subtraction is made with unsigned numbers and wraps around, too.
why: `in - out` is always right, as long as there are fewer than 2³² values in the ring.
```

## When it is full [Core]

`ring_put` refuses. This is right if no value may be lost, for example commands. But for readings, the newest ones are often more important. Then the oldest one is given up:

```c file=latest.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "ring.h"

/* Always succeeds. If the ring is full, the oldest value is lost. */
static void ring_put_over(struct ring *r, int item)
{
    if (ring_count(r) == RING_SIZE) {
        r->out++;
    }
    ring_put(r, item);
}

int main(void)
{
    struct ring r = {.in = 0};
    int item = 0;

    for (int i = 1; i <= 20; i++) {
        ring_put_over(&r, i);
    }
    while (ring_take(&r, &item)) {
        printf("%d ", item);
    }
    printf("\n");
    return 0;
}
```

```output for=latest.c
13 14 15 16 17 18 19 20
```

The last eight of twenty have remained. `out++` is enough for giving up one value. It need not be deleted. (Here, the producer changes `out`. Remember that for later: it is only allowed if producer and consumer cannot interrupt each other.)

A program should also *notice* that something was lost. A counter "so many values were refused or overwritten" costs one line. Later, it tells you whether the ring is large enough.

How large should it be? Ask for the longest pause of the consumer. Take a serial interface with a usual speed, 11,520 bytes per second, and the main program is sometimes busy with something else for 10 milliseconds. In this time, 115 bytes arrive. So take 128, or better 256, to have a reserve.

## One puts in, one takes out [Core]

Now to the special property. Look at who *changes* what in solution 3:

- The producer changes only `in`, and writes into places that are free. The consumer does not look at these.
- The consumer changes only `out`.

No variable is written by both. So nobody can overwrite the work of the other one. With solution 1, this would be different: both change `count`, and `count++` consists of three steps. An interrupt between them, and the number is wrong for ever.

But two conditions must hold. The other side must see the changes *in the right order*: first the value in the array, and only then the new counter. And the counter itself must be read and written in one piece. You know the tools from [Memory ordering](13-14-memory-ordering.md): an atomic variable, `release` when announcing, and `acquire` when looking.

```c file=tsan-threads.h hidden
#ifndef TSAN_THREADS_H
#define TSAN_THREADS_H

/* Replaces <threads.h> for tests with ThreadSanitizer, which knows only
   the functions of POSIX. Contains only what our programs need. */
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

enum { thrd_success, thrd_error, thrd_nomem };
enum { mtx_plain };

typedef pthread_t thrd_t;
typedef pthread_mutex_t mtx_t;
typedef pthread_cond_t cnd_t;

/* C23 declares these two in <stdlib.h> as well: take other names. */
#define once_flag tsan_once_flag
#define call_once tsan_call_once
#undef ONCE_FLAG_INIT
#define ONCE_FLAG_INIT PTHREAD_ONCE_INIT
typedef pthread_once_t once_flag;
typedef int (*thrd_start_t)(void *);

struct tsan_start {
    thrd_start_t function;
    void *argument;
};

static void *tsan_run(void *p)
{
    struct tsan_start s = *(struct tsan_start *)p;

    free(p);
    return (void *)(intptr_t)s.function(s.argument);
}

static inline int thrd_create(thrd_t *t, thrd_start_t function, void *argument)
{
    struct tsan_start *s = malloc(sizeof *s);

    if (s == NULL) {
        return thrd_nomem;
    }
    *s = (struct tsan_start){function, argument};
    if (pthread_create(t, NULL, tsan_run, s) != 0) {
        free(s);
        return thrd_error;
    }
    return thrd_success;
}

static inline int thrd_join(thrd_t t, int *result)
{
    void *value = NULL;

    if (pthread_join(t, &value) != 0) {
        return thrd_error;
    }
    if (result != NULL) {
        *result = (int)(intptr_t)value;
    }
    return thrd_success;
}

static inline int mtx_init(mtx_t *m, int type)
{
    (void)type;
    return pthread_mutex_init(m, NULL) == 0 ? thrd_success : thrd_error;
}

static inline int mtx_lock(mtx_t *m) { return pthread_mutex_lock(m) == 0 ? thrd_success : thrd_error; }
static inline int mtx_unlock(mtx_t *m) { return pthread_mutex_unlock(m) == 0 ? thrd_success : thrd_error; }
static inline void mtx_destroy(mtx_t *m) { pthread_mutex_destroy(m); }
static inline int cnd_init(cnd_t *c) { return pthread_cond_init(c, NULL) == 0 ? thrd_success : thrd_error; }
static inline int cnd_wait(cnd_t *c, mtx_t *m) { return pthread_cond_wait(c, m) == 0 ? thrd_success : thrd_error; }
static inline int cnd_signal(cnd_t *c) { return pthread_cond_signal(c) == 0 ? thrd_success : thrd_error; }
static inline int cnd_broadcast(cnd_t *c) { return pthread_cond_broadcast(c) == 0 ? thrd_success : thrd_error; }
static inline void cnd_destroy(cnd_t *c) { pthread_cond_destroy(c); }
static inline void call_once(once_flag *f, void (*function)(void)) { pthread_once(f, function); }
int nanosleep(const struct timespec *t, struct timespec *rest);    /* POSIX */
static inline void thrd_yield(void) { sched_yield(); }
static inline int thrd_sleep(const struct timespec *t, struct timespec *rest) { return nanosleep(t, rest); }

#endif
```

```c file=spsc.h
#ifndef SPSC_H
#define SPSC_H

#include <stdatomic.h>
#include <stdbool.h>

enum { SPSC_SIZE = 64 };        /* must be a power of two */

/* For exactly ONE producer and ONE consumer. They may be two threads,
   or an interrupt function and the main program. */
struct spsc {
    int items[SPSC_SIZE];
    atomic_uint in;             /* written only by the producer */
    atomic_uint out;            /* written only by the consumer */
};

/* Only the producer calls this. false if it is full. */
static inline bool spsc_put(struct spsc *q, int item)
{
    unsigned int in = atomic_load_explicit(&q->in, memory_order_relaxed);
    unsigned int out = atomic_load_explicit(&q->out, memory_order_acquire);

    if (in - out == SPSC_SIZE) {
        return false;
    }
    q->items[in % SPSC_SIZE] = item;
    atomic_store_explicit(&q->in, in + 1, memory_order_release);
    return true;
}

/* Only the consumer calls this. false if it is empty. */
static inline bool spsc_take(struct spsc *q, int *item)
{
    unsigned int out = atomic_load_explicit(&q->out, memory_order_relaxed);
    unsigned int in = atomic_load_explicit(&q->in, memory_order_acquire);

    if (in == out) {
        return false;
    }
    *item = q->items[out % SPSC_SIZE];
    atomic_store_explicit(&q->out, out + 1, memory_order_release);
    return true;
}

#endif
```

```c file=two-threads.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <threads.h>
#include "spsc.h"

enum { LAST = 100000 };

static struct spsc queue;

static int producer(void *unused)
{
    (void)unused;
    for (int i = 1; i <= LAST; i++) {
        while (!spsc_put(&queue, i)) {
            thrd_yield();
        }
    }
    return 0;
}

int main(void)
{
    thrd_t helper;
    int expected = 1;
    int wrong = 0;

    if (thrd_create(&helper, producer, NULL) != thrd_success) {
        return 1;
    }
    while (expected <= LAST) {
        int item = 0;

        if (!spsc_take(&queue, &item)) {
            thrd_yield();
            continue;
        }
        if (item != expected) {
            wrong++;
        }
        expected++;
    }
    thrd_join(helper, NULL);
    printf("%d values, %d in the wrong order\n", expected - 1, wrong);
    return 0;
}
```

```output for=two-threads.c
100000 values, 0 in the wrong order
```

ThreadSanitizer has nothing to complain about either. (As in [Threads](13-11-threads.md), the folder `tsan` contains a header that adapts `<threads.h>` for it.)

```console setup="mkdir tsan; cp tsan-threads.h tsan/threads.h"
$ gcc -std=c17 -g -fsanitize=thread -Itsan two-threads.c -o two-threads && ./two-threads
100000 values, 0 in the wrong order
```

Go through `spsc_put` step by step. (`spsc_take` does the same with the two counters exchanged.)

1. The producer reads its own counter. Nobody else changes it, so `relaxed` is enough.
2. It reads the counter of the other side with `acquire`, and checks whether the ring is full. The consumer has written this counter with `release`, after reading the value. So the two belong together, and the place is really free.
3. It writes the value into a place that the consumer does not look at yet.
4. It announces it with `release`. Whoever sees the new `in` also sees the value.

Such a queue is called **SPSC**, *single producer, single consumer*. If two threads put things in, both could read the same `in` in step 1, and write to the same place. Then a lock is necessary, or a much more complicated method.

(If you are unsure about the orders, use plain `atomic_load` and `atomic_store`. They are a little slower and always right.)

::: in-firmware The most important queue of all
An interrupt function receives a byte from a serial interface, puts it into the ring and returns. The main program takes the bytes out whenever it has time. No interrupts are switched off, and nobody waits. In Part 17, you will write a driver for a serial interface that is built exactly like this.

On a Cortex-M3, reading and writing an aligned 32-bit number is one single instruction. So `atomic_uint` costs nothing additional there, except that the compiler has to keep the order. `volatile` alone would not be enough: `items` is not volatile, and the compiler could write the value *after* the counter.
:::

::: fun-fact Six million orders per second, on one thread
Around 2010, the company LMAX in London built a platform for trading. Usually, orders came in one by one, but sometimes, hundreds of them arrived within a single microsecond. And each one could change the price for the next one. At first, the developers did what everybody recommends for speed: distribute the work over many threads that hand each other jobs through queues.

It was too slow. They measured, and found out that the queues themselves were the problem. The threads spent their time disturbing each other at the places at which both of them write.

So they turned it round. *One single* thread did all the calculating. It never had to wait for a lock, and its data stayed in its own cache. So it could handle six million orders per second on an ordinary server. Everything around it, receiving, storing, sending, ran in other threads. And they were connected by a large ring buffer with about 20 million places, which could also take in the sudden rushes. Every counter in it is written by only one side. They called it the "Disruptor" and published it.
:::

## Mistakes everyone makes [Core]

::: mistake Two producers in a ring for one
**What you see:** it runs for days. Then, a value is missing.

**Why:** two interrupts with different priority, or two threads, both call `spsc_put`. Both read the same `in`. The second value overwrites the first one, and the counter goes on by only one.

**How to avoid it:** give each producer a ring of its own. The consumer looks at all of them, one after the other. This is usually simpler than a lock, and cannot block.
:::

::: mistake Announcing first, writing afterwards
```c
q->in = in + 1;                 /* BROKEN - do not copy */
q->items[in % SIZE] = item;
```

**What you see:** once in a while, the consumer gets an old value.

**Why:** between the two lines, the consumer may already see the new counter, and fetch what was in this place before.

**How to avoid it:** first the data, then the counter, with `release`. And not in the other order "because it looks nicer".
:::

Some shorter ones:

- **Signed counters.** An overflow of `int` is undefined, and `%` with negative numbers gives negative places. Always unsigned.
- **`uint8_t` as the counter.** Then `in - out` is calculated as an `int` and can be negative. Write `(uint8_t)(in - out)`. And the size may be at most 128: with 256, a full ring would have the difference 256, and this is 0 in 8 bits, so "empty".
- **Resetting the ring from the wrong side.** `in = out = 0` changes both counters. Only allowed if nobody else is using it. The consumer can empty the ring at any time with `out = in`.
- **Structures as elements, half finished.** The copy into the ring must be complete before the counter is changed. With the order above, it is.

::: tip Test with a tiny ring
Set the size to 2 or 4 for the tests. Then full, empty and the jump back to the beginning happen after a few steps. With 1024 places, your tests may never reach the end of the array. And let the counters begin near `UINT_MAX` once, as in `use-ring.c`.
:::

::: wondering
**Why is there no `RING_SIZE` in the structure, so that each ring can have its own?** One can do that: a pointer to the memory, the size, and the size of an element. For a general module, this is better. Here, the constant keeps the code short, and the compiler can check it.

**Can I look at a value without taking it out?** Yes, the consumer can. `items[out % SIZE]` is the next one, if the ring is not empty. Such a function is usually called `peek`.

**Is a ring always better than a list?** If you know an upper limit, nearly always. If the number of entries varies between 0 and a million, a list is better, because it needs only as much memory as there are entries.
:::

## Whole blocks at once [Deeper]

For files and networks, one wants to put in many bytes with one `memcpy`. Because of the jump back to the beginning, there can be two pieces: up to the end of the array, and the rest from its beginning.

```c file=blocks.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

enum { SIZE = 8 };

struct byte_ring {
    char bytes[SIZE];
    size_t in;
    size_t out;
};

/* Puts in as many as fit. Returns how many. */
static size_t put_block(struct byte_ring *r, const char *data, size_t n)
{
    size_t room = SIZE - (r->in - r->out);
    size_t place = r->in % SIZE;

    if (n > room) {
        n = room;
    }

    size_t first = SIZE - place;        /* up to the end of the array */

    if (first > n) {
        first = n;
    }
    memcpy(r->bytes + place, data, first);
    memcpy(r->bytes, data + first, n - first);
    r->in += n;
    return n;
}

int main(void)
{
    struct byte_ring r = {.in = 6, .out = 6};
    size_t n = put_block(&r, "abcde", 5);

    printf("%zu bytes:", n);
    for (int i = 0; i < SIZE; i++) {
        printf(" %c", r.bytes[i] != '\0' ? r.bytes[i] : '.');
    }
    printf("\n%zu more\n", put_block(&r, "fghij", 5));
    return 0;
}
```

```output for=blocks.c
5 bytes: c d e . . . a b
3 more
```

`ab` lies at the end, and `cde` at the beginning. If nothing has to be split, the second `memcpy` copies 0 bytes, which is allowed.

On systems with virtual memory, there is a surprising trick. As you know, the operating system decides which piece of real memory lies behind an address. So one can let the *same* real memory appear at two addresses, one directly behind the other. If a block is written beyond the end of the first one, it appears at the beginning by itself.

## False sharing, once more [Expert]

`in` and `out` lie next to each other, so in the same line of the cache. On a PC with several cores, each write to `in` takes this line away from the core that is just reading `out`, although the two variables have nothing to do with each other. You know this *false sharing* from [Threads](13-11-threads.md). For the highest speed, put each counter into a line of its own, with `_Alignas(64)`.

A second improvement: the producer remembers the last value of `out` that it has seen, and looks at the real one only if the ring *seems* to be full according to it. Then the two sides hardly ever touch the same memory. Good libraries do both. On a chip with one core and without a cache, neither is necessary.

## Exercises [Core]

Save your answers in `my-work/14-06/`, and check them from there with
`python3 ../../tools/try.py 14-06 1`.

::: exercise 1 Predict, then leave one free
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int items[4];
    unsigned int in = 0;
    unsigned int out = 0;

    for (int i = 1; i <= 3; i++) {
        items[in++ % 4] = i;
    }
    out += 2;
    for (int i = 4; i <= 6; i++) {
        items[in++ % 4] = i;
    }
    printf("%d %d, count %u\n", items[0], items[out % 4], in - out);
    return 0;
}
```

```output for=ex1-start.c predict
5 3, count 4
```

Now use solution 2 in this program: `in` and `out` are places from 0 to 3 and begin again at 0, and a value is only put in if one place remains free after that. Otherwise, it is dropped. The program should print `5 3, count 3`. Save it as `ex1.c`.

::: hint
The first loop fills places 0, 1, 2. Where do 4, 5 and 6 go?
:::

::: hint
Full: `(in + 1) % 4 == out`. The count: `(in + 4 - out) % 4`.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static int items[4];
static unsigned int in = 0;
static unsigned int out = 0;

static void put(int value)
{
    unsigned int next = (in + 1) % 4;

    if (next == out) {
        return;
    }
    items[in] = value;
    in = next;
}

int main(void)
{
    for (int i = 1; i <= 3; i++) {
        put(i);
    }
    out = (out + 2) % 4;
    for (int i = 4; i <= 6; i++) {
        put(i);
    }
    printf("%d %d, count %u\n", items[0], items[out], (in + 4 - out) % 4);
    return 0;
}
```

```output for=ex1.c
5 3, count 3
```

In the first program, 4 went to place 3, 5 to place 0, and 6 to place 1. The ring was full with 4 values. With solution 2, only three fit, so the 6 is dropped.
:::
:::

::: exercise 2 Look, and count
Complete `ring_peek` and `ring_put_counted`. The first one looks at the value that is `behind` places after the oldest one, writes it to `*item`, and takes nothing out. It returns `false` if there is no such value. The second one puts a value in, or counts it in `lost` if the ring is full. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>

enum { SIZE = 4 };

struct ring {
    int items[SIZE];
    unsigned int in;
    unsigned int out;
    unsigned int lost;
};

static bool ring_peek(const struct ring *r, unsigned int behind, int *item)
{
    /* your code here */
    (void)r;
    (void)behind;
    (void)item;
    return false;
}

static void ring_put_counted(struct ring *r, int item)
{
    /* your code here */
    (void)r;
    (void)item;
}

int main(void)
{
    struct ring r = {.in = 7, .out = 7};
    int item = 0;

    for (int i = 1; i <= 6; i++) {
        ring_put_counted(&r, i * i);
    }
    for (unsigned int i = 0; ring_peek(&r, i, &item); i++) {
        printf("%d ", item);
    }
    printf("lost: %u, in the ring: %u\n", r.lost, r.in - r.out);
    return 0;
}
```

It should print `1 4 9 16 lost: 2, in the ring: 4`.

::: hint
The place is `(out + behind) % SIZE`. When does this value exist?
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

enum { SIZE = 4 };

struct ring {
    int items[SIZE];
    unsigned int in;
    unsigned int out;
    unsigned int lost;
};

static bool ring_peek(const struct ring *r, unsigned int behind, int *item)
{
    if (behind >= r->in - r->out) {
        return false;
    }
    *item = r->items[(r->out + behind) % SIZE];
    return true;
}

static void ring_put_counted(struct ring *r, int item)
{
    if (r->in - r->out == SIZE) {
        r->lost++;
        return;
    }
    r->items[r->in % SIZE] = item;
    r->in++;
}

int main(void)
{
    struct ring r = {.in = 7, .out = 7};
    int item = 0;

    for (int i = 1; i <= 6; i++) {
        ring_put_counted(&r, i * i);
    }
    for (unsigned int i = 0; ring_peek(&r, i, &item); i++) {
        printf("%d ", item);
    }
    printf("lost: %u, in the ring: %u\n", r.lost, r.in - r.out);
    return 0;
}
```

```output for=ex2.c
1 4 9 16 lost: 2, in the ring: 4
```

The counters begin at 7, so the first value goes to place 3. Nobody outside notices.
:::
:::

::: exercise 3 The ring that breaks after four billion
To save memory, somebody has chosen `uint8_t` for the counters, and a size of 10. The test sends 1000 values through the ring, always two in and two out. It should print `0 wrong`. Two decisions are bad. Repair them, but keep `uint8_t`. The ring needs room for at least 10 values. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { SIZE = 10 };

static int items[SIZE];
static uint8_t in = 0;
static uint8_t out = 0;

static bool put(int value)
{
    if (in - out == SIZE) {
        return false;
    }
    items[in % SIZE] = value;
    in++;
    return true;
}

static bool take(int *value)
{
    if (in == out) {
        return false;
    }
    *value = items[out % SIZE];
    out++;
    return true;
}

int main(void)
{
    int wrong = 0;
    int next_in = 0;
    int next_out = 0;

    while (put(next_in)) {              /* fill it completely */
        next_in++;
    }
    for (int round = 0; round < 500; round++) {
        for (int k = 0; k < 2; k++) {
            int value = -1;

            if (!take(&value) || value != next_out) {
                wrong++;
            }
            next_out++;
        }
        for (int k = 0; k < 2; k++) {
            if (!put(next_in)) {
                wrong++;
            }
            next_in++;
        }
        if (put(-1)) {                  /* it is full: this must be refused */
            wrong++;
        }
    }
    printf("%d wrong\n", wrong);
    return 0;
}
```

::: hint
Which size does the counter need, so that the places go on without a jump from 255 to 0?
:::

::: hint
`in` is 2 and `out` is 250. What is `in - out`, if both become `int` first?
:::

::: solution
```c file=ex3.c flags="-Wshadow"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { SIZE = 16 };

static int items[SIZE];
static uint8_t in = 0;
static uint8_t out = 0;

static bool put(int value)
{
    if ((uint8_t)(in - out) == SIZE) {
        return false;
    }
    items[in % SIZE] = value;
    in++;
    return true;
}

static bool take(int *value)
{
    if (in == out) {
        return false;
    }
    *value = items[out % SIZE];
    out++;
    return true;
}

int main(void)
{
    int wrong = 0;
    int next_in = 0;
    int next_out = 0;

    while (put(next_in)) {              /* fill it completely */
        next_in++;
    }
    for (int round = 0; round < 500; round++) {
        for (int k = 0; k < 2; k++) {
            int value = -1;

            if (!take(&value) || value != next_out) {
                wrong++;
            }
            next_out++;
        }
        for (int k = 0; k < 2; k++) {
            if (!put(next_in)) {
                wrong++;
            }
            next_in++;
        }
        if (put(-1)) {                  /* it is full: this must be refused */
            wrong++;
        }
    }
    printf("%d wrong\n", wrong);
    return 0;
}
```

```output for=ex3.c
0 wrong
```

With `uint32_t` counters, the size 10 would also have been wrong, but only after four billion values. At 1000 values per second, that is after 50 days. Nobody tests that long. With `uint8_t`, one sees it at once. That is why it is a good idea to test with small counters.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, which simulates a serial interface. The input consists of numbers. Each number stands for one millisecond, and says how many bytes arrive in it (0 to 1000). In each millisecond, first the bytes are put into a ring, one by one, and those that do not fit are lost. After that, the main program takes out at most 12. At the end of the input, it continues until the ring is empty.

The size of the ring is the argument of the program, a power of two from 1 to 1024. Print the largest number of bytes that were in the ring at the same time, the number of lost bytes, and the number of milliseconds until everything was finished. For `./ex4 32` and the input `10 20 30 0 5`, it prints

```
at most 32 in the ring, 6 lost, 6 ms
```

Without a correct argument, print `size?` and end with 2.

::: hint
A power of two: `n > 0 && (n & (n - 1)) == 0`.
:::

::: hint
No byte really has to be stored. For this simulation, the two counters are enough.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" args="32" input="10 20 30 0 5\n"
#include <stdio.h>
#include <stdlib.h>

enum { LARGEST = 1024, PER_MS = 12 };

int main(int argc, char **argv)
{
    char *end = NULL;
    long size = argc == 2 ? strtol(argv[1], &end, 10) : 0;

    if (size < 1 || size > LARGEST || *end != '\0' || (size & (size - 1)) != 0) {
        printf("size?\n");
        return 2;
    }

    unsigned int in = 0;
    unsigned int out = 0;
    unsigned int most = 0;
    unsigned int lost = 0;
    int ms = 0;
    int arriving = 0;
    int more = scanf("%d", &arriving) == 1;

    while (more || in != out) {
        for (int i = 0; more && i < arriving; i++) {
            if (in - out == (unsigned int)size) {
                lost++;
            } else {
                in++;
            }
        }
        if (in - out > most) {
            most = in - out;
        }
        for (int i = 0; i < PER_MS && in != out; i++) {
            out++;
        }
        ms++;
        if (more) {
            more = scanf("%d", &arriving) == 1;
        }
    }
    printf("at most %u in the ring, %u lost, %d ms\n", most, lost, ms);
    return 0;
}
```

```output for=ex4.c
10 20 30 0 5
at most 32 in the ring, 6 lost, 6 ms
```

```output for=ex4.c args="64" input="10 20 30 0 5\n"
10 20 30 0 5
at most 38 in the ring, 0 lost, 6 ms
```

```output for=ex4.c args="16" input=""
at most 0 in the ring, 0 lost, 0 ms
```

```output for=ex4.c args="20" input="1\n" exit=2
size?
```

So you can find out how large a ring must be before the device exists. In the second run, 64 places are enough, and at most 38 are used.
:::
:::

::: challenge 5 A log in the last moments
Many devices keep the last messages in a ring in memory. After a crash, it is read out. The messages have different lengths, so they are stored as bytes, one directly behind the other, each ending with a `'\n'`. If there is no room for a new message, the *oldest complete ones* are thrown out until there is.

Write `ex5.c` with a ring of 64 bytes. It reads lines from the input until the end (at most 98 characters each). Each one is put into the ring with its `'\n'`. A line that is longer than 63 characters is cut off to 63 and also gets a `'\n'`. At the end, the program prints the number of messages that were thrown out, and then the content of the ring from the oldest message to the newest. Before the program ends, all bytes in the ring must belong to complete messages.

For 5 lines `message number 1` to `message number 5`, it prints

```
2 thrown out
message number 3
message number 4
message number 5
```

::: hint
Throwing out one message: `out++` until you have passed a `'\n'`.
:::

::: hint
How many bytes does a message with 16 characters need? How many of them fit into 64 bytes?
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="message number 1\nmessage number 2\nmessage number 3\nmessage number 4\nmessage number 5\n"
#include <stdio.h>
#include <string.h>

enum { SIZE = 64 };

struct log_ring {
    char bytes[SIZE];
    unsigned int in;
    unsigned int out;
    int thrown_out;
};

static void throw_out_oldest(struct log_ring *r)
{
    while (r->bytes[r->out % SIZE] != '\n') {
        r->out++;
    }
    r->out++;
    r->thrown_out++;
}

/* The text has no '\n'. */
static void log_put(struct log_ring *r, const char *text)
{
    unsigned int length = (unsigned int)strlen(text);

    if (length > SIZE - 1) {
        length = SIZE - 1;
    }
    while (SIZE - (r->in - r->out) < length + 1) {
        throw_out_oldest(r);
    }
    for (unsigned int i = 0; i < length; i++) {
        r->bytes[r->in % SIZE] = text[i];
        r->in++;
    }
    r->bytes[r->in % SIZE] = '\n';
    r->in++;
}

int main(void)
{
    static struct log_ring ring;
    char line[100] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        log_put(&ring, line);
    }
    printf("%d thrown out\n", ring.thrown_out);
    for (unsigned int i = ring.out; i != ring.in; i++) {
        putchar(ring.bytes[i % SIZE]);
    }
    return 0;
}
```

```output for=ex5.c
message number 1
message number 2
message number 3
message number 4
message number 5
2 thrown out
message number 3
message number 4
message number 5
```

```output for=ex5.c input="a\nb\nthis line is much longer than the ring is able to store, so it will be cut off\nc\n"
a
b
this line is much longer than the ring is able to store, so it will be cut off
c
3 thrown out
c
```

```output for=ex5.c input=""
0 thrown out
```

`i != ring.in` and not `i < ring.in`: after wrapping around, `in` could be smaller than `out`. For counters that run on, only "equal", "not equal" and the difference are reliable.
:::
:::

## Quiz [Core]

```quiz
Q: In a ring, `in` and `out` are places from 0 to SIZE - 1. Both are equal. What do you know?
- [ ] It is empty :: It could just as well be full.
- [ ] It is full :: It could just as well be empty.
- [x] Without a further rule, one cannot say :: Yes. That is why one needs one of the three solutions.
why: After a complete round, the indexes look the same as at the beginning.

Q: Why may the counters in solution 3 wrap around?
- [x] The difference of unsigned numbers is still right :: Yes. As with a clock.
- [ ] It never happens in practice :: At one million values per second, it takes 72 minutes with 32 bits.
- [ ] The compiler uses 64 bits by itself :: `unsigned int` has 32 bits here.
why: Unsigned arithmetic is defined modulo a power of two.

Q: Why must the size be a power of two in solution 3?
- [ ] because the memory is fetched in such pieces :: The array can have any size.
- [x] because otherwise, the places jump when a counter wraps around :: Yes. 2³² must be divisible by the size.
- [ ] because `%` only works with powers of two :: `%` works with every number except 0.
why: And as a side effect, `%` becomes a cheap mask.

Q: What makes the ring for one producer and one consumer safe without a lock?
- [ ] The values are `volatile` :: This says nothing about the order towards other variables.
- [x] Each counter is written by only one side, and announced after the data :: Yes. With `release` and `acquire`.
- [ ] It is so fast that nothing can come in between :: An interrupt can come at any time.
why: No common writing, and the right order.

Q: The ring of a temperature sensor is full. Only the newest readings are interesting. What do you do?
- [ ] refuse the new value :: Then exactly the interesting values are lost.
- [ ] wait until there is room :: The sensor does not wait.
- [x] give up the oldest one with `out++`, and put the new one in :: Yes. But then, `out` is changed by the producer, so this is only allowed if both sides are in the same thread, or protected.
why: What to do when it is full depends on what the data is for.
```

## Summary [Core]

::: summary
- A ring buffer is a queue in an array with a fixed size. Nothing is moved, and every operation is O(1).
- If both indexes are equal, it could be empty or full. So count, leave one place free, or let the counters run on.
- With counters that run on: unsigned, and the size a power of two.
- For one producer and one consumer, no lock is needed: each counter has only one writer, and the data comes before the counter.
- Decide what happens when it is full, and count what was lost.

| To do this | Write this |
|---|---|
| number of values | `in - out` |
| empty, full | `in == out`, `in - out == SIZE` |
| place | `items[in % SIZE]` |
| check the size | `_Static_assert((SIZE & (SIZE - 1)) == 0, "...");` |
| announce to the other side | `atomic_store_explicit(&q->in, in + 1, memory_order_release);` |
| give up the oldest one | `out++` |
:::

Array, list, stack, queue, ring: all of them keep things in a row. If you look for something in them, you have to go through the row. But what if you want to find a word among a million *without searching*, by calculating where it must be? This sounds like magic. It is the hash table.
