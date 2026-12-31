# What real time means

In May 2026, Tesla had to recall 218,868 cars in the United States. (A recall means that the maker must repair a mistake in cars that have already been sold.) The reason was the camera at the back. When a driver changes into reverse, the camera shows on a screen what is behind the car: a wall, a bicycle, perhaps a child. This worked. The picture was sharp, and it showed the right things.

But sometimes it came too late. If the computer of the car had just been switched on, it could take up to 11 seconds until the picture appeared. The cause was in a new version of the software: with a certain setting, the pictures of the camera did not reach the computer that draws the screen during this time. In 11 seconds, a driver has long left the parking space, without seeing what was behind the car.

In the United States, there is a rule for this. It does not only say *what* the picture must show. It also says *when*: at most 2.0 seconds after the driver begins to go backwards. So a picture after 11 seconds is not a slow success. By the rule, the car does not do what it must do, and Tesla had to change the software.

| | The picture | After how long? | By the rule |
|---|---|---|---|
| as it should be | right | at most 2.0 seconds | good |
| after switching on, in the worst case | right | up to 11 seconds | **not good** |

Up to now, a program was correct for us if it printed the right result. For many devices, this is only half of it. This chapter is about the other half.

::: goals
- Say what a deadline and a response time are
- Tell hard, firm and soft deadlines apart
- Calculate how late a job can be in a simple main loop
- Explain what a task is, and what it costs
- Find a deadline from the real world, and check on the chip whether it is kept
:::

## Right, but too late [Core]

We need three words. Take a **job**, a piece of work that has to be done again and again, such as "look at the sensor".

- A job is **due** at the moment when there is a reason to do it. The driver has changed into reverse, or the clock has reached the planned time: 10, 20, 30 milliseconds and so on.
- The **response time** is the time from this moment until the job is *finished*. Waiting is included.
- The **deadline** is the longest response time that is allowed.

In the story, the deadline was 2.0 seconds, and the worst response time was 11 seconds.

A system in which a result must be right *and* must come before its deadline is called a **real-time system**. Real time does not mean fast. A heating system that has to react within a minute can be a real-time system. A very fast computer that usually answers in a microsecond, but sometimes in a second, is not one, if nobody can say when this happens. The important word is not "fast" but "certainly".

### Hard, firm and soft

What happens if a deadline is missed? This is very different from device to device. Here, three jobs have the same deadline of 100 milliseconds, and each one is done five times, with the same response times. Only the consequences differ:

```c file=kinds.c std=gnu17
#include <stdio.h>

enum kind { HARD, FIRM, SOFT };
enum { RUNS = 5, DEADLINE = 100 };              /* milliseconds */

static void judge(const char *name, enum kind kind, const int response[])
{
    int late = 0;

    for (int i = 0; i < RUNS; i++) {
        late += response[i] > DEADLINE;
    }
    printf("%s: %d of %d late, ", name, late, RUNS);
    switch (kind) {
    case HARD:
        printf("%s\n", late > 0 ? "the device has failed" : "good");
        break;
    case FIRM:
        printf("%d results used, %d thrown away\n", RUNS - late, late);
        break;
    case SOFT:
        printf("all %d results used, some annoyed users\n", RUNS);
        break;
    }
}

int main(void)
{
    const int response[RUNS] = {40, 35, 120, 30, 45};

    judge("stop the saw", HARD, response);
    judge("play sound", FIRM, response);
    judge("draw the menu", SOFT, response);
    return 0;
}
```

```output for=kinds.c
stop the saw: 1 of 5 late, the device has failed
play sound: 1 of 5 late, 4 results used, 1 thrown away
draw the menu: 1 of 5 late, all 5 results used, some annoyed users
```

In the line with `late +=`, the comparison gives 1 or 0, so it counts. The third run took 120 milliseconds, and this is late for all three jobs. But it is a disaster for only one of them:

| Deadline | If the result comes too late | Examples |
|---|---|---|
| **hard** | the device has failed, perhaps somebody is hurt. Not even one miss is allowed | airbag, brakes, stopping a saw |
| **firm** | the result is worthless and is thrown away. A few misses can be tolerated | a piece of sound, a picture of a video call |
| **soft** | the result is still useful, only less pleasant | menu on a display, temperature in an app |

"Firm" is easily confused with the other two. Think of a phone call. If a piece of the voice arrives after its place in the sentence, nobody wants to hear it any more. You hear a short click. This is not nice, but the call goes on.

```flow alt="Decision: Is a late result a danger or a failure of the device? If yes, the deadline is hard. If no: is a late result still useful? If no, it is firm. If yes, it is soft."
Is one late result a failure? -yes-> Hard: must never happen
Is one late result a failure? -no-> Is it still useful?
Is it still useful? -no-> Firm: throw it away
Is it still useful? -yes-> Soft: use it anyway
```

One device usually has jobs of all three kinds. This is what makes it difficult: the menu must not make the saw late.

## Where a deadline comes from [Core]

Nobody should invent a deadline. It comes from the world outside, and one can calculate it.

An example: a saw has a light barrier in front of the blade. This is a beam of light that falls on a sensor. If a hand interrupts the light, a pin of our chip changes. Then the program switches on a brake, and the blade must stand still before the hand arrives. The light barrier is 400 millimetres away from the blade, and we assume that a hand moves at 2 metres per second. That is 2 millimetres per millisecond. So the hand needs 200 milliseconds. (The numbers are only an example. For real machines, standards and tested safety parts are required.)

But these 200 milliseconds are not all for the program:

| What | Milliseconds |
|---|---|
| the hand needs, from the light barrier to the blade | 200 |
| the light barrier needs, until its pin changes | − 15 |
| the blade needs, until it stands still after the brake is switched on | − 120 |
| **left for the program** | **65** |

So there are 65 milliseconds from "the pin has changed" to "the brake is switched on". This is a hard deadline.

Now suppose that the program looks at the pin every 50 milliseconds. Is this fast enough? In the worst case, the hand comes directly *after* the program has looked. Then nearly the whole 50 milliseconds pass before the program looks again. Only 15 milliseconds remain for everything else: until the job gets its turn, and until it is finished.

::: tip The period counts, too
Two times add up here. First, the change of the pin waits until the job "look at the pin" is *due* the next time. This can take the whole period P. Then comes the response time of this job, which is counted from the moment when it is due. So from the change until the brake, it takes at most **P plus the response time**.

Many people forget P. A rough start is to give one half of the time to P and the other half to the response time. Here, half of 65 is about 32, so look every 30 milliseconds. If the response time does not fit into the other half, use an interrupt.
:::

## One loop for everything [Core]

Until now, our devices had one main loop. It asks each job whether it is due, and does it if so. You know this from [Polling, interrupts or DMA?](18-05-polling-interrupts-or-dma.md) as the super loop. How well does it keep deadlines?

We try it out with a device that has three jobs:

| Job | Due every | Needs | Deadline |
|---|---|---|---|
| valve: check the pressure, close if it is too high | 10 ms | 1 ms | 5 ms |
| buttons | 50 ms | 2 ms | 50 ms |
| display: draw everything again | 200 ms | 30 ms | 200 ms |

Before you look at the output, guess: which of the three jobs will be late?

The program simulates the time. The jobs do not really do anything. Instead, the clock `now` is moved forward by the time that the job needs:

```c file=loop.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

struct job {
    const char *name;
    int period;                         /* all times in milliseconds */
    int work;
    int deadline;
    int due;                            /* when it has to be done next */
    int worst;                          /* longest response time so far */
};

enum { COUNT = 3 };

int main(void)
{
    struct job jobs[COUNT] = {
        {.name = "valve", .period = 10, .work = 1, .deadline = 5},
        {.name = "buttons", .period = 50, .work = 2, .deadline = 50},
        {.name = "display", .period = 200, .work = 30, .deadline = 200}
    };
    int now = 0;

    while (now < 1000) {
        bool idle = true;

        for (int i = 0; i < COUNT; i++) {
            struct job *j = &jobs[i];

            if (now >= j->due) {
                now += j->work;                         /* do the job */
                if (now - j->due > j->worst) {
                    j->worst = now - j->due;
                }
                j->due += j->period;
                idle = false;
            }
        }
        if (idle) {
            now++;                                      /* nothing to do: wait */
        }
    }
    for (int i = 0; i < COUNT; i++) {
        printf("%s: worst %d ms, deadline %d ms %s\n", jobs[i].name, jobs[i].worst,
               jobs[i].deadline, jobs[i].worst <= jobs[i].deadline ? "ok" : "LATE");
    }
    return 0;
}
```

```output for=loop.c predict
valve: worst 24 ms, deadline 5 ms LATE
buttons: worst 3 ms, deadline 50 ms ok
display: worst 33 ms, deadline 200 ms ok
```

For this device, the valve is the most important job, because too much pressure is dangerous. And it is the only one that is late, and very late. Follow the first milliseconds, and you see why:

```timeline alt="The valve runs from 0 to 1, the buttons from 1 to 3, the display from 3 to 33. The valve is due again at 10, 20 and 30, but it runs only at 33, 34 and 35."
unit: ms
valve is due | 0-1 due, 10-11 due, 20-21 due, 30-31 due
valve runs | 0-1 runs, 33-36 three times
buttons run | 1-3 runs
display runs | 3-33 draws everything
```

At 10, the valve is due. But the loop is in the middle of the display, and nobody else gets a turn before the drawing is finished. This is at 33. Then the valve runs for its 1 millisecond, so it is finished at 34. The response time is 34 − 10 = 24 milliseconds.

Now look at how much there is to do altogether. The valve needs 1 of every 10 milliseconds, that is 10 percent of the time. The buttons need 2 of 50, that is 4 percent. The display needs 30 of 200, 15 percent. Together, it is only 29 percent. The processor does *nothing* for more than two thirds of the time, and the valve is still late. So the problem is not that there is too little time. The time is given to the wrong job.

### The worst case of a loop

In this run, the display began at 3, and the valve was due at 10. So a part of the drawing was already done. It can be worse. In a real device, the jobs do not always take the same time, so the moments shift. At some time, the valve will become due directly *after* the loop has asked for it. Then the loop first goes through all other jobs before it asks again. One such way through all jobs is called a **round**. So in the worst case:

**response time = all other jobs, once each + the job itself**

For the valve, this is 2 + 30 + 1 = 33 milliseconds. The deadline is 5, and 33 / 5 = 6.6. So the processor would have to be about 7 times as fast. And then it would do nothing for even more of the time.

The formula is about a loop that has kept up until now. If a job becomes due several times during one long round, as the valve here, then the oldest of these jobs waits for the longest time, and the formula gives its response time. The others are done in the next rounds, one per round. But if the rounds are *always* longer than the period of a job, then more and more is left over, and the waiting grows without an end. Then no formula helps, there is too much work.

### Cutting the long job into pieces

There is a better way than a faster processor, and you have already used it in chapter 18-05: cut the long job into pieces. The display does not have to be drawn all at once. It draws a small piece, remembers how far it has come, and returns. In the next round, it draws the next piece:

```c file=pieces.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

struct job {
    int period;
    int work;
    int piece;                          /* at most so much per round */
    int left;                           /* so much is still to be done */
    int due;
    int worst;
};

/* The same three jobs. Returns the worst response time of the valve. */
static int valve_worst(int display_piece)
{
    struct job jobs[] = {
        {.period = 10, .work = 1, .piece = 1, .left = 1},
        {.period = 50, .work = 2, .piece = 2, .left = 2},
        {.period = 200, .work = 30, .piece = display_piece, .left = 30}
    };
    int now = 0;

    while (now < 1000) {
        bool idle = true;

        for (int i = 0; i < 3; i++) {
            struct job *j = &jobs[i];

            if (now >= j->due) {
                int step = j->left < j->piece ? j->left : j->piece;

                now += step;
                j->left -= step;
                idle = false;
                if (j->left == 0) {                     /* the whole job is done */
                    j->worst = now - j->due > j->worst ? now - j->due : j->worst;
                    j->due += j->period;
                    j->left = j->work;
                }
            }
        }
        if (idle) {
            now++;
        }
    }
    return jobs[0].worst;
}

int main(void)
{
    const int pieces[] = {30, 10, 5, 2};

    for (int i = 0; i < 4; i++) {
        printf("pieces of %2d ms: valve seen %2d ms, calculated %2d ms\n", pieces[i],
               valve_worst(pieces[i]), 2 + pieces[i] + 1);
    }
    return 0;
}
```

```output for=pieces.c
pieces of 30 ms: valve seen 24 ms, calculated 33 ms
pieces of 10 ms: valve seen  6 ms, calculated 13 ms
pieces of  5 ms: valve seen  5 ms, calculated  8 ms
pieces of  2 ms: valve seen  2 ms, calculated  5 ms
```

"Seen" is the worst value in the simulation, "calculated" is the formula. It has changed a little: the valve now waits for only *one piece* of the display per round. So it is the buttons (2) + one piece + the valve itself (1). The calculated value is never smaller. A run shows only what has happened this time. The formula also covers the unlucky moments that have not come yet. For a hard deadline, only the calculated value counts.

With pieces of 2 milliseconds, the valve is always in time. So a super loop *can* keep hard deadlines. Many devices are built in this way, and there is nothing wrong with it. But there is a price:

- **Every long job must be cut up by hand.** The drawing becomes a [state machine](18-06-state-machines.md) that notes where it has stopped. The same goes for calculations, and for writing to a memory card.
- **You cannot cut up everything.** A function from a library that needs 30 milliseconds needs 30 milliseconds.
- **The long job itself takes longer.** It needs several rounds, and in each one, the other jobs may come in between. The smaller the pieces, the more rounds.
- **Every new job makes all others later.** The formula contains *all* jobs. Somebody adds a harmless log of 3 milliseconds, and the valve is late again.

## Tasks: interrupt the long job [Core]

What we really want is this: the display is written as one simple function that takes 30 milliseconds. And if the valve is due, the display stops where it is, the valve runs, and then the display goes on as if nothing had happened.

An interrupt handler does just this with `main`. **Tasks** do it with each other. A task is a function with its own endless loop and its own stack. It is written as if it had the processor for itself:

```c
void display_task(void)                 /* a sketch, not a finished program */
{
    for (;;) {
        draw_everything();              /* 30 ms, in one piece */
        wait_until_next(200);
    }
}
```

A word about names: a *job* is the work that is due at one moment, such as "check the valve at 20". The *task* is the function that does all these jobs, one after the other.

The part of the program that decides which task runs at the moment is called the **scheduler**. It belongs to a small operating system for microcontrollers, an **RTOS** (real-time operating system). `wait_until_next` is an invented name. In a real RTOS, there is such a function, and it does not wait in a loop. It tells the scheduler: "I have nothing to do until then, let somebody else run."

There are two kinds of schedulers:

- **Cooperative**: a task runs until it says itself that it can pause. This is not very different from the super loop. If the display does not give the processor back, the valve waits.
- **Preemptive**: the scheduler takes the processor away from a task when a more important one is due. The interrupted task does not notice. How important a task is, you decide yourself, when you write the program. How to choose well comes later in this part.

::: mental-model One chess master, many boards
A chess master plays against ten people at the same time. There is only one master, who walks from board to board and makes one move at each. On every board, the pieces stay as they are while the master is away. So the master can come back and go on exactly there.

The master is the processor. The boards are the tasks. The position on a board is what a task has on its own stack: its local variables, and the place where it was. For each opponent, it looks as if the master played only with them.

**Where this breaks down:** the master finishes a move before leaving. A preemptive scheduler takes the processor away in the middle of a move, with a piece in the air. For data that belong to only one task, this does not matter. For shared data, it is as dangerous as with [interrupts](18-03-sharing-data-with-interrupts.md).
:::

### The same three jobs as tasks

This program simulates a preemptive scheduler. It goes through the time millisecond by millisecond. The tasks are in the order of their importance. In each millisecond, the first one that still has something to do may run. It also draws a picture: `#` means that the task is running, `.` that it is not:

```c file=tasks.c std=gnu17
#include <stdio.h>

struct task {
    const char *name;
    int period;
    int work;
    int deadline;
    int due;
    int left;                           /* so much is still to be done */
    int worst;
};

enum { COUNT = 3, TIME = 1000, SHOWN = 60 };

int main(void)
{
    struct task tasks[COUNT] = {        /* the most important one first */
        {.name = "valve", .period = 10, .work = 1, .deadline = 5},
        {.name = "buttons", .period = 50, .work = 2, .deadline = 50},
        {.name = "display", .period = 200, .work = 30, .deadline = 200}
    };
    char picture[COUNT][SHOWN + 1] = {0};

    for (int now = 0; now < TIME; now++) {
        int running = -1;                               /* nobody */

        for (int i = 0; i < COUNT; i++) {
            if (now % tasks[i].period == 0) {
                tasks[i].due = now;
                tasks[i].left = tasks[i].work;
            }
            if (running == -1 && tasks[i].left > 0) {
                running = i;
            }
        }
        if (now < SHOWN) {
            for (int i = 0; i < COUNT; i++) {
                picture[i][now] = i == running ? '#' : '.';
            }
        }
        if (running >= 0) {
            struct task *t = &tasks[running];

            t->left--;                                  /* it runs for 1 ms */
            if (t->left == 0 && now + 1 - t->due > t->worst) {
                t->worst = now + 1 - t->due;
            }
        }
    }
    for (int i = 0; i < COUNT; i++) {
        printf("%-8s %s\n", tasks[i].name, picture[i]);
    }
    for (int i = 0; i < COUNT; i++) {
        printf("%s: worst %d ms, deadline %d ms %s\n", tasks[i].name, tasks[i].worst,
               tasks[i].deadline, tasks[i].worst <= tasks[i].deadline ? "ok" : "LATE");
    }
    return 0;
}
```

```output for=tasks.c
valve    #.........#.........#.........#.........#.........#.........
buttons  .##................................................##.......
display  ...#######.#########.#########.#####........................
valve: worst 1 ms, deadline 5 ms ok
buttons: worst 3 ms, deadline 50 ms ok
display: worst 36 ms, deadline 200 ms ok
```

Read the picture from left to right. One character is one millisecond. In no column are there two `#`, because there is only one processor. The display begins at 3 and is interrupted three times, at 10, 20 and 30. Each time, it goes on directly afterwards.

(Why `now + 1` in the program? A task that runs in millisecond 0 is finished at the *end* of it, and this is time 1.)

Compare it with the loop:

| | Loop: worst | Tasks: worst | Deadline |
|---|---|---|---|
| valve | 24 ms | 1 ms | 5 ms |
| buttons | 3 ms | 3 ms | 50 ms |
| display | 33 ms | 36 ms | 200 ms |

The work has not become less, and the processor has not become faster. The display even needs 3 milliseconds longer, because it was interrupted three times. It does not care, because it has 200. Tasks do not *create* time. They give it to the job that needs it now.

And there is a second advantage: with a preemptive scheduler, a new, unimportant task no longer makes the valve late. The new task runs only when all others have nothing to do.

### What tasks cost

| Price | How much |
|---|---|
| a stack for each task | often some hundred bytes to some kilobytes of RAM *each* |
| changing from one task to the other | a few microseconds or less each time |
| shared data | every variable that two tasks use needs protection |
| finding mistakes | an error may show up only if the scheduler changes tasks at one certain moment |

So tasks are not simply "better". A thermometer with one sensor and one display does not need them.

::: in-firmware Do I need an RTOS?
Stay with the loop, plus interrupts, if every job is short, or can easily be cut into pieces. You need no additional code, and you can test everything on the PC.

Think about an RTOS if several of these are true: there are long jobs *and* short deadlines, you use finished libraries that take long (network, file system, encryption), or several people work on different parts of the device.

There is also a way in between, and it is often forgotten: put the one urgent job into the handler of a timer, and leave everything else in the loop. For our valve, this would be enough.
:::

## Watching the deadlines [Core]

A calculation can contain a mistake, and a device changes over the years. So a good device checks by itself whether it is in time. It needs only a few lines for this:

```c file=deadline.h
#ifndef DEADLINE_H
#define DEADLINE_H

#include <stdint.h>

/* Watches one job. Set limit, and leave the others at 0. */
struct deadline {
    uint32_t limit;                     /* longest response time allowed */
    uint32_t worst;                     /* longest one so far */
    uint32_t late;                      /* so many times too late */
};

/* Call it when the job is finished. due: when it was due. */
static inline void deadline_done(struct deadline *d, uint32_t due, uint32_t now)
{
    uint32_t response = now - due;      /* also right after an overflow */

    if (response > d->worst) {
        d->worst = response;
    }
    if (response > d->limit) {
        d->late++;
    }
}

#endif
```

Now the super loop runs on our chip, with milliseconds from SysTick. To keep it short, there are only two jobs, without the buttons. The drawing is imitated by a loop that is busy for 30 milliseconds. The check of the valve is only a comment, so it needs nearly no time:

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

```c file=startup.c hidden part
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

```c file=say.c hidden part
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

```c file=systick.h hidden
#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

#define SYSTICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD    (*(volatile uint32_t *)0xE000E014)
#define SYSTICK_VALUE   (*(volatile uint32_t *)0xE000E018)

enum { CLOCK = 25000000 };              /* cycles per second on our board */

/* From now on, systick() is called so many times per second. At least 2. */
static inline void systick_start(uint32_t per_second)
{
    SYSTICK_LOAD = CLOCK / per_second - 1;
    SYSTICK_VALUE = 0;                  /* begin with a full round */
    SYSTICK_CONTROL = 7;                /* on, interrupt, clock of the core */
}

#endif
```

```c file=monitor.c part
#include "deadline.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;                 /* milliseconds */

void systick(void);
void systick(void)
{
    ticks++;
}

/* Plays a long job. */
static void work(uint32_t ms)
{
    uint32_t start = ticks;

    while (ticks - start < ms) {
        /* busy */
    }
}

int main(void)
{
    struct deadline valve = {.limit = 5};
    struct deadline display = {.limit = 200};
    uint32_t valve_due = 0;
    uint32_t display_due = 0;

    systick_start(1000);
    while (ticks < 1000) {
        if (ticks - valve_due < 0x80000000u) {          /* due, or already past */
            /* here, the valve would be checked */
            deadline_done(&valve, valve_due, ticks);
            valve_due += 10;
        }
        if (ticks - display_due < 0x80000000u) {
            work(30);
            deadline_done(&display, display_due, ticks);
            display_due += 200;
        }
    }
    say_number("valve: worst", valve.worst);
    say_number("       late", valve.late);
    say_number("display: worst", display.worst);
    say_number("         late", display.late);
    return 0;
}
```

(As in the last chapters, `build` stands for the long command with `arm-none-eabi-gcc`, and `board` for the one that starts QEMU.)

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build monitor.c -o monitor.elf
$ board -kernel monitor.elf
valve: worst 30
       late 13
display: worst 30
         late 0
```

The comparison with `0x80000000u` needs an explanation. `valve_due` is the *next* moment, so it is often still in the future. If it is 40 and `ticks` is 37, then `ticks - valve_due` is −3, and for an unsigned type, this is a huge number, more than 4 billion. If the moment has passed, the difference is small. So "smaller than half of all numbers" means "it is due". This also works when the counter overflows after 49.7 days.

The valve is late, as in the simulation. But look at the numbers: the simulation has seen 24 milliseconds, and here it is 30. Why?

The display is drawn five times in this second, at 0, 200, 400, 600 and 800. Normally, the loop serves the valve first, and then the drawing begins. The valve is due again 10, 20 and 30 milliseconds after that. `valve_due` only grows by 10 for each check, so the loop catches up on all three, one per round. When the drawing is finished at 30, they have waited 20, 10 and 0 milliseconds. So two of the three are later than 5.

But at 200, for example, both jobs are due at the same moment. The loop asks for the valve while `ticks` is still 199: not due. Directly afterwards, `ticks` changes to 200. The loop asks for the display: due! So the drawing begins *before* the valve, and the valve waits for the whole 30 milliseconds. Then three of its checks are late: after 30, 20 and 10 milliseconds. The number 13 fits this: three drawings with 3 late checks each, and two drawings with only 2, make 9 + 4 = 13.

This is just the unlucky moment that the formula warned us about. The simulation has never shown it, because there, `now` never changes between the `if` for the valve and the `if` for the display. (One can avoid this case by reading `ticks` only once per round, into a variable `now`. But for a job that is started by something from outside, such as a pressed button, this does not help.)

What should a device do if `late` is no longer 0?

- **Soft:** count, and and print the number when somebody asks the device how it is, as the `status` command of our thermostat does.
- **Firm:** throw the late result away, take the next one, and count.
- **Hard:** go into the safe state at once: valve closed, saw off. Then note it, as with a [crash](18-13-decoding-a-hardfault.md). A device that has missed one hard deadline does not know whether it will keep the next one.

## Common mistakes [Core]

::: mistake The stopwatch starts too late
This program measures how long the valve job takes, and compares it with the deadline. It uses the numbers of our loop: the job was due at 10, it got its turn at 33, and it was finished at 34.

```c file=stopwatch.c std=gnu17 broken
/* BROKEN - do not copy: the waiting time is missing. */
#include <stdio.h>

enum { DEADLINE = 5 };

int main(void)
{
    int due = 10;
    int begin = 33;
    int end = 34;
    int response = end - begin;

    printf("due at %d, response %d ms: %s\n", due, response, response <= DEADLINE ? "ok" : "LATE");
    return 0;
}
```

```output for=stopwatch.c
due at 10, response 1 ms: ok
```

**What you see:** "ok", always, while the pressure rises. No tool reports anything, because the C is correct.

**Why:** `end - begin` is only the time that the job *works*. The 23 milliseconds that it had to wait are missing. This happens easily, because the code of the job can only see when it begins itself.

```c file=stopwatch-fixed.c std=gnu17
#include <stdio.h>

enum { DEADLINE = 5 };

int main(void)
{
    int due = 10;
    int end = 34;
    int response = end - due;

    printf("due at %d, response %d ms: %s\n", due, response, response <= DEADLINE ? "ok" : "LATE");
    return 0;
}
```

```output for=stopwatch-fixed.c
due at 10, response 24 ms: LATE
```

**How to avoid it:** the stopwatch starts with the *event*. For a regular job, this is the planned time, `due`. For an interrupt, let the hardware note the time, as with [input capture](17-04-input-capture-and-encoders.md).
:::

::: mistake The average is fine
Somebody has measured a job a hundred times. The deadline is 10 milliseconds:

```c file=average.c std=gnu17 broken
/* BROKEN - do not copy: an average cannot prove that a deadline is kept. */
#include <stdio.h>

enum { RUNS = 100, DEADLINE = 10 };

int main(void)
{
    int total = 0;

    for (int i = 0; i < RUNS; i++) {
        int response = i == 70 ? 60 : 2;        /* one run is slow */

        total += response;
    }
    printf("average %.2f ms: %s\n", (double)total / RUNS, total <= DEADLINE * RUNS ? "ok" : "LATE");
    return 0;
}
```

```output for=average.c
average 2.58 ms: ok
```

**What you see:** "ok", with a lot of room.

**Why:** 99 runs took 2 milliseconds, and one took 60, six times as long as allowed. In the average, it disappears among the others.

```c file=average-fixed.c std=gnu17
#include <stdio.h>

enum { RUNS = 100, DEADLINE = 10 };

int main(void)
{
    int worst = 0;

    for (int i = 0; i < RUNS; i++) {
        int response = i == 70 ? 60 : 2;

        worst = response > worst ? response : worst;
    }
    printf("worst %d ms: %s\n", worst, worst <= DEADLINE ? "ok" : "LATE");
    return 0;
}
```

```output for=average-fixed.c
worst 60 ms: LATE
```

**How to avoid it:** always keep the largest value, and the number of misses. And remember that even the largest *measured* value is not the largest *possible* one.
:::

More mistakes, in one line each:

- "We take a faster processor." The formula of the loop shows that this often helps less than a better order.
- A deadline that nobody has calculated, such as "as fast as possible". Then nobody can test it either.
- Everything is declared to be hard. Then nothing is more important than anything else, and the menu fights against the saw.
- The time for the sensor and the motor is forgotten. Only what remains is for the program.

::: wondering
**Is a missed deadline an error of the C program?** Not for the compiler, and for no tool that you know. They check *what* a program does. Nobody except you knows *when* it has to be done.

**Why does the display take longer with tasks? That sounds like a step back.** It is finished 3 milliseconds later, but still far before its deadline. A job that is finished earlier than necessary has no advantage from this. A job that is late can destroy the machine.

**Can the loop not ask for the valve more often, for example after every other job?** Yes, and this is sometimes done. But the 30 milliseconds of the display stay in one piece, and during this time, the loop cannot ask for anything.
:::

## Three kinds of events [Deeper]

For a calculation, it matters how often a job can be due. There are three cases:

- **Periodic**: at fixed intervals, such as our valve every 10 milliseconds. This is the simplest case.
- **Sporadic**: at any time, but there is a smallest distance between two events. A character on a serial port with 115,200 baud comes at any moment, but the next one is at least 87 microseconds later (10 bits / 115,200 per second).
- **Aperiodic**: at any time, and as often as it likes. For such a job, *nobody* can promise a deadline. If there are enough events, every processor is too slow.

So with an aperiodic event, one makes a sporadic one out of it, by force. A button is only accepted every 20 milliseconds. A network interface takes at most a certain number of messages per millisecond and throws the others away. You have already done this in [debouncing](17-02-button-debounce.md), perhaps without noticing that you have also protected all other jobs.

## Can Linux do real time? [Deeper]

A normal Linux is made for getting a lot done on average. Usually, a program gets its turn at once. But the kernel gives no promise for the worst case.

For many years, there was a set of changes to the kernel with the name PREEMPT_RT. With it, nearly everything in the kernel can be interrupted, so the waiting times become short and can be estimated. Since version 6.12 from the end of 2024, it is part of the normal kernel, as an option that one switches on when building it. Machines in factories and sound studios use this.

It is still a large system with millions of lines, written by thousands of people, and nobody can calculate its worst case exactly. So for a hard deadline in the range of microseconds, one often takes both: a processor with Linux for the display and the network, and a small microcontroller beside it for the motor. Some chips even contain both.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/19-01/`.

::: exercise 1 The worst case of a loop
What does this program print? Use the formula, and calculate it by hand first.

```c file=ex1.c std=gnu17
#include <stdio.h>

struct job {
    const char *name;
    int work;
    int deadline;
};

enum { COUNT = 3 };

static const struct job jobs[COUNT] = {
    {"motor", 2, 10}, {"radio", 8, 20}, {"lamp", 3, 15}
};

int main(void)
{
    for (int i = 0; i < COUNT; i++) {
        int response = 0;

        for (int k = 0; k < COUNT; k++) {
            response += jobs[k].work;
        }
        printf("%s %d of %d %s\n", jobs[i].name, response, jobs[i].deadline,
               response <= jobs[i].deadline ? "ok" : "LATE");
    }
    return 0;
}
```

Then the radio is cut into pieces. How long may one piece be at most, so that all three jobs are in time?

::: hint
"All others once, plus the job itself" is the same sum for every job that is done in one piece.
:::

::: hint
For the second question, begin with the motor. It may wait for the lamp and one piece of the radio. Afterwards, count how many rounds the radio needs, and how long they take.
:::

::: solution
```output for=ex1.c
motor 13 of 10 LATE
radio 13 of 20 ok
lamp 13 of 15 ok
```

One whole round takes 2 + 8 + 3 = 13 milliseconds, and this is the worst response time of every job that is done in one piece. For the motor, it may be at most 10. So 2 + piece + 3 must be at most 10, and a piece can have 5 milliseconds.

With this, the radio needs two rounds, for 5 and for 3 milliseconds. In each round, the motor (2) and the lamp (3) may also run. So the rounds take 10 and 8 milliseconds, together 18. The deadline of the radio is 20, so it is in time, too.

Smaller pieces are not always better. With 3 milliseconds, the radio needs three rounds, for 3, 3 and 2. They take 8 + 8 + 7 = 23 milliseconds, and now the radio is late.
:::
:::

::: exercise 2 Who may run?
Complete `choose`. It returns the index of the task that may run: the one with the largest `priority` among those that are ready. If two have the same priority, the first one in the array wins. If nobody is ready, it returns -1.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

struct task {
    const char *name;
    int priority;                       /* here, a larger number is more important */
    bool ready;
};

static int choose(const struct task tasks[], int count)
{
    /* TODO */
    (void)tasks;
    (void)count;
    return -1;
}

int main(void)
{
    struct task tasks[] = {
        {"display", 1, true}, {"valve", 9, true}, {"log", 1, true}, {"buttons", 5, true}
    };
    int running = choose(tasks, 4);

    while (running >= 0) {
        printf("%s\n", tasks[running].name);
        tasks[running].ready = false;           /* it has finished */
        running = choose(tasks, 4);
    }
    printf("nobody\n");
    return 0;
}
```

The output should be `valve`, `buttons`, `display`, `log`, `nobody`, one per line.

::: hint
Begin with `best = -1`. A task becomes the best one if it is ready, and if there is no best one yet or its priority is larger.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

struct task {
    const char *name;
    int priority;                       /* here, a larger number is more important */
    bool ready;
};

static int choose(const struct task tasks[], int count)
{
    int best = -1;

    for (int i = 0; i < count; i++) {
        if (tasks[i].ready && (best == -1 || tasks[i].priority > tasks[best].priority)) {
            best = i;
        }
    }
    return best;
}

int main(void)
{
    struct task tasks[] = {
        {"display", 1, true}, {"valve", 9, true}, {"log", 1, true}, {"buttons", 5, true}
    };
    int running = choose(tasks, 4);

    while (running >= 0) {
        printf("%s\n", tasks[running].name);
        tasks[running].ready = false;           /* it has finished */
        running = choose(tasks, 4);
    }
    printf("nobody\n");
    return 0;
}
```

```output for=ex2.c
valve
buttons
display
log
nobody
```

This small function is the heart of many schedulers. With `>`, the first one of two equal tasks wins. With `>=`, it would be the last one.
:::
:::

::: exercise 3 Cut it into pieces
In this program, `draw` draws six rows in one go, and the valve has to wait. Change `draw` so that each call draws only *one* row, and returns `true` when the last row has been drawn. Do not change `main`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

enum { ROWS = 6 };

static void check_valve(void)
{
    printf("valve\n");
}

/* Returns true when the whole picture is finished. */
static bool draw(void)
{
    for (int row = 0; row < ROWS; row++) {
        printf("  row %d\n", row);
    }
    return true;
}

int main(void)
{
    for (int picture = 0; picture < 2; picture++) {
        bool finished = false;

        while (!finished) {
            check_valve();
            finished = draw();
        }
        printf("picture %d finished\n", picture);
    }
    return 0;
}
```

In the output, there should be one line `valve` before each row. The second picture must begin with row 0 again.

::: hint
The number of the row must survive the end of the function. You know the word for this from [Storage durations](04-15-storage-durations.md).
:::

::: hint
After the last row, set the number back to 0, and return `true`.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { ROWS = 6 };

static void check_valve(void)
{
    printf("valve\n");
}

/* Draws one row. Returns true when the whole picture is finished. */
static bool draw(void)
{
    static int row = 0;

    printf("  row %d\n", row);
    row++;
    if (row == ROWS) {
        row = 0;
        return true;
    }
    return false;
}

int main(void)
{
    for (int picture = 0; picture < 2; picture++) {
        bool finished = false;

        while (!finished) {
            check_valve();
            finished = draw();
        }
        printf("picture %d finished\n", picture);
    }
    return 0;
}
```

```output for=ex3.c
valve
  row 0
valve
  row 1
valve
  row 2
valve
  row 3
valve
  row 4
valve
  row 5
picture 0 finished
valve
  row 0
valve
  row 1
valve
  row 2
valve
  row 3
valve
  row 4
valve
  row 5
picture 1 finished
```

The variable `i` of a loop has become a `static` variable, and the loop itself is now outside. This is the work that a preemptive scheduler saves you: there, `draw` could stay as it was.
:::
:::

::: exercise 4 How much time is left?
Write `ex4.c`. It calculates the deadline for a light barrier, as in the example with the saw. It is called with five whole numbers:

`./ex4 DISTANCE SPEED SENSOR STOP PERIOD`

- DISTANCE: from the light barrier to the blade, in millimetres
- SPEED: of the hand, in millimetres per second
- SENSOR, STOP: how long the light barrier and the brake need, in milliseconds
- PERIOD: how often the program looks at the pin, in milliseconds

For `./ex4 400 2000 15 120 50`:

```text
hand 200 ms
program 65 ms
response at most 15 ms
```

The second line is hand − SENSOR − STOP. The third one is this minus PERIOD. Round the time of the hand *down* to whole milliseconds. If the third number would be less than 1, print `too slow` in place of the third line, and end with exit status 1. Otherwise, the exit status is 0.

All numbers are from 1 to 100,000. For anything else, print `Usage: ex4 DISTANCE SPEED SENSOR STOP PERIOD` on stderr, and end with 2.

::: hint
Time is distance divided by speed. In milliseconds, it is `distance * 1000 / speed`. Multiply first.
:::

::: hint
Read the five numbers in a loop into an array, with `strtol` as in earlier chapters.
:::

::: solution
```c file=ex4.c std=gnu17 args="400 2000 15 120 50"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { DISTANCE, SPEED, SENSOR, STOP, PERIOD, COUNT };

static bool parse(const char *text, long *value)
{
    char *end = NULL;

    *value = strtol(text, &end, 10);
    return end != text && *end == '\0' && *value >= 1 && *value <= 100000;
}

int main(int argc, char *argv[])
{
    long n[COUNT] = {0};
    bool ok = argc == COUNT + 1;

    for (int i = 0; ok && i < COUNT; i++) {
        ok = parse(argv[i + 1], &n[i]);
    }
    if (!ok) {
        fprintf(stderr, "Usage: ex4 DISTANCE SPEED SENSOR STOP PERIOD\n");
        return 2;
    }

    long hand = n[DISTANCE] * 1000 / n[SPEED];
    long program = hand - n[SENSOR] - n[STOP];
    long response = program - n[PERIOD];

    printf("hand %ld ms\n", hand);
    printf("program %ld ms\n", program);
    if (response < 1) {
        printf("too slow\n");
        return 1;
    }
    printf("response at most %ld ms\n", response);
    return 0;
}
```

```output for=ex4.c
hand 200 ms
program 65 ms
response at most 15 ms
```

```output for=ex4.c args="300 2000 15 120 50" exit=1
hand 150 ms
program 15 ms
too slow
```

```output for=ex4.c args="400 0 15 120 50" exit=2
Usage: ex4 DISTANCE SPEED SENSOR STOP PERIOD
```

Why down, and not to the nearest number? 199.9 milliseconds are not 200. With a deadline, one always rounds to the side that is safe. In the second example, the light barrier is only 100 millimetres closer, and the program can no longer make it, however fast it is, as long as it looks only every 50 milliseconds.
:::
:::

::: challenge 5 Your own simulator
Write `ex5.c`. `./ex5 TIME` simulates a preemptive scheduler for TIME milliseconds (1 to 1000). It reads one task per line from standard input, the most important one first: `NAME PERIOD WORK DEADLINE`. For `./ex5 30` and the lines

```text
fast 5 2 5
slow 15 6 15
idle 30 4 12
```

it prints a picture and a report:

```text
fast     ##...##...##...##...##...##...
slow     ..###..###.......###..###.....
idle     ............###............#..
fast: worst 2 of 5, late 0
slow: worst 10 of 15, late 0
idle: worst 28 of 12, late 1
```

The rules:

- All tasks are due at 0, and then every PERIOD milliseconds. In each millisecond, the first task in the list that has something left to do runs.
- "worst" is the longest response time of all jobs that were finished, or 0 if there was none.
- A job is late if it is finished after its deadline. It is also late if it is not finished when the next job of the same task is due. In this case, the rest of the old job is dropped. What is not finished when the simulation ends is not counted at all.
- In the picture, the name is printed with `%-8s`.
- The exit status is 0 if nothing was late, otherwise 1.

NAME has at most 8 characters. PERIOD is from 1 to 1000, WORK and DEADLINE are from 1 to PERIOD. There are from 1 to 10 tasks. A line that does not follow these rules, also an empty one or one with something extra at the end, or an 11th line: `line N: wrong` on stderr and exit status 2. No task at all: `no tasks` on stderr and 2. A wrong TIME: `Usage: ex5 TIME` on stderr and 2.

::: hint
Begin with `tasks.c`. New are the reading, and counting what is late.
:::

::: hint
When a task is due and `left` is still larger than 0, the old job was not finished in time. Count this before you set `left` to the new work.
:::

::: solution
```c file=ex5.c std=gnu17 args="30" input="fast 5 2 5\nslow 15 6 15\nidle 30 4 12\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 10, LONGEST = 1000 };

struct task {
    char name[9];
    int period;
    int work;
    int deadline;
    int due;
    int left;
    int worst;
    int late;
    char picture[LONGEST + 1];
};

static struct task tasks[MOST];

static bool parse(const char *line, struct task *t)
{
    char name[10] = "";
    char rest[2] = "";

    if (sscanf(line, "%9s %d %d %d %1s", name, &t->period, &t->work, &t->deadline, rest) != 4
        || name[8] != '\0') {
        return false;
    }
    snprintf(t->name, sizeof t->name, "%.8s", name);
    return t->period >= 1 && t->period <= LONGEST && t->work >= 1 && t->work <= t->period
           && t->deadline >= 1 && t->deadline <= t->period;
}

/* One millisecond. */
static void step(int count, int now)
{
    struct task *running = NULL;

    for (int i = 0; i < count; i++) {
        struct task *t = &tasks[i];

        if (now % t->period == 0) {
            t->late += t->left > 0;             /* the old job is not finished */
            t->left = t->work;
            t->due = now;
        }
        if (running == NULL && t->left > 0) {
            running = t;
        }
        t->picture[now] = running == t ? '#' : '.';
    }
    if (running != NULL) {
        running->left--;
        if (running->left == 0) {
            int response = now + 1 - running->due;

            running->worst = response > running->worst ? response : running->worst;
            running->late += response > running->deadline;
        }
    }
}

int main(int argc, char *argv[])
{
    char line[200];
    char *end = NULL;
    long time = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int count = 0;
    int late = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || time < 1 || time > LONGEST) {
        fprintf(stderr, "Usage: ex5 TIME\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &tasks[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    if (count == 0) {
        fprintf(stderr, "no tasks\n");
        return 2;
    }
    for (int now = 0; now < time; now++) {
        step(count, now);
    }
    for (int i = 0; i < count; i++) {
        printf("%-8s %s\n", tasks[i].name, tasks[i].picture);
    }
    for (int i = 0; i < count; i++) {
        printf("%s: worst %d of %d, late %d\n", tasks[i].name, tasks[i].worst, tasks[i].deadline,
               tasks[i].late);
        late += tasks[i].late;
    }
    return late > 0;
}
```

```output for=ex5.c stream=stdout
fast     ##...##...##...##...##...##...
slow     ..###..###.......###..###.....
idle     ............###............#..
fast: worst 2 of 5, late 0
slow: worst 10 of 15, late 0
idle: worst 28 of 12, late 1
```

```output for=ex5.c stream=stdout args="20" input="a 4 2 4\nb 5 3 5\n" exit=1
a        ##..##..##..##..##..
b        ..##..##..##..##..##
a: worst 2 of 4, late 0
b: worst 5 of 5, late 2
```

```output for=ex5.c stream=stdout args="20" input="valve 10 1 5\n" exit=0
valve    #.........#.........
valve: worst 1 of 5, late 0
```

```output for=ex5.c args="20" input="a 4 5 4\n" exit=2
a 4 5 4
line 1: wrong
```

```output for=ex5.c args="20" input="" exit=2
no tasks
```

```output for=ex5.c args="0" input="" exit=2
Usage: ex5 TIME
```

Try your own numbers with it. In the second example, `a` needs 2 of 4 milliseconds and `b` 3 of 5. This is 50 and 60 percent, together 110 percent. No scheduler in the world can manage this. But in the first example, the tasks need only 40 + 40 + 13 = 93 percent, and `idle` is late all the same. So how can one know *beforehand* whether a set of tasks will be in time? This is the subject of a later chapter in this part, "Will it meet its deadline?".
:::
:::

## Quiz [Core]

```quiz
Q: What makes a system a real-time system?
- [ ] It is especially fast. :: A slow system can be one, if its deadlines are long.
- [x] Its results must be right, and must come before their deadline. :: Yes. The time is part of being correct.
- [ ] It knows the date and the time of day. :: This is the job of an RTC. The names are only similar.
why: Not "fast", but "certainly in time".

Q: In a video call, a picture that arrives too late is thrown away, and the call goes on. Which kind of deadline is this?
- [ ] hard :: Then one late picture would be a failure of the whole device.
- [ ] soft :: Then the late picture would still be shown.
- [x] firm :: Yes. A late result is worthless, but a few misses can be tolerated.
why: Ask first whether a miss is a failure, then whether the result is still useful.

Q: A super loop has jobs of 1, 4 and 20 milliseconds. How long is the worst response time of the first one?
- [x] 25 milliseconds :: Yes. All others once, and the job itself: 4 + 20 + 1.
- [ ] 1 millisecond :: This is only its own work, without waiting.
- [ ] 20 milliseconds :: The other two are missing.
why: The event may come directly after the loop has asked for it.

Q: What does a preemptive scheduler change?
- [ ] All jobs are finished sooner. :: The less important ones are finished later.
- [ ] The processor has less to do. :: It even has a little more to do, for changing tasks.
- [x] A more important task no longer waits until a long one is finished. :: Yes. The long one is interrupted.
why: Tasks do not create time. They give it to the job that needs it now.

Q: A program looks at a pin every 20 ms. The job is finished at most 3 ms after it is due. How long can it take from the change of the pin until the job is finished?
- [ ] 3 ms :: The pin may have changed directly after the last look.
- [x] nearly 23 ms :: Yes. The period plus the response time.
- [ ] 20 ms :: The response time comes on top.
why: The period is part of the reaction.
```

::: summary
- A result has to be right and in time. Real time means "certainly", not "fast".
- Response time: from "due" to "finished", with waiting. Deadline: the longest one allowed.
- Hard: never late. Firm: late is worthless. Soft: late is only unpleasant.
- A deadline comes from the real world. Subtract the time of the sensor, of the brake or motor, and the period.
- Super loop: all other jobs once, plus the job itself. Cut long jobs into pieces.
- Task: a function with its own loop and its own stack. A preemptive scheduler interrupts the less important one.
- Tasks cost RAM, some time, and care with shared data.

| You see | Think of |
|---|---|
| the processor has little to do, but something is late | one long job blocks the loop |
| "ok", but the device reacts too late | the watch starts with the job, not with the event |
| a good average | ask for the worst value |
| a new feature makes something else late | in a loop, everybody waits for everybody |
:::

A preemptive scheduler takes the processor away from a function in the middle of a line, and later gives it back as if nothing had happened. How can that work? In the next chapter, you build it yourself. It is smaller than you might think.
