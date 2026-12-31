# pthreads

A program wants to start a thread with a very small stack. This fails, and the program reports it like this:

```c file=success.c std=gnu17 broken
#include <pthread.h>
#include <stdio.h>

static void *work(void *argument)
{
    return argument;
}

int main(void)
{
    pthread_attr_t wishes;
    pthread_t helper;

    pthread_attr_init(&wishes);
    if (pthread_attr_setstacksize(&wishes, 1000) != 0) {
        perror("cannot set the size of the stack");
        return 1;
    }
    if (pthread_create(&helper, &wishes, work, NULL) != 0) {
        perror("cannot start a thread");
        return 1;
    }
    pthread_attr_destroy(&wishes);
    pthread_join(helper, NULL);
    return 0;
}
```

```output for=success.c exit=1
cannot set the size of the stack: Success
```

It failed because of: success. Such messages really appear in log files, and they have cost many people many hours.

Something has failed, and the program has noticed it. It has asked `errno` for the reason, as you have learned in this part. But `errno` is 0. The functions for threads on Linux follow a different rule, which one has to know.

In [Threads](13-11-threads.md), you worked with `<threads.h>` from the C standard. It is pleasantly small. But nearly every existing program on Linux and macOS uses its older sister, **pthreads**. You will be able to read it quickly, because the ideas are the same. This chapter shows what is different, and what is additionally possible.

::: goals
- Translate between `<threads.h>` and pthreads
- Report errors of pthread functions correctly
- Give a thread its task, and get a result back
- Use what only pthreads have: read-write locks, checking mutexes, and wishes for the stack
- Decide which of the two you take
:::

## The same thing with other names [Core]

The standard for POSIX threads appeared in 1995, 16 years before the threads of C11. The committee for C took over the ideas, and shortened the names:

| `<threads.h>` | `<pthread.h>` |
|---|---|
| `thrd_t`, `mtx_t`, `cnd_t` | `pthread_t`, `pthread_mutex_t`, `pthread_cond_t` |
| `thrd_create(&t, f, arg)` | `pthread_create(&t, NULL, f, arg)` |
| `thrd_join(t, &number)` | `pthread_join(t, &pointer)` |
| `mtx_init(&m, mtx_plain)` | `pthread_mutex_init(&m, NULL)` |
| `mtx_lock`, `mtx_unlock` | `pthread_mutex_lock`, `pthread_mutex_unlock` |
| `cnd_wait`, `cnd_signal`, `cnd_broadcast` | `pthread_cond_wait`, `pthread_cond_signal`, `pthread_cond_broadcast` |
| `call_once(&flag, f)` | `pthread_once(&flag, f)` |
| `int f(void *)` | `void *f(void *)` |

So two functions that belong together look like this:

```c file=first.c std=gnu17 threads
#include <pthread.h>
#include <stdio.h>
#include <string.h>

static void *work(void *argument)
{
    int *number = argument;

    *number = *number * *number;
    return NULL;
}

int main(void)
{
    pthread_t helper;
    int number = 12;
    int error = pthread_create(&helper, NULL, work, &number);

    if (error != 0) {
        fprintf(stderr, "cannot start a thread: %s\n", strerror(error));
        return 1;
    }
    pthread_join(helper, NULL);
    printf("the helper says %d\n", number);
    return 0;
}
```

```output for=first.c
the helper says 144
```

There are four differences:

1. **The second argument** of `pthread_create` contains special wishes, for example for the stack. `NULL` means: none.
2. **The function returns a `void *`**, and not an `int`. We will come to this in a moment.
3. **The error is the return value.** 0 means that everything went well. Any other number *is* the reason. `errno` is not touched. So one does not use `perror`, but `strerror(error)`.
4. **A mutex can be ready from the start**, without a function: `static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;`. This is practical for global ones. `<threads.h>` has nothing like this.

The third point solves the riddle from the beginning. The correct lines are:

```c
int error = pthread_attr_setstacksize(&wishes, 1000);

if (error != 0) {
    fprintf(stderr, "cannot set the size of the stack: %s\n", strerror(error));
}
```

Then, `Invalid argument` appears. 1000 bytes are too few for a stack. The smallest permitted number is `PTHREAD_STACK_MIN` (from `<limits.h>`), which is 16,384 on many systems.

When compiling, one adds `-pthread`: `gcc -std=gnu17 -pthread first.c -o first`. On new systems, it is no longer necessary, but it does no harm.

::: wondering Why do these functions not simply use `errno`?
When they were designed, `errno` was a single global variable on many systems. With several threads, this does not work: one thread would overwrite the error of the other. So the designers returned the error directly. Today, each thread has its own `errno`, so this problem no longer exists. But the rule has remained.
:::

## Give a task, get a result [Core]

A thread gets exactly one pointer. If it needs more, one hands over a structure. The result goes into the same structure. So each thread has its own sheet of paper, on which stands what it has to do, and on which it writes its answer:

```c file=parts.c std=gnu17 threads
#include <pthread.h>
#include <stdio.h>
#include <string.h>

enum { THREADS = 4, COUNT = 1000000 };

struct task {
    const int *values;          /* in: the piece of this thread */
    int count;
    long long sum;              /* out */
};

static void *add_up(void *argument)
{
    struct task *t = argument;
    long long sum = 0;

    for (int i = 0; i < t->count; i++) {
        sum += t->values[i];
    }
    t->sum = sum;
    return NULL;
}

int main(void)
{
    static int values[COUNT];
    pthread_t helpers[THREADS];
    struct task tasks[THREADS];
    int started = 0;
    long long total = 0;

    for (int i = 0; i < COUNT; i++) {
        values[i] = i % 10;
    }
    for (int i = 0; i < THREADS; i++) {
        int from = i * (COUNT / THREADS);

        tasks[i] = (struct task){.values = &values[from], .count = COUNT / THREADS};

        int error = pthread_create(&helpers[i], NULL, add_up, &tasks[i]);

        if (error != 0) {
            fprintf(stderr, "cannot start a thread: %s\n", strerror(error));
            break;
        }
        started++;
    }
    for (int i = 0; i < started; i++) {
        pthread_join(helpers[i], NULL);
        total += tasks[i].sum;
    }
    if (started < THREADS) {
        return 1;
    }
    printf("sum %lld\n", total);
    return 0;
}
```

```output for=parts.c
sum 4500000
```

No mutex is needed. Each thread only writes into its own `struct task`, and `main` reads only after `pthread_join`. Notice also that only the threads that have really been started are joined.

```layers alt="The array of values is divided into four pieces. Each thread has its own task structure with a pointer to its piece and a place for its sum."
**values** | 0 ... 249,999 | 250,000 ... 499,999 | 500,000 ... 749,999 | 750,000 ... 999,999
**thread** | 1 | 2 | 3 | 4
**writes to** | `tasks[0].sum` | `tasks[1].sum` | `tasks[2].sum` | `tasks[3].sum`
```

### The returned pointer

`pthread_join(t, &result)` delivers the pointer that the function has returned. It must point to something that is still there when the thread has ended, for example memory from `malloc`:

```c file=returned.c std=gnu17 threads
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

static void *work(void *argument)
{
    int *result = malloc(sizeof *result);

    (void)argument;
    if (result != NULL) {
        *result = 42;
    }
    return result;
}

int main(void)
{
    pthread_t helper;
    void *place = NULL;

    if (pthread_create(&helper, NULL, work, NULL) != 0) {
        return 1;
    }
    pthread_join(helper, &place);

    int *result = place;

    if (result != NULL) {
        printf("%d\n", *result);
    }
    free(result);
    return 0;
}
```

```output for=returned.c
42
```

The thread reserves the memory, and `main` has to free it. The structure from above is usually simpler.

::: mistake A pointer into a stack that no longer exists
```c
static void *work(void *argument)
{
    int result = 42;

    return &result;             /* wrong: result dies with the thread */
}
```

**What you see:** sometimes 42, sometimes nonsense, sometimes a crash.

**Why:** each thread has its own stack, and local variables lie on it. When the thread ends, they are gone. It is the same mistake as with a normal function that returns the address of a local variable, only harder to see.

**How to avoid it:** write the result into the structure that the caller has handed over.

The same mistake exists in the other direction: `pthread_create(&t[i], NULL, work, &i)` in a loop. All threads get the address of the *same* `i`, and while they are starting, `i` goes on counting. So give each thread an address of its own, as `&tasks[i]` above.
:::

## What only pthreads can do [Core]

### Locks for reading and for writing

A normal mutex lets only one thread in. But if many threads only *read*, they do not disturb each other. For this, there is the **read-write lock**: any number of readers at the same time, *or* one single writer.

```c file=shared-settings.c std=gnu17 threads
#include <pthread.h>
#include <stdio.h>

enum { READERS = 3, TURNS = 1000 };

/* Both numbers always belong together: high is low + 10. */
static struct { int low; int high; } limits = {0, 10};
static pthread_rwlock_t lock = PTHREAD_RWLOCK_INITIALIZER;

static void *reader(void *argument)
{
    int *wrong = argument;

    for (int i = 0; i < TURNS; i++) {
        pthread_rwlock_rdlock(&lock);           /* together with other readers */
        if (limits.high - limits.low != 10) {
            (*wrong)++;
        }
        pthread_rwlock_unlock(&lock);
    }
    return NULL;
}

int main(void)
{
    pthread_t readers[READERS];
    int wrong[READERS] = {0};
    int total = 0;

    for (int i = 0; i < READERS; i++) {
        if (pthread_create(&readers[i], NULL, reader, &wrong[i]) != 0) {
            return 1;
        }
    }
    for (int i = 0; i < TURNS; i++) {
        pthread_rwlock_wrlock(&lock);           /* alone */
        limits.low++;
        limits.high++;
        pthread_rwlock_unlock(&lock);
    }
    for (int i = 0; i < READERS; i++) {
        pthread_join(readers[i], NULL);
        total += wrong[i];
    }
    printf("limits %d to %d, %d times wrong\n", limits.low, limits.high, total);
    return 0;
}
```

```output for=shared-settings.c
limits 1000 to 1010, 0 times wrong
```

Is it always better than a mutex? No. It has more to manage, so each locking and unlocking takes longer. It pays off only if one reads much more often than one writes, *and* if the readers need the lock for a longer time. For two numbers as here, a mutex would be faster. So measure first.

### A mutex that notices mistakes

If a thread locks a normal mutex twice, it waits for itself, for ever. For testing, there is a kind that reports this:

```c file=checking.c std=gnu17
#include <pthread.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    pthread_mutexattr_t wishes;
    pthread_mutex_t lock;

    pthread_mutexattr_init(&wishes);
    pthread_mutexattr_settype(&wishes, PTHREAD_MUTEX_ERRORCHECK);
    pthread_mutex_init(&lock, &wishes);
    pthread_mutexattr_destroy(&wishes);

    printf("lock:   %s\n", strerror(pthread_mutex_lock(&lock)));
    printf("again:  %s\n", strerror(pthread_mutex_lock(&lock)));
    printf("unlock: %s\n", strerror(pthread_mutex_unlock(&lock)));
    printf("again:  %s\n", strerror(pthread_mutex_unlock(&lock)));
    pthread_mutex_destroy(&lock);
    return 0;
}
```

```output for=checking.c
lock:   Success
again:  Resource deadlock avoided
unlock: Success
again:  Operation not permitted
```

(`strerror(0)` is `Success`.) The second `lock` would have waited for ever with a normal mutex. The second `unlock` was refused, because the mutex was no longer locked.

The pattern with the wishes is the same everywhere in pthreads. The types for wishes have `attr` in their names, short for *attributes*. `pthread_mutexattr_init` prepares a set of wishes, and `pthread_mutexattr_settype` changes one of them. Then one hands the set over when creating the mutex. After that, it is no longer needed, and `pthread_mutexattr_destroy` ends it.

There is also `PTHREAD_MUTEX_RECURSIVE`: here, the same thread may lock several times, and must unlock as often. It is often a sign that nobody knows any more who holds which lock.

### Wishes for the stack

On Linux with the usual C library, each thread gets 8 megabytes for its stack. On the small Linux system Alpine, which is popular for containers, it is only 128 kilobytes. A program with a large local array works on the one system, and crashes on the other with a segmentation fault. If you need a certain size, say so:

```c
pthread_attr_t wishes;

pthread_attr_init(&wishes);
pthread_attr_setstacksize(&wishes, 1024 * 1024);        /* 1 MiB */
error = pthread_create(&helper, &wishes, work, &task);
pthread_attr_destroy(&wishes);
```

```quiz
Q: `pthread_mutex_lock(&lock)` returns 35. How do you find out what this means?
- [ ] `perror("lock")` :: It asks `errno`, and pthread functions do not set it.
- [x] `strerror(35)` :: Yes. The returned number is the error itself. (On Linux, 35 is `EDEADLK`.)
- [ ] `strerror(errno)` :: The same as `perror`: the wrong source.
why: Not -1 and `errno`, but the number directly.
```

## Which one should I take? [Core]

| Take `<threads.h>` | Take pthreads |
|---|---|
| for learning, and for small new programs | if the existing code already uses them |
| if the program should also run on systems without POSIX | if it should run on macOS: `<threads.h>` is missing there |
| if a thread, a mutex and a condition variable are enough | if you need read-write locks, stack sizes, names or priorities |
| | if you want to use ThreadSanitizer: it knows pthreads best |

`<threads.h>` is optional in the standard. If `__STDC_NO_THREADS__` is defined, it does not exist. So in practice, pthreads are often the more portable choice, although they do not belong to C.

On Linux, both are the same thing inside. Nevertheless, do not mix them for the same object: do not lock a `mtx_t` with `pthread_mutex_lock`.

::: mental-model Two keyboards for the same instrument
`<threads.h>` and pthreads are like a small keyboard and a large organ that play the same pipes. Whoever knows the melody can play it on both. The small one has fewer keys, and one learns it faster. The large one can do more, and one needs it rarely, but then nothing else will do.

**Where this breaks down:** on some systems, only one of the two is there.
:::

::: tip Give your threads names
`pthread_setname_np(pthread_self(), "network")` gives the running thread a name of at most 15 characters on Linux. It then appears in gdb with `info threads`, and in `top -H`. With ten threads, this saves a lot of guessing. (`_np` means *non-portable*: other systems have it in a different form, or not at all.)
:::

::: in-firmware Pthreads on small chips
Some operating systems for microcontrollers, such as Zephyr and NuttX, offer a part of pthreads in addition to their own functions. So one can take over existing code. But the stack becomes really important there: 8 megabytes are more than the whole memory of the chip. Usually, a task gets 512 bytes to 4 kilobytes, and one has to measure how much of it is used.
:::

## Signals in a program with threads [Deeper]

A signal for the process can be delivered to any thread. So a handler could run in a thread that is just holding a lock. If the handler wants the same lock, the thread waits for itself, for ever. The clean solution is: all threads block the signals, and one single thread waits for them with `sigwait`.

```c file=signal-thread.c std=gnu17 threads
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static bool stop = false;

static void *signal_thread(void *argument)
{
    const sigset_t *wanted = argument;
    int number = 0;

    sigwait(wanted, &number);
    printf("signal thread: SIGTERM\n");
    pthread_mutex_lock(&lock);                  /* everything is allowed here */
    stop = true;
    pthread_cond_broadcast(&changed);
    pthread_mutex_unlock(&lock);
    return NULL;
}

int main(void)
{
    static sigset_t wanted;
    pthread_t helper;

    sigemptyset(&wanted);
    sigaddset(&wanted, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &wanted, NULL);  /* before the first thread */
    if (pthread_create(&helper, NULL, signal_thread, &wanted) != 0) {
        return 1;
    }
    kill(getpid(), SIGTERM);

    pthread_mutex_lock(&lock);
    while (!stop) {
        pthread_cond_wait(&changed, &lock);
    }
    pthread_mutex_unlock(&lock);
    pthread_join(helper, NULL);
    printf("main: finished\n");
    return 0;
}
```

```output for=signal-thread.c
signal thread: SIGTERM
main: finished
```

`pthread_sigmask` works like `sigprocmask`, but for the calling thread, because each thread has a mask of its own. A new thread inherits the mask of the one that creates it. So it must be set *before* the first `pthread_create`. If one does it afterwards, the thread that was already created does not block the signal, and `SIGTERM` simply ends the program there.

**Waiting with a time limit:** `pthread_cond_timedwait` waits until a certain moment, by default measured with the normal clock of the computer, the one that shows date and time. If somebody sets the clock in the meantime, the waiting becomes longer or shorter. Pthreads can avoid this: with `pthread_condattr_setclock(&wishes, CLOCK_MONOTONIC)`, the clock that never jumps is used. `<threads.h>` cannot do this.

## Cancelling, sharing, and robust locks [Expert]

- **`pthread_cancel(t)`** asks a thread to end. It then ends at the next *cancellation point*, for example in `read` or `pthread_cond_wait`. If it is just holding a lock or has memory from `malloc`, functions must have been registered beforehand with `pthread_cleanup_push`. This is so easy to get wrong that most projects forbid it. A `stop` variable is better.
- **`pthread_detach(t)`**: nobody will wait for this thread. The kernel and the library free its stack automatically when it ends. But then you never know whether it has finished, and at the end of `main`, it is simply cut off.
- **`return` from `main` ends all threads.** `pthread_exit(NULL)` in `main` ends only the thread of `main`, and the others go on.
- **Mutexes between processes:** with the wish `PTHREAD_PROCESS_SHARED`, a mutex can lie in memory that several processes share ([next chapter](15-08-mapping-and-sharing-memory.md)), and be used by several processes. If one of them dies while holding it, all others would wait for ever. With `PTHREAD_MUTEX_ROBUST`, the next one gets the error `EOWNERDEAD`, and can repair the data.
- **Priorities:** a thread with low priority that holds a lock can hold up an important one. With `PTHREAD_PRIO_INHERIT`, it temporarily gets the higher priority. You will need this with real-time operating systems.
- **How a mutex works inside:** on Linux, it is an `int` in your memory. If it is free, one atomic instruction is enough, without any system call. Only if a thread really has to wait does it call the kernel, with `futex`. That is why a lock without competition costs only about 20 nanoseconds.
- **`fork` in a program with threads:** only the calling thread exists in the child. (See [Processes](15-04-processes.md).)

## Exercises [Core]

::: exercise 1 What do they return?
A small number can also be hidden in the pointer itself, without any memory. Then the pointer does not point to anything, and nobody may follow it. It is only used as a transport for the number. `intptr_t` from `<stdint.h>` is an integer type that is as large as a pointer. This is an old trick that you will see in the code of others. Which three lines appear?

```c file=ex1.c std=gnu17 threads
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>

static void *twice(void *argument)
{
    intptr_t number = (intptr_t)argument;

    return (void *)(number * 2);
}

int main(void)
{
    pthread_t a;
    pthread_t b;
    void *result = NULL;

    if (pthread_create(&a, NULL, twice, (void *)(intptr_t)21) != 0
        || pthread_create(&b, NULL, twice, (void *)(intptr_t)5) != 0) {
        return 1;
    }
    pthread_join(b, &result);
    printf("%d\n", (int)(intptr_t)result);
    pthread_join(a, &result);
    printf("%d\n", (int)(intptr_t)result);
    printf("%d\n", pthread_create(&a, NULL, twice, NULL));
    pthread_join(a, NULL);
    return 0;
}
```

Is the order always the same, although both threads run at the same time?

::: hint
`pthread_join(b, ...)` waits for `b`, no matter which one is finished first.
:::

::: solution
```output for=ex1.c
10
42
0
```

The order is always the same, because `main` prints, and decides itself for whom it waits first. The last line shows that `pthread_create` returns 0 for success.

The conversion between `intptr_t` and `void *` is implementation-defined. It works on all usual systems. The structure is cleaner.
:::
:::

::: exercise 2 The largest one
Complete the program. Three threads each search for the largest value in their own part of the array. `main` then takes the largest of the three. Use no global variables.

```c file=ex2-start.c std=gnu17 starter
#include <pthread.h>
#include <stdio.h>

enum { THREADS = 3, PART = 4 };

struct task {
    const int *values;
    int largest;
};

/* TODO: the function for the threads */

int main(void)
{
    const int values[THREADS * PART] = {4, 9, 2, 7, 15, 3, 8, 1, 6, 12, 11, 5};
    struct task tasks[THREADS];
    int largest = 0;

    /* TODO: start three threads, wait for them, and compare */
    (void)values;
    (void)tasks;
    printf("largest: %d\n", largest);
    return 0;
}
```

::: hint
Two loops in `main`: in the first one, all are started. In the second one, `main` waits. If you wait in the first one, the threads work one after the other.
:::

::: solution
```c file=ex2.c std=gnu17 threads
#include <pthread.h>
#include <stdio.h>
#include <string.h>

enum { THREADS = 3, PART = 4 };

struct task {
    const int *values;
    int largest;
};

static void *search(void *argument)
{
    struct task *t = argument;

    t->largest = t->values[0];
    for (int i = 1; i < PART; i++) {
        if (t->values[i] > t->largest) {
            t->largest = t->values[i];
        }
    }
    return NULL;
}

int main(void)
{
    const int values[THREADS * PART] = {4, 9, 2, 7, 15, 3, 8, 1, 6, 12, 11, 5};
    struct task tasks[THREADS];
    pthread_t helpers[THREADS];
    int largest = 0;

    for (int i = 0; i < THREADS; i++) {
        tasks[i].values = &values[i * PART];

        int error = pthread_create(&helpers[i], NULL, search, &tasks[i]);

        if (error != 0) {
            fprintf(stderr, "cannot start a thread: %s\n", strerror(error));
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        pthread_join(helpers[i], NULL);
        if (i == 0 || tasks[i].largest > largest) {
            largest = tasks[i].largest;
        }
    }
    printf("largest: %d\n", largest);
    return 0;
}
```

```output for=ex2.c
largest: 15
```

If the second `pthread_create` fails, this program simply ends, and with it the first thread. For such a small program, this is fine.
:::
:::

::: exercise 3 The account that nobody can open any more
Two threads withdraw money from an account, each 5 times 30, and there are 200 on it. The program hangs. Find the mistake, and repair it. It should print `6 times paid out, 20 left`.

```c file=ex3-start.c std=gnu17 starter
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int balance = 200;
static int paid = 0;

static bool withdraw(int amount)
{
    pthread_mutex_lock(&lock);
    if (balance < amount) {
        return false;
    }
    balance -= amount;
    paid++;
    pthread_mutex_unlock(&lock);
    return true;
}

static void *customer(void *argument)
{
    (void)argument;
    for (int i = 0; i < 5; i++) {
        withdraw(30);
    }
    return NULL;
}

int main(void)
{
    pthread_t a;
    pthread_t b;

    if (pthread_create(&a, NULL, customer, NULL) != 0
        || pthread_create(&b, NULL, customer, NULL) != 0) {
        return 1;
    }
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    printf("%d times paid out, %d left\n", paid, balance);
    return 0;
}
```

::: hint
Follow each way out of `withdraw`.
:::

::: solution
```c file=ex3.c std=gnu17 threads
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int balance = 200;
static int paid = 0;

static bool withdraw(int amount)
{
    bool possible = false;

    pthread_mutex_lock(&lock);
    if (balance >= amount) {
        balance -= amount;
        paid++;
        possible = true;
    }
    pthread_mutex_unlock(&lock);
    return possible;
}

static void *customer(void *argument)
{
    (void)argument;
    for (int i = 0; i < 5; i++) {
        withdraw(30);
    }
    return NULL;
}

int main(void)
{
    pthread_t a;
    pthread_t b;

    if (pthread_create(&a, NULL, customer, NULL) != 0
        || pthread_create(&b, NULL, customer, NULL) != 0) {
        return 1;
    }
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    printf("%d times paid out, %d left\n", paid, balance);
    return 0;
}
```

```output for=ex3.c
6 times paid out, 20 left
```

The first refusal left the function without `pthread_mutex_unlock`. From then on, everybody waited. The best protection: one single way out, with the `unlock` directly before it.

`main` reads `paid` and `balance` without the lock. This is allowed, because both threads have ended, and `pthread_join` creates the necessary order.
:::
:::

::: exercise 4 Counting prime numbers
Write `ex4.c`. `./ex4 T N` counts the prime numbers from 2 to N with T threads, and prints `N: COUNT primes`. T from 1 to 16, N from 2 to 10,000,000. The number must be the same for every T. Wrong use: `Usage: ex4 T N` on stderr and 2.

Large numbers need longer than small ones. If each thread gets one piece in a row, the last one works the longest. So let thread number k take the numbers k + 2, k + 2 + T, k + 2 + 2T and so on. Then everybody gets small and large ones.

Compare the times: `time ./ex4 1 5000000` and `time ./ex4 4 5000000`.

::: hint
For testing whether n is prime, it is enough to try all divisors d with d · d <= n.
:::

::: solution
```c file=ex4.c std=gnu17 threads args="4 100000" timeout=20
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST_THREADS = 16, LARGEST = 10000000 };

struct task {
    long first;
    long step;
    long last;
    long count;                 /* out */
};

static bool is_prime(long n)
{
    if (n % 2 == 0) {
        return n == 2;
    }
    for (long d = 3; d * d <= n; d += 2) {
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

static void *count_primes(void *argument)
{
    struct task *t = argument;
    long count = 0;             /* local: no thread disturbs another one */

    for (long n = t->first; n <= t->last; n += t->step) {
        if (is_prime(n)) {
            count++;
        }
    }
    t->count = count;
    return NULL;
}

/* The number in text, or 0 if it is not from 1 to largest. */
static long parse(const char *text, long largest)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= 1 && n <= largest ? n : 0;
}

int main(int argc, char *argv[])
{
    long threads = argc == 3 ? parse(argv[1], MOST_THREADS) : 0;
    long last = argc == 3 ? parse(argv[2], LARGEST) : 0;
    pthread_t helpers[MOST_THREADS];
    struct task tasks[MOST_THREADS];
    long total = 0;

    if (threads == 0 || last < 2) {
        fprintf(stderr, "Usage: ex4 T N\n");
        return 2;
    }
    for (long i = 0; i < threads; i++) {
        tasks[i] = (struct task){.first = i + 2, .step = threads, .last = last};

        int error = pthread_create(&helpers[i], NULL, count_primes, &tasks[i]);

        if (error != 0) {
            fprintf(stderr, "ex4: %s\n", strerror(error));
            return 1;
        }
    }
    for (long i = 0; i < threads; i++) {
        pthread_join(helpers[i], NULL);
        total += tasks[i].count;
    }
    printf("%ld: %ld primes\n", last, total);
    return 0;
}
```

```output for=ex4.c
100000: 9592 primes
```

```output for=ex4.c args="1 100000"
100000: 9592 primes
```

```output for=ex4.c args="16 10"
10: 4 primes
```

```output for=ex4.c args="17 10" exit=2
Usage: ex4 T N
```

One point deserves attention: with an even number of threads, one half of them only gets even numbers, and is finished at once. With T = 4, only two threads really work. Better: let the threads fetch the next piece from a common counter, one that is protected by a mutex or atomic. Then nobody is idle, whatever the numbers look like. That is the idea of the next task.
:::
:::

::: challenge 5 A pool of workers
Starting a new thread for each small task is expensive. So one starts a few **workers** once, and gives them the tasks through a queue. This is a *thread pool*.

Write `ex5.c`. It reads whole numbers from 1 to 1,000,000 from standard input (at most 1000 of them), and calculates for each one how many steps it takes to reach 1 with the following rule: an even n becomes n / 2, an odd n becomes 3n + 1. The numbers are calculated by 4 workers. The queue has only 8 places, so `main` sometimes has to wait. At the end, all results are printed in the order of the input, as `N: S steps`. After invalid input, or at the end, no more numbers are read.

::: hint
Put into the queue only the *index* of the task in an array. Each task has its own place for the result there.
:::

::: hint
The end: a member `closed` in the structure of the queue. After the last task, `main` sets it, and wakes all workers with `pthread_cond_broadcast`.
:::

::: solution
```c file=ex5.c std=gnu17 threads input="27\n1\n97\n6\n871\n1000000\nend\n"
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { WORKERS = 4, PLACES = 8, MOST = 1000, LARGEST = 1000000 };

struct task {
    long number;
    int steps;                          /* out */
};

struct queue {
    pthread_mutex_t lock;               /* protects everything below */
    pthread_cond_t changed;
    struct task *items[PLACES];
    unsigned int in;
    unsigned int out;
    bool closed;
};

static void put(struct queue *q, struct task *t)
{
    pthread_mutex_lock(&q->lock);
    while (q->in - q->out == PLACES) {
        pthread_cond_wait(&q->changed, &q->lock);
    }
    q->items[q->in % PLACES] = t;
    q->in++;
    pthread_cond_broadcast(&q->changed);
    pthread_mutex_unlock(&q->lock);
}

/* NULL: the queue is closed and empty. */
static struct task *take(struct queue *q)
{
    struct task *t = NULL;

    pthread_mutex_lock(&q->lock);
    while (q->in == q->out && !q->closed) {
        pthread_cond_wait(&q->changed, &q->lock);
    }
    if (q->in != q->out) {
        t = q->items[q->out % PLACES];
        q->out++;
        pthread_cond_broadcast(&q->changed);
    }
    pthread_mutex_unlock(&q->lock);
    return t;
}

static void close_queue(struct queue *q)
{
    pthread_mutex_lock(&q->lock);
    q->closed = true;
    pthread_cond_broadcast(&q->changed);
    pthread_mutex_unlock(&q->lock);
}

static int count_steps(long long n)
{
    int steps = 0;

    while (n != 1) {
        n = n % 2 == 0 ? n / 2 : 3 * n + 1;
        steps++;
    }
    return steps;
}

static void *worker(void *argument)
{
    struct queue *q = argument;

    for (struct task *t = take(q); t != NULL; t = take(q)) {
        t->steps = count_steps(t->number);      /* without the lock */
    }
    return NULL;
}

int main(void)
{
    static struct task tasks[MOST];
    static struct queue q = {
        .lock = PTHREAD_MUTEX_INITIALIZER, .changed = PTHREAD_COND_INITIALIZER
    };
    pthread_t workers[WORKERS];
    int count = 0;
    long number = 0;

    for (int i = 0; i < WORKERS; i++) {
        int error = pthread_create(&workers[i], NULL, worker, &q);

        if (error != 0) {
            fprintf(stderr, "ex5: %s\n", strerror(error));
            return 1;
        }
    }
    while (count < MOST && scanf("%ld", &number) == 1 && number >= 1 && number <= LARGEST) {
        tasks[count].number = number;
        put(&q, &tasks[count]);
        count++;
    }
    close_queue(&q);
    for (int i = 0; i < WORKERS; i++) {
        pthread_join(workers[i], NULL);
    }
    for (int i = 0; i < count; i++) {
        printf("%ld: %d steps\n", tasks[i].number, tasks[i].steps);
    }
    return 0;
}
```

```output for=ex5.c
27
1
97
6
871
1000000
end
27: 111 steps
1: 0 steps
97: 118 steps
6: 8 steps
871: 178 steps
1000000: 152 steps
```

The expensive calculation takes place outside of the lock. Inside, only a few lines are executed. If `count_steps` were called while holding the lock, the workers would work strictly one after the other, and the pool would be useless.

`tasks[i].steps` needs no lock: each worker writes only into the tasks that it has taken out of the queue, and `main` reads only after `pthread_join`.
:::
:::

## Quiz [Core]

```quiz
Q: How does a pthread function report an error?
- [ ] with -1 and `errno` :: That is how system calls do it.
- [ ] with `thrd_error` :: This belongs to `<threads.h>`.
- [x] it returns the number of the error, and 0 for success :: Yes. So use `strerror(error)`.
why: That is why `perror` can print "Success" after an error.

Q: What is wrong with `pthread_create(&t[i], NULL, work, &i);` in a loop?
- [x] All threads get the address of the same `i` :: Yes. When they look, it may already contain another value.
- [ ] `i` must be `static` :: Then it would still be the same for all.
- [ ] A thread must not get an `int *` :: It may get any address.
why: Each thread needs an address of its own, for example `&tasks[i]`.

Q: When does a read-write lock pay off?
- [ ] always, because it can do more :: It costs more, too.
- [x] with many readers that hold the lock for longer, and few writers :: Yes. Then they really do something at the same time.
- [ ] with many writers :: They have to go in one by one anyway.
why: Measure it. With short sections, a mutex often wins.

Q: A thread writes its result into its own structure, and `main` reads it after `pthread_join`. Is a mutex missing?
- [ ] Yes, two threads access the same memory :: But never at the same time.
- [ ] Yes, but only on computers with several cores :: The number of cores does not matter for this question.
- [x] No, `pthread_join` creates the order :: Yes. Everything that the thread has done is visible afterwards.
why: Starting and joining are points of synchronisation, just as a mutex.

Q: A program must also run on macOS. What do you take?
- [ ] `<threads.h>`, because it is in the standard :: It is optional there, and macOS does not have it.
- [x] pthreads :: Yes. macOS follows POSIX.
- [ ] `fork` :: This would be a completely different design.
why: The standard permits an implementation to leave `<threads.h>` out.
```

::: summary
- pthreads and `<threads.h>` have the same ideas and different names.
- pthread functions return the error itself. Use `strerror(error)`, and never `perror`.
- Give each thread a structure of its own, for the task and for the result. Never the address of a loop variable.
- Only pthreads have: `PTHREAD_MUTEX_INITIALIZER`, read-write locks, checking mutexes, stack sizes.
- Many small tasks: a pool of workers and a queue.

| Task | Code |
|---|---|
| start | `int error = pthread_create(&t, NULL, f, &task);` |
| report | `if (error != 0) ... strerror(error)` |
| wait | `pthread_join(t, NULL);` |
| lock | `static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;` |
| many readers | `pthread_rwlock_rdlock`, `pthread_rwlock_wrlock` |
| find double locking | `PTHREAD_MUTEX_ERRORCHECK` |
| signals | `pthread_sigmask` before the first thread, one thread with `sigwait` |
:::

Threads share all their memory, processes share nothing. Is there something in between? Yes: two processes can agree on a piece of memory that both of them see. And in the same way, a file can become a piece of memory that one reads like an array: [Mapping and sharing memory](15-08-mapping-and-sharing-memory.md).
