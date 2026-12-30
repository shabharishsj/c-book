# Threads working together

Two friends send each other money. Ada transfers 10 to Ben, and at the same moment, Ben transfers 20 to Ada. Each account has its own lock, just as you have learned it. Both accounts are locked during a transfer, so nothing can be lost.

```c file=stuck.c part
#include <stdio.h>
#include <threads.h>

struct account {
    mtx_t lock;                 /* protects balance */
    int balance;
};

static struct account ada = {.balance = 100};
static struct account ben = {.balance = 100};

static void transfer(struct account *from, struct account *to, int amount)
{
    mtx_lock(&from->lock);
    thrd_sleep(&(struct timespec){.tv_nsec = 10000000}, NULL);  /* 10 ms */
    mtx_lock(&to->lock);
    from->balance -= amount;
    to->balance += amount;
    mtx_unlock(&to->lock);
    mtx_unlock(&from->lock);
}

static int ada_pays(void *argument)
{
    (void)argument;
    transfer(&ada, &ben, 10);
    return 0;
}

static int ben_pays(void *argument)
{
    (void)argument;
    transfer(&ben, &ada, 20);
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;

    mtx_init(&ada.lock, mtx_plain);
    mtx_init(&ben.lock, mtx_plain);
    thrd_create(&a, ada_pays, NULL);
    thrd_create(&b, ben_pays, NULL);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("Ada %d, Ben %d\n", ada.balance, ben.balance);
    return 0;
}
```

```console
$ gcc -std=c17 -Wall -Wextra stuck.c -o stuck
$ timeout 2 ./stuck; echo "exit status $?"
exit status 124
```

After two seconds, `timeout` had to end the program (124). It would have waited for ever. It does not crash, needs no computing time, and says nothing. Can you see why?

::: goals
- Explain how a deadlock arises, and avoid it with a fixed order
- Let a thread wait until something has *happened*, without wasting time
- Build a queue between two threads
- Prepare something exactly once, and give each thread a variable of its own
:::

## Deadlock [Core]

Let us go through it step by step:

```flow alt="Thread a locks the account of Ada. Thread b locks the account of Ben. Thread a wants the lock of Ben, and waits. Thread b wants the lock of Ada, and waits. Nobody can go on: a deadlock."
Thread a locks Ada's account -> Thread b locks Ben's account -> Thread a wants Ben's lock, and waits for b -> Thread b wants Ada's lock, and waits for a -> Each one waits for the other, for ever [bad]
```

This is a **deadlock**. It can only arise if four things come together:

1. Each lock belongs to only one thread at a time.
2. A thread keeps one lock while it waits for another.
3. Nobody can take a lock away from a thread.
4. The waiting goes round in a *circle*.

It is enough to make one of these four impossible. The usual way is to prevent the circle: **all threads take the locks in the same order.** Which order this is does not matter, as long as everybody keeps to it. For the accounts, we add a member `int number;` to the structure, and give each account a different one:

```c part
/* Always lock the account with the smaller number first. */
struct account *first = from->number < to->number ? from : to;
struct account *second = first == from ? to : from;

mtx_lock(&first->lock);
mtx_lock(&second->lock);
```

Now both threads want Ada's lock first. One of them gets it, and the other one waits *without holding anything*. So the first one can finish its work.

In real programs, the two locks often lie in different files, and nobody sees the circle. The deadlock happens once a month. ThreadSanitizer can find it all the same: it notes the order in which locks are taken, and reports a contradiction, *even if nobody has got stuck*. For this, both orders must really occur during the test, but not at the same time. In `one-by-one.c`, a copy of `stuck.c`, the second thread is started only after the first one has ended. So this program runs to its end:

```console setup="mkdir tsan; cp tsan-threads.h tsan/threads.h; sed -e '/thrd_create(&b/d' -e 's/thrd_join(a, NULL);/thrd_join(a, NULL); thrd_create(\&b, ben_pays, NULL);/' stuck.c > one-by-one.c" match="lock-order-inversion \(potential deadlock\)[\s\S]*Ada 110, Ben 90"
$ gcc -std=c17 -g -fsanitize=thread -I tsan one-by-one.c -o watched
$ ./watched 2>&1 | grep -E 'WARNING|Cycle|Ada'
WARNING: ThreadSanitizer: lock-order-inversion (potential deadlock) (pid=1102)
  Cycle in lock order graph: M0 (0x559c11c0b020) => M1 (0x559c11c0b060) => M0
Ada 110, Ben 90
```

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

`M0` and `M1` are the two locks, and the arrow means "was held, while the next one was taken". (The header in the folder `tsan` is the one from [Threads](13-11-threads.md), with a few more functions. It is in `code/13-12-threads-working-together/`.)

::: fun-fact Five philosophers and an exam
In 1965, Edsger Dijkstra needed an exercise for an examination. Several computers want to use several devices (drives for magnetic tapes, the storage of that time), and each one needs two of them at the same time. How does one prevent them from blocking each other?

Tony Hoare soon gave the exercise the form in which it is known today. Five philosophers are sitting at a round table. In front of each one there is a plate of spaghetti, and between every two plates there is *one* fork. For spaghetti, one needs two forks. Each philosopher thinks for a while, becomes hungry, takes the left fork, then the right one, eats, and puts both back.

If all five become hungry at the same moment, each one takes the left fork. Then there is no fork left on the table, and all of them wait politely for the right one, until they starve.

One solution is that of our accounts: number the forks, and always take the one with the smaller number first. Then the last philosopher reaches to the *right* first, and the circle is broken. You build that in the challenge.
:::

## Waiting until something happens [Core]

A mutex answers the question "is it free?". Often, the question is another one: "is there something to do?" One thread produces something, and another one uses it. How does the second one find out that something is there?

One could look again and again, in a loop:

```c part
while (!full) {                 /* wrong: a data race, and 100 % computing time */
}
```

For this, there is the **condition variable**. A thread can sleep on it, and be woken up by another one. It always comes together with a mutex and an ordinary variable that says *what* one is waiting for:

```c file=box.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

static mtx_t lock;              /* protects full and content */
static cnd_t changed;           /* "something has changed in the box" */
static bool full = false;
static int content = 0;

static void put(int value)
{
    mtx_lock(&lock);
    while (full) {
        cnd_wait(&changed, &lock);      /* sleep until there is room */
    }
    content = value;
    full = true;
    cnd_broadcast(&changed);            /* wake everybody who is waiting */
    mtx_unlock(&lock);
}

static int take(void)
{
    mtx_lock(&lock);
    while (!full) {
        cnd_wait(&changed, &lock);      /* sleep until there is something */
    }

    int value = content;

    full = false;
    cnd_broadcast(&changed);
    mtx_unlock(&lock);
    return value;
}

static int producer(void *argument)
{
    (void)argument;
    for (int i = 1; i <= 3; i++) {
        put(i * 10);
    }
    return 0;
}

int main(void)
{
    thrd_t helper;

    if (mtx_init(&lock, mtx_plain) != thrd_success
        || cnd_init(&changed) != thrd_success
        || thrd_create(&helper, producer, NULL) != thrd_success) {
        return 1;
    }
    for (int i = 0; i < 3; i++) {
        printf("%d\n", take());
    }
    thrd_join(helper, NULL);
    cnd_destroy(&changed);
    mtx_destroy(&lock);
    return 0;
}
```

```output for=box.c
10
20
30
```

The most important line is **`cnd_wait(&changed, &lock)`**. It does three things:

1. It gives back the lock and falls asleep, *in one step*. Whoever wants to change `full` needs the lock. So they cannot do it in the gap between checking and falling asleep. (With `pause` in [Signals](13-09-signals.md), there was the same kind of gap, and no lock to close it.)
2. It sleeps until somebody wakes it up. This costs no computing time.
3. Before it returns, it takes the lock again.

Why `while`, and not `if`? For two reasons. Between waking up and getting the lock, a *third* thread could have been faster, and emptied the box. And the standard allows a thread to wake up without any reason. So: **after waking up, always check again.**

`cnd_signal` wakes only one of the waiting threads, and `cnd_broadcast` wakes all. If you are not certain, take `cnd_broadcast`. Those who have been woken for nothing check their condition, and go back to sleep.

::: mental-model The doctor's waiting room
You go to the doctor. In the consulting room, there is room for only one patient (the mutex). If it is not your turn yet, you do not stand in the door and block it. You sit down in the waiting room, and read (`cnd_wait` gives the lock back).

When the door opens, the assistant calls: "The next, please!" (`cnd_broadcast`). Everybody looks up. But you do not simply walk in. You check whether it is *really* your turn (the `while`). If somebody else was faster, you sit down again.

**Where this breaks down:** in a waiting room, the call can still be heard by somebody who comes in a second later. With a condition variable, it is gone. Whoever is not yet asleep does not hear it. That is why there is the variable `full`: the call is only a hint, and the truth is in the variable.
:::

```quiz
Q: A thread calls `cnd_signal`, but nobody is waiting at this moment. What happens to the signal?
- [ ] It is kept for the next one who waits :: There is no memory for it.
- [x] It is lost :: Yes. This does no harm if everybody checks the variable *before* waiting.
- [ ] The thread waits until somebody comes :: `cnd_signal` never waits.
why: The state is in the ordinary variable, and not in the condition variable.
```

## A queue [Core]

A box with only one place forces both to keep the same pace. With a *queue*, each one can work ahead a little. You know the ring from the history of the thermostat:

```c part
enum { SIZE = 8 };

struct queue {
    mtx_t lock;                 /* protects everything in here */
    cnd_t changed;
    int items[SIZE];
    int count;                  /* how many are in it */
    int first;                  /* the place of the oldest one */
};
```

`put` waits while `count == SIZE`, and `take` waits while `count == 0`. You write both in exercise 2.

This pattern is called **producer and consumer**, and it is the most important one of all. Threads that only talk through queues share *nothing else*. All locks are inside of the queue, in two functions that one can test. Many large programs, and nearly all firmware with an operating system, are built from tasks and queues.

**How does it end?** The consumer has to find out that nothing more will come. There are two usual ways:

- **A special value** such as -1, which means "end". Each consumer needs one of its own, because whoever takes it out ends, and the others do not see it.
- **A member `closed` in the queue.** The producer sets it at the end, with the lock, and wakes everybody. `take` waits with `while (q->count == 0 && !q->closed)`, and reports "nothing more" if the queue is empty after that.

## Once, and each for itself [Core]

There are two smaller tools for threads that work together.

**Prepare something exactly once.** Several threads need the same table, and whoever comes first should fill it. With `if (!ready) { fill(); ready = true; }`, there would be a race. `call_once(&flag, function)` does it right. The variable `flag`, of the type `once_flag`, remembers whether the function was already called. The first thread that comes calls it, and all others wait until it has finished.

**Each thread gets a variable of its own.** With `_Thread_local`, a global variable exists once *per thread*. It lives as long as the thread:

```c file=own.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <threads.h>

static once_flag prepared = ONCE_FLAG_INIT;
static int factor = 0;
static _Thread_local int calls = 0;     /* one for each thread */

static void prepare(void)
{
    printf("prepared\n");
    factor = 3;
}

static int times_factor(int x)
{
    call_once(&prepared, prepare);
    calls++;
    return x * factor;
}

static int work(void *argument)
{
    const int *rounds = argument;

    for (int i = 0; i < *rounds; i++) {
        times_factor(i);
    }
    return calls;
}

int main(void)
{
    int rounds[2] = {5, 8};
    thrd_t threads[2];

    for (int i = 0; i < 2; i++) {
        if (thrd_create(&threads[i], work, &rounds[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < 2; i++) {
        int result = 0;

        thrd_join(threads[i], &result);
        printf("thread %d: %d calls\n", i, result);
    }
    printf("main: %d calls\n", calls);
    return 0;
}
```

```output for=own.c
prepared
thread 0: 5 calls
thread 1: 8 calls
main: 0 calls
```

You have already been using such a variable for a long time: **`errno`**. Each thread has its own. Otherwise, one thread could read the error of another one.

::: tip First without sharing, then with a queue, and only then with locks
If you design a program with several threads, go through these steps:

1. Can each one work on its own data, and are the results collected at the end?
2. Can they talk through a queue?
3. Only if both do not fit: common data with a lock. Then write next to it *which* lock, and in which order.

The further down you are in this list, the more difficult the mistakes will be.
:::

::: in-firmware An interrupt fills, a task empties
In firmware, the producer is often an interrupt: a character has arrived, and must be fetched at once. The consumer is a task that puts together whole messages at its leisure. Between them lies a queue.

But an interrupt must never wait. So for it, there is a second version of `put`. If the queue is full, it does not wait, but says so: "no room". What to do then has to be decided when the program is being designed: throw away the new one, or the oldest one? In FreeRTOS, these functions have `FromISR` at the end of their names.
:::

## Mistakes everyone makes [Core]

::: mistake if in place of while
```c part
mtx_lock(&lock);
if (count == 0) {                       /* wrong: must be while */
    cnd_wait(&changed, &lock);
}
item = items[first];
count--;
mtx_unlock(&lock);
```

**What you see:** with one consumer, it nearly always works. With two, something is taken out of an empty queue once in a while, and `count` becomes -1.

**Why:** both were asleep, and both were woken up. The first one takes the only item. The second one gets the lock after that, and does not look again.

**How to avoid it:** `cnd_wait` always stands in a `while`, without any exception.
:::

::: mistake Changing the variable without the lock
```c part
stop = true;                            /* no lock */
cnd_broadcast(&changed);
```

**What you see:** the program usually ends. Once in a while, it hangs at the end.

Here, another thread waits with `while (!stop) { cnd_wait(&changed, &lock); }`.

**Why:** this thread holds the lock, has just seen that `stop` is false, and is about to fall asleep. In exactly this moment, `stop` is set, and the call comes. The thread does not hear it, because it is not yet asleep. Then it sleeps, for ever. If `main` had to take the lock first, it could only do so when the other one is already asleep. (In addition, it is a data race.)

**How to avoid it:** change the variable that one is waiting for only while holding the lock.
:::

Some shorter ones:

- **Calling a foreign function while holding a lock.** You do not know which locks it takes. This is how circles arise that nobody sees.
- **A long piece of work while holding a lock.** Fetch the item, unlock, and only then work.
- **`thrd_sleep` in place of waiting.** "After 100 ms, the other one will surely have finished." Not on a computer that is busy.
- **Destroying a mutex or a condition variable while somebody is still waiting on it.** First `join`, then `destroy`.

::: wondering
**What can I do if a program hangs?** Attach GDB to it, or run it in GDB from the beginning, and press Ctrl+C. `thread apply all backtrace` shows for each thread where it is. If two of them are standing in `mtx_lock`, you have found your deadlock.

**Is there a lock that many may use for reading at the same time?** Not in C11. POSIX has one: `pthread_rwlock_t`. It pays only if there is much reading, and hardly any writing.

**What is `mtx_trylock`?** It takes the lock if it is free, and otherwise returns `thrd_busy` at once. With it, one can break circles: if the second lock is not free, one gives the first one back, and begins again.
:::

## Waiting, but not for ever [Deeper]

`cnd_timedwait` waits until a certain *moment*, and not for a certain time. So one takes the present time, and adds something:

```c file=timed.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <threads.h>
#include <time.h>

int main(void)
{
    mtx_t lock;
    cnd_t never;
    struct timespec until;
    int result = thrd_success;

    if (mtx_init(&lock, mtx_plain) != thrd_success || cnd_init(&never) != thrd_success) {
        return 1;
    }
    timespec_get(&until, TIME_UTC);
    until.tv_sec += 1;

    mtx_lock(&lock);
    while (result == thrd_success) {            /* nobody ever calls */
        result = cnd_timedwait(&never, &lock, &until);
    }
    mtx_unlock(&lock);
    printf("%s\n", result == thrd_timedout ? "nobody came" : "error");
    cnd_destroy(&never);
    mtx_destroy(&lock);
    return 0;
}
```

```output for=timed.c
nobody came
```

A moment has an advantage: if one wakes up without a reason and goes back to sleep, the end does not move. A disadvantage: it is the time of the calendar. If somebody sets the clock, the waiting becomes longer or shorter. (POSIX can also use a clock that is never set.)

## The exact rules [Expert]

- `cnd_wait` must be called while holding the mutex. All threads that wait on the same condition variable at the same time must use the same mutex.
- "Waking up without a reason" is called *spurious wakeup*. It is allowed so that condition variables can be built efficiently.
- `call_once` creates an order, as `thrd_join` does: whoever comes back from `call_once` may use everything that the function has prepared, without a race.
- Variables with `_Thread_local` must be `static` or `extern` if they stand in a block. They are initialised when their thread starts, with a constant expression. C23 also writes `thread_local`.
- Since C11, the standard says explicitly that `errno` exists once per thread.
- Which waiting thread gets a mutex first is not defined. It need not be fair: a thread may, in theory, come too late again and again, while the others go on. This is called *starvation*. (In a deadlock, on the other hand, *nobody* goes on.)

## Exercises [Core]

Save your answers in `my-work/13-12/`, and check them from there with
`python3 ../../tools/try.py 13-12 1`.

::: exercise 1 Predict, then count together
What does this program print?

```c file=ex1-start.c
#include <stdio.h>
#include <threads.h>

static _Thread_local int own = 1;

static int work(void *argument)
{
    const int *amount = argument;

    own += *amount;
    own += *amount;
    return own;
}

int main(void)
{
    int amounts[2] = {10, 100};
    thrd_t threads[2];

    own = 5;
    for (int i = 0; i < 2; i++) {
        if (thrd_create(&threads[i], work, &amounts[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < 2; i++) {
        int result = 0;

        thrd_join(threads[i], &result);
        printf("%d\n", result);
    }
    printf("%d\n", own);
    return 0;
}
```

```output for=ex1-start.c predict
21
201
5
```

Save it as `ex1.c`, and extend it: there should be an additional global variable `all`, to which each thread adds its `own` at the end, protected by a mutex. After the three lines, the program prints `all`. It should be 222.

::: hint
`own` stays as it is. `work` gets a critical section with one line, and `main` prepares the mutex and prints one more line.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <threads.h>

static _Thread_local int own = 1;
static mtx_t lock;
static int all = 0;             /* only while holding lock */

static int work(void *argument)
{
    const int *amount = argument;

    own += *amount;
    own += *amount;
    mtx_lock(&lock);
    all += own;
    mtx_unlock(&lock);
    return own;
}

int main(void)
{
    int amounts[2] = {10, 100};
    thrd_t threads[2];

    own = 5;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        if (thrd_create(&threads[i], work, &amounts[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < 2; i++) {
        int result = 0;

        thrd_join(threads[i], &result);
        printf("%d\n", result);
    }
    printf("%d\n", own);
    printf("%d\n", all);
    mtx_destroy(&lock);
    return 0;
}
```

```output for=ex1.c
21
201
5
222
```

Each new thread begins with `own == 1`, whatever `main` has done with *its* `own`. In the last line, `main` needs no lock: after the `join`, nobody else is there any more.
:::
:::

::: exercise 2 Complete the queue
Complete `queue_put` and `queue_take`. `queue_put` waits while the queue is full, and `queue_take` waits while it is empty. Two consumers fetch numbers and add them up, until a 0 comes. Save the program as `ex2.c`.

```c file=ex2-starter.c starter quiet
#include <stdio.h>
#include <threads.h>

enum { SIZE = 4, LAST = 1000 };

struct queue {
    mtx_t lock;                 /* protects everything in here */
    cnd_t changed;
    int items[SIZE];
    int count;                  /* how many are in it */
    int first;                  /* the place of the oldest one */
};

static struct queue queue;

static void queue_put(struct queue *q, int item)
{
    /* your code here */
    (void)q;
    (void)item;
}

static int queue_take(struct queue *q)
{
    /* your code here */
    (void)q;
    return 0;
}

static int consumer(void *argument)
{
    int *sum = argument;

    for (int n = queue_take(&queue); n != 0; n = queue_take(&queue)) {
        *sum += n;
    }
    return 0;
}

int main(void)
{
    int sums[2] = {0};
    thrd_t threads[2];

    if (mtx_init(&queue.lock, mtx_plain) != thrd_success
        || cnd_init(&queue.changed) != thrd_success) {
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        if (thrd_create(&threads[i], consumer, &sums[i]) != thrd_success) {
            return 1;
        }
    }
    for (int n = 1; n <= LAST; n++) {
        queue_put(&queue, n);
    }
    queue_put(&queue, 0);               /* one end sign for each consumer */
    queue_put(&queue, 0);
    for (int i = 0; i < 2; i++) {
        thrd_join(threads[i], NULL);
    }
    printf("%d\n", sums[0] + sums[1]);
    cnd_destroy(&queue.changed);
    mtx_destroy(&queue.lock);
    return 0;
}
```

It should print 500500.

::: hint
The new item belongs to the place `(first + count) % SIZE`.
:::

::: hint
Who has to be woken up after `put`, and who after `take`? With `cnd_broadcast`, you need not think about it.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <threads.h>

enum { SIZE = 4, LAST = 1000 };

struct queue {
    mtx_t lock;                 /* protects everything in here */
    cnd_t changed;
    int items[SIZE];
    int count;                  /* how many are in it */
    int first;                  /* the place of the oldest one */
};

static struct queue queue;

static void queue_put(struct queue *q, int item)
{
    mtx_lock(&q->lock);
    while (q->count == SIZE) {
        cnd_wait(&q->changed, &q->lock);
    }
    q->items[(q->first + q->count) % SIZE] = item;
    q->count++;
    cnd_broadcast(&q->changed);
    mtx_unlock(&q->lock);
}

static int queue_take(struct queue *q)
{
    mtx_lock(&q->lock);
    while (q->count == 0) {
        cnd_wait(&q->changed, &q->lock);
    }

    int item = q->items[q->first];

    q->first = (q->first + 1) % SIZE;
    q->count--;
    cnd_broadcast(&q->changed);
    mtx_unlock(&q->lock);
    return item;
}

static int consumer(void *argument)
{
    int *sum = argument;

    for (int n = queue_take(&queue); n != 0; n = queue_take(&queue)) {
        *sum += n;
    }
    return 0;
}

int main(void)
{
    int sums[2] = {0};
    thrd_t threads[2];

    if (mtx_init(&queue.lock, mtx_plain) != thrd_success
        || cnd_init(&queue.changed) != thrd_success) {
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        if (thrd_create(&threads[i], consumer, &sums[i]) != thrd_success) {
            return 1;
        }
    }
    for (int n = 1; n <= LAST; n++) {
        queue_put(&queue, n);
    }
    queue_put(&queue, 0);               /* one end sign for each consumer */
    queue_put(&queue, 0);
    for (int i = 0; i < 2; i++) {
        thrd_join(threads[i], NULL);
    }
    printf("%d\n", sums[0] + sums[1]);
    cnd_destroy(&queue.changed);
    mtx_destroy(&queue.lock);
    return 0;
}
```

```output for=ex2.c
500500
```

Why two zeros? Each consumer ends after its *first* 0. With only one, the second consumer would wait for ever. How the numbers are divided between the two is different each time. The sum of both is always right.
:::
:::

::: exercise 3 The friends
Repair the program from the beginning so that it can never get stuck, however often the two transfer something. Do not remove the `thrd_sleep`: it shows that your solution does not depend on luck. Both locks must be held during a transfer. Save the program as `ex3.c`. It should print `Ada 110, Ben 90`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <threads.h>

struct account {
    int number;
    mtx_t lock;                 /* protects balance */
    int balance;
};

static struct account ada = {.number = 1, .balance = 100};
static struct account ben = {.number = 2, .balance = 100};

static void transfer(struct account *from, struct account *to, int amount)
{
    mtx_lock(&from->lock);
    thrd_sleep(&(struct timespec){.tv_nsec = 10000000}, NULL);  /* 10 ms */
    mtx_lock(&to->lock);
    from->balance -= amount;
    to->balance += amount;
    mtx_unlock(&to->lock);
    mtx_unlock(&from->lock);
}

static int ada_pays(void *argument)
{
    (void)argument;
    transfer(&ada, &ben, 10);
    return 0;
}

static int ben_pays(void *argument)
{
    (void)argument;
    transfer(&ben, &ada, 20);
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;

    mtx_init(&ada.lock, mtx_plain);
    mtx_init(&ben.lock, mtx_plain);
    thrd_create(&a, ada_pays, NULL);
    thrd_create(&b, ben_pays, NULL);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("Ada %d, Ben %d\n", ada.balance, ben.balance);
    return 0;
}
```

::: hint
The order of the locks must not depend on who pays.
:::

::: hint
A thread that locks an ordinary mutex twice waits for itself, for ever. When could this happen in `transfer`?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <threads.h>

struct account {
    int number;
    mtx_t lock;                 /* protects balance */
    int balance;
};

static struct account ada = {.number = 1, .balance = 100};
static struct account ben = {.number = 2, .balance = 100};

/* Always locks the account with the smaller number first. */
static void transfer(struct account *from, struct account *to, int amount)
{
    struct account *first = from->number < to->number ? from : to;
    struct account *second = first == from ? to : from;

    if (from == to) {
        return;                 /* the same lock twice would never end */
    }
    mtx_lock(&first->lock);
    thrd_sleep(&(struct timespec){.tv_nsec = 10000000}, NULL);  /* 10 ms */
    mtx_lock(&second->lock);
    from->balance -= amount;
    to->balance += amount;
    mtx_unlock(&second->lock);
    mtx_unlock(&first->lock);
}

static int ada_pays(void *argument)
{
    (void)argument;
    transfer(&ada, &ben, 10);
    return 0;
}

static int ben_pays(void *argument)
{
    (void)argument;
    transfer(&ben, &ada, 20);
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;

    mtx_init(&ada.lock, mtx_plain);
    mtx_init(&ben.lock, mtx_plain);
    thrd_create(&a, ada_pays, NULL);
    thrd_create(&b, ben_pays, NULL);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("Ada %d, Ben %d\n", ada.balance, ben.balance);
    return 0;
}
```

```output for=ex3.c
Ada 110, Ben 90
```

The order of *unlocking* does not matter: nobody waits there. A transfer to the same account would be a deadlock with only one thread, because an ordinary mutex cannot be taken twice.
:::
:::

::: exercise 4 From an empty file
Two threads play table tennis. One of them prints `ping`, and the other one `pong`, always in turns. Write `ex4.c`. It reads the number of rounds from the standard input (1 to 1000). For 2, it prints:

```
ping
pong
ping
pong
```

- `ping` is always first.
- Both threads use the *same* function, and get different data.
- No `thrd_sleep`, and no waiting loop without a condition variable.

::: hint
A common variable says whose turn it is: 0 or 1. Each player waits until it contains their own number.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="2\n"
#include <stdio.h>
#include <threads.h>

struct player {
    int number;                 /* 0 or 1 */
    int rounds;
    const char *word;
};

static mtx_t lock;              /* protects turn */
static cnd_t changed;
static int turn = 0;            /* the number of the player who is next */

static int play(void *argument)
{
    const struct player *p = argument;

    for (int i = 0; i < p->rounds; i++) {
        mtx_lock(&lock);
        while (turn != p->number) {
            cnd_wait(&changed, &lock);
        }
        printf("%s\n", p->word);
        turn = 1 - turn;
        cnd_broadcast(&changed);
        mtx_unlock(&lock);
    }
    return 0;
}

int main(void)
{
    int rounds = 0;

    if (scanf("%d", &rounds) != 1 || rounds < 1 || rounds > 1000) {
        printf("1 to 1000, please\n");
        return 1;
    }

    struct player players[2] = {{0, rounds, "ping"}, {1, rounds, "pong"}};
    thrd_t threads[2];

    if (mtx_init(&lock, mtx_plain) != thrd_success
        || cnd_init(&changed) != thrd_success) {
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        if (thrd_create(&threads[i], play, &players[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < 2; i++) {
        thrd_join(threads[i], NULL);
    }
    cnd_destroy(&changed);
    mtx_destroy(&lock);
    return 0;
}
```

```output for=ex4.c
2
ping
pong
ping
pong
```

Here, the `printf` has to be inside of the critical section, although this is slow: the *order* of the lines is what matters. Strictly speaking, two threads that always wait for each other are of no use. But this is the simplest exercise for understanding a condition variable.
:::
:::

::: challenge 5 The philosophers
Write `ex5.c`. It reads the number of philosophers P (2 to 20) and the number of meals M (1 to 10000). Each philosopher is a thread, and each fork is a mutex. Philosopher `i` sits between the forks `i` and `(i + 1) % P`. For a meal, they need both. Each one eats M times.

In addition, the program checks itself. If your locks are right, a fork can never be in two hands. To test that, write the number of the user into the fork after locking it, and delete it before unlocking. If somebody has locked a fork and finds a user in it, the program prints `two hands on fork N`. At the end, it prints how many meals there were altogether, for `5 1000`:

```
5000 meals, 0 mistakes
```

It must never get stuck.

::: hint
The forks are numbered already. Which one does the last philosopher have to take first?
:::

::: hint
Count meals and mistakes in each thread for itself, and add them up at the end.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="5 1000\n"
#include <stdio.h>
#include <threads.h>

enum { MAX_PHILOSOPHERS = 20, NOBODY = -1 };

struct fork {
    mtx_t lock;                 /* protects user */
    int user;
};

struct philosopher {
    int number;
    int first;                  /* the fork with the smaller number */
    int second;
    int meals_wanted;
    int meals;
    int mistakes;
};

static struct fork forks[MAX_PHILOSOPHERS];

static void take_fork(struct philosopher *p, int number)
{
    struct fork *f = &forks[number];

    mtx_lock(&f->lock);
    if (f->user != NOBODY) {
        printf("two hands on fork %d\n", number);
        p->mistakes++;
    }
    f->user = p->number;
}

static void put_back(int number)
{
    struct fork *f = &forks[number];

    f->user = NOBODY;
    mtx_unlock(&f->lock);
}

static int live(void *argument)
{
    struct philosopher *p = argument;

    for (int i = 0; i < p->meals_wanted; i++) {
        take_fork(p, p->first);
        take_fork(p, p->second);
        p->meals++;
        put_back(p->second);
        put_back(p->first);
    }
    return 0;
}

int main(void)
{
    struct philosopher people[MAX_PHILOSOPHERS] = {{0}};
    thrd_t threads[MAX_PHILOSOPHERS];
    int count = 0;
    int wanted = 0;
    int meals = 0;
    int mistakes = 0;

    if (scanf("%d %d", &count, &wanted) != 2 || count < 2
        || count > MAX_PHILOSOPHERS || wanted < 1 || wanted > 10000) {
        printf("P (2 to 20) and M (1 to 10000), please\n");
        return 1;
    }
    for (int i = 0; i < count; i++) {
        forks[i].user = NOBODY;
        if (mtx_init(&forks[i].lock, mtx_plain) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < count; i++) {
        int left = i;
        int right = (i + 1) % count;

        people[i].number = i;
        people[i].first = left < right ? left : right;
        people[i].second = left < right ? right : left;
        people[i].meals_wanted = wanted;
        if (thrd_create(&threads[i], live, &people[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < count; i++) {
        thrd_join(threads[i], NULL);
        meals += people[i].meals;
        mistakes += people[i].mistakes;
    }
    printf("%d meals, %d mistakes\n", meals, mistakes);
    return 0;
}
```

```output for=ex5.c
5 1000
5000 meals, 0 mistakes
```

```output for=ex5.c input="2 10000\n"
2 10000
20000 meals, 0 mistakes
```

With `first = left` for everybody, the program would get stuck once in a while. Try it with `2 10000`. The last philosopher is the only one for whom the right fork has the smaller number. This one exception is enough.
:::
:::

## Quiz [Core]

```quiz
Q: Function f takes lock A, and then lock B. Function g takes B, and then A. When is this a mistake?
- [ ] only if both are called by the same thread :: One thread carries them out one after the other. This works.
- [x] always, if two threads can call them at the same time :: Yes. Then each one can hold what the other one needs.
- [ ] never, since each lock is given back :: They never get as far as giving back.
why: A different order means a possible circle.

Q: What does `cnd_wait` do with the mutex?
- [ ] Nothing, it only needs it for checking :: Then nobody else could change the variable.
- [x] It gives it back while sleeping, and has it again when it returns :: Yes.
- [ ] It destroys it, and makes a new one :: The mutex stays the same.
why: Sleeping with the lock in hand would block everybody.

Q: Why does the condition variable need an ordinary variable such as `full`?
- [x] Because a call that nobody hears is lost :: Yes. Whoever comes later sees in the variable that something is already there.
- [ ] Because `cnd_t` can store only numbers up to 255 :: It stores nothing at all for you.
- [ ] Because the compiler demands it :: It is translated without it as well, and is wrong.
why: The variable is the truth, and the call is only a hint to look.

Q: `static _Thread_local int depth;` How many of them are there in a program with `main` and three helpers?
- [ ] one :: This would be so without `_Thread_local`.
- [ ] three :: `main` has one, too.
- [x] four :: Yes. One for each thread.
why: `main` runs in a thread as well.

Q: Two threads should talk to each other. What is usually the best beginning?
- [ ] global variables, and a lock for each :: Many locks mean many possible circles.
- [x] a queue between them :: Yes. Then the locks are only in there, in two functions.
- [ ] `thrd_sleep`, until the other one is certainly ready :: "Certainly" does not exist with times.
why: Share as little as possible, and in one place.
```

## Summary [Core]

::: summary
- Deadlock: several threads wait for each other in a circle. A fixed order of the locks prevents it.
- A condition variable lets a thread sleep until something has happened. It belongs together with a mutex and an ordinary variable.
- `cnd_wait` always stands in a `while`. The variable is changed only while holding the lock.
- Producer, queue, consumer: threads that only talk through queues need no other locks.
- `call_once` prepares something once. `_Thread_local` gives each thread a variable of its own.
- ThreadSanitizer also reports contradictions in the order of locks.

| To do this | Write this |
|---|---|
| wait for something | `while (!full) { cnd_wait(&changed, &lock); }` |
| report a change | `full = true; cnd_broadcast(&changed);`, with the lock |
| wait at most until a moment | `cnd_timedwait(&changed, &lock, &until)` |
| exactly once | `once_flag f = ONCE_FLAG_INIT;`, `call_once(&f, prepare);` |
| one variable per thread | `static _Thread_local int depth;` |
| take a lock only if it is free | `mtx_trylock(&lock) == thrd_success` |
| where does each thread stand? | in GDB: `thread apply all backtrace` |
:::

For a single counter, a mutex is a lot of effort: lock, add 1, unlock. Processors can do that in *one* instruction that nobody can interrupt. In the next chapter, you learn how to use it, with the word `_Atomic`.
