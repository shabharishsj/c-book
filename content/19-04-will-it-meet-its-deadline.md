# Will it meet its deadline?

A device has two tasks. `motor` is due every 50 milliseconds and needs 25. `camera` is due every 100 milliseconds and needs 40. Each one must be finished before it is due again.

The camera is what the customer has paid for. So the developer gives it the higher priority. This is what the processor does in the first 100 milliseconds:

```timeline alt="With the camera first: the camera runs from 0 to 40, the motor from 40 to 65. But the motor was due again at 50, so it is 15 milliseconds late."
unit: ms
camera (more important) | 0-40 works
motor | 40-65 late, 65-90 works
```

The motor should be finished at 50, but it is only finished at 65. Its deadline is missed in the very first round. (Directly afterwards, from 65 to 90, it does its second job, which was already due at 50.)

Now the developer exchanges the two priorities. Nothing else is changed: the same processor, the same work.

```timeline alt="With the motor first: the motor runs from 0 to 25, the camera from 25 to 50, the motor again from 50 to 75, and the camera finishes from 75 to 90."
unit: ms
motor (more important) | 0-25 works, 50-75 works
camera | 25-50 works, 75-90 works
```

The motor is finished at 25 and at 75, the camera at 90. Everything is in time. So whether a device works can depend on a single number, and the "more important" task was the wrong one to prefer.

How does one find the right order? And how can one be sure *before* the device is built that no deadline will ever be missed, not only in the first 100 milliseconds? Both can be calculated, and the calculation is short.

::: goals
- Calculate the load of a set of tasks, and say what it tells you and what not
- Choose priorities with a simple rule
- Calculate the worst response time of each task
- Say what a worst-case execution time is, and why one cannot simply measure it
- Include locks and interrupts in the calculation
:::

## The load [Core]

Each task needs a certain part of the processor's time. `motor` needs 25 of every 50 milliseconds, so 50 percent. `camera` needs 40 of 100, so 40 percent. Together, these are 90 percent. This number is called the **load** (or *utilisation*):

**load = work / period, added up for all tasks**

What does it tell you?

- **Above 100 percent**, it is impossible. There is more work than time, and no order of the priorities helps.
- **Below 100 percent**, it *can* work. But you have just seen a device with 90 percent that failed, and it worked after two numbers had been exchanged.

So the load alone is only a first check. It answers "is there enough time?", but not "is the time there when it is needed?".

## The shorter period wins [Core]

Look at the two timelines again. Why is it better to prefer the motor? It comes more often, so it has less time in which it can wait. The camera has 100 milliseconds and can easily be interrupted for 25. The motor has only 50, and cannot wait for 40.

This is the whole rule:

**The shorter the period of a task, the higher its priority.**

It is called **rate monotonic** ("in the order of the rate", so of how often something happens). It does not ask which task is *important* to people. This is what surprises most beginners. The priority is not a medal. It is a tool that makes sure that *all* are in time.

One can even prove that this rule is the best one. If any fixed order of priorities at all keeps all deadlines, then the order by period does it, too. (This holds under some conditions: each deadline is as long as the period, the tasks do not wait for each other, and the priorities do not change.)

If a deadline is shorter than the period, as with our valve (every 10 ms, but finished within 5), one takes the deadline instead: **the shorter the deadline, the higher the priority**. This is called *deadline monotonic*.

::: mental-model Three appointments and one car
You have one car, and three people have to be driven regularly: one every ten minutes for one minute, one every hour for five minutes, one every day for two hours. If you are on the long trip and the first person calls, you make a short stop for them. The long trip becomes a little longer, and nobody minds. The other way round, the first person would wait for two hours.

You do not prefer the first person because they are more important, but because they can wait the least.

**Where this breaks down:** changing passengers takes time with a real car. In our calculation, it takes nothing at first. We will add it at the end.
:::

::: fun-fact 69 percent
In 1973, C. L. Liu and James Layland asked how much load is *always* safe if one follows this rule, whatever the numbers are. They found a formula for it: with *n* tasks, the limit is *n* × (2^(1/*n*) − 1). For one task, it is 100 percent. For two tasks, it is about 83 percent, for three 78, and with more and more tasks, it goes down to 69.3 percent.

So with a load of up to 69 percent and priorities by period, you need no further calculation. All deadlines are kept, always. (Again under the conditions from above.)

The article has about 15 pages, and became one of the most quoted ones about real-time systems. It was theory when it was written. Today, many engineers use the 69 percent as a rule of thumb, often without knowing where the number comes from.
:::

This program prints the table of Liu and Layland. `pow(2.0, 1.0 / n)` is the *n*-th root of 2. (For very many tasks, the formula comes nearer and nearer to the natural logarithm of 2, `log(2.0)`.)

```c file=bound.c std=gnu17 flags="-lm"
#include <math.h>
#include <stdio.h>

int main(void)
{
    for (int n = 1; n <= 5; n++) {
        printf("%d tasks: %5.1f%%\n", n, 100 * n * (pow(2.0, 1.0 / n) - 1));
    }
    printf("very many: %.1f%%\n", 100 * log(2.0));
    return 0;
}
```

```output for=bound.c
1 tasks: 100.0%
2 tasks:  82.8%
3 tasks:  78.0%
4 tasks:  75.7%
5 tasks:  74.3%
very many: 69.3%
```

If the load is between this limit and 100 percent, the table says nothing. Our motor and camera have 90 percent, more than 82.8, and it works all the same. For such cases, there is an exact method.

## The worst response time, calculated [Core]

When does a task have to wait the longest? When it becomes due at the same moment as all more important ones. All of them run first, and while our task is working, they interrupt it again and again.

So we calculate the response time *R* of a task for this worst moment. It consists of its own work, plus all interruptions during this time. A more important task with a period of 10 comes once in the first 10 milliseconds, twice in 20, three times in 30. In a time *R*, it comes *R* / 10 times, *rounded up*.

**R = own work + for each more important task: (R / its period, rounded up) × its work**

There is a problem: *R* is on both sides. To know how often we are interrupted, we must know how long we need. And to know how long we need, we must know how often we are interrupted. The way out is to begin with a guess that is certainly too small, and to correct it until nothing changes any more.

Let us do it for the display from the last chapters. It needs 30 milliseconds. More important are the valve (every 10 ms, 1 ms) and the buttons (every 50 ms, 2 ms):

| Round | Guess for R | Valve comes | Buttons come | New R |
|---|---|---|---|---|
| 1 | 30 | 30 / 10 = 3 times | 30 / 50, rounded up: once | 30 + 3 × 1 + 1 × 2 = 35 |
| 2 | 35 | 35 / 10, rounded up: 4 times | once | 30 + 4 × 1 + 1 × 2 = 36 |
| 3 | 36 | 4 times | once | 30 + 4 + 2 = 36 |

In the third round, nothing changes. So the display needs at most 36 milliseconds. This is exactly what the simulation in [What real time means](19-01-what-real-time-means.md) has shown. But the simulation has only shown one run. This number is valid for *all* runs.

In C, it is a function with two loops:

```c file=response.c std=gnu17
#include <stdio.h>

struct task {
    const char *name;
    int period;                         /* all times in ms */
    int work;                           /* in the worst case */
    int deadline;
};

/* The worst response time of tasks[i]. The more important tasks stand before
   it. Returns -1 if the deadline is missed. */
static int response_of(const struct task tasks[], int i)
{
    int r = tasks[i].work;

    for (;;) {
        int next = tasks[i].work;

        for (int k = 0; k < i; k++) {
            int times = (r + tasks[k].period - 1) / tasks[k].period;    /* rounded up */

            next += times * tasks[k].work;
        }
        if (next > tasks[i].deadline) {
            return -1;
        }
        if (next == r) {
            return r;                   /* nothing has changed */
        }
        r = next;
    }
}

static void check(const char *title, const struct task tasks[], int count)
{
    double load = 0;

    printf("%s\n", title);
    for (int i = 0; i < count; i++) {
        int r = response_of(tasks, i);

        load += (double)tasks[i].work / tasks[i].period;
        if (r < 0) {
            printf("  %s: LATE\n", tasks[i].name);
        } else {
            printf("  %s: %d of %d ms\n", tasks[i].name, r, tasks[i].deadline);
        }
    }
    printf("  load %.0f%%\n", 100 * load);
}

int main(void)
{
    const struct task device[] = {
        {"valve", 10, 1, 5}, {"buttons", 50, 2, 50}, {"display", 200, 30, 200}
    };
    const struct task wrong[] = {{"camera", 100, 40, 100}, {"motor", 50, 25, 50}};
    const struct task right[] = {{"motor", 50, 25, 50}, {"camera", 100, 40, 100}};

    check("valve, buttons, display", device, 3);
    check("camera first", wrong, 2);
    check("motor first", right, 2);
    return 0;
}
```

```output for=response.c
valve, buttons, display
  valve: 1 of 5 ms
  buttons: 3 of 50 ms
  display: 36 of 200 ms
  load 29%
camera first
  camera: 40 of 100 ms
  motor: LATE
  load 90%
motor first
  motor: 25 of 50 ms
  camera: 90 of 100 ms
  load 90%
```

`(r + period - 1) / period` is a division that rounds up, with whole numbers only. For 30 and 10, it is 39 / 10 = 3. For 31, it is 40 / 10 = 4. "LATE" has no number, because the function gives up as soon as the deadline is exceeded. The function ends for certain: `next` can only grow, and as soon as it is larger than the deadline, we stop.

For the camera, the result is 90, as in the second timeline. It has 10 milliseconds left. So you see not only *whether* it works, but also how much reserve there is.

## How long is the work? [Core]

All of this depends on one number: how long does a task work *in the worst case*? This is called the **worst-case execution time**, or **WCET**. It is meant without interruptions, only the work itself.

It sounds easy. One measures it. But look at this function. It sorts eight values, and counts how many times it has to move one. More moves mean more time, so we use the number of moves in place of a clock:

```c file=wcet.c std=gnu17
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { N = 8, RUNS = 1000 };

/* Insertion sort. Returns the number of moves. */
static int sort(int a[])
{
    int moves = 0;

    for (int i = 1; i < N; i++) {
        int value = a[i];
        int k = i;

        while (k > 0 && a[k - 1] > value) {
            a[k] = a[k - 1];
            k--;
            moves++;
        }
        a[k] = value;
    }
    return moves;
}

int main(void)
{
    const int reversed[N] = {8, 7, 6, 5, 4, 3, 2, 1};
    int a[N];
    int most = 0;
    long total = 0;

    srand(1);
    for (int run = 0; run < RUNS; run++) {
        for (int i = 0; i < N; i++) {
            a[i] = rand() % 1000;
        }

        int moves = sort(a);

        total += moves;
        most = moves > most ? moves : most;
    }
    printf("%d random tests: %.0f moves on average, at most %d\n", RUNS, (double)total / RUNS, most);
    memcpy(a, reversed, sizeof a);
    printf("in reverse order: %d moves\n", sort(a));
    return 0;
}
```

```output for=wcet.c
1000 random tests: 14 moves on average, at most 25
in reverse order: 28 moves
```

A thousand tests, and the worst case was not among them. This is not bad luck. Eight different values can stand in 8 × 7 × 6 × 5 × 4 × 3 × 2 × 1 = 40,320 orders, and only one of them is the worst. The real sensor may deliver just this one some day, for example when the temperature falls steadily.

So a measurement gives you a *lower* limit: the worst case is at least so long. To come near the real worst case, you have three tools:

1. **Think about the worst input.** Read the function, and ask for each loop: how many times at most? For each `if`: which way takes longer? Then build this input, and measure *it*.
2. **Write code whose time hardly varies.** Then a measured value is already close to the worst one. No loop without a fixed upper limit. No waiting without a time limit. No `malloc`, because its time depends on how full the heap is. Sometimes, a simpler method that always takes the same time is better than one that is usually faster.
3. **Add a reserve.** If the largest measured time is 0.8 ms, calculate with 1.0 or 1.2 ms. How much is enough depends on how dangerous a miss would be.

On a Cortex-M3 without a cache, an instruction takes nearly always the same time, so this works well. On fast processors with caches, the same function can take ten times longer if its data are not in the cache. There, a good estimate is really difficult. In aircraft and cars, special programs calculate a safe limit from the machine code and a model of the processor.

::: tip Measure it during the whole life of the device
Note the longest time of each task in the running device: read a timer before and after the work, and keep the largest value, as with `deadline_done`. If it comes near the number with which you have calculated, you learn it before the customer does. But remember that interruptions by other tasks are included in such a measurement.
:::

## Locks and interrupts belong to it [Core]

The calculation has assumed that a task has to wait only for more important ones. In a real device, there are two more things.

**Interrupt handlers.** They interrupt every task, even the most important one. So each handler is like a further task at the very top of the list. Its period is the smallest distance between two of its events, and its work is the running time of the handler.

The tick of the RTOS is such a handler, too. It comes every millisecond. Suppose it needs 0.02 milliseconds, together with a change of the task. (This is only an assumption, to show the calculation.) For the display, it is added in the formula like a fourth task. It comes 36 or 37 times during the work, so 37 × 0.02 = 0.74 milliseconds. The result is 36.74 in place of 36. On the chip, we measured 37, in whole milliseconds. This fits.

**Locks.** A less important task can hold up a more important one, too: when it locks the interrupts for a moment. In the next chapters, you will meet locks between tasks that have the same effect. This waiting for a *less* important task is called **blocking**.

How often can this happen to our task while it does one job? Only once. If the less important task is just inside a lock when our task becomes due, our task waits until the lock ends. But from then on, the less important task does not run any more until we are finished, so it cannot begin another lock. So one simply adds the *longest* lock of all less important tasks, once:

**R = own work + longest lock + interruptions by all more important tasks**

An example: the display transfers a picture in 3 milliseconds, and nobody may interrupt this. Then for the valve: 1 + 3 = 4 milliseconds. Its deadline is 5, so this is still all right. If the transfer takes 5 milliseconds, the valve needs 6 and is late, although the load has not changed at all.

For the buttons, there are interruptions as well. The guess now begins with own work + lock: 2 + 3 = 5. In 5 milliseconds, the valve comes once, so the next value is 2 + 3 + 1 = 6. In 6 milliseconds, it still comes only once. So R = 6.

```flow alt="The way to a safe device: list all tasks with period, worst work and deadline. Is the load above 100 percent? Then reduce the work. Otherwise, give priorities by deadline and calculate R for each task. Is each R at most its deadline? If yes, it is good, if no, shorten work or locks."
List period, worst work, deadline -> Is the load above 100%?
Is the load above 100%? -yes-> Reduce the work [bad]
Is the load above 100%? -no-> Order the priorities by deadline
Order the priorities by deadline -> Is each R at most its deadline?
Is each R at most its deadline? -yes-> All deadlines are kept [good]
Is each R at most its deadline? -no-> Shorten work or locks, then again
```

::: in-firmware A table in the documentation
Many projects have such a table, and it is one of the most useful pages:

| Task | Period | Worst work | Deadline | Priority | R |
|---|---|---|---|---|---|
| valve | 10 ms | 1 ms | 5 ms | 3 | 1 ms |
| buttons | 50 ms | 2 ms | 50 ms | 2 | 3 ms |
| display | 200 ms | 30 ms | 200 ms | 1 | 36 ms |

If somebody wants to add a new task, a line is added, and `response.c` calculates again. Then one sees *before* writing the task whether there is room for it.
:::

## Common mistakes [Core]

::: mistake Priority as importance
**What you see:** a device has a load of only 50 percent, and one task is late now and then.

**Why:** the priorities were given by feeling. "The alarm is the most important thing, so it gets the highest priority." But the alarm task writes a long text to a memory card and needs 80 milliseconds for it. During this time, another task that has to control a motor every 20 milliseconds does not run.

**How to avoid it:** order by deadline. If a really important task is long, divide it into a short urgent part (switch on the siren) and a long part that can wait (write the log). Then each part has a deadline of its own, and gets a fitting priority.
:::

::: mistake Calculated with the measured average
**What you see:** the table says that everything fits. The device misses deadlines now and then.

**Why:** in the column "worst work", there are average values from the laboratory. There, the sensor delivered calm values, and the radio had good reception. With bad reception, the radio driver tries everything three times.

**How to avoid it:** write behind each number where it comes from: measured with which input, or calculated how. A number without an origin is a guess.
:::

More mistakes, in one line each:

- Tasks with equal priorities are calculated as if the other one did not exist. They take turns, so each one also counts as an interruption for the other.
- The time for sending over a slow connection such as I2C is not counted, although the task waits for it in a loop.

::: wondering
**Why is the worst moment the one at which all are due together?** Because then, all more important tasks run before ours, and come again as early as possible. If one of them had been due a little earlier, a part of its work would already be done. Liu and Layland have proved this.

**What if a task is not periodic, such as one that reacts to a button?** Take the smallest distance between two events as its period. For a button with 20 ms of debouncing, this is 20 ms. The calculation is then on the safe side.

**Can I use this without an RTOS?** Yes. With interrupts of different priorities, it is the same calculation, only that the NVIC is the scheduler. In [Fast and safe handlers](18-02-fast-and-safe-handlers.md), we counted each handler only once. Now you know how to do it exactly.
:::

## Earliest deadline first [Deeper]

With fixed priorities, one cannot always use 100 percent of the processor. There is another way: the scheduler always runs the task whose deadline is the *nearest at this moment*. So the priorities change all the time. This is called **earliest deadline first**, or EDF. Liu and Layland showed in the same article that with it, every load up to 100 percent works (if the deadlines are as long as the periods).

Why does not everybody use it, then? If there is too much work for a moment, EDF behaves badly: nobody can say beforehand *which* task will be late, and often one after the other misses its deadline. With fixed priorities, the tasks with the lowest priorities are late first, and the ones at the top still work. For many devices, this is worth more than the last 20 percent of the time. FreeRTOS has only fixed priorities. Zephyr can do EDF as an additional rule among tasks of equal priority, and Linux offers it under the name `SCHED_DEADLINE`.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/19-04/`.

::: exercise 1 How much load?
What does this program print?

```c file=ex1.c std=gnu17
#include <stdio.h>

struct task {
    const char *name;
    int period;
    int work;
};

int main(void)
{
    const struct task tasks[] = {{"audio", 5, 2}, {"radio", 20, 5}, {"log", 100, 10}};
    int percent = 0;

    for (int i = 0; i < 3; i++) {
        percent += 100 * tasks[i].work / tasks[i].period;
        printf("with %s: %d%%\n", tasks[i].name, percent);
    }
    return 0;
}
```

The order is already by period, and each deadline is as long as the period. Is a further calculation needed, or is the table of Liu and Layland enough? And how large may the work of `log` be at most, in whole milliseconds, so that the table is still enough?

::: hint
For three tasks, the exact limit is 77.98 percent. The table shows it rounded to 78.0.
:::

::: solution
```output for=ex1.c
with audio: 40%
with radio: 65%
with log: 75%
```

75 percent is less than 77.98, so all deadlines are kept, without any further calculation. The other two need 65 percent, so 12.98 are left for `log`: at most 12 whole milliseconds. With 13, it would be 78 percent, a tiny bit too much for the table. (It may still work, but then you have to calculate the response times.)
:::
:::

::: exercise 2 How often does it come?
Complete `interruptions`. It returns how often a task with the period `period` becomes due in a time of `time` milliseconds, if it is due for the first time at the very beginning. This is `time / period`, rounded up. For the time 0, it is 0.

```c file=ex2-start.c std=gnu17 starter
#include <stdio.h>

static int interruptions(int time, int period)
{
    /* TODO */
    (void)period;
    return time;
}

int main(void)
{
    const int times[] = {0, 1, 9, 10, 11, 30, 31};

    for (int i = 0; i < 7; i++) {
        printf("in %d ms: %d times\n", times[i], interruptions(times[i], 10));
    }
    return 0;
}
```

::: hint
At 9 and at 10, it is once. At 11, it is twice, because the task becomes due again at 10.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdio.h>

static int interruptions(int time, int period)
{
    return (time + period - 1) / period;
}

int main(void)
{
    const int times[] = {0, 1, 9, 10, 11, 30, 31};

    for (int i = 0; i < 7; i++) {
        printf("in %d ms: %d times\n", times[i], interruptions(times[i], 10));
    }
    return 0;
}
```

```output for=ex2.c
in 0 ms: 0 times
in 1 ms: 1 times
in 9 ms: 1 times
in 10 ms: 1 times
in 11 ms: 2 times
in 30 ms: 3 times
in 31 ms: 4 times
```

Why only once with exactly 10? If our task is finished at 10, the next interruption comes too late to disturb it.
:::
:::

::: exercise 3 The wrong order
This program should give the highest priority to the task with the shortest *deadline*. For equal deadlines, the order of the names decides. But at present, the program does the opposite: the task that has the most time gets the highest priority. Correct the comparison function.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct task {
    char name[12];
    int period;
    int deadline;
};

static int compare(const void *a, const void *b)
{
    const struct task *x = a;
    const struct task *y = b;

    return y->period - x->period;
}

int main(void)
{
    struct task tasks[] = {
        {"display", 200, 200}, {"valve", 10, 5}, {"radio", 50, 50}, {"alarm", 1000, 3},
        {"buttons", 50, 50}
    };

    qsort(tasks, 5, sizeof tasks[0], compare);
    for (int i = 0; i < 5; i++) {
        printf("priority %d: %s (%d ms)\n", 5 - i, tasks[i].name, tasks[i].deadline);
    }
    return 0;
}
```

::: hint
`qsort` puts `x` first if the result is negative. For equal deadlines, return the result of `strcmp`.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct task {
    char name[12];
    int period;
    int deadline;
};

static int compare(const void *a, const void *b)
{
    const struct task *x = a;
    const struct task *y = b;

    if (x->deadline != y->deadline) {
        return x->deadline < y->deadline ? -1 : 1;
    }
    return strcmp(x->name, y->name);
}

int main(void)
{
    struct task tasks[] = {
        {"display", 200, 200}, {"valve", 10, 5}, {"radio", 50, 50}, {"alarm", 1000, 3},
        {"buttons", 50, 50}
    };

    qsort(tasks, 5, sizeof tasks[0], compare);
    for (int i = 0; i < 5; i++) {
        printf("priority %d: %s (%d ms)\n", 5 - i, tasks[i].name, tasks[i].deadline);
    }
    return 0;
}
```

```output for=ex3.c
priority 5: alarm (3 ms)
priority 4: valve (5 ms)
priority 3: buttons (50 ms)
priority 2: radio (50 ms)
priority 1: display (200 ms)
```

`alarm` comes only once per second at most, but then it must be finished within 3 milliseconds. So it comes first. By the period, it would have been last.
:::
:::

::: exercise 4 The table as a program
Write `ex4.c`. It reads one task per line from standard input, the most important one first: `NAME PERIOD WORK DEADLINE`. The command line may contain one number: the longest lock in milliseconds. To keep it simple, it is added for every task, also for the least important one. Without it, the lock is 0. For `./ex4 3` and the lines

```text
valve 10 1 5
buttons 50 2 50
display 200 30 200
```

it prints

```text
valve: 4 of 5 ok
buttons: 6 of 50 ok
display: 39 of 200 ok
load 29%
```

Calculate each response time as in this chapter, with the lock added to the own work. If the response time is larger than the deadline, print `NAME: LATE`. The load is rounded to the nearest whole number. The exit status is 0 if all are in time, otherwise 1.

NAME has at most 15 characters. PERIOD is from 1 to 1,000,000, WORK and DEADLINE from 1 to PERIOD, and the lock from 0 to 1,000,000. There are at most 30 tasks. A wrong line, or too many: `line N: wrong` on stderr and exit status 2. Wrong use: `Usage: ex4 [LOCK]` on stderr and 2. Without any task, print only `load 0%`.

::: hint
Take `response_of` from this chapter. Both `r` at the beginning and `next` in each round begin with `work + lock`.
:::

::: hint
Numbers can become large: 30 tasks with up to 1,000,000. Stop as soon as `next` is larger than the deadline, and use `long`.
:::

::: solution
```c file=ex4.c std=gnu17 args="3" input="valve 10 1 5\nbuttons 50 2 50\ndisplay 200 30 200\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 30, LARGEST = 1000000 };

struct task {
    char name[17];
    long period;
    long work;
    long deadline;
};

static bool in_range(long n, long most)
{
    return n >= 1 && n <= most;
}

static bool parse(const char *line, struct task *t)
{
    char rest[2] = "";

    return sscanf(line, "%16s %ld %ld %ld %1s", t->name, &t->period, &t->work, &t->deadline, rest) == 4
           && t->name[15] == '\0' && in_range(t->period, LARGEST) && in_range(t->work, t->period)
           && in_range(t->deadline, t->period);
}

/* -1 if the deadline is missed. */
static long response_of(const struct task tasks[], int i, long lock)
{
    long r = tasks[i].work + lock;

    for (;;) {
        long next = tasks[i].work + lock;

        for (int k = 0; k < i; k++) {
            next += (r + tasks[k].period - 1) / tasks[k].period * tasks[k].work;
        }
        if (next > tasks[i].deadline) {
            return -1;
        }
        if (next == r) {
            return r;
        }
        r = next;
    }
}

int main(int argc, char *argv[])
{
    struct task tasks[MOST] = {0};
    char line[200];
    char *end = NULL;
    long lock = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int count = 0;
    bool ok = true;
    double load = 0;

    if (argc > 2 || (argc == 2 && (end == argv[1] || *end != '\0' || lock < 0 || lock > LARGEST))) {
        fprintf(stderr, "Usage: ex4 [LOCK]\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &tasks[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    for (int i = 0; i < count; i++) {
        long r = response_of(tasks, i, lock);

        load += (double)tasks[i].work / (double)tasks[i].period;
        if (r < 0) {
            printf("%s: LATE\n", tasks[i].name);
            ok = false;
        } else {
            printf("%s: %ld of %ld ok\n", tasks[i].name, r, tasks[i].deadline);
        }
    }
    printf("load %.0f%%\n", 100 * load);
    return ok ? 0 : 1;
}
```

```output for=ex4.c stream=stdout
valve: 4 of 5 ok
buttons: 6 of 50 ok
display: 39 of 200 ok
load 29%
```

```output for=ex4.c stream=stdout args="" input="camera 100 40 100\nmotor 50 25 50\n" exit=1
camera: 40 of 100 ok
motor: LATE
load 90%
```

```output for=ex4.c stream=stdout args="" input="" exit=0
load 0%
```

```output for=ex4.c args="" input="a 10 11 10\n" exit=2
a 10 11 10
line 1: wrong
```

```output for=ex4.c args="-1" input="" exit=2
Usage: ex4 [LOCK]
```

It is cautious to add the same lock for everybody. The least important task has nobody below it, so it never has to wait for a lock of a less important one. Whoever wants to know it exactly takes a separate number for each task.
:::
:::

::: challenge 5 Find the order
If each task may have to wait for a different time because of locks, then the order by deadline is no longer always the best one. But there is a simple method that always finds an order if there is one:

1. Look for a task that keeps its deadline *even at the very bottom*, below all others. For this, it does not matter in which order the others are.
2. If there is one, it gets the lowest free priority. Remove it from the list, and begin again with the rest.
3. If there is none, no order works at all.

Write `ex5.c`. It reads lines of the form `NAME PERIOD WORK DEADLINE LOCK`. LOCK is the time for which this task may have to wait because of locks of others, and is added to its own work. (To keep it simple, this number stays the same, whatever priority the task gets.) If several tasks could be at the bottom, take the one that stands *last* in the input. For the input

```text
camera 100 40 100 0
motor 50 25 50 0
```

it prints the order, the most important one first, with the response times:

```text
motor 25
camera 90
```

If there is no order, print `impossible`, and end with exit status 1. The limits are those of exercise 4, with LOCK from 0 to 1,000,000. A wrong line: `line N: wrong` on stderr, exit status 2. Without any task, nothing is printed, and the exit status is 0.

::: hint
Write a function that calculates the response time of task `i`, if all tasks that are *not yet placed* are more important than it.
:::

::: hint
Fill an array `order` from the end: the first task that you find goes to the last place.
:::

::: solution
```c file=ex5.c std=gnu17 input="camera 100 40 100 0\nmotor 50 25 50 0\n"
#include <stdbool.h>
#include <stdio.h>

enum { MOST = 30, LARGEST = 1000000 };

struct task {
    char name[17];
    long period;
    long work;
    long deadline;
    long lock;
    long response;
    bool placed;
};

static struct task tasks[MOST];
static int count;

static bool in_range(long n, long most)
{
    return n >= 1 && n <= most;
}

static bool parse(const char *line, struct task *t)
{
    char rest[2] = "";

    return sscanf(line, "%16s %ld %ld %ld %ld %1s", t->name, &t->period, &t->work, &t->deadline,
                  &t->lock, rest) == 5
           && t->name[15] == '\0' && in_range(t->period, LARGEST) && in_range(t->work, t->period)
           && in_range(t->deadline, t->period) && t->lock >= 0 && t->lock <= LARGEST;
}

/* Is task i in time, if all others that are not placed yet go before it? */
static bool fits_below(int i)
{
    struct task *t = &tasks[i];
    long r = t->work + t->lock;

    for (;;) {
        long next = t->work + t->lock;

        for (int k = 0; k < count; k++) {
            if (k != i && !tasks[k].placed) {
                next += (r + tasks[k].period - 1) / tasks[k].period * tasks[k].work;
            }
        }
        if (next > t->deadline) {
            return false;
        }
        if (next == r) {
            t->response = r;
            return true;
        }
        r = next;
    }
}

int main(void)
{
    char line[200];
    int order[MOST];

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &tasks[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    for (int place = count - 1; place >= 0; place--) {
        int found = -1;

        for (int i = count - 1; i >= 0 && found < 0; i--) {
            if (!tasks[i].placed && fits_below(i)) {
                found = i;
            }
        }
        if (found < 0) {
            printf("impossible\n");
            return 1;
        }
        tasks[found].placed = true;
        order[place] = found;
    }
    for (int i = 0; i < count; i++) {
        printf("%s %ld\n", tasks[order[i]].name, tasks[order[i]].response);
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
motor 25
camera 90
```

```output for=ex5.c stream=stdout input="a 20 3 20 0\nb 10 4 9 3\nc 40 10 40 0\n" exit=0
b 7
a 7
c 28
```

```output for=ex5.c stream=stdout input="a 10 6 10 0\nb 10 5 10 0\n" exit=1
impossible
```

```output for=ex5.c input="a 10 6 10\n" exit=2
a 10 6 10
line 1: wrong
```

To try all orders of 30 tasks would take longer than the universe has existed. This method needs at most 30 + 29 + 28 + ... tries, because the question "does it fit at the very bottom?" does not depend on the order of the others. It was found by Neil Audsley in about 1991.
:::
:::

## Quiz [Core]

```quiz
Q: The load is 70 percent. What do you know?
- [ ] All deadlines are kept. :: With the wrong priorities, one may be missed even with a small load.
- [x] There is enough time altogether, but whether each task gets it in time is still open :: Yes. This depends on the priorities.
- [ ] 30 percent of the tasks are late. :: The load says nothing about this.
why: The load is only a first check.

Q: Which task gets the highest priority in the rate monotonic order?
- [x] the one with the shortest period :: Yes. It can wait the least.
- [ ] the one that is most important for the customer :: This is the most frequent mistake.
- [ ] the one with the most work :: Then all others would have to wait for a long time.
why: The priority is a tool, not a medal.

Q: A task works for 4 ms. More important is only one, with a period of 5 ms and 2 ms of work. How long is the worst response time?
- [ ] 6 ms :: In 6 ms, the more important one comes twice.
- [ ] 7 ms :: Only whole runs of the other task count here.
- [x] 8 ms :: Yes. 4 + 2 = 6, then 4 + 2 × 2 = 8, and in 8 ms it still comes twice.
why: Calculate until nothing changes any more.

Q: You have measured a function 10,000 times. The longest time was 300 microseconds. What is its worst case?
- [ ] 300 microseconds :: This was only the worst among the tested ones.
- [x] at least 300 microseconds :: Yes. A measurement is a lower limit.
- [ ] at most 300 microseconds :: No test can prove this.
why: Look for the worst input, and add a reserve.

Q: A less important task locks the interrupts for 2 ms. Who has to wait longer because of this?
- [ ] nobody, because it is less important :: A lock holds up everybody.
- [ ] only tasks that are even less important :: They have to wait anyway.
- [x] all more important tasks :: Yes. So the longest lock is added to their response time.
why: R = own work + longest lock + interruptions.
```

::: summary
- Load = work / period, added up. Above 100 percent, it is impossible.
- Rate monotonic: the shorter the period, the higher the priority. If deadlines are shorter than periods, go by the deadline.
- If each deadline is as long as the period, up to 69 percent are always safe (three tasks: 78, two tasks: 83).
- Exactly: R = own work + longest lock + for each more important one (R / period, rounded up) × work. Repeat until R stays the same.
- WCET: the longest time of the work itself. A measurement is only a lower limit.
- Interrupt handlers count as the most important tasks.

| You see | Think of |
|---|---|
| small load, a task is late | wrong order, or a long lock |
| fits in the table, not in the device | average in place of worst case |
| load near 100 percent | no reserve for the next feature |
:::

Up to now, our tasks have worked side by side, and none of them has needed anything from another one. In a real device, the sensor measures, the control calculates, and the display shows the result. How do the values come from one task to the other, without a lost or half-written one? For this, there are [queues](19-05-queues.md).
