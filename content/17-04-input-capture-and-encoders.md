# Input capture and encoders

How fast does this wheel turn? There is a magnet on it, and a sensor stands beside it. Each time the magnet passes, the sensor makes its wire high for a moment. This happens once per turn. So you only have to measure the time between two rising edges. This time is called the **period**. And the **frequency** says how many periods there are in one second: 1 divided by the period in seconds. Its unit is the hertz (Hz).

The wheel here turns once per millisecond. A handler reads the clock at each edge, and subtracts:

| | First edge | Second edge | Measured |
|---|---|---|---|
| really | 1000.0 µs | 2000.0 µs | 1000.0 µs |
| the handler reads the clock at | 1002.1 µs | 2009.6 µs | 1007.5 µs |

The wheel turns completely evenly. And yet, the program sees it jump. The first time, the handler began 2.1 microseconds after the edge. The second time, another interrupt was in the way, and it took 9.6. The clock itself is exact. It is only read too late, and each time by a different amount.

There is a simple solution: do not let the program read the clock at all. Let the timer do it. In the same clock beat in which the edge comes, it copies its count into a register, and there, the number waits until somebody has time.

::: goals
- Explain why a time from a handler is inexact, and one from the timer is not
- Calculate period, frequency and pulse width from captured values, also across an overflow
- Say when one measures the time, and when one counts edges
- Read an encoder: how far, and in which direction?
- Recognise lost steps
:::

## The timer looks at the clock itself [Core]

This function of a timer is called **input capture**. A pin is connected to the timer. When the chosen edge comes there, three things happen at once, without the core:

1. The present count is copied into the **capture register**.
2. A flag is set.
3. If it is permitted, there is an interrupt.

The handler may come a little late now. It does not read the clock, but the capture register, and there, the right number is waiting. The handler only has to fetch it before the *next* edge comes. Otherwise, the old number is overwritten. Many timers report this with a second flag, *overcapture*.

::: mental-model The photo finish
At a race, one could have somebody stand at the finish with a stopwatch. They see the runner, think, press. Each time, this takes a little longer or shorter. So there is a camera at the finish that is triggered by the runner itself. The photo shows the clock at exactly this moment. The judge can look at it later, after a coffee. The time in it does not change any more.

**Where this breaks down:** the camera takes any number of photos. The timer has only one place for each input. The next photo overwrites the last one.
:::

QEMU has no timer with this function for our board. So the timer is simulated here, and you write what comes after it: the calculation. This is where the mistakes happen anyway.

```c file=capture.h
#ifndef CAPTURE_H
#define CAPTURE_H

#include <stdbool.h>
#include <stdint.h>

/* What the handler has to remember. Begin with {0}. */
struct capture {
    uint16_t last;                      /* the count at the last rising edge */
    bool valid;                         /* false until the first edge */
    uint16_t period;                    /* in beats. 0: not known yet */
};

/* Called at each rising edge, with the content of the capture register. */
void capture_edge(struct capture *c, uint16_t captured);

/* In tenths of a hertz. 0 if nothing is known. */
uint32_t capture_frequency(const struct capture *c, uint32_t beats_per_second);

#endif
```

```c file=capture.c std=gnu17 part
#include "capture.h"

void capture_edge(struct capture *c, uint16_t captured)
{
    if (c->valid) {
        c->period = (uint16_t)(captured - c->last);     /* right across the overflow */
    }
    c->last = captured;
    c->valid = true;
}

uint32_t capture_frequency(const struct capture *c, uint32_t beats_per_second)
{
    if (c->period == 0) {
        return 0;
    }
    return (uint32_t)(((uint64_t)beats_per_second * 10 + c->period / 2) / c->period);
}
```

```c file=wheel.c std=gnu17 with="capture.c"
#include <stdio.h>
#include "capture.h"

int main(void)
{
    /* The timer counts microseconds with 16 bits. The wheel: every 25,000. */
    const uint32_t edges[] = {10000, 35000, 60000, 85000, 110000};
    struct capture c = {0};

    for (unsigned int i = 0; i < sizeof edges / sizeof edges[0]; i++) {
        uint16_t captured = (uint16_t)edges[i];         /* the lower 16 bits */
        uint32_t f = 0;

        capture_edge(&c, captured);
        f = capture_frequency(&c, 1000000);
        printf("captured %5u, period %5u, %u.%u Hz\n", (unsigned)captured,
               (unsigned)c.period, (unsigned)(f / 10), (unsigned)(f % 10));
    }
    return 0;
}
```

```output for=wheel.c
captured 10000, period     0, 0.0 Hz
captured 35000, period 25000, 40.0 Hz
captured 60000, period 25000, 40.0 Hz
captured 19464, period 25000, 40.0 Hz
captured 44464, period 25000, 40.0 Hz
```

Look at the fourth line. The count has run over, and 19464 is *smaller* than 60000. But the difference is still right, because `uint16_t` calculates in a circle, just like the timer. The cast to `(uint16_t)` is necessary for this. Without it, C would calculate with `int`, and get -40536.

This only works if there is *at most one* overflow between two edges, or more exactly: if the period is shorter than one complete round. Here, a round has 65,536 microseconds, so 0.0655 seconds. So the wheel must have at least 1 / 0.0655 = 15.3 Hz. For a slower wheel, choose a larger prescaler, or count the overflows as well (see Deeper).

### How long is it high?

One can tell the timer to capture both edges, the rising and the falling ones. (The handler looks at the pin to find out which one it was, or one uses a capture register for each of them.) Then one can calculate more. Take a rising edge at 1000, a falling one at 1250, and the next rising one at 2000. The signal was high for 250. This is the **pulse width**. The period is 1000. So it was high for 25 percent of each period. This share is called the **duty cycle**. Many sensors tell their measurement in exactly this way. And radio receivers for model cars deliver a pulse of 1 to 2 milliseconds for each channel, 50 times per second: 1.5 means that the stick of the remote control is in the middle.

## Measure the time or count the edges? [Core]

There are two ways to a frequency:

- **Measure the period:** the time between two edges. Good for slow signals.
- **Count the edges** in a fixed time, for example one second. Good for fast signals. (For this, one connects the signal to a timer in place of the clock. Then each edge moves the counter on by one, without any interrupt.)

How exact is each of them? Both can be wrong by one. But by one *what*? With the period, it is one microsecond, if the timer counts microseconds. With counting, it is one edge. The program calculates how many percent this is, if one counts for one second:

```c file=which.c std=gnu17
#include <stdio.h>

int main(void)
{
    const double signals[] = {2, 50, 1000, 20000, 400000};

    printf("signal in Hz   error by period   error by counting\n");
    for (int i = 0; i < 5; i++) {
        double period = 1e6 / signals[i];               /* in microseconds */

        printf("%12.0f %15.4f %% %17.4f %%\n", signals[i], 100 / period, 100 / signals[i]);
    }
    return 0;
}
```

```output for=which.c
signal in Hz   error by period   error by counting
           2          0.0002 %           50.0000 %
          50          0.0050 %            2.0000 %
        1000          0.1000 %            0.1000 %
       20000          2.0000 %            0.0050 %
      400000         40.0000 %            0.0003 %
```

For the period, 1 of 500,000 microseconds is wrong at 2 Hz, and this is nothing. For counting, 1 of 2 edges is wrong, so 50 percent. At 2 Hz, counting is useless: in one second, there are two edges, or perhaps three. At 400 kHz, the period is 2.5 steps long, and is measured as 2 or 3. At 1000 Hz, both ways are equally good. (With another clock, or another counting time, this point is somewhere else.)

```quiz
Q: A sensor in a water pipe delivers about 5 pulses per second. You want to know the flow exactly, and once per second. What do you do?
- [ ] count the pulses in one second :: 5 or 6: this is an error of 20 percent.
- [x] measure the time between two pulses :: Yes. 200,000 microseconds, with an error of one.
- [ ] make the timer faster :: With counting, the clock of the timer does not matter.
why: Slow signals: measure the time. Fast ones: count.
```

::: mistake The motor that never stops
**What you see:** the display shows 1200 revolutions per minute, although the motor has long been standing still.

**Why:** when nothing turns, no edge comes. So no new period is calculated, and the last value remains for ever. Nobody has made a mistake in calculating.

**How to avoid it:** note *when* the last edge came. If it is longer ago than, say, half a second, the speed is 0. For this, use the milliseconds from SysTick, because our timer has gone round several times in half a second. In the handler: `last_edge = ms;`, and when displaying: `if (ms - last_edge > 500)`. Every measurement that depends on events from outside needs such a time limit.
:::

## Encoders: how far, and in which direction? [Core]

With one signal, one learns how fast something turns, but not in which direction. An **encoder** solves this with two sensors. On the wheel, there is a disc with slots. The two sensors, A and B, look at the same slots, but B is placed a little further on. So B sees every slot a little later than A, by a quarter of a period:

```timeline alt="Two signals A and B, both high half of the time. B follows A by a quarter of a period."
unit: steps
A high | 0-2 high, 4-6 high, 8-10 high
B high | 1-3 high, 5-7 high, 9-11 high
```

If the wheel turns to the right, the pair AB goes through the values `00, 10, 11, 01`, and begins again. If it turns to the left, it goes through the same values the other way round. In each step, exactly *one* of the two bits changes. This is called **quadrature** encoding, because there are four steps for each period.

So one needs to know only two things: the old pair, and the new one. With two bits each, there are 16 combinations, and they fit into a small table:

| From \ to | `00` | `01` | `10` | `11` |
|---|---|---|---|---|
| `00` | 0 | -1 | +1 | ? |
| `01` | +1 | 0 | ? | -1 |
| `10` | -1 | ? | 0 | +1 |
| `11` | ? | +1 | -1 | 0 |

A `?` means: both bits have changed at the same time. This is impossible with a turning wheel. So a step must have been lost in between, and nobody knows in which direction.

```c file=encoder.h
#ifndef ENCODER_H
#define ENCODER_H

#include <stdbool.h>

/* Begin with {0}, and call encoder_update once with the present levels. */
struct encoder {
    int position;                       /* in quarter steps */
    int errors;                         /* both bits changed at once */
    unsigned int state;                 /* A and B, as a number from 0 to 3 */
    bool known;
};

void encoder_update(struct encoder *e, bool a, bool b);

#endif
```

```c file=encoder.c std=gnu17 part
#include "encoder.h"

enum { LOST = 2 };

void encoder_update(struct encoder *e, bool a, bool b)
{
    static const signed char table[4][4] = {
        {0, -1, 1, LOST},
        {1, 0, LOST, -1},
        {-1, LOST, 0, 1},
        {LOST, 1, -1, 0}
    };
    unsigned int state = (unsigned int)a << 1 | (unsigned int)b;

    if (e->known) {
        int step = table[e->state][state];

        if (step == LOST) {
            e->errors++;
        } else {
            e->position += step;
        }
    }
    e->state = state;
    e->known = true;
}
```

```c file=turn.c std=gnu17 with="encoder.c"
#include <stdio.h>
#include "encoder.h"

int main(void)
{
    /* right, right, right, right, left, left, then one is missed */
    const char *const pairs[] = {"00", "10", "11", "01", "00", "01", "11", "00"};
    struct encoder e = {0};

    for (int i = 0; i < 8; i++) {
        encoder_update(&e, pairs[i][0] == '1', pairs[i][1] == '1');
        printf("%s: position %d, errors %d\n", pairs[i], e.position, e.errors);
    }
    return 0;
}
```

```output for=turn.c
00: position 0, errors 0
10: position 1, errors 0
11: position 2, errors 0
01: position 3, errors 0
00: position 4, errors 0
01: position 3, errors 0
11: position 2, errors 0
00: position 2, errors 1
```

Cheap encoders, such as the knobs for volume, have metal contacts in place of light sensors, and these bounce like buttons. But this method does not need to be debounced. If contact A bounces while B is quiet, the pair goes back and forth between two neighbours: +1, -1, +1. In the end, the position is right. 

### The timer can do this, too

Take a motor with 1000 slots in its disc and 3000 turns per minute, so 50 per second. Each slot gives 4 steps. These are 200,000 steps per second. No handler can keep up with this. So many timers have an **encoder mode**: A and B go directly into the timer, and it counts up or down by itself, with exactly the table from above built in hardware. The program only reads the counter now and then.

The counter has 16 bits, and runs over. But if you read it often enough, you know how to deal with this: the difference as a signed number.

```c
/* static: uint16_t last; int32_t position; */
uint16_t now = (uint16_t)TIMER_VALUE;               /* the counter of the timer */
int16_t moved = (int16_t)(uint16_t)(now - last);    /* forward or backward */

position += moved;
last = now;
```

This is right as long as the wheel has moved by less than 32,768 steps between two readings. (The conversion of large values into `int16_t` is implementation-defined. GCC wraps around, as wished here.)

::: fun-fact A wheel for each direction
The first computer mouse, from Douglas Engelbart's laboratory in the 1960s, was a wooden box with two wheels: one for left and right, one for forward and backward. In the ball mice that later stood on every desk, a rubber ball turned two small rollers. On each of them, there was a disc with slots, and beside it two small lights with light sensors, slightly apart. This is exactly an encoder with A and B, one for each direction. Whoever used such a mouse also remembers cleaning the rollers.
:::

::: tip Which way is right?
If the position counts backwards, simply exchange A and B, in the wiring or in the program. This happens with about half of all devices. So make the direction a setting from the beginning, and do not search for a mistake in your table.
:::

::: in-firmware Lost steps
If `errors` is not 0, your program calls `encoder_update` too rarely, or there are disturbances on the wires. The position is then wrong, and *remains* wrong, because an encoder only tells changes. That is why machines drive to a fixed point at the start (*homing*): a switch at the end of the rail says "here is zero". Many encoders also have a third wire, *index*, which gives one pulse per revolution. Between two of these pulses, the position must have changed by exactly one full turn. If it has not, one knows that steps were lost, and how many.
:::

::: wondering
**Does the chip really copy the count in the same clock beat?** Nearly. The signal first goes through a small circuit that adapts it to the clock of the chip, and this takes about two or three beats. But this delay is the same for every edge, except for one beat at most. So nearly all of it disappears in the difference.

**Could one not simply look at B whenever A rises?** Yes, B then says the direction, and many simple programs do so. But they use only one of the four steps, and if A bounces, each bounce counts as a new step. Exercise 3 shows this.
:::

## More than one round [Deeper]

For periods longer than a round of the timer, one also counts the overflows, in the handler of the timer. The full time is `overflows * 65536 + captured`. This looks simple, but it has a famous trap. If the edge comes almost at the same time as the overflow, the handler sees *both* flags. Did the edge come before or after it?

```c file=extend.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* The handler sees a captured value. overflow_waiting: the overflow flag is
   also set, and has not been counted yet. */
static uint32_t full_time(uint32_t overflows, uint16_t captured, bool overflow_waiting)
{
    if (overflow_waiting && captured < 0x8000) {
        overflows++;                    /* small number: the edge came after it */
    }
    return overflows << 16 | captured;
}

int main(void)
{
    printf("%u\n", (unsigned)full_time(1, 65530, true));    /* before the overflow */
    printf("%u\n", (unsigned)full_time(1, 5, true));        /* after it */
    printf("%u\n", (unsigned)full_time(2, 5, false));       /* already counted */
    return 0;
}
```

```output for=extend.c
131066
131077
131077
```

The captured number itself gives the answer. A large one such as 65,530 belongs to the end of the old round. A small one such as 5 belongs to the beginning of the new one. The border `0x8000` is half a round. So this works as long as the handler is less than half a round late. Without this `if`, a measurement is wrong by 65,536 now and then, always when both come together. One can search for such a mistake for weeks.

Other extras of many timers: a **filter** accepts an edge only if the level remains the same for some beats. And in a mode that is often called **PWM input**, one pin is connected to two capture registers, one for each edge. Then period and pulse width are there without any calculation.

## Exercises [Core]

Save your answers in `my-work/17-04/`.

::: exercise 1 Around the corner
What does this program print? Calculate the third line on paper.

```c file=ex1.c std=gnu17
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t captured[] = {10, 110, 210, 54, 154};     /* a timer with 8 bits */

    for (int i = 1; i < 5; i++) {
        uint8_t period = (uint8_t)(captured[i] - captured[i - 1]);

        printf("%u\n", (unsigned)period);
    }
    return 0;
}
```

What would happen if the real period were 300?

::: hint
`54 - 210` is -156. How many times 256 do you have to add to get a number from 0 to 255?
:::

::: solution
```output for=ex1.c
100
100
100
100
```

-156 + 256 = 100. With a period of 300, the program would see 44, because one complete round is missing. No calculation can bring it back. So the timer must be slower, or have more bits.
:::
:::

::: exercise 2 The duty cycle
Complete `duty`. It gets three captured values: a rising edge, the falling edge after it, and the next rising edge. It returns for how many percent of the period the signal was high, rounded to the nearest whole number. The period is the time from one rising edge to the next. The timer has 16 bits, and may run over in between. If the period is 0, it returns -1.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static int duty(uint16_t rise, uint16_t fall, uint16_t next_rise)
{
    /* TODO */
    (void)rise;
    (void)fall;
    (void)next_rise;
    return 0;
}

int main(void)
{
    printf("%d\n", duty(1000, 1250, 2000));
    printf("%d\n", duty(65000, 464, 1000));
    printf("%d\n", duty(65000, 65010, 60000));
    printf("%d\n", duty(5, 5, 5));
    printf("%d\n", duty(0, 1, 3));
    return 0;
}
```

::: hint
High time and period are two differences. Calculate both as `uint16_t`, and then the percentage as `uint32_t`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static int duty(uint16_t rise, uint16_t fall, uint16_t next_rise)
{
    uint16_t high = (uint16_t)(fall - rise);
    uint16_t period = (uint16_t)(next_rise - rise);

    if (period == 0) {
        return -1;
    }
    return (int)((high * 100u + period / 2u) / period);
}

int main(void)
{
    printf("%d\n", duty(1000, 1250, 2000));
    printf("%d\n", duty(65000, 464, 1000));
    printf("%d\n", duty(65000, 65010, 60000));
    printf("%d\n", duty(5, 5, 5));
    printf("%d\n", duty(0, 1, 3));
    return 0;
}
```

```output for=ex2.c
25
65
0
-1
33
```

In the second line, the high time is 464 + 536 = 1000, and the period 1536. The third one is nearly a whole round long (60,536), and only 10 beats of it are high, so 0 percent.
:::
:::

::: exercise 3 The knob that jumps
This program is to read an encoder. It turns 8 quarter steps to the right and 4 to the left, so it should print 4. Contact A bounces once, but this must not matter. Find out what is wrong with the method, and repair `update`.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>
#include <string.h>

static int position;

/* At each rising edge of A, B says the direction. */
static void update(const char *old, const char *new)
{
    if (old[0] == '0' && new[0] == '1') {
        position += new[1] == '0' ? 4 : -4;
    }
}

int main(void)
{
    const char *const pairs[] = {
        "00", "10", "00", "10", "11", "01", "00", "10", "11", "01", "00",
        "01", "11", "10", "00"
    };

    for (size_t i = 1; i < sizeof pairs / sizeof pairs[0]; i++) {
        update(pairs[i - 1], pairs[i]);
    }
    printf("%d\n", position);
    return 0;
}
```

::: hint
How many rising edges of A are there when it bounces? And who subtracts again what was too much?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>
#include <string.h>

static int position;

/* Every single step counts, forward and backward. */
static void update(const char *old, const char *new)
{
    static const char *const order[4] = {"00", "10", "11", "01"};
    int from = 0;
    int to = 0;

    for (int i = 0; i < 4; i++) {
        from = strcmp(old, order[i]) == 0 ? i : from;
        to = strcmp(new, order[i]) == 0 ? i : to;
    }
    if (to == (from + 1) % 4) {
        position++;
    } else if (from == (to + 1) % 4) {
        position--;
    }
}

int main(void)
{
    const char *const pairs[] = {
        "00", "10", "00", "10", "11", "01", "00", "10", "11", "01", "00",
        "01", "11", "10", "00"
    };

    for (size_t i = 1; i < sizeof pairs / sizeof pairs[0]; i++) {
        update(pairs[i - 1], pairs[i]);
    }
    printf("%d\n", position);
    return 0;
}
```

```output for=ex3.c
4
```

The old version looked only at rising edges of A. When A bounced, it counted 4 twice, and the step back in between was not an edge that it looked at. The solution also shows another way without a table: write down the order once, and compare the places in it.
:::
:::

::: exercise 4 The speedometer
A bicycle has a magnet on its wheel, and the circumference of the wheel is 2.10 metres. Write `ex4.c`. Standard input contains lines of two kinds, at least one every 3 seconds:

- `edge N`: a pulse. N is the content of the capture register, 16 bits. The timer counts 10,000 beats per second.
- `show N`: somebody looks at the display. N is the present count of the same timer.

At `show`, print the speed: `21.6 km/h`, with one decimal place. If there were fewer than two pulses so far, `0.0 km/h`. If the last pulse came more than 3 seconds ago (30,000 beats), `0.0 km/h` as well, and the next pulse is a first one again. (The counter goes round after 6.5 seconds. Because at least every 3 seconds something happens, the program always notices in time that a pulse is too old.)

A wrong line, or N above 65,535: `line N: wrong` on stderr and exit status 2. A period of 0 is ignored: the pulse is treated as if it had not come.

::: hint
Metres per second is `2.10 * 10000 / period`. One m/s is 3.6 km/h.
:::

::: hint
At `edge`, check as well whether the last pulse is more than 30,000 beats ago. Then it does not give a valid period.
:::

::: solution
```c file=ex4.c std=gnu17 input="show 0\nedge 60000\nshow 61000\nedge 63500\nshow 64000\nedge 1464\nshow 2000\nshow 31464\nshow 31465\nedge 40000\nshow 40001\nedge 43600\nshow 43601\n"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { BEATS = 10000, LIMIT = 30000 };

struct wheel {
    bool any;                                   /* there is a last pulse */
    uint16_t last;
    uint16_t period;                            /* 0: not known */
};

/* Forgets everything if the last pulse is too long ago. */
static void check_age(struct wheel *w, uint16_t now)
{
    if (w->any && (uint16_t)(now - w->last) > LIMIT) {
        w->any = false;
        w->period = 0;
    }
}

int main(void)
{
    struct wheel w = {0};
    char line[100];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char word[8] = "";
        char rest[2] = "";
        unsigned int n = 0;

        number++;
        if (sscanf(line, "%7s %u %1s", word, &n, rest) != 2 || n > UINT16_MAX
            || (strcmp(word, "edge") != 0 && strcmp(word, "show") != 0)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        uint16_t now = (uint16_t)n;

        check_age(&w, now);
        if (word[0] == 's') {
            double speed = w.period == 0 ? 0 : 2.10 * BEATS / w.period * 3.6;

            printf("%.1f km/h\n", speed);
        } else if (!w.any || now != w.last) {
            w.period = w.any ? (uint16_t)(now - w.last) : 0;
            w.last = now;
            w.any = true;
        }
    }
    return 0;
}
```

```output for=ex4.c stream=stdout
0.0 km/h
0.0 km/h
21.6 km/h
21.6 km/h
21.6 km/h
0.0 km/h
0.0 km/h
21.0 km/h
```

```output for=ex4.c input="edge 70000\n" exit=2
edge 70000
line 1: wrong
```

Between the two pulses with 63500 and 1464, the counter has run over, and the period is still 3500. After exactly 30,000 beats, the old speed is still shown, and one beat later, it is 0.
:::
:::

::: challenge 5 A knob with a feeling for speed
Whoever turns a knob slowly wants to set something exactly. Whoever turns it quickly wants to go far. Write `ex5.c`, a volume control with an encoder. It reads lines `TIME AB` from standard input, for example `1200 10`: the time in milliseconds (rising, from 0 to 1,000,000,000), and the new levels. The first line is the starting position. If it is not `00`, the first movement counts only from the next `00` on.

The knob has a *detent*: it clicks into place every 4 quarter steps, always at `00`. A click is a movement from `00` through 4 steps to the next `00`. Turning a little and then back to the same `00` is no click.

A click changes the volume by 1. But if the click before it went in the same direction, and was at most 50 milliseconds ago, it changes it by 5. The volume is from 0 to 100, and begins at 50. It is limited at both ends.

After each click, print `1250 ms: 51`. If a step is lost (both bits at once), print `1300 ms: lost`, and the present movement begins anew at the next `00`. At the end: `volume N, lost M`. A line with a wrong form, with a time that is smaller than the one before, or with other characters than 0 and 1 for AB: `line N: wrong` on stderr and exit status 2.

::: hint
Count the quarter steps since the last `00`. When you arrive at `00`, 4 is a click to the right, -4 one to the left, and everything else nothing. Then set it to 0.
:::

::: hint
After a lost step, ignore everything until the next `00`, and there, begin with 0.
:::

::: solution
```c file=ex5.c std=gnu17 input="0 00\n10 10\n20 11\n30 01\n40 00\n50 10\n60 11\n70 01\n80 00\n300 10\n310 00\n400 01\n410 11\n420 10\n430 00\n500 10\n510 01\n520 00\n600 10\n610 11\n620 01\n630 00\n"
#include <stdbool.h>
#include <stdio.h>

enum { LOST = 2, QUICK = 50, FAR = 5, MOST = 100, LARGEST = 1000000000 };

struct knob {
    int state;
    int steps;                                  /* since the last 00 */
    bool confused;                              /* wait for the next 00 */
    int last_direction;                         /* 0: no click so far */
    long last_time;
    int volume;
    int lost;
};

static int step_between(int from, int to)
{
    static const signed char table[4][4] = {
        {0, -1, 1, LOST}, {1, 0, LOST, -1}, {-1, LOST, 0, 1}, {LOST, 1, -1, 0}
    };

    return table[from][to];
}

static void click(struct knob *k, long now, int direction)
{
    bool quick = direction == k->last_direction && now - k->last_time <= QUICK;

    k->volume += direction * (quick ? FAR : 1);
    k->volume = k->volume < 0 ? 0 : k->volume > MOST ? MOST : k->volume;
    k->last_direction = direction;
    k->last_time = now;
    printf("%ld ms: %d\n", now, k->volume);
}

static void turn(struct knob *k, long now, int state)
{
    int step = step_between(k->state, state);

    k->state = state;
    if (step == LOST) {
        k->lost++;
        k->confused = true;
        printf("%ld ms: lost\n", now);
    } else {
        k->steps += step;
    }
    if (state == 0) {
        if (!k->confused && (k->steps == 4 || k->steps == -4)) {
            click(k, now, k->steps / 4);
        }
        k->steps = 0;
        k->confused = false;
    }
}

int main(void)
{
    struct knob k = {.volume = 50};
    char line[100];
    long before = 0;
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        long now = 0;
        char a = 0;
        char b = 0;
        char rest[2] = "";

        number++;
        if (sscanf(line, "%ld %c%c %1s", &now, &a, &b, rest) != 3 || now < before
            || now > LARGEST || (a != '0' && a != '1') || (b != '0' && b != '1')) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        int state = (a - '0') * 2 + (b - '0');

        if (number == 1) {
            k.state = state;
            k.confused = state != 0;
        } else {
            turn(&k, now, state);
        }
        before = now;
    }
    printf("volume %d, lost %d\n", k.volume, k.lost);
    return 0;
}
```

```output for=ex5.c stream=stdout
40 ms: 51
80 ms: 56
430 ms: 55
510 ms: lost
630 ms: 56
volume 56, lost 1
```

```output for=ex5.c input="0 00\n5 2\n" exit=2
0 00
5 2
line 2: wrong
```

The second click comes 40 milliseconds after the first one, so it counts 5. The little wobble at 300 changes nothing. This is what a good knob feels like, and it is only a few lines of C.
:::
:::

## Quiz [Core]

```quiz
Q: What does input capture do better than reading the clock in the handler?
- [ ] It needs no timer :: It is a function of the timer.
- [ ] It makes the handler faster :: The handler takes as long as before.
- [x] The time is right, no matter how late the handler comes :: Yes. The timer has written it down at the edge.
why: The number waits in the capture register. It only must be fetched before the next edge.

Q: A `uint16_t` timer captures 65,000 and then 500. What is the period?
- [ ] -64,500 :: This is what one gets when calculating with `int`.
- [x] 1036 :: Yes. 536 up to the overflow, and 500 after it.
- [ ] 64,500 :: This would be the other way round.
why: Cast the difference to `uint16_t`. The circle of the type is the circle of the timer.

Q: The pair AB changes from `10` to `01`. What does this mean?
- [ ] one step to the right :: From `10`, this would be `11`.
- [ ] two steps to the right :: Or to the left. Nobody can know this.
- [x] A step was lost :: Yes. Both bits at the same time do not occur when a wheel turns.
why: Count such cases. They say that you ask too rarely.

Q: Why does an encoder need no debouncing?
- [x] Bouncing gives +1 and -1 in turn, and this cancels out :: Yes. It moves between two neighbours.
- [ ] Its contacts do not bounce :: Mechanical ones bounce like buttons.
- [ ] The timer is too slow to see it :: A handler would see it.
why: This is only so if one counts every step, and not only one edge.

Q: The wheel stands still. What does the program show if it only calculates at edges?
- [ ] 0 :: For this, somebody would have to notice that nothing comes.
- [ ] an overflow :: Nothing is calculated any more.
- [x] the last speed, for ever :: Yes. No edge, no new value.
why: "No event" is also a piece of information. It needs a time limit.
```

::: summary
- Input capture: at the edge, the timer copies its count by itself. The handler may come later.
- Period = difference as an unsigned number with the width of the timer. This is right across one overflow.
- Slow signals: measure the period. Fast ones: count edges in a fixed time.
- An encoder has two shifted signals. Old pair and new pair give +1, -1, or "lost".
- Without edges, there are no new values. So always check how old the last one is.

| You want | Way |
|---|---|
| exact time of an edge | input capture |
| speed of a slow wheel | time between two edges |
| frequency of a fast signal | count edges, with the signal as the clock |
| position and direction | encoder, for fast ones in hardware |
| an absolute position | homing or index |
:::

A timer can note when something happens outside. It can also do the opposite: change a pin at an exact moment, again and again, without the program. With this, a pin that knows only "on" and "off" suddenly becomes "a little on". The [next chapter](17-05-pwm.md) dims a lamp.
