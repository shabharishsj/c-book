# Threads

On 14 August 2003, in the early afternoon, an alarm system failed in a control room in Ohio. It was supposed to tell the operators when something was wrong in their electricity network. It fell silent, and did not say that it had fallen silent. Outside, one power line after another was failing. The operators heard no alarm, thought that everything was in order, and did nothing. Shortly after four o'clock, the lights went out for about 50 million people, in eight states of the USA and in Canada.

It took the makers of the program weeks to find the mistake. The program consisted of four million lines of C. Two parts of it ran at the same time, and used the same data. Each one was correct by itself. But there was a period of a few milliseconds in which both could write at once. If this happened, the data was damaged, and the alarm program ran in circles for ever.

The program had been running at many customers before, for more than three million hours altogether. In all this time, the two had never met in these few milliseconds.

In this chapter, you write programs in which two things really happen at the same time. This is not difficult. But you get to know a kind of mistake that no test finds reliably, and a tool that does.

::: goals
- Start threads, hand something over to them, and collect their results
- Recognise a data race, and say why it is undefined behaviour
- Protect shared data with a mutex
- Find races with ThreadSanitizer, even if nothing goes wrong
:::

## A second worker [Core]

A **thread** is a part of a program that runs independently. Up to now, your programs had exactly one: it begins with `main`. With the header `<threads.h>` of C11, you can start more of them. If your computer has several cores, they really run at the same time.

```c file=hello.c
#include <stdio.h>
#include <threads.h>

static int work(void *argument)
{
    const int *number = argument;

    return *number * *number;
}

int main(void)
{
    thrd_t helper;
    int number = 12;
    int result = 0;

    if (thrd_create(&helper, work, &number) != thrd_success) {
        fprintf(stderr, "cannot start a thread\n");
        return 1;
    }
    /* here, main and work are running at the same time */
    thrd_join(helper, &result);
    printf("the helper says %d\n", result);
    return 0;
}
```

```output for=hello.c
the helper says 144
```

- **`thrd_create(&helper, work, &number)`** starts `work` in a new thread, and does not wait for it. `helper` is of the type `thrd_t`, and stands for this thread from now on. If the start has worked, `thrd_create` returns `thrd_success`. The function for the thread, here `work`, always has the same form: it gets a `void *`, and returns an `int`, whose meaning you decide yourself.
- **`thrd_join(helper, &result)`** waits until the thread has ended, and fetches the value that it has returned. If this value does not matter to you, hand over `NULL`.

Each thread has its **own stack**. So its local variables belong only to it, as long as it does not give their address to anybody. Everything else is **common**: global and static variables, the heap, and everything that you hand over with a pointer, such as `number` here.

```layers alt="Own things of each thread: its stack with local variables, its place in the program, its registers. Common things: global and static variables, the heap, open files, the program code."
each thread has its own | stack with the local variables | place in the program, registers
all threads share | global and `static` variables, the heap | open files, the machine code
```

::: mental-model Two people in one kitchen
A program with two threads is a kitchen with two people. Each one has their own recipe in their hand, and a board for cutting (the stack). The refrigerator, the stove and the salt belong to both.

- Things go faster if both work on *different* dishes, each at their own board.
- Things go wrong if both reach for the same thing. One takes the last egg while the other one is just writing on the list: "one egg left".
- "Join" means: wait until the other one has finished, before the table is laid.

**Where this breaks down:** people see each other, and say "careful, I am just using this". Threads see nothing of each other. And they are a million times faster.
:::

### Each one gets a piece of its own

The safest way to use several threads: divide the work so that each one has its own data. Nobody changes anything that somebody else uses, and the results are put together only after the `join`:

```c file=parts.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, NUMBERS = 1000 };

struct part {
    const int *numbers;         /* only read */
    int count;
    long sum;                   /* written by exactly one thread */
};

static int add_part(void *argument)
{
    struct part *p = argument;

    for (int i = 0; i < p->count; i++) {
        p->sum += p->numbers[i];
    }
    return 0;
}

int main(void)
{
    static int numbers[NUMBERS];
    struct part parts[THREADS] = {{0}};
    thrd_t threads[THREADS];
    int each = NUMBERS / THREADS;
    long total = 0;

    for (int i = 0; i < NUMBERS; i++) {
        numbers[i] = i + 1;
    }
    for (int t = 0; t < THREADS; t++) {
        parts[t].numbers = numbers + t * each;
        parts[t].count = each;
        if (thrd_create(&threads[t], add_part, &parts[t]) != thrd_success) {
            fprintf(stderr, "cannot start a thread\n");
            return 1;
        }
    }
    for (int t = 0; t < THREADS; t++) {
        thrd_join(threads[t], NULL);
        total += parts[t].sum;
    }
    printf("%ld\n", total);
    return 0;
}
```

```output for=parts.c
500500
```

Reading together is allowed, as long as nobody writes. For so few numbers, it is not worth it: starting a thread takes much longer than 250 additions. It pays from work that takes some milliseconds.

## When two write at the same time [Core]

Now two threads count visitors, in the *same* variable:

```c file=visitors.c part
#include <stdio.h>
#include <threads.h>

enum { EACH = 1000000 };

static int visitors = 0;

static int count(void *argument)
{
    (void)argument;
    for (int i = 0; i < EACH; i++) {
        visitors++;
    }
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;

    thrd_create(&a, count, NULL);
    thrd_create(&b, count, NULL);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("%d\n", visitors);
    return 0;
}
```

```console match="^(?!2000000).*"
$ gcc -std=c17 -Wall -Wextra visitors.c -o visitors
$ ./visitors; ./visitors; ./visitors
1233600
1398625
1299773
```

There should be 2,000,000 each time. You know the reason from [Volatile](13-07-volatile.md): `visitors++` consists of three steps, load, add and store. If both load the same number, one of the two visitors is lost:

```timeline alt="Thread a loads, adds and stores. Thread b loads while a is still adding, so it loads the old number, and stores the same result as a. One visitor is lost."
unit: step
thread a | 0-2 load, 2-4 add, 4-6 store
thread b | 1-3 load, 3-5 add, 5-7 store
```

This is called a **data race**. The definition is short:

> Two threads access the same place, at least one of them writes, and nothing determines which one comes first.

What *can* determine the order? You already know two things. Everything that `main` does before `thrd_create` comes before the work of the new thread. And everything that the thread does comes before the end of `thrd_join`. So in `hello.c` and `parts.c`, there is no race. The third one is the lock, which comes now.

A data race is **undefined behaviour**. So it is not only that some visitors are missing. The compiler may assume that there are no races, with all the consequences that you know. With `-O2`, for example, GCC turns the loop into a single addition, and the right number often comes out. This does not make the program right.

```quiz
Q: Two threads only *read* a global table that was filled before they were started. Is this a data race?
- [ ] Yes, they use the same place at the same time :: At least one of them would have to write.
- [x] No :: Yes. Reading together is harmless.
- [ ] Only if there are more than two :: The number does not matter.
why: Shared *and* changed: only both together are dangerous.
```

## A lock: the mutex [Core]

So the three steps must not be interrupted by the other thread. For this, there is the **mutex** ("mutual exclusion"). It is a lock for which there is only one key:

```c file=locked.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <threads.h>

enum { EACH = 100000 };

static mtx_t lock;              /* protects visitors */
static int visitors = 0;

static int count(void *argument)
{
    (void)argument;
    for (int i = 0; i < EACH; i++) {
        mtx_lock(&lock);
        visitors++;
        mtx_unlock(&lock);
    }
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;

    if (mtx_init(&lock, mtx_plain) != thrd_success
        || thrd_create(&a, count, NULL) != thrd_success
        || thrd_create(&b, count, NULL) != thrd_success) {
        fprintf(stderr, "cannot begin\n");
        return 1;
    }
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    mtx_destroy(&lock);
    printf("%d\n", visitors);
    return 0;
}
```

```output for=locked.c
200000
```

- **`mtx_t lock;`** is the variable for the lock. `mtx_init` prepares it, before the threads are started, and `mtx_destroy` clears it away, after they have ended. `mtx_plain` is the ordinary kind.
- **`mtx_lock`** takes the key. If another thread has it, it waits until the key is free.
- **`mtx_unlock`** gives it back.

What stands between the two is called a **critical section**. At any moment, at most one thread is in it.

Notice: the mutex does not know what it protects. This is an *agreement* among the people who write the program: "`visitors` is touched only by somebody who holds `lock`." If only one place does not keep to it, the race is there again. So write the agreement next to the variable, as above. Even better: put both into one structure, and let only a few functions access it.

::: tip As short as possible, but complete
Between `lock` and `unlock`, the others are waiting. So calculate before, and print afterwards. But everything that *belongs together* must be in the same section. `if (balance >= 50)` in one, and `balance -= 50;` in the next one, is wrong: between the two, somebody else can take the money.
:::

## The tool: ThreadSanitizer [Core]

The worst thing about races: they often do not show themselves. If you count only 1000 visitors per thread, the first one has finished before the second one has really started, and the result is right nearly every time. The alarm program had run for three million hours before anybody saw its mistake.

**ThreadSanitizer** (short: TSan) does not look at the result. It watches each access, and checks whether there is an *order* between two of them, for example by a mutex or a join. If there is none, it reports a race, even if nothing has gone wrong this time.

There is one difficulty. The TSan of GCC knows only the thread functions of POSIX (the standard for Unix systems. They come in [pthreads](15-07-pthreads.md)). With `thrd_create`, it crashes (tried with GCC 15). So this book has a small header that replaces `<threads.h>` for tests, and passes everything on to POSIX. You need not understand it. In the folder with your program, make a folder `tsan`, and copy the file there under the name `threads.h`: `mkdir tsan`, and then `cp ../../code/13-11-threads/tsan-threads.h tsan/threads.h`.

```c file=tsan-threads.h
#ifndef TSAN_THREADS_H
#define TSAN_THREADS_H

/* Replaces <threads.h> for tests with ThreadSanitizer, which knows only
   the functions of POSIX. Contains only what this chapter needs. */
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdlib.h>

enum { thrd_success, thrd_error, thrd_nomem };
enum { mtx_plain };

typedef pthread_t thrd_t;
typedef pthread_mutex_t mtx_t;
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

static inline int mtx_lock(mtx_t *m)
{
    return pthread_mutex_lock(m) == 0 ? thrd_success : thrd_error;
}

static inline int mtx_unlock(mtx_t *m)
{
    return pthread_mutex_unlock(m) == 0 ? thrd_success : thrd_error;
}

static inline void mtx_destroy(mtx_t *m)
{
    pthread_mutex_destroy(m);
}

static inline void thrd_yield(void)
{
    sched_yield();
}

#endif
```

`-I tsan` lets the compiler look there first. Our program with the race, and then the one with the lock:

```console setup="mkdir tsan; cp tsan-threads.h tsan/threads.h" match="data race[\s\S]*visitors\.c:\d+[\s\S]*visitors\.c:\d+[\s\S]*200000"
$ gcc -std=c17 -g -fsanitize=thread -I tsan visitors.c -o watched
$ ./watched 2>&1 | grep -E 'WARNING|Read|Write|Previous|visitors.c|Location'
WARNING: ThreadSanitizer: data race (pid=1308)
  Read of size 4 at 0x555555558014 by thread T2:
    #0 count ~/13-11-threads/visitors.c:12 (watched+0x14ef) (BuildId: 650b6b52b72204d62fb6895594ca1ce1a6d6737a)
  Previous write of size 4 at 0x555555558014 by thread T1:
    #0 count ~/13-11-threads/visitors.c:12 (watched+0x1507) (BuildId: 650b6b52b72204d62fb6895594ca1ce1a6d6737a)
  Location is global 'visitors' of size 4 at 0x555555558014 (watched+0x4014)
    #2 main ~/13-11-threads/visitors.c:23 (watched+0x158a) (BuildId: 650b6b52b72204d62fb6895594ca1ce1a6d6737a)
    #2 main ~/13-11-threads/visitors.c:22 (watched+0x156f) (BuildId: 650b6b52b72204d62fb6895594ca1ce1a6d6737a)
SUMMARY: ThreadSanitizer: data race ~/13-11-threads/visitors.c:12 in count
WARNING: ThreadSanitizer: data race (pid=1308)
  Write of size 4 at 0x555555558014 by thread T2:
    #0 count ~/13-11-threads/visitors.c:12 (watched+0x1507) (BuildId: 650b6b52b72204d62fb6895594ca1ce1a6d6737a)
  Previous write of size 4 at 0x555555558014 by thread T1:
    #0 count ~/13-11-threads/visitors.c:12 (watched+0x1507) (BuildId: 650b6b52b72204d62fb6895594ca1ce1a6d6737a)
  Location is global 'visitors' of size 4 at 0x555555558014 (watched+0x4014)
    #2 main ~/13-11-threads/visitors.c:23 (watched+0x158a) (BuildId: 650b6b52b72204d62fb6895594ca1ce1a6d6737a)
    #2 main ~/13-11-threads/visitors.c:22 (watched+0x156f) (BuildId: 650b6b52b72204d62fb6895594ca1ce1a6d6737a)
SUMMARY: ThreadSanitizer: data race ~/13-11-threads/visitors.c:12 in count
$ gcc -std=c17 -g -fsanitize=thread -I tsan locked.c -o watched-locked && ./watched-locked
200000
```

You read the report like one of ASan. Thread T2 has read in line 12. Before that, thread T1 has written in line 12, and nothing fixes the order of the two. `Location` names the variable. (Lines 22 and 23 are the places where the threads were started.) The second program gets no report. It only prints its result.

TSan cannot be combined with ASan, so it needs a build of its own. It makes the program 5 to 15 times slower. It finds only races on ways that are really taken. But it needs no luck for this: once through the critical place is enough.

::: in-firmware Threads are called tasks there
On a chip with an operating system such as FreeRTOS, there are *tasks*. They are threads with a small stack and a priority. Most chips have only one core, so only one task runs at any moment, and the system switches between them. All the same, there are races, since it can switch in the middle of `visitors++`.

And in addition, there are interrupts. A mutex does not help against them: an interrupt cannot wait. There, one switches them off for a few instructions. In Part 18, you get to know both.
:::

## Mistakes everyone makes [Core]

::: mistake The same address for all
```c file=same-address.c part
#include <stdio.h>
#include <threads.h>

static int greet(void *argument)
{
    printf("I am number %d\n", *(int *)argument);
    return 0;
}

int main(void)
{
    thrd_t threads[4];

    for (int i = 0; i < 4; i++) {
        thrd_create(&threads[i], greet, &i);    /* all get the same address */
    }
    for (int i = 0; i < 4; i++) {
        thrd_join(threads[i], NULL);
    }
    return 0;
}
```

**What you see:** some numbers are missing, others come twice, and perhaps there is a 4, or nonsense.

**Why:** all threads get the address of the *same* `i`, while `main` goes on counting it. When a thread looks, `i` has already changed. This is a data race as well. And at the end of the loop, `i` does not even exist any more.

**Fixed:** one element for each. `int numbers[4];` stands in front of the loop, and in it: `numbers[i] = i;`, and then `thrd_create(&threads[i], greet, &numbers[i]);`.

**How to avoid it:** what you hand over must exist until the `join`, and nobody else may change it.
:::

::: mistake Forgetting to unlock
```c part
mtx_lock(&lock);
if (count == MAX) {
    return false;               /* the key is taken along! */
}
list[count] = value;
count++;
mtx_unlock(&lock);
```

**What you see:** the program runs. At some time, the list is full. From then on, every thread that comes to this lock waits for ever.

**Why:** the way out with `return` leads past the `mtx_unlock`.

**How to avoid it:** only one way out, as with `fclose` and `free`. Or a function that takes the lock, calls a second function for the work, and gives it back.
:::

Some shorter ones:

- **`volatile` in place of a mutex.** It does not keep the three steps together, and creates no order. The race remains.
- **Ending `main` without `join`.** When `main` returns, the whole program ends, also the threads that are still working.
- **Two locks for one variable.** If one function takes `lock_a`, and another one `lock_b`, both are in the "critical" section at the same time.
- **Functions with a hidden memory.** `strtok`, `localtime` and `rand` use a common static variable. Two threads disturb each other. Look into the manual for "thread safety".

::: wondering
**Is `printf` allowed in several threads?** Yes. Each call by itself is protected. But the order of the lines is open, and two calls that belong together can be separated by somebody else.

**How many threads are sensible?** For calculating: about as many as the computer has cores. (`nproc` shows the number.) More of them only take time away from each other. For waiting, for example for network connections, there may be more.

**Why does my program not become four times as fast with four threads?** Because some part of the work can only be done by one, because locks make the others wait, and because all of them share the same memory. If a tenth of the work cannot be divided, it never becomes more than ten times as fast, not even with a thousand cores.

**Do I need `-pthread`?** With older systems, yes. Since version 2.34 of glibc (2021), the functions are in the normal library. The option does no harm.
:::

## False sharing [Deeper]

Even if each thread has its *own* variable, they can slow each other down. A processor does not fetch single bytes from memory, but whole lines of usually 64 bytes (see [Virtual memory and cache](07-08-virtual-memory-and-cache.md)). In our `struct part`, several `sum` may lie in the same line. If one core writes to it, the line becomes out of date for the others, and must be fetched again. The result stays right. It only takes longer.

This is called **false sharing**. The remedy: collect in a local variable, and store it only once at the end. Or put the structures so far apart that each one has a line of its own, with `_Alignas(64)`.

```c part
static int add_part(void *argument)
{
    struct part *p = argument;
    long sum = 0;               /* on the stack of this thread */

    for (int i = 0; i < p->count; i++) {
        sum += p->numbers[i];
    }
    p->sum = sum;               /* written once */
    return 0;
}
```

## The exact rules [Expert]

- The definition of a data race stands in 5.1.2.4 of the standard: two accesses to the same place in different threads, at least one of which writes, at least one of which is not atomic (see [Atomics](13-13-atomics.md)), and neither *happens before* the other. A data race results in undefined behaviour.
- "Happens before" arises, among others, from: the order within a thread, `thrd_create` (everything before it happens before the start of the new thread), `thrd_join`, and from `mtx_unlock` to the next `mtx_lock` of the same mutex.
- Two *different* members of a structure, or two elements of an array, are different places, also if they are single bytes. Neighbouring bit-fields, however, count as *one* place.
- `<threads.h>` is optional. If the library does not have it, it defines `__STDC_NO_THREADS__`. (On macOS, for example, it was missing for a long time.)
- A mutex of the type `mtx_plain` must not be locked twice by the same thread. For this, there is `mtx_recursive`. A mutex must be unlocked by the thread that has locked it.

## Exercises [Core]

Save your answers in `my-work/13-11/`, and check them from there with
`python3 ../../tools/try.py 13-11 1`.

::: exercise 1 Predict, then let more of them work
What does this program print? Is there a data race in it?

```c file=ex1-start.c
#include <stdio.h>
#include <threads.h>

static int number = 5;

static int change(void *argument)
{
    (void)argument;
    number = number * 2;
    return number + 1;
}

int main(void)
{
    thrd_t t;
    int result = 0;

    number = 7;
    if (thrd_create(&t, change, NULL) != thrd_success) {
        return 1;
    }
    thrd_join(t, &result);
    printf("%d %d\n", number, result);
    return 0;
}
```

```output for=ex1-start.c predict
14 15
```

Now write `ex1.c`: three threads get the numbers 10, 20 and 30, and each one returns the square of its number. `main` prints them *in this order*, one per line: 100, 400, 900.

::: hint
An array with three numbers, and one with three `thrd_t`.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <threads.h>

enum { THREADS = 3 };

static int square(void *argument)
{
    const int *number = argument;

    return *number * *number;
}

int main(void)
{
    int numbers[THREADS] = {10, 20, 30};
    thrd_t threads[THREADS];

    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], square, &numbers[i]) != thrd_success) {
            fprintf(stderr, "cannot start a thread\n");
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        int result = 0;

        thrd_join(threads[i], &result);
        printf("%d\n", result);
    }
    return 0;
}
```

```output for=ex1.c
100
400
900
```

In the first program, there is no race: `main` writes 7 *before* `thrd_create`, and reads only *after* `thrd_join`. In between, only the thread touches the number. In the second one, the threads may finish in any order. The `join` brings the results into the right one.
:::
:::

::: exercise 2 Complete the search
Four threads look for the largest number in an array, each in its own quarter. Complete `find_largest` and the end of `main`. No thread writes into something that another one uses, so no mutex is needed. Save the program as `ex2.c`.

```c file=ex2-starter.c starter quiet
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, NUMBERS = 40000 };

struct part {
    const int *numbers;
    int count;
    int largest;
};

static int find_largest(void *argument)
{
    /* your code here */
    (void)argument;
    return 0;
}

int main(void)
{
    static int numbers[NUMBERS];
    struct part parts[THREADS] = {{0}};
    thrd_t threads[THREADS];
    int largest = 0;

    for (int i = 0; i < NUMBERS; i++) {
        numbers[i] = (int)((i * 7919LL) % 100003) - 60000;
    }
    for (int t = 0; t < THREADS; t++) {
        parts[t].numbers = numbers + t * (NUMBERS / THREADS);
        parts[t].count = NUMBERS / THREADS;
        if (thrd_create(&threads[t], find_largest, &parts[t]) != thrd_success) {
            return 1;
        }
    }
    for (int t = 0; t < THREADS; t++) {
        thrd_join(threads[t], NULL);
        printf("part %d: %d\n", t, parts[t].largest);
        /* your code here */
    }
    printf("largest: %d\n", largest);
    return 0;
}
```

::: hint
Begin with the first number of the part, and not with 0. The numbers could all be negative. The same is true for the overall result in `main`: take over the first part in any case.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, NUMBERS = 40000 };

struct part {
    const int *numbers;
    int count;
    int largest;
};

static int find_largest(void *argument)
{
    struct part *p = argument;
    int largest = p->numbers[0];

    for (int i = 1; i < p->count; i++) {
        if (p->numbers[i] > largest) {
            largest = p->numbers[i];
        }
    }
    p->largest = largest;
    return 0;
}

int main(void)
{
    static int numbers[NUMBERS];
    struct part parts[THREADS] = {{0}};
    thrd_t threads[THREADS];
    int largest = 0;

    for (int i = 0; i < NUMBERS; i++) {
        numbers[i] = (int)((i * 7919LL) % 100003) - 60000;
    }
    for (int t = 0; t < THREADS; t++) {
        parts[t].numbers = numbers + t * (NUMBERS / THREADS);
        parts[t].count = NUMBERS / THREADS;
        if (thrd_create(&threads[t], find_largest, &parts[t]) != thrd_success) {
            return 1;
        }
    }
    for (int t = 0; t < THREADS; t++) {
        thrd_join(threads[t], NULL);
        printf("part %d: %d\n", t, parts[t].largest);
        if (t == 0 || parts[t].largest > largest) {
            largest = parts[t].largest;
        }
    }
    printf("largest: %d\n", largest);
    return 0;
}
```

```output for=ex2.c
part 0: 40001
part 1: 39999
part 2: 39995
part 3: 39991
largest: 40001
```

Dividing, working separately, putting together: most programs with several threads can be built like this. Whoever shares nothing needs no lock.
:::
:::

::: exercise 3 The account
Two threads take money out of one account with 20000 in it, 1 each time, as long as there is enough. Afterwards, there must be 0 in it, and altogether exactly 20000 withdrawals. The program usually allows more than that. (`thrd_yield` says to the system: "somebody else may go first". It only makes the mistake appear more often.) Repair it, and save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

static int balance = 20000;
static mtx_t lock;

static bool withdraw(int amount)
{
    bool enough;

    mtx_lock(&lock);
    enough = balance >= amount;
    mtx_unlock(&lock);
    thrd_yield();
    if (!enough) {
        return false;
    }
    int rest = balance - amount;

    thrd_yield();
    balance = rest;
    return true;
}

static int customer(void *argument)
{
    int *count = argument;

    while (withdraw(1)) {
        (*count)++;
    }
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;
    int count_a = 0;
    int count_b = 0;

    mtx_init(&lock, mtx_plain);
    thrd_create(&a, customer, &count_a);
    thrd_create(&b, customer, &count_b);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    mtx_destroy(&lock);
    printf("%d withdrawals, balance %d\n", count_a + count_b, balance);
    return 0;
}
```

::: hint
What belongs together here? Asking and taking.
:::

::: hint
There should be only one way out of the critical section.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

static int balance = 20000;     /* only while holding lock */
static mtx_t lock;

static bool withdraw(int amount)
{
    bool enough = false;

    mtx_lock(&lock);
    if (balance >= amount) {
        balance -= amount;
        enough = true;
    }
    mtx_unlock(&lock);
    return enough;
}

static int customer(void *argument)
{
    int *count = argument;

    while (withdraw(1)) {
        (*count)++;
    }
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;
    int count_a = 0;
    int count_b = 0;

    mtx_init(&lock, mtx_plain);
    thrd_create(&a, customer, &count_a);
    thrd_create(&b, customer, &count_b);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    mtx_destroy(&lock);
    printf("%d withdrawals, balance %d\n", count_a + count_b, balance);
    return 0;
}
```

```output for=ex3.c
20000 withdrawals, balance 0
```

The starter *had* a lock, and was wrong all the same. This mistake has a name: "check, then act". Between the two, the world has changed. Who of the two gets how much is still open, and may be different each time. Only the sum is certain.
:::
:::

::: exercise 4 From an empty file
How many prime numbers are there up to N? Write `ex4.c`. It reads N (2 to 1000000) and the number of threads T (1 to 16) from the standard input, and prints the number of primes: for `100 4`, it prints `25`.

Large numbers take longer to check than small ones. If each thread got a fixed piece, the one with the small numbers would have finished long before the others. So let the threads *fetch* their work: a common variable says which number is next. Whoever has nothing to do takes the next block of 100 numbers.

- The fetching is a critical section, and the checking is not.
- Each thread counts for itself, and the results are added up after the `join`.

::: hint
`static int next_block(void)` returns the first number of the next block, and moves the common variable on by 100.
:::

::: hint
A number `n` is prime if no `d` with `d * d <= n` divides it. 0 and 1 are not prime.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="100 4\n"
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

enum { MAX_THREADS = 16, BLOCK = 100, MAX_N = 1000000 };

static mtx_t lock;
static int next = 0;            /* only while holding lock */
static int last = 0;            /* not changed any more after the start */

/* The first number of a block that nobody else gets. */
static int next_block(void)
{
    mtx_lock(&lock);

    int first = next;

    if (next <= last) {
        next += BLOCK;
    }
    mtx_unlock(&lock);
    return first;
}

static bool is_prime(int n)
{
    if (n < 2) {
        return false;
    }
    for (int d = 2; d * d <= n; d++) {
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

/* Returns how many primes this thread has found. */
static int worker(void *argument)
{
    int found = 0;

    (void)argument;
    for (int first = next_block(); first <= last; first = next_block()) {
        for (int n = first; n < first + BLOCK && n <= last; n++) {
            if (is_prime(n)) {
                found++;
            }
        }
    }
    return found;
}

int main(void)
{
    thrd_t threads[MAX_THREADS];
    int count = 0;
    int total = 0;

    if (scanf("%d %d", &last, &count) != 2 || last < 2 || last > MAX_N
        || count < 1 || count > MAX_THREADS) {
        fprintf(stderr, "usage: N (2 to 1000000) and T (1 to 16)\n");
        return 1;
    }
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return 1;
    }
    for (int i = 0; i < count; i++) {
        if (thrd_create(&threads[i], worker, NULL) != thrd_success) {
            fprintf(stderr, "cannot start a thread\n");
            return 1;
        }
    }
    for (int i = 0; i < count; i++) {
        int found = 0;

        thrd_join(threads[i], &found);
        total += found;
    }
    mtx_destroy(&lock);
    printf("%d\n", total);
    return 0;
}
```

```output for=ex4.c
100 4
25
```

```output for=ex4.c input="1000000 8\n"
1000000 8
78498
```

Try it with `time`: with 1, 2, 4 and 8 threads. A block of 100 numbers is a compromise: with a block of 1, the threads would spend much time with waiting for the lock.
:::
:::

::: challenge 5 Sorting with several hands
Write `ex5.c`. It reads up to 100000 whole numbers from the standard input until the end, sorts them with several threads, and prints them on one line, separated by spaces.

The method is called *merge sort*: divide the array into two halves, sort each one, and then merge the two sorted halves into one, by always taking the smaller one of the two first elements.

- While one half is being sorted by a new thread, the present thread sorts the other one.
- New threads are started only for pieces with more than 1000 numbers, and at most down to a depth of 3 (so at most 7 additional threads). Below that, the function calls itself normally.
- If a thread cannot be started, the present thread does the work itself.

::: hint
Everything that a thread needs goes into a structure: the array, a second array of the same size for merging, the beginning, the end, and the depth.
:::

::: hint
Two threads work on *different* parts of the same two arrays. Is this a race? What must have happened before the merging?
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="5 3 9 -1 3 7\n"
#include <stdio.h>
#include <string.h>
#include <threads.h>

enum { MAX = 100000, SMALL = 1000, MAX_DEPTH = 3 };

struct job {
    int *numbers;
    int *spare;                 /* just as large, for merging */
    int first;
    int end;                    /* one behind the last one */
    int depth;
};

/* Both halves are sorted. Makes one sorted piece out of them. */
static void merge(const struct job *j, int middle)
{
    int left = j->first;
    int right = middle;

    for (int i = j->first; i < j->end; i++) {
        if (right >= j->end
            || (left < middle && j->numbers[left] <= j->numbers[right])) {
            j->spare[i] = j->numbers[left];
            left++;
        } else {
            j->spare[i] = j->numbers[right];
            right++;
        }
    }
    memcpy(j->numbers + j->first, j->spare + j->first,
           (size_t)(j->end - j->first) * sizeof j->numbers[0]);
}

static int sort(void *argument)
{
    const struct job *j = argument;
    int middle = j->first + (j->end - j->first) / 2;

    if (j->end - j->first < 2) {
        return 0;
    }

    struct job left = *j;
    struct job right = *j;
    thrd_t helper;
    int has_helper = 0;

    left.end = middle;
    right.first = middle;
    left.depth = right.depth = j->depth + 1;
    if (j->depth < MAX_DEPTH && j->end - j->first > SMALL) {
        has_helper = thrd_create(&helper, sort, &left) == thrd_success;
    }
    if (!has_helper) {
        sort(&left);
    }
    sort(&right);
    if (has_helper) {
        thrd_join(helper, NULL);        /* only now is the left half sorted */
    }
    merge(j, middle);
    return 0;
}

int main(void)
{
    static int numbers[MAX];
    static int spare[MAX];
    int count = 0;

    while (count < MAX && scanf("%d", &numbers[count]) == 1) {
        count++;
    }
    sort(&(struct job){numbers, spare, 0, count, 0});
    for (int i = 0; i < count; i++) {
        printf("%s%d", i == 0 ? "" : " ", numbers[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex5.c
5 3 9 -1 3 7
-1 3 3 5 7 9
```

Different elements of an array are different places, so there is no race. `left` and `right` lie on the stack of the thread that waits at the `join`, so they exist long enough. With six numbers, no thread is started at all. Try it with many: `shuf -i 1-100000 | ./ex5 | head -c 50`.
:::
:::

## Quiz [Core]

```quiz
Q: What do two threads of a program *not* share?
- [ ] global variables :: They are common to all.
- [ ] memory from `malloc` :: The heap is common, too. One only needs the address.
- [x] the local variables of their functions :: Yes. Each thread has a stack of its own.
why: Own stack, common rest.

Q: A program with a data race gives the right result in 10,000 tests. What do you know?
- [ ] The race is harmless :: There are no harmless ones. It is undefined behaviour.
- [x] Nothing. The unfavourable moment has not come yet :: Yes. In Ohio, it took three million hours.
- [ ] The compiler has removed it :: It does not know of it.
why: Races are found by looking for a missing order, and not by looking at results.

Q: One thread writes `ready = true` with a mutex, and another one reads `ready` without. What is right?
- [ ] That is enough, reading needs no lock :: It does, if somebody else writes.
- [x] It is a data race. Both have to take the *same* lock :: Yes. A lock works only if everybody uses it.
- [ ] A second mutex for reading is missing :: Two different locks do not exclude each other.
why: A mutex is an agreement among all.

Q: What does `thrd_join` guarantee, besides waiting?
- [x] that `main` may now use everything that the thread has written, without a race :: Yes. It creates an order.
- [ ] that the thread has worked without mistakes :: One has to look at its result for this.
- [ ] that the memory of the thread is deleted :: What it has requested with `malloc`, somebody must free.
why: Before the start and after the join, there is only one who uses the data.

Q: Which part belongs into the critical section?
- [ ] as much as possible, so that nothing can happen :: Then the others wait, and the threads are of no use.
- [ ] only the writing :: Between asking and writing, something can change.
- [x] everything that must belong together, and nothing else :: Yes. For example "is there enough?" and "take it".
why: Check and act in one go.
```

## Summary [Core]

::: summary
- `thrd_create` starts a function in a thread of its own, and `thrd_join` waits for it.
- Each thread has its own stack. Global variables and the heap are common.
- A data race: two threads at the same place, at least one writes, and no order. This is undefined behaviour.
- The best protection is to share nothing. The second best is a mutex.
- A mutex protects only if all keep to the agreement. Check and act belong into the same section.
- Test with ThreadSanitizer. A right result proves nothing.

| To do this | Write this |
|---|---|
| start, and wait | `thrd_create(&t, work, &data)`, `thrd_join(t, &result)` |
| the function | `static int work(void *argument)` |
| prepare a lock | `mtx_t lock;`, `mtx_init(&lock, mtx_plain)` |
| critical section | `mtx_lock(&lock); ... mtx_unlock(&lock);` |
| look for races | `gcc -g -fsanitize=thread -I tsan ...` |
| how many cores? | `nproc` in the shell |
:::

With a mutex, a thread can wait until a variable is *free*. But often, it wants to wait until something has *happened*: until there is work, or until a place is free. And two locks bring a new danger: two threads that wait for each other, for ever. Both are the subject of the next chapter.
