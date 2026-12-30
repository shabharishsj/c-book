# Memory ordering

Two variables, `x` and `y`, both 0. Two threads begin at the same time:

| Thread 1 | Thread 2 |
|---|---|
| `x = 1;` | `y = 1;` |
| `a = y;` | `b = x;` |

Afterwards, we look at `a` and `b`. Which results are possible?

You can think it through. Somebody has to be first. If thread 1 writes first, then thread 2 later sees `x == 1`, so `b` is 1. If thread 2 writes first, `a` is 1. Perhaps both are 1. But **both can never be 0**: for this, each one would have had to read before the other one wrote.

The following program tries it 200,000 times, and counts how often both were 0. (`x` and `y` are atomic, and `finished` makes sure that `main` reads `a` and `b` only when both threads have written them. So there is no data race. The functions with `_explicit` at the end do the same as `atomic_store` and `atomic_load`, and get one more argument: an *order*. `memory_order_relaxed` is the weakest one, which promises hardly anything.)

```c file=store-load.c part
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

#ifndef ORDER
#define ORDER memory_order_relaxed
#endif

enum { ROUNDS = 200000 };

static atomic_int x;
static atomic_int y;
static atomic_int round_number;         /* both wait for the start of a round */
static atomic_int finished;
static int a;
static int b;

static int thread_1(void *argument)
{
    (void)argument;
    for (int i = 1; i <= ROUNDS; i++) {
        while (atomic_load(&round_number) != i) {
        }
        atomic_store_explicit(&x, 1, ORDER);
        a = atomic_load_explicit(&y, ORDER);
        atomic_fetch_add(&finished, 1);
    }
    return 0;
}

static int thread_2(void *argument)
{
    (void)argument;
    for (int i = 1; i <= ROUNDS; i++) {
        while (atomic_load(&round_number) != i) {
        }
        atomic_store_explicit(&y, 1, ORDER);
        b = atomic_load_explicit(&x, ORDER);
        atomic_fetch_add(&finished, 1);
    }
    return 0;
}

int main(void)
{
    thrd_t t1;
    thrd_t t2;
    int both_zero = 0;

    thrd_create(&t1, thread_1, NULL);
    thrd_create(&t2, thread_2, NULL);
    for (int i = 1; i <= ROUNDS; i++) {
        atomic_store(&x, 0);
        atomic_store(&y, 0);
        atomic_store(&finished, 0);
        atomic_store(&round_number, i);         /* go! */
        while (atomic_load(&finished) != 2) {
        }
        if (a == 0 && b == 0) {
            both_zero++;
        }
    }
    thrd_join(t1, NULL);
    thrd_join(t2, NULL);
    printf("both 0: %s\n", both_zero > 0 ? "yes, it happened" : "never");
    return 0;
}
```

```console match="yes, it happened"
$ gcc -std=c17 -O2 store-load.c -o store-load && ./store-load
both 0: yes, it happened
```

It happens, and not rarely: on the computer on which this book was written, in one run in about half of all rounds, and in another one in about a tenth. Your reasoning was not wrong. But it had an assumption that is not true: that there is *one* order in which everything happens, and that all threads see the same one.

This is the most difficult chapter of this part. The good news is that you hardly ever need it in practice. Two simple rules in it are enough for nearly all programs.

::: goals
- Say why threads can see the same events in a different order
- Hand over data with *release* and *acquire*
- Know what the default does, and why one should keep it
- Recognise the wrong forms of "prepare once"
:::

## Why there is no common order [Core]

Two parties rearrange your program:

1. **The compiler.** It may exchange, join and leave out accesses, as long as *one* thread alone does not notice.
2. **The processor.** Writing to memory is slow. So each core first puts its writes into a small waiting line of its own, the **store buffer**, and goes on working at once. The core itself always looks there first, so it does not notice anything. But the *others* see the write only when it has left the waiting line.

So in our experiment, thread 1 writes its 1 into its own waiting line, and already reads `y`, while the 1 is still waiting. Thread 2 does the same. Both read the old 0.

```layers alt="Core 1 has a store buffer with x = 1 in it, not yet visible. Core 2 has a store buffer with y = 1 in it, not yet visible. In the common memory, x and y are still 0. Both cores read from there."
core 1 | store buffer: `x = 1`, still waiting | reads `y`: 0
core 2 | store buffer: `y = 1`, still waiting | reads `x`: 0
common memory | `x` is still 0 | `y` is still 0
```

Processors of the PC do only this one kind of rearranging: a write can be overtaken by a later read of another place. Two writes always arrive in their order. Processors of telephones, of new Apple computers and of many chips (Arm) do much more. So a program can run for years on a PC, and fail on an Arm processor on the first day.

**With one thread, you never notice any of this.** And with several threads, you do not either, as long as you use mutexes, condition variables, `thrd_create` and `thrd_join` correctly: they contain everything that is necessary. So the first rule is:

> **Rule 1:** Protect common data with a mutex, and you need not know anything about this chapter.

::: mental-model Letters between two towns
Two friends live in different towns, and write letters to each other. Each one puts their letters into a letter box, and goes on living. When a letter arrives depends on the post.

- Ada posts a letter with the news "I have moved", and then looks into her own letter box. It is empty. At the same time, Ben does the same. Both *have written*, and both have *received nothing*. This is our experiment.
- If the post delivers letters in any order, "the parcel is on its way" may arrive before "I have ordered something".
- If Ada wants to be certain that Ben has everything, she puts all of it into *one* registered parcel, and writes on it: "everything that I wanted to tell you up to now is in here". This is **release**. When Ben has opened it, he knows everything that Ada knew. This is **acquire**.

**Where this breaks down:** letters may get lost. Writes never do. They only arrive late, or in another order.
:::

## Release and acquire [Core]

The most important case: one thread prepares data, and then says "ready". The other one sees "ready", and reads the data.

```c file=publish.c flags="-Wshadow -Wconversion"
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

static int message[2];                  /* ordinary variables */
static atomic_int ready = 0;

static int writer(void *argument)
{
    (void)argument;
    message[0] = 20;
    message[1] = 27;
    atomic_store_explicit(&ready, 1, memory_order_release);
    return 0;
}

int main(void)
{
    thrd_t helper;

    if (thrd_create(&helper, writer, NULL) != thrd_success) {
        return 1;
    }
    while (atomic_load_explicit(&ready, memory_order_acquire) == 0) {
        thrd_yield();
    }
    printf("%d%d\n", message[0], message[1]);   /* certainly complete */
    thrd_join(helper, NULL);
    return 0;
}
```

```output for=publish.c
2027
```

- **`memory_order_release`** at the write: "Everything that I have written *before* this must be visible before this write is."
- **`memory_order_acquire`** at the read: "Whatever stands behind this read in my program must not be done before it."

If the read sees the value from the release, then the two are connected: whatever the writer did before the release, the reader sees after the acquire. This is why `message` can be ordinary variables, and there is no data race.

It works only as a **pair**, and only through the *same* atomic variable. With `volatile int ready`, as in [Volatile](13-07-volatile.md), nothing of this would be promised.

On a Cortex-M3, one can see what the compiler does for it. `str` stores a value, and `dmb` ("data memory barrier") is the instruction with which the processor finishes all accesses in front of it first. (A chip with a Cortex-M3 has only one core, but the compiler does not know that, and plays safe.)

```c file=orders.c part
#include <stdatomic.h>

int data;
atomic_int ready;

void publish_relaxed(int value)
{
    data = value;
    atomic_store_explicit(&ready, 1, memory_order_relaxed);
}

void publish_release(int value)
{
    data = value;
    atomic_store_explicit(&ready, 1, memory_order_release);
}
```

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - orders.c | grep -E '^publish|str|dmb'
publish_relaxed:
	str	r0, [r3]
	str	r2, [r3, #4]
publish_release:
	str	r0, [r3]
	dmb	ish
	str	r2, [r3, #4]
```

On a PC, both functions give the same instructions, because its processors never exchange two writes. But the *compiler* may exchange them with `relaxed`, on the PC as well.

And here is how the mutex fits in: `mtx_unlock` is a release, and `mtx_lock` is an acquire. That is why everything that one thread has done in the critical section is visible to the next one in there. The spinlock in [Atomics](13-13-atomics.md) worked for the same reason.

```quiz
Q: The writer uses `memory_order_release`, but the reader reads `ready` with `memory_order_relaxed`. Is `message` certain?
- [ ] Yes, the writer has done everything right :: The reader may still read `message` *before* `ready`.
- [x] No, both halves are needed :: Yes. Without the acquire, there is no connection, and `message` is a data race.
- [ ] Only on a PC :: There, the processor would keep the order. But the compiler need not.
why: Release and acquire are a pair.
```

## The default, and the others [Core]

If you write `atomic_store(&x, 1)`, `x = 1` or `x++`, you get the strictest order of all: **sequentially consistent**, `memory_order_seq_cst`. All accesses with this order have *one* common sequence, which all threads agree on. It is exactly what you had assumed at the beginning:

```console
$ gcc -std=c17 -O2 -DORDER=memory_order_seq_cst store-load.c -o strict && ./strict
both 0: never
```

Now it never happens. This has a price: after a write, the core has to wait until its waiting line is empty.

| Order | Promises | For |
|---|---|---|
| `memory_order_seq_cst` | one common sequence for all | **the default, and nearly always right** |
| `memory_order_release`, `memory_order_acquire` | what was before the release is visible after the acquire | handing over data |
| `memory_order_acq_rel` | both at once | can be chosen for operations that read *and* write, for example in `atomic_fetch_add_explicit` |
| `memory_order_relaxed` | only that the operation itself is indivisible | counters for statistics |

`relaxed` is useful if *nothing else* depends on the variable. A visitor counter that is read only after the `join` can use it: `atomic_fetch_add_explicit(&visitors, 1, memory_order_relaxed)`. No visitor is lost. There is only no promise about anything *around* it.

::: tip Rule 2
If you use atomics, keep the default. Think about anything else only if you have measured that it is too slow, and can explain in a comment why the weaker order is enough.
:::

::: bug-story Broken, signed by thirteen
In the 1990s, a clever form of "prepare once" became popular. First one looks *without* a lock whether the object is already there. Only if it is not does one take the lock, look once more, and create it. So one saves the lock in all later calls. This was called **double-checked locking**. It stood in books and articles, and thousands of people copied it.

In short, it looks like this:

```c part
if (table == NULL) {                    /* first look, without a lock: a data race! */
    mtx_lock(&lock);
    if (table == NULL) {                /* second look, with the lock */
        table = make_table();           /* write the content, then the pointer */
    }
    mtx_unlock(&lock);
}
```

But the first look, without a lock, is a data race. The thread that creates the object writes two things: the *content* of the object, and the *pointer* to it. The others may see these two writes in the other order. Then they find a pointer that is no longer empty, and behind it an object that is not yet filled.

Many people did not want to believe it, since it worked for them. Then somebody showed it: with one of the usual systems for Java, the pointer was really stored before the object was prepared, and one could read it in the machine code. Thirteen specialists for Java and for processors signed a public declaration. Its title says everything: "The 'Double-Checked Locking is Broken' Declaration".

Later, Java changed its rules, so that the pattern could be written correctly. In C, it is correct if the pointer is an atomic variable (with the default order). But why the effort? `call_once` does exactly this, and somebody has already thought about it.
:::

## Fences [Core]

A **fence** is a barrier without a variable of its own. It stands between other accesses:

```c part
message[0] = 20;
message[1] = 27;
atomic_thread_fence(memory_order_release);      /* everything above comes first */
atomic_store_explicit(&ready, 1, memory_order_relaxed);
```

The effect is the same as with a release at the store. The other side needs its half as well: an acquire at the load, or a fence with `memory_order_acquire` directly after it. A fence is useful if one barrier is to be valid for *several* accesses after it. You will mostly meet them in firmware and in the source text of operating systems. In your own programs, write the order directly at the access. This is easier to read.

There are three kinds of barrier that you now know:

| | Holds up the compiler | Holds up the processor |
|---|---|---|
| `volatile` | only for the volatile accesses among each other | no |
| `__asm__ volatile ("" : : : "memory")` | yes | no |
| `atomic_thread_fence(...)` | yes | yes, as far as necessary |

::: in-firmware One core, and yet a dmb
A Cortex-M has only one core. Between a program and its interrupt, the processor keeps the order, so a barrier for the *compiler* is enough. In C, there is a fence of its own for this: `atomic_signal_fence`. It is also right for signal handlers.

But there may be a second party: the **DMA**, a piece of hardware that copies data by itself. If you first write the data and then say to the DMA "go", the data must really have arrived in memory. For this, there is the instruction `dmb`, or the stricter `dsb`. Manufacturers offer them as `__DMB()` and `__DSB()`. If the first bytes of a transfer are sometimes old, this is what is missing.
:::

## Mistakes everyone makes [Core]

::: mistake "It works on my computer"
Somebody replaces all orders with `memory_order_relaxed`, because "it is faster, and all tests pass".

**What you see:** nothing, for a year. Then the program is built for a computer with an Arm processor. There, it crashes once an hour.

**Why:** the processors of the PC rearrange only little. They forgive many mistakes.

**How to avoid it:** ThreadSanitizer checks the *rules* of C, and not the habits of the processor. It reports the race in `message` on the PC as well:

```console setup="mkdir tsan; cp tsan-threads.h tsan/threads.h; sed 's/memory_order_release/memory_order_relaxed/; s/memory_order_acquire/memory_order_relaxed/' publish.c > careless.c" match="data race[\s\S]*message"
$ gcc -std=c17 -g -fsanitize=thread -I tsan careless.c -o careless
$ ./careless 2>&1 | grep -E 'WARNING|Location' | head -n 2
WARNING: ThreadSanitizer: data race (pid=689)
  Location is global 'message' of size 8 at 0x555555558018 (careless+0x401c)
```

(`careless.c` is `publish.c` with twice `memory_order_relaxed`. The header in `tsan` is the one from the last chapters.)
:::

::: mistake The flag first, and then the data
```c part
atomic_store(&ready, 1);
message[0] = 20;                /* too late! */
```

**What you see:** once in a while, the reader gets old data.

**Why:** a release protects only what stands *before* it.

**How to avoid it:** the flag is always the *last* thing that the writer does, and the *first* that the reader looks at.
:::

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

Some shorter ones:

- **Using the data again after the release.** After "ready", the message belongs to the reader. If the writer changes it once more, there is a race again.
- **Two flags with `relaxed`, and a conclusion about their order.** One thread sets `first`, and then `second`. The other one sees `second`, and thinks: "Then `first` must be set, too." With `relaxed`, this is not certain.
- **Fences scattered everywhere "to be on the safe side".** They cost time, and a fence on one side without its partner on the other side is of no use.

::: wondering
**Do I have to understand this in order to write programs with threads?** No. With mutexes, condition variables and queues, you get along without it. But you should know that this ground exists, so that you do not build something of your own on it by accident.

**How can "visible" be delayed, if all cores have the same memory?** The memory is the same, but in front of it lie store buffers and the queues of the caches. For *one* place, all cores always agree on the order of its changes. The question is only in which order changes of *different* places arrive.

**Is there `memory_order_consume`, too?** It is in the standard, was meant as a cheaper form of acquire, and is treated as acquire by all usual compilers. It is deprecated in newer versions. Do not use it.
:::

## The words of the memory model [Deeper]

The standard does not speak about store buffers. It describes relations between accesses:

- **Sequenced before:** the order within *one* thread, as it stands in the program.
- **Synchronizes with:** a release, and an acquire on the same variable that reads the value from it. Also: `mtx_unlock` with the next `mtx_lock`, `thrd_create` with the beginning of the thread, and the end of a thread with `thrd_join`.
- **Happens before:** the two together, as a chain. If A is sequenced before B, B synchronizes with C, and C is sequenced before D, then A happens before D.

And with this, everything can be said. If a write happens before a read, the read sees it (or a later one). If two threads access the same ordinary variable, at least one of them writes, and neither access happens before the other, there is a data race.

So when you check a program with threads, do not ask "what could the processor do?". For each pair of accesses to the same data, ask: **"where is the chain?"** If you can name it, for example "he writes, unlocks, I lock, I read", all is well. If you cannot, the program is wrong, whatever it shows on the screen.

## The exact rules [Expert]

- The memory model stands in 5.1.2.4, and the orders in 7.17.3. A store may have `relaxed`, `release` or `seq_cst`, a load `relaxed`, `consume`, `acquire` or `seq_cst`, and read-modify-write operations all of them.
- Also with `relaxed`, all threads agree on the order of the changes of *one single* variable (*modification order*).
- All `seq_cst` operations have one common total order. If only a few accesses in a program are weaker, this guarantee holds only for the others. Mixing is difficult.
- `atomic_compare_exchange_weak_explicit` takes *two* orders: one for success, and one for failure. The second one must not contain a release.
- On 64-bit Arm, there are special instructions for it, `stlr` (store-release) and `ldar` (load-acquire), so no complete barrier is needed.

## Exercises [Core]

Save your answers in `my-work/13-14/`, and check them from there with
`python3 ../../tools/try.py 13-14 1`.

::: exercise 1 Predict, then connect
Here, only one thread is running. What does the program print? Do the orders make any difference?

```c file=ex1-start.c
#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    atomic_int x = 0;
    int data = 1;

    atomic_store_explicit(&x, 5, memory_order_relaxed);
    data = atomic_load_explicit(&x, memory_order_relaxed) + data;
    atomic_fetch_add_explicit(&x, data, memory_order_relaxed);
    printf("%d %d\n", data, atomic_load_explicit(&x, memory_order_relaxed));
    return 0;
}
```

```output for=ex1-start.c predict
6 11
```

Now write `ex1.c`. A helper thread calculates the sum of the numbers from 1 to 1000, stores it in an *ordinary* variable, and reports with an atomic flag that it is ready. `main` waits for the flag, prints the sum, and only then calls `thrd_join`. Use release and acquire.

::: hint
The order in the program: calculate, store, flag. And on the other side: flag, read.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

static int sum = 0;                     /* handed over through ready */
static atomic_int ready = 0;

static int calculate(void *argument)
{
    (void)argument;
    for (int i = 1; i <= 1000; i++) {
        sum += i;
    }
    atomic_store_explicit(&ready, 1, memory_order_release);
    return 0;
}

int main(void)
{
    thrd_t helper;

    if (thrd_create(&helper, calculate, NULL) != thrd_success) {
        return 1;
    }
    while (atomic_load_explicit(&ready, memory_order_acquire) == 0) {
        thrd_yield();
    }
    printf("%d\n", sum);
    thrd_join(helper, NULL);
    return 0;
}
```

```output for=ex1.c
500500
```

In the first program, the orders make no difference: *one* thread always sees its own actions in the order in which they stand in the program.
:::
:::

::: exercise 2 Complete the queue without a lock
If there is exactly *one* producer and *one* consumer, a ring needs no lock at all. Only the producer changes `written`, and only the consumer changes `taken`. Both counters are only counted up, and begin again at 0 after the largest value. (That is why `SIZE` must be a power of two: then the places go on in the right order there.) Complete the two functions. `queue_put` returns `false` if the queue is full, and `queue_take` returns `false` if it is empty. Save the program as `ex2.c`.

```c file=ex2-starter.c starter quiet
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

enum { SIZE = 16, LAST = 100000 };      /* SIZE must be a power of two */

struct queue {
    int items[SIZE];
    atomic_uint written;                /* changed only by the producer */
    atomic_uint taken;                  /* changed only by the consumer */
};

static struct queue queue;

static bool queue_put(struct queue *q, int item)
{
    /* your code here */
    (void)q;
    (void)item;
    return true;
}

static bool queue_take(struct queue *q, int *item)
{
    /* your code here */
    (void)q;
    *item = LAST;
    return true;
}

static int producer(void *argument)
{
    (void)argument;
    for (int i = 1; i <= LAST; i++) {
        while (!queue_put(&queue, i)) {
            thrd_yield();
        }
    }
    return 0;
}

int main(void)
{
    thrd_t helper;
    long long sum = 0;
    int item = 0;

    if (thrd_create(&helper, producer, NULL) != thrd_success) {
        return 1;
    }
    while (item != LAST) {
        while (!queue_take(&queue, &item)) {
            thrd_yield();
        }
        sum += item;
    }
    thrd_join(helper, NULL);
    printf("%lld\n", sum);
    return 0;
}
```

It should print 5000050000.

::: hint
There are `written - taken` items in the queue. The place of an item is `written % SIZE`.
:::

::: hint
Each side reads the counter of the *other* one with acquire, and stores its own with release, *after* it has written or read the item. It may read its own with relaxed.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

enum { SIZE = 16, LAST = 100000 };      /* SIZE must be a power of two */

struct queue {
    int items[SIZE];
    atomic_uint written;                /* changed only by the producer */
    atomic_uint taken;                  /* changed only by the consumer */
};

static struct queue queue;

static bool queue_put(struct queue *q, int item)
{
    unsigned int written = atomic_load_explicit(&q->written, memory_order_relaxed);
    unsigned int taken = atomic_load_explicit(&q->taken, memory_order_acquire);

    if (written - taken == SIZE) {
        return false;
    }
    q->items[written % SIZE] = item;
    atomic_store_explicit(&q->written, written + 1, memory_order_release);
    return true;
}

static bool queue_take(struct queue *q, int *item)
{
    unsigned int taken = atomic_load_explicit(&q->taken, memory_order_relaxed);
    unsigned int written = atomic_load_explicit(&q->written, memory_order_acquire);

    if (written == taken) {
        return false;
    }
    *item = q->items[taken % SIZE];
    atomic_store_explicit(&q->taken, taken + 1, memory_order_release);
    return true;
}

static int producer(void *argument)
{
    (void)argument;
    for (int i = 1; i <= LAST; i++) {
        while (!queue_put(&queue, i)) {
            thrd_yield();
        }
    }
    return 0;
}

int main(void)
{
    thrd_t helper;
    long long sum = 0;
    int item = 0;

    if (thrd_create(&helper, producer, NULL) != thrd_success) {
        return 1;
    }
    while (item != LAST) {
        while (!queue_take(&queue, &item)) {
            thrd_yield();
        }
        sum += item;
    }
    thrd_join(helper, NULL);
    printf("%lld\n", sum);
    return 0;
}
```

```output for=ex2.c
5000050000
```

Why a power of two? The counters go round after 4,294,967,295. Only if `SIZE` divides 2 to the power of 32 without a remainder does `% SIZE` go on correctly there. This queue is a classic of firmware: the producer is an interrupt, and the consumer is the main program.
:::
:::

::: exercise 3 The table that is not ready
Several threads need a table of squares. Whoever comes first should fill it. This program tries to do it itself, and does it wrongly. Repair it in the simplest correct way, and save it as `ex3.c`. It should print `4 threads, 0 wrong`.

```c file=ex3-starter.c starter
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, SIZE = 100 };

static int squares[SIZE];
static atomic_int prepared = 0;

static void prepare(void)
{
    if (atomic_exchange(&prepared, 1) == 0) {   /* only the first one */
        thrd_sleep(&(struct timespec){.tv_nsec = 10000000}, NULL);  /* takes a while */
        for (int i = 0; i < SIZE; i++) {
            squares[i] = i * i;
        }
    }
}

static int work(void *argument)
{
    int wrong = 0;

    (void)argument;
    prepare();
    for (int i = 0; i < SIZE; i++) {
        if (squares[i] != i * i) {
            wrong++;
        }
    }
    return wrong;
}

int main(void)
{
    thrd_t threads[THREADS];
    int wrong = 0;

    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], work, NULL) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        int result = 0;

        thrd_join(threads[i], &result);
        wrong += result;
    }
    printf("%d threads, %d wrong\n", THREADS, wrong);
    return 0;
}
```

::: hint
What does the second thread do while the first one is still filling the table?
:::

::: hint
In [Threads working together](13-12-threads-working-together.md), there was a function for just this.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, SIZE = 100 };

static int squares[SIZE];
static once_flag prepared = ONCE_FLAG_INIT;

static void prepare(void)
{
    thrd_sleep(&(struct timespec){.tv_nsec = 10000000}, NULL);      /* takes a while */
    for (int i = 0; i < SIZE; i++) {
        squares[i] = i * i;
    }
}

static int work(void *argument)
{
    int wrong = 0;

    (void)argument;
    call_once(&prepared, prepare);
    for (int i = 0; i < SIZE; i++) {
        if (squares[i] != i * i) {
            wrong++;
        }
    }
    return wrong;
}

int main(void)
{
    thrd_t threads[THREADS];
    int wrong = 0;

    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], work, NULL) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        int result = 0;

        thrd_join(threads[i], &result);
        wrong += result;
    }
    printf("%d threads, %d wrong\n", THREADS, wrong);
    return 0;
}
```

```output for=ex3.c
4 threads, 0 wrong
```

The atomic flag said "somebody has *begun*", and the others understood "it is *finished*". `call_once` lets them wait, and connects the end of `prepare` with everybody who comes back from it.
:::
:::

::: exercise 4 From an empty file
Write a "calculating service". `ex4.c` reads whole numbers from the standard input until the end (from -1000 to 1000). `main` puts each one into a common box, and hands it over to a helper thread. The helper replaces it by its square, and hands the box back. Then `main` prints the content. There is only *one* helper for all numbers, and it is started only once.

- For handing over, there are an ordinary variable `box` and an atomic variable `turn`: 0 means "`main` may use the box", 1 means "the helper may use it", and 2 means "end".
- No mutex, and no condition variable. While waiting, call `thrd_yield()`.

For the input `3 -4 10`, it prints 9, 16 and 100, one per line.

::: hint
Whoever hands over the box writes into it first, and *then* changes `turn`, with release. Whoever waits reads `turn` with acquire.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="3 -4 10\n"
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { MAIN = 0, HELPER = 1, END = 2 };

static int box = 0;                     /* belongs to whoever turn names */
static atomic_int turn = MAIN;

static int helper(void *argument)
{
    (void)argument;
    while (1) {
        int now = atomic_load_explicit(&turn, memory_order_acquire);

        if (now == END) {
            return 0;
        }
        if (now == HELPER) {
            box = box * box;
            atomic_store_explicit(&turn, MAIN, memory_order_release);
        } else {
            thrd_yield();
        }
    }
}

int main(void)
{
    thrd_t thread;
    int number = 0;

    if (thrd_create(&thread, helper, NULL) != thrd_success) {
        return 1;
    }
    while (scanf("%d", &number) == 1) {
        box = number;
        atomic_store_explicit(&turn, HELPER, memory_order_release);
        while (atomic_load_explicit(&turn, memory_order_acquire) != MAIN) {
            thrd_yield();
        }
        printf("%d\n", box);
    }
    atomic_store_explicit(&turn, END, memory_order_release);
    thrd_join(thread, NULL);
    return 0;
}
```

```output for=ex4.c
3 -4 10
9
16
100
```

`turn` says who *owns* the box. Each change of the owner is a release on the one side and an acquire on the other. So the chain is never broken. While waiting, both use computing time. A condition variable would be better if the waiting takes long.
:::
:::

::: challenge 5 All possible worlds
Write `ex5.c`, a program that finds out which results are possible if two threads run in *one common sequence* (so with the default order). The input has two lines, one for each thread. In each line, there are 1 to 5 steps, separated by spaces:

- `x=1` stores a digit (0 to 9) in the common variable `x`. There are `x` and `y`.
- `a=x` reads a common variable into the own variable `a`. There are `a` and `b`.

At the beginning, all four are 0. The program goes through *all* ways of mixing the steps of the two threads, without changing the order within a thread. It prints each possible result of `a` and `b` once, sorted by `a`, and then by `b`. For the experiment from the beginning:

```
x=1 a=y
y=1 b=x
```

it prints

```
a=0 b=1
a=1 b=0
a=1 b=1
```

`a=0 b=0` is not among them. So if a computer shows it, it has not kept to a common sequence.

::: hint
A function that calls itself: at each moment, either the first thread does its next step, or the second one. Hand over the state (four digits) as a copy.
:::

::: hint
For the results, a table `bool possible[10][10]` is enough.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="x=1 a=y\ny=1 b=x\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MAX_STEPS = 5, NAMES = 4 };

static const char names[NAMES + 1] = "xyab";

struct step {
    int target;                 /* which of the four is changed */
    int source;                 /* which one is read, or -1 for a digit */
    int digit;
};

struct thread {
    struct step steps[MAX_STEPS];
    int count;
};

struct state {
    int values[NAMES];
};

static bool possible[10][10];

static int find_name(char c)
{
    const char *place = c == '\0' ? NULL : strchr(names, c);

    return place == NULL ? -1 : (int)(place - names);
}

static bool read_thread(struct thread *t)
{
    char line[100] = "";

    if (fgets(line, sizeof line, stdin) == NULL) {
        return false;
    }
    for (char *word = strtok(line, " \n"); word != NULL && t->count < MAX_STEPS;
         word = strtok(NULL, " \n")) {
        struct step s = {0};

        if (strlen(word) != 3 || word[1] != '=' || find_name(word[0]) < 0) {
            return false;
        }
        s.target = find_name(word[0]);
        s.source = find_name(word[2]);
        s.digit = word[2] - '0';
        if (s.source < 0 && (s.digit < 0 || s.digit > 9)) {
            return false;
        }
        t->steps[t->count] = s;
        t->count++;
    }
    return true;
}

static struct state after(struct state now, const struct step *s)
{
    now.values[s->target] = s->source < 0 ? s->digit : now.values[s->source];
    return now;
}

/* done1 and done2: so many steps have already been carried out. */
static void explore(const struct thread *t1, int done1, const struct thread *t2,
                    int done2, struct state now)
{
    if (done1 == t1->count && done2 == t2->count) {
        possible[now.values[2]][now.values[3]] = true;
        return;
    }
    if (done1 < t1->count) {
        explore(t1, done1 + 1, t2, done2, after(now, &t1->steps[done1]));
    }
    if (done2 < t2->count) {
        explore(t1, done1, t2, done2 + 1, after(now, &t2->steps[done2]));
    }
}

int main(void)
{
    struct thread t1 = {.count = 0};
    struct thread t2 = {.count = 0};

    if (!read_thread(&t1) || !read_thread(&t2)) {
        printf("cannot read this\n");
        return 1;
    }
    explore(&t1, 0, &t2, 0, (struct state){{0}});
    for (int a = 0; a < 10; a++) {
        for (int b = 0; b < 10; b++) {
            if (possible[a][b]) {
                printf("a=%d b=%d\n", a, b);
            }
        }
    }
    return 0;
}
```

```output for=ex5.c
x=1 a=y
y=1 b=x
a=0 b=1
a=1 b=0
a=1 b=1
```

```output for=ex5.c input="x=7 y=1\na=y b=x\n"
x=7 y=1
a=y b=x
a=0 b=0
a=0 b=7
a=1 b=7
```

The second example is handing over data: `x` is the message, and `y` the flag. `a=1 b=0` ("ready, but no message") is not possible. This is exactly what release and acquire also guarantee, for less effort. With two threads of 5 steps each, there are 252 ways. There are research tools that do the same for whole programs, and with all orders of the standard.
:::
:::

## Quiz [Core]

```quiz
Q: Why can both threads read a 0 in the first experiment?
- [ ] The accesses are not atomic :: They are. There is no data race.
- [x] Each write may still be waiting in the store buffer of its core while the read is already done :: Yes. So the other one sees it later.
- [ ] The two threads run one after the other :: Then at least one of them would see the 1.
why: "I have written" does not mean "everybody sees it".

Q: What does `memory_order_release` at a store promise?
- [ ] The store happens at once :: It says nothing about time.
- [x] Whoever sees this value with an acquire also sees everything that was written before it :: Yes.
- [ ] No other thread can write in between :: A release is no lock.
why: Release: "everything up to here belongs to it".

Q: Which order does `counter++` have with an `atomic_int`?
- [ ] `memory_order_relaxed` :: One would have to ask for this explicitly.
- [ ] `memory_order_acq_rel` :: It is one step stricter still.
- [x] `memory_order_seq_cst` :: Yes, the strictest one. This is the default everywhere.
why: Whoever writes nothing gets the safest.

Q: A program with `relaxed` runs on your PC without any mistake for a week. What about a telephone with an Arm processor?
- [ ] The same, C is C :: The program may contain a mistake that the PC forgives.
- [x] It can fail there, because this processor rearranges more :: Yes. And also a new compiler on the PC can bring it to light.
- [ ] It is not translated there :: Atomics exist there as well.
why: Test the rules with ThreadSanitizer, and not only the behaviour of one processor.

Q: You protect all common data with one mutex. What do you have to know about memory orders?
- [x] nothing: locking is an acquire, and unlocking is a release :: Yes. The mutex contains both.
- [ ] you have to add a fence behind each `mtx_unlock` :: It is already in there.
- [ ] the data must be `volatile` in addition :: No. This would only make it slower.
why: Rule 1.
```

## Summary [Core]

::: summary
- Compiler and processor rearrange accesses. One thread never notices it by itself, and several threads can.
- Without an agreement, there is no common order of events.
- Release and acquire on the same atomic variable connect two threads: what was before the one is visible after the other.
- The flag comes last when writing, and first when reading.
- Atomics without any further word have the strictest order. Keep it.
- A mutex contains everything. For "prepare once", take `call_once`.

| To do this | Write this |
|---|---|
| hand over data | `atomic_store_explicit(&ready, 1, memory_order_release)` |
| receive it | `atomic_load_explicit(&ready, memory_order_acquire)` |
| only count | `atomic_fetch_add_explicit(&n, 1, memory_order_relaxed)` |
| the strictest order (default) | `atomic_store(&x, 1)`, `x++` |
| a barrier by itself | `atomic_thread_fence(memory_order_release)` |
| only against the compiler (signals) | `atomic_signal_fence(memory_order_seq_cst)` |
:::

Several times in this part, you have looked at machine code, and mostly passed over the details. In the next chapter, you learn to read it properly: which registers there are, how a function gets its arguments, and what the usual instructions mean.
