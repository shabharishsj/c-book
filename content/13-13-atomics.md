# Atomics

Two threads count visitors in the same variable. In [Threads](13-11-threads.md), hundreds of thousands of them were lost. Here is the same program again, with a single changed word:

```c file=visitors.c flags="-Wshadow -Wconversion"
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { EACH = 1000000 };

static atomic_int visitors = 0;         /* was: static int */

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

    if (thrd_create(&a, count, NULL) != thrd_success
        || thrd_create(&b, count, NULL) != thrd_success) {
        return 1;
    }
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("%d\n", visitors);
    return 0;
}
```

```output for=visitors.c
2000000
```

No mutex, no waiting, and not one visitor is missing. (Wherever the name of an atomic variable stands in an expression, as in the `printf`, it is read, and the result is an ordinary `int`.) What does this word do, and why does one not simply write it everywhere?

::: goals
- Declare atomic variables, and say which operations on them cannot be interrupted
- Recognise when an atomic variable is enough, and when only a mutex helps
- Use compare-and-exchange, and understand the loop around it
- Read what the processor does for it
:::

## Indivisible [Core]

An operation is called **atomic** if nobody can see it half-finished, or come in between. (The word is Greek, and means "indivisible".) For the other threads, it either has happened completely, or not at all.

`atomic_int` from `<stdatomic.h>` is an `int` with this property. In the machine code, the difference is small:

```c file=both.c part
#include <stdatomic.h>

atomic_int atomic_counter;
int plain_counter;

void atomic_up(void)
{
    atomic_counter++;
}

void plain_up(void)
{
    plain_counter++;
}
```

```console
$ gcc -std=c17 -O2 -S -masm=intel -fno-asynchronous-unwind-tables -o - both.c | grep -E '^(atomic|plain)_up:|add'
atomic_up:
	lock add	DWORD PTR atomic_counter[rip], 1
plain_up:
	add	DWORD PTR plain_counter[rip], 1
```

The word `lock` in front of `add` has nothing to do with a mutex. It tells the processor: "During this instruction, no other core may touch this place." This costs more time than an ordinary addition, because the cores have to come to an agreement. But it is much less effort than a mutex.

You can write `_Atomic int` or `atomic_int`. Both are the same. There is such a name for each usual type: `atomic_bool`, `atomic_uint`, `atomic_long`, `atomic_size_t` and so on.

### Which operations are atomic?

| You write | Atomic? |
|---|---|
| `x = 5;` and `int y = x;` | yes, each by itself |
| `x++;`, `x--;`, `x += 3;`, `x \|= 4;` | yes, reading and writing in one go |
| `x = x + 3;` | **no**: reading and writing are two operations |
| `if (x > 0) x--;` | **no**: asking and changing are two operations |

The third line is the most frequent trap. `x += 3` and `x = x + 3` have been the same since Part 2, but not here. For the last one, there is a solution, which we see in a moment.

Beside the operators, there are functions. They say more clearly what happens, and they return the *old* value:

```c part
int before = atomic_fetch_add(&visitors, 1);    /* like visitors++, and tells the old value */
int now = atomic_load(&visitors);               /* read */

atomic_store(&visitors, 0);                     /* write */
int last = atomic_exchange(&visitors, 0);       /* write, and fetch the old value */
```

`atomic_exchange` is useful for "fetch, and begin again at 0". With two separate operations, the visitors who come in between would be lost.

::: mental-model The ticket machine
At an office, there is a machine that gives out numbers. You press the button, and get the 57. The next person gets the 58. The machine does two things at once: it *reads* its counter, and *moves it on*. Nobody can press between the two. So no number is given out twice, even if a hundred people crowd round it.

This is `atomic_fetch_add`. There is no queue in front of the machine, and no key. It is simply built so that it does the two things in one.

**Where this breaks down:** a real machine gives you a number, and *afterwards*, everything has its order. Atomics protect only this one number. If something else has to fit the number, for example a list, you still need a lock.
:::

```quiz
Q: `atomic_int stock = 1;` Two threads carry out `if (stock > 0) { stock--; }`. What can happen?
- [ ] Nothing bad, `stock` is atomic :: Each of the two operations is atomic, but not both together.
- [x] `stock` becomes -1 :: Yes. Both see the 1, and both subtract.
- [ ] It is a data race :: No, because each access is atomic. All the same, the program is wrong.
why: No data race does not mean no mistake.
```

## Compare, and exchange [Core]

"Subtract 1, but only if there is something left" is not in the table. For everything that is not there, one uses the most important operation of all, **compare-and-exchange** (often called CAS, "compare and swap"):

> If the variable still contains the value that I expect, then store the new one. Otherwise, do nothing, and tell me what is in it now.

All of this in one single, indivisible step. The function returns `true` if it has exchanged, and otherwise `false`. The expected value is handed over with its *address*, `&seen`: if the exchange fails, the function stores the present value there. With it, one builds a loop:

```c file=take.c flags="-Wshadow -Wconversion"
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>

/* Takes one if there is something left. Never goes below 0. */
static bool take_one(atomic_int *stock)
{
    int seen = atomic_load(stock);

    while (seen > 0) {
        if (atomic_compare_exchange_weak(stock, &seen, seen - 1)) {
            return true;
        }
        /* somebody was faster. seen now contains the present value */
    }
    return false;
}

int main(void)
{
    atomic_int stock = 2;

    for (int i = 0; i < 3; i++) {
        printf("%s\n", take_one(&stock) ? "taken" : "nothing left");
    }
    printf("%d\n", atomic_load(&stock));
    return 0;
}
```

```output for=take.c
taken
taken
nothing left
0
```

Read the loop slowly:

1. Look: how many are there? (`seen`)
2. Calculate what should be in it afterwards. (`seen - 1`)
3. Try: "If there is still `seen` in it, then store `seen - 1`."
4. If it did not work, somebody else has been there. `seen` now contains the present value. Begin again.

```flow alt="Read the present value. Calculate the new one. Exchange, if the old value is still there. Did it work? Yes: done. No: somebody was faster. The present value has been fetched. Calculate again."
Read the present value -> Calculate the new one from it -> Exchange, *if* the old one is still there -> Did it work? -yes-> Done [good]
Did it work? -no-> Somebody was faster. Take the present value, and calculate again
```

In this form, every calculation with *one* variable can be made atomic: a maximum, a multiplication, a limit. A thread may have to try several times. But each time it fails, another one has succeeded, so the work as a whole goes on. If a thread is stopped in the middle of the loop, the others are not disturbed. With a mutex, they would have to wait until it goes on.

There are two versions. `atomic_compare_exchange_strong` fails only if the value is really different. `atomic_compare_exchange_weak` may fail without a reason, and is a little faster on some processors. In a loop, take `weak`, because it tries again anyway. Outside of loops, take `strong`.

::: fun-fact An instruction with initials
At the end of the 1960s, people at the Cambridge Scientific Center of IBM were working on CP-67, an operating system that several users could use at the same time, on computers with more than one processor. For this, they needed many small locks, and the instruction that the machines had could only set a single mark ("taken"), and not change a number or a pointer.

One of them, Charlie Salisbury, thought of a better one: compare a value, and exchange it only if it is still the same. His colleague Lynn Wheeler has told what happened next: they looked for a name whose first letters would be Charlie's initials, C. A. S. The result was *compare and swap*.

This is how those who were there tell it, and nobody has a document that proves it. What is certain is that the instruction came into the machines of the series System/370 in the early 1970s. Today, nearly every processor has it, or something that does the same. On your PC, it is called `cmpxchg`, and everybody who writes about it says "CAS".
:::

## When is an atomic variable enough? [Core]

| Situation | Suitable |
|---|---|
| one counter, one flag, one maximum | atomic variable |
| several variables that must fit together | mutex |
| waiting until something happens | condition variable |
| data between two threads | queue |

The second line is decisive. An example: a program keeps `total` and `count`, both atomic, and calculates the average. Each one by itself is always right. But whoever reads between the two changes gets a sum that does not fit the number. Atomics protect *single* variables, and not the *relation* between them.

A flag is the simplest useful case. Here, a thread works until `main` asks it to stop:

```c file=flag.c flags="-Wshadow -Wconversion"
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

static atomic_bool stop = false;
static atomic_long rounds = 0;

static int work(void *argument)
{
    (void)argument;
    while (!stop) {
        rounds++;
    }
    return 0;
}

int main(void)
{
    thrd_t helper;

    if (thrd_create(&helper, work, NULL) != thrd_success) {
        return 1;
    }
    thrd_sleep(&(struct timespec){.tv_nsec = 20000000}, NULL);  /* 20 ms */
    stop = true;
    thrd_join(helper, NULL);
    printf("%s\n", rounds > 0 ? "it has worked" : "it never got a turn");
    return 0;
}
```

```output for=flag.c match="it (has worked|never got a turn)"
it has worked
```

With an ordinary `bool`, this would be a data race, and the loop could run for ever, as with the signal handler. `volatile` would not help either. `atomic_bool` is the right word here.

::: tip First the mutex, then measure
Programs with atomics are short, and hard to understand. If you are not certain that one variable is enough, take a mutex. If nobody else holds it, locking and unlocking takes far less than a microsecond. Only if you have measured that this is too much is it worth thinking about anything else.
:::

::: in-firmware Which chip can do that?
On a Cortex-M3 or M4, there are two special instructions: `ldrex` loads a value and marks the place. `strex` stores only if nobody has been there in the meantime, and otherwise reports a failure. This is a compare-and-exchange in two parts, and the compiler builds the loop around it.

The smallest ones, Cortex-M0, do not have these instructions. There, a simple read or a simple write of 32 bits is atomic as well, but `visitors++` is not. For it, the compiler calls a helper function that you may have to write yourself. Such a function usually switches off the interrupts for a moment.
:::

## Mistakes everyone makes [Core]

::: mistake Two atomic steps are not one
```c file=two-steps.c part
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

static atomic_int total = 0;

static int add(void *argument)
{
    (void)argument;
    for (int i = 0; i < 1000000; i++) {
        total = total + 1;              /* one load, and then one store */
    }
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;

    thrd_create(&a, add, NULL);
    thrd_create(&b, add, NULL);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("%d\n", total);
    return 0;
}
```

```console match="^(?!2000000).*"
$ gcc -std=c17 -Wall -Wextra two-steps.c -o two-steps && ./two-steps
1709506
```

**What you see:** less than 2,000,000. And ThreadSanitizer reports *nothing*, because there is no data race: each access is atomic.

**Why:** between the load and the store, the other thread can come in.

**Fixed:** `total += 1;` or `atomic_fetch_add(&total, 1);`

**How to avoid it:** in one line, an atomic variable should appear only *once*.
:::

::: mistake Reading twice
```c part
if (atomic_load(&current) != NULL) {
    use(atomic_load(&current));         /* may be NULL by now */
}
```

**What you see:** a crash, once a week.

**Why:** between the two reads, another thread has set `current` to `NULL`.

**How to avoid it:** the same rule as with `volatile`: copy once into a local variable, and then work only with the copy. (Whether the memory that it points to still exists is another question. For this, one usually does need a mutex.)
:::

Some shorter ones:

- **Counting first, and reading afterwards.** `x++; printf("%d\n", x);` can print the number of somebody else. `int mine = x++;` is right: the operation itself returns the old value.
- **A large `_Atomic struct`.** This is allowed, but the library then uses a hidden lock. (`atomic_is_lock_free(&x)` says whether it is so.) Then you can just as well take a mutex.
- **No start value.** A local atomic variable without one must not be used. Write `atomic_int x = 0;`. (Global and `static` ones begin with 0, also in arrays: `static atomic_int counts[26];`.)

::: wondering
**Is `volatile` not enough for a flag?** No. It does not create an order between threads, and the access remains a data race. In C, the two words have nothing to do with each other.

**What does "lock-free" mean?** That a thread that is stopped can never block the others. This is important in a signal handler, for example: a mutex could be held by just the thread that the handler has interrupted, and then nobody could ever go on. That is why handlers may use lock-free atomic variables, besides `volatile sig_atomic_t`.

**Can I write a whole list or queue without locks?** It is possible, and there are books about it. It is among the most difficult things in programming. Use a finished library.
:::

## A lock of your own [Deeper]

With an atomic variable, one can build a simple lock. For this, there is `atomic_flag`. It has only two states, set and clear, and `ATOMIC_FLAG_INIT` means clear. It is the only atomic type of which the standard guarantees that the library does not use a hidden mutex for it:

```c file=spin.c flags="-Wshadow -Wconversion"
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

static atomic_flag busy = ATOMIC_FLAG_INIT;
static int visitors = 0;                /* only while busy is ours */

static void enter(void)
{
    while (atomic_flag_test_and_set(&busy)) {
        thrd_yield();                   /* somebody else is in there */
    }
}

static void leave(void)
{
    atomic_flag_clear(&busy);
}

static int count(void *argument)
{
    (void)argument;
    for (int i = 0; i < 100000; i++) {
        enter();
        visitors++;
        leave();
    }
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;

    if (thrd_create(&a, count, NULL) != thrd_success
        || thrd_create(&b, count, NULL) != thrd_success) {
        return 1;
    }
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("%d\n", visitors);
    return 0;
}
```

```output for=spin.c
200000
```

`atomic_flag_test_and_set` sets the flag, and returns what was there before. If it was already set, somebody else is inside, and one tries again. This is called a **spinlock**, because the thread "spins" in a circle. While doing so, it uses computing time. It pays only if the lock is held for a few instructions, and if the other thread is really running on another core at this moment. A mutex is cleverer: it tries for a short time, and then goes to sleep.

Notice that `visitors` is an ordinary variable here, and there is still no data race. The atomic flag not only protects itself. It also creates an *order* for everything around it. How that works is the subject of the next chapter.

## The exact rules [Expert]

- Operators such as `++` and `+=` on atomic types are *read-modify-write* operations with the strictest order (`memory_order_seq_cst`, see the next chapter). An assignment and a simple read are one atomic access each.
- `atomic_compare_exchange_weak` may fail *spuriously*. The reason is just the pair `ldrex` and `strex`: `strex` can also fail because of an interrupt.
- Integer atomics wrap around when they overflow, also those with a sign: `atomic_fetch_add` with an `atomic_int` has no undefined behaviour there.
- `_Atomic` as a qualifier and `_Atomic(T)` as a type specifier are both possible. The size and the alignment of an atomic type may differ from those of the ordinary one. So do not cast an `int *` into an `atomic_int *`.
- `<stdatomic.h>` is optional: if the macro `__STDC_NO_ATOMICS__` is defined, it is missing.
- **ABA problem:** a compare-and-exchange only sees the *value*. If it was A, became B, and then A again, the exchange succeeds, although a lot has happened in between. With pointers into a list whose elements are used again, this destroys the list. One remedy is a counter that is stored and exchanged together with the pointer.

## Exercises [Core]

Save your answers in `my-work/13-13/`, and check them from there with
`python3 ../../tools/try.py 13-13 1`.

::: exercise 1 Predict, then give out numbers
Only one thread is running here. What does the program print?

```c file=ex1-start.c
#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    atomic_int x = 10;
    int expected = 10;

    printf("%d\n", atomic_fetch_add(&x, 5));
    printf("%d\n", atomic_exchange(&x, 7));
    printf("%d\n", atomic_compare_exchange_strong(&x, &expected, 99));
    printf("%d %d\n", atomic_load(&x), expected);
    return 0;
}
```

```output for=ex1-start.c predict
10
15
0
7 7
```

Now write a ticket machine as `ex1.c`: `static int next_ticket(void)` returns 1, 2, 3 ... and never the same number twice, also with several threads. Four threads fetch 1000 tickets each, and add up their numbers. `main` prints the sum of all. It must be 8002000, the sum from 1 to 4000.

::: hint
`atomic_fetch_add` returns the value from *before*.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, EACH = 1000 };

static int next_ticket(void)
{
    static atomic_int last = 0;

    return atomic_fetch_add(&last, 1) + 1;
}

static int customer(void *argument)
{
    long *sum = argument;

    for (int i = 0; i < EACH; i++) {
        *sum += next_ticket();
    }
    return 0;
}

int main(void)
{
    thrd_t threads[THREADS];
    long sums[THREADS] = {0};
    long total = 0;

    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], customer, &sums[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        thrd_join(threads[i], NULL);
        total += sums[i];
    }
    printf("%ld\n", total);
    return 0;
}
```

```output for=ex1.c
8002000
```

If a number had been given out twice, another one would have been missing, and the sum would be wrong. In the first program, the comparison fails: 7 is in it, and not 10. After that, `expected` contains the 7.
:::
:::

::: exercise 2 Complete the record
Several threads measure temperatures. A common variable should contain the largest value of all. Complete `keep_largest`, with compare-and-exchange and without a mutex. Save the program as `ex2.c`.

```c file=ex2-starter.c starter quiet
#include <limits.h>
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, EACH = 50000 };

static atomic_int largest = INT_MIN;

static void keep_largest(atomic_int *record, int value)
{
    /* your code here */
    (void)record;
    (void)value;
}

static int measure(void *argument)
{
    const int *number = argument;

    for (int i = 0; i < EACH; i++) {
        keep_largest(&largest, (int)((i * 7919LL + *number) % 100003) - 60000);
    }
    return 0;
}

int main(void)
{
    thrd_t threads[THREADS];
    int numbers[THREADS] = {0, 1, 2, 3};

    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], measure, &numbers[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        thrd_join(threads[i], NULL);
    }
    printf("%d\n", atomic_load(&largest));
    return 0;
}
```

::: hint
If the value is not larger than the present record, there is nothing to do. This also ends the loop when somebody else was faster with a larger one.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <limits.h>
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, EACH = 50000 };

static atomic_int largest = INT_MIN;

static void keep_largest(atomic_int *record, int value)
{
    int seen = atomic_load(record);

    while (value > seen
           && !atomic_compare_exchange_weak(record, &seen, value)) {
        /* seen is up to date now: check again */
    }
}

static int measure(void *argument)
{
    const int *number = argument;

    for (int i = 0; i < EACH; i++) {
        keep_largest(&largest, (int)((i * 7919LL + *number) % 100003) - 60000);
    }
    return 0;
}

int main(void)
{
    thrd_t threads[THREADS];
    int numbers[THREADS] = {0, 1, 2, 3};

    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], measure, &numbers[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        thrd_join(threads[i], NULL);
    }
    printf("%d\n", atomic_load(&largest));
    return 0;
}
```

```output for=ex2.c
40002
```

`if (value > record) record = value;` would be wrong: between the two, somebody could store a larger record, and it would be overwritten by the smaller one.
:::
:::

::: exercise 3 Sold out
A concert hall has 1000 seats, and four ticket offices sell them at the same time. The variable is atomic, but too many tickets are sold. Repair `sell`, without a mutex, and save the program as `ex3.c`. It should print `1000 sold, 0 left`.

```c file=ex3-starter.c starter
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

enum { OFFICES = 4 };

static atomic_int seats = 1000;

static bool sell(void)
{
    if (seats > 0) {
        thrd_yield();
        seats = seats - 1;
        return true;
    }
    return false;
}

static int office(void *argument)
{
    int *sold = argument;

    while (sell()) {
        (*sold)++;
    }
    return 0;
}

int main(void)
{
    thrd_t threads[OFFICES];
    int sold[OFFICES] = {0};
    int total = 0;

    for (int i = 0; i < OFFICES; i++) {
        thrd_create(&threads[i], office, &sold[i]);
    }
    for (int i = 0; i < OFFICES; i++) {
        thrd_join(threads[i], NULL);
        total += sold[i];
    }
    printf("%d sold, %d left\n", total, seats);
    return 0;
}
```

::: hint
There are *two* gaps in `sell`. Where are they?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

enum { OFFICES = 4 };

static atomic_int seats = 1000;

static bool sell(void)
{
    int seen = atomic_load(&seats);

    while (seen > 0) {
        if (atomic_compare_exchange_weak(&seats, &seen, seen - 1)) {
            return true;
        }
    }
    return false;
}

static int office(void *argument)
{
    int *sold = argument;

    while (sell()) {
        (*sold)++;
    }
    return 0;
}

int main(void)
{
    thrd_t threads[OFFICES];
    int sold[OFFICES] = {0};
    int total = 0;

    for (int i = 0; i < OFFICES; i++) {
        thrd_create(&threads[i], office, &sold[i]);
    }
    for (int i = 0; i < OFFICES; i++) {
        thrd_join(threads[i], NULL);
        total += sold[i];
    }
    printf("%d sold, %d left\n", total, atomic_load(&seats));
    return 0;
}
```

```output for=ex3.c
1000 sold, 0 left
```

The first gap lies between asking and subtracting, and the second one in `seats = seats - 1`. With `seats--` alone, only the second one would be closed: then a few seats too many would still be sold at the end.
:::
:::

::: exercise 4 From an empty file
Several threads count how often each letter occurs in a text. Write `ex4.c`. It reads the whole standard input (at most 100000 characters), and four threads share the work: whoever has nothing to do fetches the next piece of 1000 characters, until there are no more. (The last piece may be shorter.) All of them count directly into *one* common array with 26 atomic counters. Capital and small letters count as the same, and everything else is ignored.

In the end, the program prints each letter that occurs, in the order of the alphabet, with its number: for `Hello, world`, it prints

```
d 1
e 1
h 1
l 3
o 2
r 1
w 1
```

- No mutex. The beginning of the next piece comes from an atomic variable as well.

::: hint
`int first = atomic_fetch_add(&next, PIECE);` gives each thread a different beginning.
:::

::: hint
`tolower((unsigned char)c) - 'a'` is the index, if the letters lie next to each other, as in ASCII.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="Hello, world\n"
#include <ctype.h>
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, PIECE = 1000, MAX = 100000, LETTERS = 26 };

static char text[MAX];
static int length = 0;                  /* not changed after the start */
static atomic_int next = 0;             /* the beginning of the next piece */
static atomic_int counts[LETTERS];

static int worker(void *argument)
{
    (void)argument;
    for (int first = atomic_fetch_add(&next, PIECE); first < length;
         first = atomic_fetch_add(&next, PIECE)) {
        for (int i = first; i < first + PIECE && i < length; i++) {
            int letter = tolower((unsigned char)text[i]) - 'a';

            if (letter >= 0 && letter < LETTERS) {
                atomic_fetch_add(&counts[letter], 1);
            }
        }
    }
    return 0;
}

int main(void)
{
    thrd_t threads[THREADS];

    length = (int)fread(text, 1, sizeof text, stdin);
    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], worker, NULL) != thrd_success) {
            fprintf(stderr, "cannot start a thread\n");
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        thrd_join(threads[i], NULL);
    }
    for (int i = 0; i < LETTERS; i++) {
        int count = atomic_load(&counts[i]);

        if (count > 0) {
            printf("%c %d\n", 'a' + i, count);
        }
    }
    return 0;
}
```

```output for=ex4.c
Hello, world
d 1
e 1
h 1
l 3
o 2
r 1
w 1
```

It works, but it is not especially fast: all threads keep writing to the same few places, and the cores take the memory away from each other. It would be better if each one counted in 26 variables of its own, and added them to the common ones only at the end. This is so in general: the best atomic operation is the one that one does not need.
:::
:::

::: challenge 5 A pile without a lock
Write `ex5.c`, a pile (the last one in is the first one out) for several threads, without a mutex. For this, there is an array of `N` places. In place of pointers, we use numbers: each place contains the number of the place below it.

- `static void push(int place)` puts a place onto the pile, and `static int pop(void)` takes the uppermost one, or returns -1 if the pile is empty. Both work with compare-and-exchange on *one* atomic variable `top`.
- To avoid the ABA problem, `top` is an `atomic_ulong` (64 bits on Linux) that contains two things: in the lower 32 bits, the number of the uppermost place plus 1 (0 means empty), and in the upper 32 bits, a counter that becomes larger by 1 with each change.
- The program first puts the places 0 to 99 onto the pile. Then four threads take a place and put it back, 20000 times each. At the end, `main` takes everything off, and checks that each place is there exactly once. It prints `100 places, all different`, or `the pile is damaged`.

::: hint
Two numbers in one: `(counter << 32) | number`, and back again with `word >> 32` and `word & 0xFFFFFFFF`. `push`: store the number from `top` in `below[place]`, and then exchange `top`. If the exchange fails, `below[place]` has to be set again.
:::

::: hint
In `pop`, a thread may read `below[...]` of a place that somebody else has just taken. The value is then useless, but the exchange fails because of the counter. So that this is not a data race, the elements of `below` must be atomic as well.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion"
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

enum { PLACES = 100, THREADS = 4, ROUNDS = 20000 };

_Static_assert(sizeof(unsigned long) == 8, "top needs 64 bits");

static atomic_ulong top = 0;            /* counter above, place + 1 below */
static atomic_int below[PLACES];        /* place + 1 of the one below, or 0 */

static int place_of(unsigned long word)
{
    return (int)(word & 0xFFFFFFFFUL) - 1;
}

/* A new word for top, with the counter one larger than in old. */
static unsigned long next_word(unsigned long old, int place)
{
    return ((old >> 32) + 1) << 32 | (unsigned long)(place + 1);
}

static void push(int place)
{
    unsigned long seen = atomic_load(&top);

    do {
        atomic_store(&below[place], place_of(seen) + 1);
    } while (!atomic_compare_exchange_weak(&top, &seen, next_word(seen, place)));
}

/* -1 if the pile is empty. */
static int pop(void)
{
    unsigned long seen = atomic_load(&top);

    while (place_of(seen) >= 0) {
        int place = place_of(seen);
        int under = atomic_load(&below[place]) - 1;

        if (atomic_compare_exchange_weak(&top, &seen, next_word(seen, under))) {
            return place;
        }
    }
    return -1;
}

static int worker(void *argument)
{
    (void)argument;
    for (int i = 0; i < ROUNDS; i++) {
        int place = pop();

        if (place >= 0) {
            push(place);
        }
    }
    return 0;
}

int main(void)
{
    thrd_t threads[THREADS];
    bool seen[PLACES] = {false};
    bool good = true;
    int count = 0;

    for (int i = 0; i < PLACES; i++) {
        push(i);
    }
    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], worker, NULL) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        thrd_join(threads[i], NULL);
    }
    for (int place = pop(); place >= 0 && good; place = pop()) {
        good = !seen[place];
        seen[place] = true;
        count++;
    }
    if (good && count == PLACES) {
        printf("%d places, all different\n", count);
    } else {
        printf("the pile is damaged\n");
    }
    return 0;
}
```

```output for=ex5.c
100 places, all different
```

This is the usual form of a *lock-free* list of free places, as memory managers use it. Leave out the counter for a try (`next_word` then returns only `place + 1`). On the computer on which this book was written, the pile was damaged in each of 20 runs. This is the ABA problem in reality.
:::
:::

## Quiz [Core]

```quiz
Q: `atomic_int x`. Which line can lose a change of another thread?
- [ ] `x += 2;` :: This is one single operation.
- [ ] `atomic_fetch_sub(&x, 1);` :: This one as well.
- [x] `x = x * 2;` :: Yes. First a read, then a write, and a gap in between.
why: An atomic variable should appear only once in a line.

Q: What does `atomic_compare_exchange_weak(&x, &seen, 5)` do if `x` does not contain the value of `seen`?
- [ ] It waits until it does :: It never waits.
- [x] It leaves `x` alone, stores its present value in `seen`, and returns `false` :: Yes. So the loop can go on at once.
- [ ] It stores the 5 all the same :: Then the comparison would be of no use.
why: Failing also means: here is the news.

Q: A program changes `total` and `count`, which must fit together. Both are atomic. Is this enough?
- [ ] Yes, both are protected :: Each by itself, but not their relation.
- [x] No, one needs a mutex around both :: Yes. Otherwise, somebody sees the one without the other.
- [ ] Yes, if one always changes `count` first :: Then somebody else sees just this state.
why: Atomics are for one variable.

Q: ThreadSanitizer reports nothing. Is the program with `total = total + 1` (atomic) right?
- [ ] Yes, otherwise there would be a report :: TSan looks for data races. There is none here.
- [x] No. It has no data race, but a mistake in its logic :: Yes. Changes are lost.
- [ ] It cannot be translated :: It is valid C.
why: "No race" is necessary, but not enough.

Q: When is a spinlock sensible?
- [ ] always, because it needs no operating system :: While waiting, it uses a whole core.
- [ ] if one has to wait for user input :: This would be the worst case.
- [x] if the lock is held for only a few instructions :: Yes. Then going to sleep would take longer than waiting.
why: Whoever waits for long should sleep.
```

## Summary [Core]

::: summary
- Atomic means: nobody sees the operation half-finished, and nobody comes in between.
- With atomic variables, `x++` and `x += n` are one operation. `x = x + 1` consists of two.
- Compare-and-exchange in a loop makes each calculation with *one* variable atomic.
- If several variables must fit together, take a mutex.
- `volatile` has nothing to do with it.
- First think about how to share less. Then take a mutex. Only then atomics.

| To do this | Write this |
|---|---|
| declare | `static atomic_int count = 0;` |
| count, and get the old value | `atomic_fetch_add(&count, 1)` |
| read, write | `atomic_load(&count)`, `atomic_store(&count, 0)` |
| fetch, and set anew | `atomic_exchange(&count, 0)` |
| "only if still unchanged" | `atomic_compare_exchange_weak(&x, &seen, new_value)` |
| a flag for stopping | `static atomic_bool stop = false;` |
| without a hidden lock? | `atomic_is_lock_free(&x)` |
:::

With the spinlock, an ordinary variable was suddenly safe, only because there was an atomic one beside it. Why? And why does this not work with every kind of atomic access? The next chapter is about the order in which threads see each other's work. It is the most difficult one in this part.
