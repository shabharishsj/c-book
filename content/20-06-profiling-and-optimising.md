# Profiling and optimising

This program belongs to a weather station. It takes 20,000 measured values, calculates how much they spread, smooths them, and writes a report. On the small, slow computer in the station, this takes 6 seconds. It should take at most 2. Where do you begin?

```c file=station.c flags="-lm -Wconversion -Wshadow"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define READINGS 20000
#define WINDOW     100
#define LINES     2000

static int readings[READINGS];          /* tenths of a degree */
static int smooth[READINGS];
static char report[LINES * 16];

static void make_readings(void)
{
    unsigned int x = 1;

    for (int i = 0; i < READINGS; i++) {
        x = x * 1103515245u + 12345u;
        readings[i] = 200 + (int)(x >> 16) % 50;
    }
}

/* How much do the values spread? With a square root at the end. */
static double spread(void)
{
    double sum = 0.0;
    double squares = 0.0;

    for (int i = 0; i < READINGS; i++) {
        double value = readings[i] / 10.0;

        sum += value;
        squares += value * value;
    }

    double average = sum / READINGS;

    return sqrt(squares / READINGS - average * average);
}

/* Each value becomes the average of the last WINDOW values. */
static void make_smooth(void)
{
    for (int i = 0; i < READINGS; i++) {
        int from = i >= WINDOW ? i - WINDOW + 1 : 0;
        int sum = 0;

        for (int k = from; k <= i; k++) {
            sum += readings[k];
        }
        smooth[i] = sum / (i - from + 1);
    }
}

/* Adds a text at the end of the report. */
static void append(const char *text)
{
    char *end = report;

    while (*end != '\0') {
        end++;
    }
    while (*text != '\0') {
        *end = *text;
        end++;
        text++;
    }
    *end = '\0';
}

static void make_report(void)
{
    char line[32];

    for (int i = 0; i < LINES; i++) {
        snprintf(line, sizeof line, "%d;%d\n", i, smooth[i * (READINGS / LINES)]);
        append(line);
    }
}

int main(void)
{
    size_t length = 0;

    make_readings();
    double s = spread();

    make_smooth();
    make_report();
    while (report[length] != '\0') {
        length++;
    }
    printf("spread %.2f, report of %zu characters\n", s, length);
    return 0;
}
```

```output for=station.c
spread 1.44, report of 16890 characters
```

Choose one of the four, before you read on:

- `spread`: 20,000 divisions with `double`, and a square root
- `make_smooth`: two loops inside each other, so 20,000 times 100 steps
- `append`: it copies a few characters
- `make_report`: 2,000 calls of `snprintf`, which is known to be slow

Most people choose `make_smooth` or `make_report`. Let us not guess, but look. There is a tool that counts how much work each function does. It is called *callgrind*, and belongs to Valgrind. (What the options mean comes later in this chapter.)

```console needs="valgrind" match="append"
$ gcc -std=c17 -g -O2 -fno-inline station.c -lm -o station
$ valgrind --tool=callgrind --callgrind-out-file=before.out ./station 2>/dev/null
spread 1.44, report of 16890 characters
$ callgrind_annotate before.out | grep '%' | head -n 6 | cut -c 1-43
59,663,858 (100.0%)  PROGRAM TOTALS
48,947,155 (82.04%)  station.c:append [/tmp
 8,380,204 (14.05%)  station.c:make_smooth 
   392,084 ( 0.66%)  ./stdio-common/./stdio
   318,175 ( 0.53%)  ./stdio-common/./stdio
   280,009 ( 0.47%)  station.c:make_reading
```

Each line shows how many instructions of the processor a function has carried out, and their share of the whole. (The lines are cut off on the right. The ones with `stdio-common` are parts of `snprintf`.) More than 80 percent of the work is in `append`, the most harmless of the four. `snprintf` needs very little. And `spread` does not even appear among the first five. Everything that you could do there would gain less than half a percent.

::: goals
- Measure before you change anything, and again afterwards
- Find the expensive place with a profiler
- Calculate in advance what a change can gain at most
- Know the order in which to try improvements
- Measure on a chip that has no operating system
:::

## Why is the harmless one so slow? [Core]

`append` adds a text at the end of the report. But it does not know where the end is. So it walks there, from the very first character. For the first line, this is quick. For the last one, it walks past nearly 17,000 characters. On average, it is half of that:

2,000 calls × 8,500 characters ≈ 17 million steps, in order to write 17,000 characters.

You know this pattern from [Building and splitting strings](06-12-building-and-splitting-strings.md) and from [Counting the work](14-01-counting-the-work.md): twice as many lines mean four times as much work. `strcat` does the same. The cure is a single variable that remembers the end:

```c
static size_t used;                     /* so many characters are in the report */

static void append(const char *text)
{
    while (*text != '\0') {
        report[used] = *text;
        used++;
        text++;
    }
    report[used] = '\0';
}
```

```c file=faster.c hidden quiet flags="-lm -Wconversion -Wshadow"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define READINGS 20000
#define WINDOW     100
#define LINES     2000

static int readings[READINGS];          /* tenths of a degree */
static int smooth[READINGS];
static char report[LINES * 16];

static void make_readings(void)
{
    unsigned int x = 1;

    for (int i = 0; i < READINGS; i++) {
        x = x * 1103515245u + 12345u;
        readings[i] = 200 + (int)(x >> 16) % 50;
    }
}

/* How much do the values spread? With a square root at the end. */
static double spread(void)
{
    double sum = 0.0;
    double squares = 0.0;

    for (int i = 0; i < READINGS; i++) {
        double value = readings[i] / 10.0;

        sum += value;
        squares += value * value;
    }

    double average = sum / READINGS;

    return sqrt(squares / READINGS - average * average);
}

/* Each value becomes the average of the last WINDOW values. */
static void make_smooth(void)
{
    for (int i = 0; i < READINGS; i++) {
        int from = i >= WINDOW ? i - WINDOW + 1 : 0;
        int sum = 0;

        for (int k = from; k <= i; k++) {
            sum += readings[k];
        }
        smooth[i] = sum / (i - from + 1);
    }
}

static size_t used;                     /* so many characters are in the report */

/* Adds a text at the end of the report. */
static void append(const char *text)
{
    while (*text != '\0') {
        report[used] = *text;
        used++;
        text++;
    }
    report[used] = '\0';
}

static void make_report(void)
{
    char line[32];

    for (int i = 0; i < LINES; i++) {
        snprintf(line, sizeof line, "%d;%d\n", i, smooth[i * (READINGS / LINES)]);
        append(line);
    }
}

int main(void)
{
    size_t length = 0;

    make_readings();
    double s = spread();

    make_smooth();
    make_report();
    while (report[length] != '\0') {
        length++;
    }
    printf("spread %.2f, report of %zu characters\n", s, length);
    return 0;
}
```

`faster.c` is the same program with this new `append`:

```console needs="valgrind" match="make_smooth" continue
$ gcc -std=c17 -g -O2 -fno-inline faster.c -lm -o faster
$ ./faster
spread 1.44, report of 16890 characters
$ valgrind --tool=callgrind --callgrind-out-file=after.out ./faster > /dev/null 2>&1
$ callgrind_annotate after.out | grep '%' | head -n 4 | cut -c 1-43
10,819,171 (100.0%)  PROGRAM TOTALS
8,380,204 (77.46%)  faster.c:make_smooth [/
  392,084 ( 3.62%)  ./stdio-common/./stdio-
  318,175 ( 2.94%)  ./stdio-common/./stdio-
```

The output is still the same: this is the first thing to check after every optimisation. The whole program now needs less than a fifth of the instructions. If the time shrinks in the same way, 6 seconds become a little more than 1. The aim was 2. So you are finished.

The list has a new first place, `make_smooth`. You could go on. But nobody has asked for it. (Later in this chapter, we do it all the same, for practice.)

## Measure first [Core]

The most important rule of this chapter has only two words: **measure first**. In detail, it is a circle:

```flow alt="Set a goal in numbers. Measure. Is it fast enough? If yes, stop. If not, find the most expensive place with a profiler, change one thing, check that the result is the same, and measure again."
Goal in numbers -> Measure -> Fast enough?
Fast enough? -yes-> Stop [good]
Fast enough? -no-> Profiler: which place? -> Change ONE thing -> Same result? Then measure again
```

- **A goal in numbers.** "Faster" is not a goal. "The report must be ready in 50 ms" is one. Without it, you never know when to stop.
- **Only one change at a time.** If you change three things and it is faster, you do not know which one it was. Perhaps two of them made it slower.
- **Keep it only if it helps.** Many clever changes gain nothing. Then take them out again. They only make the program harder to read.

### The stopwatch

For the whole program, `time ./station` is enough: the shell starts it, and then prints how long it took. Look at the line `real`. For one part, take the time in the program itself. A single measurement is worth little: the computer does a hundred other things at the same time. So measure many times, and look at the *smallest* value. Disturbances can only make it slower, never faster.

```c file=stopwatch.c varying-output flags="-Wconversion -Wshadow"
#include <stdio.h>
#include <time.h>

#define VALUES 100000
#define ROUNDS    200

static int values[VALUES];
static volatile long result;            /* somebody "uses" the result */

static double now_us(void)
{
    struct timespec t;

    timespec_get(&t, TIME_UTC);
    return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3;
}

static long sum_of(const int *v, int count)
{
    long sum = 0;

    for (int i = 0; i < count; i++) {
        sum += v[i] % 7;
    }
    return sum;
}

int main(void)
{
    double best = 1e9;
    double worst = 0.0;

    for (int i = 0; i < VALUES; i++) {
        values[i] = i;
    }
    for (int round = 0; round < ROUNDS; round++) {
        double start = now_us();

        result = sum_of(values, VALUES);

        double needed = now_us() - start;

        best = needed < best ? needed : best;
        worst = needed > worst ? needed : worst;
    }
    printf("best %.0f us, worst %.0f us\n", best, worst);
    return 0;
}
```

```output for=stopwatch.c match="best \d+ us, worst \d+ us"
best 126 us, worst 252 us
```

The program does exactly the same 200 times. Look at the distance between the best and the worst time. If you had measured only once before a change, and once after it, you might have compared a good moment with a bad one. (`timespec_get` can also jump if somebody sets the clock. On Linux, `clock_gettime(CLOCK_MONOTONIC, ...)` from [Clocks](15-12-clocks-and-serial-ports.md) is better.)

::: mental-model The traffic jam
Every morning, you need 60 minutes to work: 5 minutes to the motorway, 50 minutes in a jam in front of one bridge, and 5 minutes in the city. You can buy a faster car. You can take a short cut in the city. It gains two minutes. Only the bridge counts.

And if the bridge gets a second lane, the jam is gone, and suddenly the traffic light in the city is the slowest place. So after every change, look again where you are waiting.

**Where this breaks down:** in a jam, you see that you are standing still. A program looks equally busy everywhere. You need an instrument to see where the time goes.
:::

## The profiler [Core]

A **profiler** is a tool that shows how much each function contributes. There are two kinds:

| Kind | How | Examples | Good | Bad |
|---|---|---|---|---|
| **counting** | runs the program step by step and counts every instruction | `callgrind` | exact, nearly the same numbers in each run | the program becomes about 50 times slower, and it counts instructions, not time |
| **sampling** | looks many times per second at which line the program is right now | `perf` | hardly slows it down, real time | only a statistic: it needs a run of some seconds |

You have already seen callgrind, a part of Valgrind. Three things belong to a good measurement:

- **`-O2`**, because you want to know about the program that you deliver. Without optimisation, other places are slow.
- **`-g`**, so that the tool knows the names and the lines.
- **`-fno-inline`** only for looking. Otherwise GCC puts small functions into their callers, and they disappear from the list. This changes the program a little. So use it for finding the place, and not for the final measurement of the time.

`--callgrind-out-file` is the name of the file for the result, and `callgrind_annotate` turns it into a readable list. The first column is the number of instructions, and `PROGRAM TOTALS` is everything together. callgrind can also show the count for each single line of the source:

```console needs="valgrind" match="while" setup="gcc -std=c17 -g -O2 -fno-inline station.c -lm -o station; valgrind --tool=callgrind --callgrind-out-file=before.out ./station > /dev/null 2>&1"
$ callgrind_annotate --auto=yes before.out | grep -E 'end\+\+|\*end !=' | cut -c 1-60
32,557,210 (54.57%)      while (*end != '\0') {
16,276,605 (27.28%)          end++;
    16,890 ( 0.03%)          end++;
```

Nearly everything is in the two lines of the loop that looks for the end. (The third line, with only 16,890, is the `end++` in the loop that copies.) For large programs, `kcachegrind` shows the same data as a picture.

The second one, `perf`, belongs to Linux. The first command runs the program and collects the samples, also with the callers of each function (`-g`). The second one shows a list of the functions, like the one above, but with the share of the *time*:

```console not-tested="perf needs a counter in the processor and a fitting package for the kernel. Neither was available under WSL"
$ perf record -g ./station
$ perf report
```

An older tool is `gprof`: build with `-pg`, run the program, and `gprof ./station gmon.out` shows a table. For our short program, it shows only zeros: it looks a hundred times per second, and the whole program needs only a few milliseconds.

::: tip Without any tool
If a program is *really* slow, start it in GDB, and press Ctrl+C at any moment. `bt` shows where it is. Do this five times. If it is in the same function four times, you have found it. This is a profiler with five samples, and mostly, it is enough.
:::

## What can it gain at most? [Core]

Before you invest a day, calculate. Suppose a part takes 14 percent of the time. (For `make_smooth`, it was 14 percent of the instructions. For a rough calculation, this is good enough.) You make it ten times faster. What is gained?

Of 100 ms, 86 stay as they are. The 14 become 1.4. Together: 87.4 ms. After all this work, the program needs 87 percent of the old time. And even if this part took *no time at all*, 86 ms would be left.

This is **Amdahl's law**, named after Gene Amdahl, who described it in 1967: the part that you do *not* improve sets the limit. As a formula, with p for the share of the part (here 0.14) and f for how many times faster it becomes (here 10):

new time = (1 - p) + p / f, if the old time is 1

The **speedup** is the old time divided by the new one, so 1 / new time. Here it is 1 / 0.874 = 1.14.

| Share p | 2 times faster | 10 times faster | infinitely fast |
|---|---|---|---|
| 82 % (`append`) | 1.7 | 3.8 | 5.6 |
| 14 % (`make_smooth`) | 1.08 | 1.14 | 1.16 |
| 1 % | 1.005 | 1.009 | 1.01 |

That is why one starts at the top of the list, and why one can stop early.

```quiz
Q: A function takes 5 percent of the time. A colleague spends a week on it, and it is now 100 times faster. How much faster is the program?
- [ ] About 100 times :: Only this one part is.
- [ ] About 5 times :: 95 percent have not changed.
- [x] About 1.05 times :: Yes. Even if it took no time at all, 95 percent would be left.
why: The part that you do not improve sets the limit.
```

## The ladder of improvements [Core]

You have found the place. What do you do there? Try these steps from top to bottom. The upper ones gain most, and often even make the program simpler.

1. **Do not do it at all.** Does anybody need this result? In our program, 20,000 smooth values are calculated, but the report shows only every tenth one. The other 18,000 are thrown away.
2. **Do it less often.** Calculate something once *before* the loop, and not in every round. Store a result that is needed again.
3. **Choose a better way.** Another algorithm or another data structure: the remembered end, a [hash table](14-07-hash-table.md) in place of a search through everything.
4. **Go through memory in order.** Neighbours are already in the [cache](07-08-virtual-memory-and-cache.md). An array beats a linked list nearly always.
5. **Let the compiler do it.** `-O2` in place of `-O0` is often two or three times faster, for free. After that, `-O3` or `-march=native`, but measure.
6. **Only then the small tricks:** fewer divisions, fewer branches, special instructions. They gain 10 or 30 percent, and cost readability.

Here is step 3 for `make_smooth`. At each position, it adds up 100 values. But the next sum differs from the last one in only two values: one is new, and one drops out. So one does not begin again, but takes the old sum with it:

```c file=smooth.c varying-output flags="-Wconversion -Wshadow"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define READINGS 20000
#define WINDOW     100

static int readings[READINGS];
static int slow[READINGS];
static int fast[READINGS];

static void smooth_slow(int *out)
{
    for (int i = 0; i < READINGS; i++) {
        int from = i >= WINDOW ? i - WINDOW + 1 : 0;
        int sum = 0;

        for (int k = from; k <= i; k++) {
            sum += readings[k];
        }
        out[i] = sum / (i - from + 1);
    }
}

/* The sum moves along: one value comes in, one goes out. */
static void smooth_fast(int *out)
{
    int sum = 0;

    for (int i = 0; i < READINGS; i++) {
        sum += readings[i];
        if (i >= WINDOW) {
            sum -= readings[i - WINDOW];
        }
        out[i] = sum / (i < WINDOW ? i + 1 : WINDOW);
    }
}

/* The best of 50 runs, in microseconds. */
static double best_us(void (*function)(int *), int *out)
{
    double best = 1e9;

    for (int round = 0; round < 50; round++) {
        struct timespec a;
        struct timespec b;

        timespec_get(&a, TIME_UTC);
        function(out);
        timespec_get(&b, TIME_UTC);

        double needed = (double)(b.tv_sec - a.tv_sec) * 1e6
                        + (double)(b.tv_nsec - a.tv_nsec) / 1e3;

        best = needed < best ? needed : best;
    }
    return best;
}

int main(void)
{
    for (int i = 0; i < READINGS; i++) {
        readings[i] = 200 + i * 37 % 50;
    }

    double t_slow = best_us(smooth_slow, slow);
    double t_fast = best_us(smooth_fast, fast);

    printf("same result: %s\n", memcmp(slow, fast, sizeof slow) == 0 ? "yes" : "NO");
    printf("%.0f us, now %.0f us\n", t_slow, t_fast);
    return 0;
}
```

```output for=smooth.c match="same result: yes\n\d+ us, now \d+ us"
same result: yes
1629 us, now 33 us
```

(The programs of this book are recorded without `-O2`, so these are not the times of a finished product. But both functions were built in the same way, and here we only want to compare them. On your computer, the numbers will be different.) The first line is as important as the second one. An optimisation that changes the result is a mistake. So keep the slow, simple version in the test, and compare.

The slow version adds up to 100 values for each position, and the fast one adds one and subtracts one. So you might expect it to be 50 or 100 times faster. How close it comes depends on everything else that happens in each round, such as the division. That is normal. Counting steps tells you which way wins for many values. How much it is, only the measurement tells you.

::: fun-fact The sentence that everybody quotes
"Premature optimization is the root of all evil." (*Premature* means "too early".) You will hear this sentence often, mostly from people who do not want to think about speed at all. It comes from Donald Knuth, from an article of 1974.

But the sentence is only half of the thought. He was speaking of the small gains, in about 97 percent of the program: forget them. And directly after it, he says that one should not miss the chance in the remaining critical 3 percent. A good programmer looks at this part very carefully, but only *after* it has been found. His advice was that every compiler should show programmers which parts of their programs cost most. For he had seen again and again that their guesses were wrong.
:::

## On the chip [Core]

On a microcontroller, there is no Valgrind, and mostly no clock with nanoseconds. But there are three good ways:

**1. Count cycles.** Every Cortex-M has the timer SysTick, which counts down with the clock of the processor. Read it before and after. (Larger ones also have the register `DWT->CYCCNT`, which counts up.)

```c file=startup.c hidden std=gnu17 part compiler=arm-none-eabi-gcc
#include <stdint.h>

/* Places from the linker script. Only their addresses are interesting. */
extern uint32_t stack_top;
extern uint32_t data_source;                    /* in the flash */
extern uint32_t data_begin;
extern uint32_t data_end;
extern uint32_t bss_begin;
extern uint32_t bss_end;

int main(void);
void stop(void);

/* The first function of all. */
void reset(void)
{
    const uint32_t *from = &data_source;

    for (uint32_t *to = &data_begin; to < &data_end; to++) {
        *to = *from;
        from++;
    }
    for (uint32_t *to = &bss_begin; to < &bss_end; to++) {
        *to = 0;
    }
    main();
    stop();                                     /* only for our experiments */
    for (;;) {
        /* main must not return. If it does, stay here. */
    }
}

/* For everything for which the program has no function of its own. */
void unexpected(void)
{
    for (;;) {
        /* stay here, so that the debugger can find us */
    }
}

/* weak: if the program defines a function with this name, it wins. */
__attribute__((weak, alias("unexpected"))) void nmi(void);
__attribute__((weak, alias("unexpected"))) void fault(void);
__attribute__((weak, alias("unexpected"))) void svc(void);
__attribute__((weak, alias("unexpected"))) void pendsv(void);
__attribute__((weak, alias("unexpected"))) void systick(void);

/* The peripherals of our board, in the order of its manual. */
__attribute__((weak, alias("unexpected"))) void uart0_receive(void);
__attribute__((weak, alias("unexpected"))) void uart0_send(void);
__attribute__((weak, alias("unexpected"))) void timer0(void);
__attribute__((weak, alias("unexpected"))) void timer1(void);
__attribute__((weak, alias("unexpected"))) void dualtimer(void);

typedef void (*handler)(void);

__attribute__((section(".vectors"), used))
static const union {
    const void *stack;
    handler function;
} vectors[16 + 32] = {
    [0] = {.stack = &stack_top},
    [1] = {.function = reset},
    [2] = {.function = nmi},
    [3] = {.function = fault},                  /* HardFault */
    [4] = {.function = fault},                  /* memory protection */
    [5] = {.function = fault},                  /* bus */
    [6] = {.function = fault},                  /* invalid instruction */
    [11] = {.function = svc},
    [14] = {.function = pendsv},
    [15] = {.function = systick},
    [16 + 0] = {.function = uart0_receive},
    [16 + 1] = {.function = uart0_send},
    [16 + 8] = {.function = timer0},
    [16 + 9] = {.function = timer1},
    [16 + 10] = {.function = dualtimer}
};
```

```c file=say.h hidden
#ifndef SAY_H
#define SAY_H

#include <stdint.h>

void say(const char *text);
void say_hex(const char *name, uint32_t value);         /* name 0x0000002a */
void say_number(const char *name, uint32_t value);      /* name 42 */

/* Ends the program, and QEMU with it. Only for trying things out. */
void stop(void);

#endif
```

```c file=say.c hidden std=gnu17 part compiler=arm-none-eabi-gcc
#include "say.h"

#define UART_DATA (*(volatile uint32_t *)0x40004000)
#define UART_STATE (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL (*(volatile uint32_t *)0x40004008)
#define UART_DIVIDER (*(volatile uint32_t *)0x40004010)

enum { SENDER_FULL = 1u << 0, SENDER_ON = 1u << 0 };

void say(const char *text)
{
    UART_DIVIDER = 217;                 /* 25 MHz / 115200 */
    UART_CONTROL = SENDER_ON;
    for (; *text != '\0'; text++) {
        while (UART_STATE & SENDER_FULL) {
            /* wait until there is room */
        }
        UART_DATA = (unsigned char)*text;
    }
}

void say_hex(const char *name, uint32_t value)
{
    char text[] = " 0x00000000\n";

    for (int i = 0; i < 8; i++) {
        text[10 - i] = "0123456789abcdef"[value & 15];
        value >>= 4;
    }
    say(name);
    say(text);
}

void say_number(const char *name, uint32_t value)
{
    char text[13];
    int place = 11;

    text[11] = '\n';
    text[12] = '\0';
    do {
        place--;
        text[place] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0);
    say(name);
    say(" ");
    say(text + place);
}

/* Semihosting: asks the debugger, here QEMU, to end the program. */
void stop(void)
{
    register int operation __asm__("r0") = 0x18;
    register int reason __asm__("r1") = 0x20026;

    __asm__ volatile ("bkpt 0xAB" : "+r" (operation) : "r" (reason) : "memory");
    for (;;) {
        /* without a debugger, we stay here */
    }
}

/* The core comes here after a fault. See startup.c. */
void fault(void)
{
    uint32_t reason = *(volatile uint32_t *)0xE000ED28;

    say("fault");
    if (reason & 1u << 15) {
        say_hex(" at", *(volatile uint32_t *)0xE000ED38);
    } else {
        say_hex(", reason", reason);
    }
    stop();
}
```

```c file=placement.ld hidden part
/* As small.ld from chapter 16-09, plus .ramfunc and the two names for the flash. */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
ENTRY(reset)
flash_begin = ORIGIN(flash);
flash_end = ORIGIN(flash) + LENGTH(flash);
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash
    .data :
    {
        data_begin = .;
        *(.data*)
        . = ALIGN(4);
        *(.ramfunc*)
        . = ALIGN(4);
        data_end = .;
    } > ram AT > flash
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
}
```

```c file=cycles.c std=gnu17 part compiler=arm-none-eabi-gcc
#include <stdint.h>

#include "say.h"

#define TICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define TICK_RELOAD  (*(volatile uint32_t *)0xE000E014)
#define TICK_NOW     (*(volatile uint32_t *)0xE000E018)

#define TICK_MASK 0x00FFFFFFu           /* it has 24 bits */

static volatile uint32_t input = 100;
static volatile uint32_t output;

/* 1 + 2 + 3 + ... + input */
static uint32_t with_loop(void)
{
    uint32_t sum = 0;

    for (uint32_t i = 1; i <= input; i++) {
        sum += i;
    }
    return sum;
}

static uint32_t with_formula(void)
{
    uint32_t n = input;

    return n * (n + 1) / 2;
}

/* How many ticks does it take? At most 16 million. (The mask makes the
   subtraction right, also if the timer began again at the top in between.) */
static uint32_t cycles_of(uint32_t (*function)(void))
{
    uint32_t start = TICK_NOW;

    output = function();
    return (start - TICK_NOW) & TICK_MASK;      /* it counts down */
}

static uint32_t nothing(void)
{
    return 0;
}

int main(void)
{
    TICK_RELOAD = TICK_MASK;
    TICK_CONTROL = 5;                           /* on, clock of the processor */

    uint32_t empty = cycles_of(nothing);        /* the measuring costs something, too */

    say_number("loop", cycles_of(with_loop) - empty);
    say_number("formula", cycles_of(with_formula) - empty);
}
```

```console needs="qemu-system-arm arm-none-eabi-gcc" match="loop \d+\nformula \d+"
$ arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -O2 -ffreestanding \
>     -nostdlib -T placement.ld startup.c say.c cycles.c -lgcc -o cycles.elf
$ qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio \
>     -semihosting -icount shift=5 -kernel cycles.elf
loop 405
formula 3
```

Both calculate the sum of the numbers from 1 to 100. Look only at the relation of the two numbers, and not at their size. QEMU does not imitate the real duration of an instruction. With `-icount`, each one takes the same time, and the clock of the timer does not fit it exactly. On the real chip, these would be cycles. There, a division takes longer than an addition, and reading from a slow flash also costs time. The method is the same, but only the real hardware knows the real numbers. (`startup.c`, `say.c` and `placement.ld` are the files from [Timers](17-03-timers.md).)

Two details are worth copying: the measuring itself costs some cycles, so one subtracts an empty run. And input and output are `volatile`, so that the compiler does not calculate everything in advance.

**2. A pin and an oscilloscope.** Switch a pin on at the beginning of the function, and off at its end. The width of the pulse is the duration, with all interrupts in between. This hardly costs anything, and you even see how much it *varies*. (See [Hardware debugging](19-12-hardware-debugging.md).)

**3. Take samples.** Halt the chip a few times with the debugger, and look where it is. Or let a timer interrupt write down the program counter each time. This is again the profiler with samples.

On a chip, time is often not the only scarce thing. The same rule, measure first, holds for **memory** (`size`, the map file, `nm --size-sort`) and for **energy**. In a device with a battery, the question is not how fast it calculates, but how long it can *sleep*. If it calculates for 1 ms and sends by radio for 50 ms, then a faster calculation gains nearly nothing. Sending less often gains nearly everything.

## Mistakes everyone makes [Core]

::: mistake The measurement that measures nothing
```c file=nothing.c broken varying-output
/* BROKEN - do not copy */
#include <math.h>
#include <stdio.h>
#include <time.h>

int main(void)
{
    clock_t start = clock();

    for (int i = 0; i < 100000000; i++) {
        double x = i * 0.5;

        (void)(x * x);
    }
    printf("%.0f ms\n", 1000.0 * (double)(clock() - start) / CLOCKS_PER_SEC);
    return 0;
}
```

```output for=nothing.c tool=O2 match="0 ms"
0 ms
```

**What you see:** a hundred million multiplications in 0 ms. (Built with `-O2`.)

**Why:** nobody uses the results. So the compiler has removed the whole loop, and it is allowed to do so ([What the optimiser may do](09-02-what-the-optimiser-may-do.md)). Many "surprising" comparisons on the internet have this mistake.

**Fixed:** store the result in a `volatile` variable, as in `stopwatch.c`, or print it.

**How to avoid it:** if a number is too good to be true, look into the assembly with `gcc -O2 -S`, or double the work. If the time does not double as well, you are not measuring what you think.
:::

Some shorter ones:

- **Measured with `-O0`.** This is another program than the one that you deliver. Tricks that help there are often done by GCC itself at `-O2`.
- **Test data that is too small or too tidy.** With 10 values, everything is fast. And a modern processor guesses in advance how an `if` will turn out. With sorted data, it guesses nearly always right, and is much faster than with real, mixed data. So take data as in real life.
- **Faster, but wrong.** `-Ofast` and `-ffast-math` allow GCC to break rules for floating-point numbers. Then `isnan` may no longer work. Only with a good reason.
- **Unreadable for 2 percent.** Write down in the comment what was measured: "table in place of `sin`: 340 in place of 2100 cycles, 3 May". If you cannot give such a number, take the trick out again.
- **Only the average.** For a control loop, the *worst* time counts. One late reaction in an hour is a failure ([What real time means](19-01-what-real-time-means.md)).

::: wondering
**Should I write slowly on purpose, and optimise later?** No. Choose a sensible algorithm and a good data structure from the beginning. This costs nothing, and is hard to change later. What you leave for later are the tricks.

**Is C not fast anyway?** C gives you the *possibility*. You have just seen a C program that wasted 80 percent of its work. A good algorithm in a slow language beats a bad one in C as soon as there is enough data.

**What do I do if all functions take about the same time?** Then there is no quick win. Think about the whole plan: does all this have to happen? At the same time? On this chip? Sometimes, the honest answer is a faster chip for 40 cents more.
:::

## Let the compiler learn from a real run [Deeper]

GCC guesses which branch is taken more often, and which loop is long. But it can also use a measurement. This is called **profile-guided optimisation**. It has three steps: build with `-fprofile-generate`, run the program with typical data, and build again with `-fprofile-use`:

```console
$ gcc -std=c17 -O2 -fprofile-generate station.c -lm -o station
$ ./station
spread 1.44, report of 16890 characters
$ ls *.gcda
station.gcda
$ gcc -std=c17 -O2 -fprofile-use station.c -lm -o station
$ ./station
spread 1.44, report of 16890 characters
```

The file `.gcda` contains how often each part was run. In the second build, GCC puts the frequent parts close together, and the rare ones out of the way. Large programs such as compilers, browsers and Python are built like this. They often gain about 10 percent, without one changed line. For our `append`, it does not help: it makes the wrong way a little faster, but it does not find a better one.

## Why times differ from run to run [Expert]

Even with nothing else running, the times vary. Some reasons:

- **The clock of the processor changes.** It becomes faster for a short time, and slower when it gets warm. So always measure A and B alternately, and not first all A and then all B.
- **The addresses change.** With each start, Linux puts the stack and the libraries in another place, for security. So sometimes, two arrays want the same place in the cache and push each other out, and sometimes not. Even a longer environment variable can move the stack, and with it the speed. In 2009, a group around Todd Mytkowicz showed that such chance effects can be larger than the gain that one wanted to prove.
- **The first run is slower**, because files and pages of memory have to be fetched. Decide whether you want to know the first or the tenth run.

For small differences, below about 5 percent, you therefore need many *starts* of the program, and not only many rounds in one start. Compare the best times of all these starts, and also how far they are apart. Or count instructions, as callgrind does: this number hardly varies, but it does not know about the cache.

## Exercises [Core]

Save your answers in `my-work/20-06/`, and check them from there with
`python3 ../../tools/try.py 20-06 1`.

::: exercise 1 Predict, then do it less often
This program counts the letters `a` in a long text. `length_of` does the same as `strlen`, but also counts its own steps. What does the program print?

```c file=ex1-start.c
#include <stdio.h>
#include <string.h>

static long steps;

static size_t length_of(const char *text)       /* like strlen, but it counts */
{
    size_t length = 0;

    while (text[length] != '\0') {
        steps++;
        length++;
    }
    return length;
}

int main(void)
{
    char text[1001];
    int count = 0;

    memset(text, 'a', 1000);
    text[1000] = '\0';
    for (size_t i = 0; i < length_of(text); i++) {
        if (text[i] == 'a') {
            count++;
        }
    }
    printf("%d letters, %ld steps\n", count, steps);
    return 0;
}
```

```output for=ex1-start.c predict
1000 letters, 1001000 steps
```

Save it as `ex1.c`, and change one or two lines in `main`, so that it prints `1000 letters, 1000 steps`.

::: hint
How often is the condition of a `for` loop evaluated? Step 2 of the ladder.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <string.h>

static long steps;

static size_t length_of(const char *text)       /* like strlen, but it counts */
{
    size_t length = 0;

    while (text[length] != '\0') {
        steps++;
        length++;
    }
    return length;
}

int main(void)
{
    char text[1001];
    int count = 0;

    memset(text, 'a', 1000);
    text[1000] = '\0';

    size_t length = length_of(text);

    for (size_t i = 0; i < length; i++) {
        if (text[i] == 'a') {
            count++;
        }
    }
    printf("%d letters, %ld steps\n", count, steps);
    return 0;
}
```

```output for=ex1.c
1000 letters, 1000 steps
```

The condition is evaluated 1001 times: for each of the 1000 letters, and once more at the end. With 1000 steps each, this is 1,001,000. For the real `strlen`, GCC can sometimes take the call out of the loop by itself, but only if it is certain that the text does not change.
:::
:::

::: exercise 2 Complete the calculator for Amdahl's law
Complete `speedup`. `share` is the part of the time that is improved (0.0 to 1.0), and `factor` says how many times faster it becomes. Save the program as `ex2.c`. It should print:

```
82% of the time,  2 times faster: 1.69
82% of the time, 10 times faster: 3.82
14% of the time, 10 times faster: 1.14
50% of the time,  2 times faster: 1.33
at most for 82%: 5.56
```

The last line answers: what if the part took no time at all? Complete `limit` for it.

```c file=ex2-starter.c starter
#include <stdio.h>

static double speedup(double share, double factor)
{
    /* your code here */
    return share * factor;
}

static double limit(double share)
{
    /* your code here */
    return share;
}

int main(void)
{
    static const struct {
        double share;
        double factor;
    } cases[] = {{0.82, 2.0}, {0.82, 10.0}, {0.14, 10.0}, {0.5, 2.0}};

    for (int i = 0; i < 4; i++) {
        printf("%2.0f%% of the time, %2.0f times faster: %.2f\n", cases[i].share * 100.0,
               cases[i].factor, speedup(cases[i].share, cases[i].factor));
    }
    printf("at most for 82%%: %.2f\n", limit(0.82));
    return 0;
}
```

::: hint
Take 1.0 as the old time. The new time is what stays, plus the improved part divided by the factor.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

static double speedup(double share, double factor)
{
    double new_time = (1.0 - share) + share / factor;

    return 1.0 / new_time;
}

static double limit(double share)
{
    return 1.0 / (1.0 - share);
}

int main(void)
{
    static const struct {
        double share;
        double factor;
    } cases[] = {{0.82, 2.0}, {0.82, 10.0}, {0.14, 10.0}, {0.5, 2.0}};

    for (int i = 0; i < 4; i++) {
        printf("%2.0f%% of the time, %2.0f times faster: %.2f\n", cases[i].share * 100.0,
               cases[i].factor, speedup(cases[i].share, cases[i].factor));
    }
    printf("at most for 82%%: %.2f\n", limit(0.82));
    return 0;
}
```

```output for=ex2.c
82% of the time,  2 times faster: 1.69
82% of the time, 10 times faster: 3.82
14% of the time, 10 times faster: 1.14
50% of the time,  2 times faster: 1.33
at most for 82%: 5.56
```
:::
:::

::: exercise 3 Faster, but wrong
A colleague has made `is_prime` faster. It needs far fewer steps, but the number of primes is wrong. It should find as many as the slow one. Repair `fast_is_prime`, without testing more divisors than necessary. Save the program as `ex3.c`. It should print:

```
slow: 1229 primes, 5775222 steps
fast: 1229 primes, 55958 steps
```

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>

static long steps;

static bool slow_is_prime(int n)
{
    if (n < 2) {
        return false;
    }
    for (int d = 2; d < n; d++) {
        steps++;
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

/* Even numbers at once, then only odd divisors up to the root. */
static bool fast_is_prime(int n)
{
    if (n % 2 == 0) {
        return false;
    }
    for (int d = 3; d * d < n; d += 2) {
        steps++;
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

static void count(const char *name, bool (*is_prime)(int))
{
    int primes = 0;

    steps = 0;
    for (int n = 0; n < 10000; n++) {
        if (is_prime(n)) {
            primes++;
        }
    }
    printf("%s: %d primes, %ld steps\n", name, primes, steps);
}

int main(void)
{
    count("slow", slow_is_prime);
    count("fast", fast_is_prime);
    return 0;
}
```

::: hint
Compare both functions for small numbers: 0, 1, 2, 3, 9, 25. Where do they differ?
:::

::: hint
There are three mistakes: 1 is not a prime, 2 is one, and 9 = 3 × 3 is not.
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stdio.h>

static long steps;

static bool slow_is_prime(int n)
{
    if (n < 2) {
        return false;
    }
    for (int d = 2; d < n; d++) {
        steps++;
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

/* Even numbers at once, then only odd divisors up to the root. */
static bool fast_is_prime(int n)
{
    if (n < 2) {
        return false;
    }
    if (n % 2 == 0) {
        return n == 2;
    }
    for (int d = 3; d * d <= n; d += 2) {
        steps++;
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

static void count(const char *name, bool (*is_prime)(int))
{
    int primes = 0;

    steps = 0;
    for (int n = 0; n < 10000; n++) {
        if (is_prime(n)) {
            primes++;
        }
    }
    printf("%s: %d primes, %ld steps\n", name, primes, steps);
}

int main(void)
{
    count("slow", slow_is_prime);
    count("fast", fast_is_prime);
    return 0;
}
```

```output for=ex3.c
slow: 1229 primes, 5775222 steps
fast: 1229 primes, 55958 steps
```

The slow version was worth its weight in gold here: without it, nobody would have known that 1229 is right.
:::
:::

::: exercise 4 From an empty file
Write a small profiler for your own programs, `ex4.c`. In it, parts of a program have names, and it adds up how much time was spent in each part. The time is played, so that the output is always the same: `static long now;`, and the "work" is a function `work(long ticks)` that only adds to `now`.

- `profile_enter("name")` starts a part, and `profile_leave()` ends the last one that was started. Parts can be inside each other, up to 8 deep. If the same name comes again, its time is added to the old one.
- The time counts only for the *innermost* part that is open.
- `profile_print()` prints all parts, the most expensive first (with equal times, the one that was entered first), with the time, and the percentage of the sum of all times. There are at most 10 different names.

`main` runs this: enter `read`, work 10, leave. Then three times: enter `calculate`, work 5, enter `root`, work 20, leave, work 5, leave. Then enter `print`, work 10, leave. The output:

```
root           60  54%
calculate      30  27%
read           10   9%
print          10   9%
```

The format is `"%-10s%7ld%4ld%%\n"`. The percentages are whole numbers, and are cut off.

::: hint
Remember `last`, the moment of the last change. With each `enter` and `leave`, the time since `last` belongs to the place that was open until now.
:::

::: hint
A stack of indexes says which place is open. For the output, sort a copy, or look for the largest that has not been printed yet, again and again.
:::

::: solution
```c file=ex4.c flags="-Wconversion -Wshadow"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_PLACES 10
#define MAX_DEPTH   8

struct place {
    const char *name;
    long time;
    bool is_printed;
};

static struct place places[MAX_PLACES];
static int place_count;
static int open[MAX_DEPTH];     /* indexes in places */
static int depth;
static long last;               /* the last change */
static long now;                /* the played time */

static void work(long ticks)
{
    now += ticks;
}

/* The time since the last change belongs to the innermost open place. */
static void account(void)
{
    if (depth > 0) {
        places[open[depth - 1]].time += now - last;
    }
    last = now;
}

static int find_or_add(const char *name)
{
    for (int i = 0; i < place_count; i++) {
        if (strcmp(places[i].name, name) == 0) {
            return i;
        }
    }
    assert(place_count < MAX_PLACES);
    places[place_count] = (struct place){.name = name};
    place_count++;
    return place_count - 1;
}

static void profile_enter(const char *name)
{
    assert(depth < MAX_DEPTH);
    account();
    open[depth] = find_or_add(name);
    depth++;
}

static void profile_leave(void)
{
    assert(depth > 0);
    account();
    depth--;
}

static void profile_print(void)
{
    long total = 0;

    for (int i = 0; i < place_count; i++) {
        total += places[i].time;
        places[i].is_printed = false;
    }
    for (int line = 0; line < place_count; line++) {
        struct place *best = NULL;

        for (int i = 0; i < place_count; i++) {
            if (!places[i].is_printed && (best == NULL || places[i].time > best->time)) {
                best = &places[i];
            }
        }
        best->is_printed = true;
        printf("%-10s%7ld%4ld%%\n", best->name, best->time,
               total > 0 ? best->time * 100 / total : 0);
    }
}

int main(void)
{
    profile_enter("read");
    work(10);
    profile_leave();
    for (int i = 0; i < 3; i++) {
        profile_enter("calculate");
        work(5);
        profile_enter("root");
        work(20);
        profile_leave();
        work(5);
        profile_leave();
    }
    profile_enter("print");
    work(10);
    profile_leave();
    profile_print();
    return 0;
}
```

```output for=ex4.c
root           60  54%
calculate      30  27%
read           10   9%
print          10   9%
```

If you replace `now` by a real clock or by the cycle counter of a chip, you can really use it.
:::
:::

::: challenge 5 Remember what was calculated
How many ways are there to climb a staircase with `n` steps, if you can take 1, 2 or 3 steps at a time? For n > 3, the answer is ways(n - 1) + ways(n - 2) + ways(n - 3). For 1, 2 and 3 steps, there are 1, 2 and 4 ways.

1. Write `slow_ways` with recursion, directly from this rule.
2. Write `fast_ways`, also with recursion, which stores each result in a table and uses it if it is already there.
3. Count the calls of each. Print the result, the calls of the slow one, and after "now" the calls of the fast one, for 5, 20 and 30 steps. Then calculate only with the fast one for 60 steps. Save the program as `ex5.c`:

```
 5: 13 ways, 7 calls, now 7
20: 121415 ways, 69748 calls, now 52
30: 53798080 ways, 30905041 calls, now 82
60: 4680045560037375 ways, now 172 calls
```

(The numbers of calls depend on how you write it. Count at the beginning of each function, and let 1, 2 and 3 return at once, without the table.)

::: hint
The table stands outside of the functions: `static long long known[MAX_STEPS + 1];`. 0 means "not known yet".
:::

::: hint
Empty the table before each measurement, with `memset`. Otherwise, the second run finds everything already there.
:::

::: solution
```c file=ex5.c flags="-Wconversion -Wshadow"
#include <stdio.h>
#include <string.h>

#define MAX_STEPS 60

static long calls;
static long long known[MAX_STEPS + 1];      /* 0: not known yet */

static long long slow_ways(int n)
{
    calls++;
    if (n <= 2) {
        return n;
    }
    if (n == 3) {
        return 4;
    }
    return slow_ways(n - 1) + slow_ways(n - 2) + slow_ways(n - 3);
}

static long long fast_ways(int n)
{
    calls++;
    if (n <= 2) {
        return n;
    }
    if (n == 3) {
        return 4;
    }
    if (known[n] == 0) {
        known[n] = fast_ways(n - 1) + fast_ways(n - 2) + fast_ways(n - 3);
    }
    return known[n];
}

int main(void)
{
    const int steps[] = {5, 20, 30};

    for (int i = 0; i < 3; i++) {
        calls = 0;

        long long ways = slow_ways(steps[i]);
        long slow_calls = calls;

        calls = 0;
        memset(known, 0, sizeof known);
        if (fast_ways(steps[i]) != ways) {
            printf("DIFFERENT\n");
            return 1;
        }
        printf("%2d: %lld ways, %ld calls, now %ld\n", steps[i], ways, slow_calls, calls);
    }
    calls = 0;
    memset(known, 0, sizeof known);

    long long ways = fast_ways(60);

    printf("60: %lld ways, now %ld calls\n", ways, calls);
    return 0;
}
```

```output for=ex5.c
 5: 13 ways, 7 calls, now 7
20: 121415 ways, 69748 calls, now 52
30: 53798080 ways, 30905041 calls, now 82
60: 4680045560037375 ways, now 172 calls
```

For 60 steps, the slow version would need nearly 3 thousand million million calls. At a thousand million calls per second, this takes about a month. The fast one needs 172. This way of remembering results is called *memoisation*. It is step 2 of the ladder: do not do the same thing twice.
:::
:::

## Quiz [Core]

```quiz
Q: Your program is too slow. What do you do first?
- [ ] Rewrite the inner loop in assembly :: Perhaps it takes one percent of the time.
- [x] Measure where the time goes :: Yes. Your guess is probably wrong, like that of everybody else.
- [ ] Switch on `-O3` :: This is quickly tried, but it did not find the walk to the end of the text.
why: In `station.c`, the harmless function took more than 80 percent.

Q: Why does one take the smallest of many times, and not the average?
- [x] Disturbances by other programs only ever make it slower :: Yes. The smallest one is closest to the truth.
- [ ] Because it looks better in the report :: It should be true, and not look good.
- [ ] The average cannot be calculated :: It can, but it contains all disturbances.
why: For a control loop, on the other hand, the largest one is the interesting one.

Q: Which improvement should you try first at the expensive place?
- [ ] Replace divisions by shifts :: This is the lowest step of the ladder.
- [ ] A larger cache :: You cannot program one.
- [x] Ask whether the work is necessary at all, or so often :: Yes. What you do not do costs nothing.
why: From top to bottom: not at all, less often, better way, memory, compiler, tricks.

Q: A loop with a hundred million rounds needs 0 ms. What has happened?
- [ ] The computer is very fast :: At 5 thousand million instructions per second, this would still be 20 ms.
- [x] The compiler has removed it, because nobody uses the result :: Yes.
- [ ] `clock` is broken :: It is right: nothing was done.
why: If the time does not grow with the work, you are measuring something else.

Q: What can callgrind *not* tell you?
- [ ] Which function carries out the most instructions :: This is exactly what it shows.
- [ ] Which line is expensive :: With `-g`, it shows this, too.
- [x] How many milliseconds the program really takes on your processor :: Yes. It counts instructions. Not all of them take the same time.
why: For real time, use a stopwatch or `perf`.
```

## Summary [Core]

::: summary
- Measure first. Set a goal in numbers, change one thing, check the result, measure again, and stop when it is enough.
- Measure the program that you deliver, with `-O2`, many times, and take the smallest value.
- A profiler shows the expensive place. It is mostly not where you think.
- Amdahl: what you do not improve sets the limit.
- The ladder: not at all, less often, a better way, memory in order, the compiler, and only then tricks.
- On the chip: count cycles, watch a pin, take samples. Memory and energy count, too.
- Keep the slow version in the test.

| To do this | Write this |
|---|---|
| time of the whole program | `time ./program` |
| instructions per function | `valgrind --tool=callgrind ./program` |
| show the result | `callgrind_annotate callgrind.out.*` |
| samples in real time | `perf record -g ./program`, then `perf report` |
| cycles on a Cortex-M | SysTick, or `DWT->CYCCNT` |
| keep a result alive | a `volatile` variable |
:::

You can now improve your own program. But in most jobs, you will not begin with your own one. On the first day, somebody shows you 200,000 lines that others have written. The next chapter is about how to find your way in them.
