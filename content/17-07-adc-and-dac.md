# ADC and DAC

Every audio CD contains 44,100 numbers per second for each ear. Not 40,000, and not 50,000. Who invents such a number?

At the end of the 1970s, there was sound as numbers, but no device that could store so many of them. A computer disk was far too small and too expensive. What did exist was the video recorder. It could store that much, and every studio could buy one. So engineers built a box that turned the numbers into a black and white picture: a pattern of light and dark dots. An ordinary video recorder recorded this picture, as if it were a film.

A television picture has fixed lines. In 60 pictures per second, 245 lines each were usable, and three numbers fitted into each line. 60 x 245 x 3 is 44,100. When the CD came later, the studios already had their recordings on such video tapes. If the CD had used another number, they would have had to convert everything. So the CD took over the number.

But one thing was necessary first, with the video recorder as with the CD: the sound, a voltage that goes up and down, had to become numbers. How many numbers one takes per second is called the **sampling rate**. The work is done by a part that is also in nearly every microcontroller, the ADC. The way back is done by a DAC. This chapter is about both, and about how much one may believe the numbers.

::: goals
- Convert a number from an ADC into a voltage, and a voltage into a temperature
- Say how large one step is, and why more bits do not automatically help
- Choose the sampling rate, and recognise false slow waves (aliasing)
- Calm a noisy measurement: average, median, low-pass
- Create a voltage with a DAC
:::

## Voltages become numbers [Core]

An **ADC** (*analog-to-digital converter*) measures the voltage at a pin, and delivers a whole number. It compares the voltage with a known one, the **reference voltage**, often 3.3 volts. With 12 bits, there are 4096 possible numbers: 0 means 0 volts, and 4095 means (nearly) 3.3 volts.

The number of bits is called **resolution**. It says how large one step is: 3.3 V / 4096 = 0.8 millivolts.

```layers alt="A sensor turns a temperature into a voltage. The ADC turns the voltage into a number. The program turns the number into millivolts and then into a temperature."
**Sensor** | 25.0 degrees become 750 mV
**ADC**, 12 bits, 3300 mV | 750 mV become 931
**Program** | 931 becomes 750 mV, and this becomes 25.0 degrees
```

::: mental-model A ruler with 4096 marks
An ADC is a ruler that is as long as the reference voltage. It has 4096 marks. You hold it beside the voltage, and read the mark that is just below it. What lies between two marks, it cannot see.

**Where this breaks down:** a ruler always has the same length. But the reference voltage is often simply the supply of the chip. If this drops from 3.3 to 3.2 volts because a motor starts, the ruler becomes shorter, and *all* measurements become larger, although nothing has changed at the pin.
:::

In the program, one calculates back. In whole millivolts, no floating point is necessary:

```c file=volts.c std=gnu17
#include <stdint.h>
#include <stdio.h>

enum { REFERENCE = 3300, STEPS = 4096 };        /* millivolts, 12 bits */

static uint32_t to_millivolts(uint32_t raw)
{
    return (raw * REFERENCE + STEPS / 2) / STEPS;
}

/* A sensor of the type TMP36: 750 mV at 25 degrees, and 10 mV per degree. */
static int to_tenths(uint32_t millivolts)
{
    return (int)millivolts - 750 + 250;         /* 1 mV is a tenth of a degree */
}

int main(void)
{
    const uint32_t raw[] = {0, 1, 931, 932, 2048, 4095};

    for (int i = 0; i < 6; i++) {
        uint32_t mv = to_millivolts(raw[i]);

        printf("%4u: %4u mV, %d tenths of a degree\n", (unsigned)raw[i], (unsigned)mv,
               to_tenths(mv));
    }
    return 0;
}
```

```output for=volts.c
   0:    0 mV, -500 tenths of a degree
   1:    1 mV, -499 tenths of a degree
 931:  750 mV, 250 tenths of a degree
 932:  751 mV, 251 tenths of a degree
2048: 1650 mV, 1150 tenths of a degree
4095: 3299 mV, 2799 tenths of a degree
```

Look at the two lines with 931 and 932. One step of the ADC is 0.8 millivolts, and with this sensor, 1 millivolt is a tenth of a degree. So one step is a little less than a tenth of a degree. A smaller change of the temperature remains invisible. And only about half of the 4096 steps are ever used, because this sensor delivers at most about 1.8 volts.

### How the ADC works

Most ADCs in microcontrollers work by guessing, like the number game at the beginning of this book. First: is the voltage at least half of the reference? If yes: at least three quarters? If no: at least one quarter? And so on. Each question halves the range. With 12 questions, it finds one of 4096 numbers. (You know this as binary search. In the manual, it is called *SAR*.) Each question costs a clock beat, so a measurement takes about a microsecond.

A chip has one ADC, or two or three, but it can measure at 10 or 20 pins. A switch inside connects one of them to the ADC at a time. Such an input is called a **channel**.

During the measurement, the voltage must stand still. So a tiny capacitor is first connected to the pin for a moment (*sampling*), then disconnected, and the ADC measures the voltage of this capacitor in peace. This is why there is a setting for the **sampling time**.

::: mistake The first measurement is always wrong
**What you see:** you measure two pins in turn. The value of the second one depends on what is at the first one.

**Why:** both pins use the same small capacitor. It still has the voltage of the first pin, and needs time to take over the new one. Some sensors are weak, and can fill it only slowly, like a thin water pipe that fills a bucket. Then the sampling time is over while the capacitor is still halfway.

**How to avoid it:** choose a longer sampling time. Its price is only some microseconds. As a quick test: measure the same pin twice, one after the other. If the two values are very different, it was too short.
:::

## A driver for an ADC [Core]

QEMU has no ADC for our board. So we take simulated registers again. The pin itself must be in the mode "analog", as you know from [GPIO](17-01-gpio.md). One chooses a channel, starts the ADC, waits for a flag, and fetches the result:

```c file=adc.h
#ifndef ADC_H
#define ADC_H

#include <stdbool.h>
#include <stdint.h>

struct adc {
    volatile uint32_t control;          /* bit 0: on, bit 1: start (goes back to 0) */
    volatile uint32_t channel;          /* 0 to 15 */
    volatile uint32_t state;            /* bit 0: finished; reading DATA deletes it */
    volatile uint32_t data;
};

enum { ADC_ON = 1u << 0, ADC_START = 1u << 1, ADC_FINISHED = 1u << 0 };

/* false if the ADC does not answer in time. */
bool adc_read(struct adc *a, unsigned int channel, uint16_t *value);

/* What the hardware does meanwhile. On the chip, this function is empty. */
void adc_hardware(struct adc *a);

#endif
```

```c file=adc.c std=gnu17 part
#include "adc.h"

enum { PATIENCE = 1000 };

bool adc_read(struct adc *a, unsigned int channel, uint16_t *value)
{
    a->channel = channel;
    a->control = ADC_ON | ADC_START;
    for (int i = 0; i < PATIENCE; i++) {
        adc_hardware(a);
        if (a->state & ADC_FINISHED) {
            *value = (uint16_t)a->data;
            return true;
        }
    }
    return false;                               /* no clock? broken? */
}
```

```c file=test-adc.c std=gnu17 with="adc.c"
#include <assert.h>
#include <stdio.h>
#include "adc.h"

static uint16_t voltages[16];                   /* what is at the pins */
static int beats;
static bool broken;

/* A measurement takes 14 beats: 2 for sampling, 12 for the questions. */
void adc_hardware(struct adc *a)
{
    if (broken || (a->control & ADC_START) == 0) {
        return;
    }
    beats++;
    if (beats == 14) {
        a->data = voltages[a->channel];
        a->state = ADC_FINISHED;
        a->control = ADC_ON;
        beats = 0;
    }
}

int main(void)
{
    struct adc a = {0};
    uint16_t value = 0;

    voltages[3] = 931;
    assert(adc_read(&a, 3, &value) && value == 931);
    a.state = 0;                                /* reading has deleted the flag */
    broken = true;
    assert(!adc_read(&a, 3, &value));
    printf("one value read, one failure noticed\n");
    return 0;
}
```

```output for=test-adc.c
one value read, one failure noticed
```

The important thing about it is `PATIENCE`. If one writes `while (!finished) { }`, and the clock of the ADC is not switched on, the whole device stands still for ever. Every waiting loop in a driver needs a limit, and a way to tell others that it has failed.

Usually, one does not let the core wait at all. A timer starts the measurement regularly, and an interrupt fetches the result. In [DMA](17-13-dma.md), you will see an even better way.

## How often? [Core]

You measure a signal at certain moments. What happens between them, you do not know. What can go wrong?

```c file=alias.c std=gnu17 flags="-lm"
#include <math.h>
#include <stdio.h>

static const double TURN = 6.283185307179586;   /* 2 pi */

int main(void)
{
    /* A vibration of 9 Hz, measured 10 times per second. */
    for (int i = 0; i <= 10; i++) {
        double t = i / 10.0;
        int fast = (int)lround(10 * sin(TURN * 9 * t));
        int slow = (int)lround(-10 * sin(TURN * 1 * t));     /* upside down */

        printf("%.1f s: 9 Hz gives %3d, 1 Hz gives %3d\n", t, fast, slow);
    }
    return 0;
}
```

```output for=alias.c
0.0 s: 9 Hz gives   0, 1 Hz gives   0
0.1 s: 9 Hz gives  -6, 1 Hz gives  -6
0.2 s: 9 Hz gives -10, 1 Hz gives -10
0.3 s: 9 Hz gives -10, 1 Hz gives -10
0.4 s: 9 Hz gives  -6, 1 Hz gives  -6
0.5 s: 9 Hz gives   0, 1 Hz gives   0
0.6 s: 9 Hz gives   6, 1 Hz gives   6
0.7 s: 9 Hz gives  10, 1 Hz gives  10
0.8 s: 9 Hz gives  10, 1 Hz gives  10
0.9 s: 9 Hz gives   6, 1 Hz gives   6
1.0 s: 9 Hz gives   0, 1 Hz gives   0
```

Both columns are the same! If you measure a vibration of 9 Hz ten times per second, you see one of 1 Hz (turned upside down). It does not exist, and there is no way to find this out from the numbers afterwards. This is called **aliasing**: a fast signal appears under a false name.

Why 1? Between two measurements, the fast wave makes nearly a whole vibration, only a tenth is missing. So each time, you see it a tenth *earlier* than before. Its false frequency is the distance to the sampling rate: 10 - 9 = 1. And a vibration of exactly 10 Hz would always be at the same place when you look. You would see a constant value, so 0 Hz.

You know this from films. A film takes 24 pictures per second. If the wheel of a car makes nearly a full turn between two pictures, it seems to turn slowly backwards.

The rule against it: **measure at least more than twice as fast as the fastest vibration in the signal.** (This is the *sampling theorem* of Nyquist and Shannon.) People hear up to 20,000 Hz. So a CD needs more than 40,000 numbers per second, and 44,100 is enough.

But what if there is something faster in it that you do not even want, such as interference from a motor? Then it appears as a false slow signal in your measurement. No program can remove it any more. So one needs a filter *before* the ADC, in the simplest case a resistor and a capacitor. The capacitor needs time to be filled through the resistor, so quick changes hardly get through.

```quiz
Q: You measure a temperature sensor 50 times per second. From the power lines in the wall, its signal has caught a small disturbance of 50 Hz. What do you see of the disturbance?
- [ ] a vibration of 50 Hz :: For this, you would have to measure more than 100 times per second.
- [x] The temperature is wrong by the same amount all the time :: Yes. You always hit the same place of the wave.
- [ ] nothing, it is too fast :: It does not disappear. It gets a false name.
why: 50 - 50 = 0 Hz. Nobody can explain this wrong temperature by looking at the numbers.
```

## Noise [Core]

Even if nothing changes at the pin, the last digits jump: 931, 933, 930, 931, 947, 932. This is **noise**. A part of it comes from the ADC itself, and a part from the rest of the chip, which switches millions of times per second. So 12 bits in the manual are often only 10 that one can believe.

Three simple means help, and each one is good at something else:

```c file=calm.c std=gnu17
#include <stdio.h>
#include <stdlib.h>

enum { COUNT = 5 };

static int average(const int *v)
{
    int sum = 0;

    for (int i = 0; i < COUNT; i++) {
        sum += v[i];
    }
    return (sum + COUNT / 2) / COUNT;
}

static int by_value(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

/* The one in the middle after sorting. */
static int median(const int *v)
{
    int copy[COUNT];

    for (int i = 0; i < COUNT; i++) {
        copy[i] = v[i];
    }
    qsort(copy, COUNT, sizeof copy[0], by_value);
    return copy[COUNT / 2];
}

int main(void)
{
    const int calm[COUNT] = {931, 933, 930, 931, 932};
    const int spike[COUNT] = {931, 933, 3900, 931, 932};

    printf("calm:  average %d, median %d\n", average(calm), median(calm));
    printf("spike: average %d, median %d\n", average(spike), median(spike));
    return 0;
}
```

```output for=calm.c
calm:  average 931, median 931
spike: average 1525, median 932
```

- The **average** calms small, even noise. But a single spike pulls it far away.
- The **median** does not care about a single spike at all.
- And for a continuous stream, there is a filter that needs only one variable, the **low-pass**: the filtered value moves towards each new one, but only by a part of the distance, for example an eighth.

```c file=lowpass.c std=gnu17
#include <stdio.h>

int main(void)
{
    const int raw[] = {800, 800, 1600, 1600, 1600, 1600, 1600, 1600};
    int state = raw[0] * 8;                     /* times 8: keeps the fractions */

    for (int i = 0; i < 8; i++) {
        state += raw[i] - state / 8;
        printf("%d ", state / 8);
    }
    printf("\n");
    return 0;
}
```

```output for=lowpass.c
800 800 900 987 1064 1131 1189 1241
```

How does the line with `state` do this? `state` contains 8 times the filtered value. The filtered value is `state / 8`. The distance to the new value is `raw - state / 8`, and one should move by an eighth of it. But since `state` is 8 times as large, the movement is also 8 times as large, and this is the whole distance. So nothing has to be divided, and no fraction gets lost.

The jump from 800 to 1600 arrives slowly. This is the price of every filter: **calm costs time.** After 6 steps, it has done only a little more than half. If you had to switch off a motor because of too much heat, this would perhaps be too late.

::: mistake The fan that cannot decide
**What you see:** the fan is to go on at 40 degrees. At 39.9 to 40.1, it goes on and off several times per second.

**Why:** the value is not exactly at the limit, but dances around it because of the noise. And each crossing switches.

**How to avoid it:** two limits, one for on and one for off, as in your thermostat since Part 3. It is called *hysteresis*. A filter alone only makes the problem rarer.
:::

::: tip More bits out of noise
If the noise is at least as large as one step, one can win resolution by measuring many times. Add up 16 measurements with 12 bits. The sum is up to 16 times as large, so it has 16 bits. But the noise is in it as well, and only 14 of them are worth anything. So divide by 4, and you have a number with 14 bits in place of 12. (Each additional bit needs 4 times as many measurements.) This is called *oversampling*. Without noise, it does not work, because then the same number comes 16 times.
:::

## The way back: DAC [Core]

A **DAC** (*digital-to-analog converter*) does the opposite: you write a number into a register, and the corresponding voltage appears at a pin. With 12 bits and 3.3 volts, 2048 gives 1.65 volts.

With this, one can create a sound. One calculates the values of one vibration in advance, and puts them into a table. A timer then comes regularly, and its handler writes the next value from the table to the DAC. This program calculates such a table, and draws it. (The time goes from top to bottom.)

```c file=sine.c std=gnu17 flags="-lm"
#include <math.h>
#include <stdio.h>

enum { POINTS = 16, MIDDLE = 2048, HEIGHT = 2047 };

int main(void)
{
    for (int i = 0; i < POINTS; i++) {
        int value = MIDDLE + (int)lround(HEIGHT * sin(6.283185307179586 * i / POINTS));

        printf("%4d %*s\n", value, 1 + value / 100, "*");
    }
    return 0;
}
```

```output for=sine.c
2048                     *
2831                             *
3495                                   *
3939                                        *
4095                                         *
3939                                        *
3495                                   *
2831                             *
2048                     *
1265             *
 601       *
 157  *
   1 *
 157  *
 601       *
1265             *
```

A voltage below 0 is impossible, so the wave lies around the middle. For a note of 440 Hz with 16 points, there must be 16 x 440 = 7040 timer interrupts per second. (From the points, one can also hear the steps between them, as a rough sound. A low-pass behind the pin smooths them.)

Many small chips have no DAC. There, one takes [PWM](17-05-pwm.md) with a resistor and a capacitor behind it.

::: in-firmware What to measure first
Many ADCs have two hidden channels: a temperature sensor in the chip, and a fixed internal voltage, for example 1.21 volts. This internal voltage is very useful, because it always stays the same, even if the supply changes. If the supply is the reference, the ADC gives `raw = 1210 mV x 4096 / supply`. Turned round, this is `supply = 1210 mV x 4096 / raw`. So by measuring the internal voltage, you learn how long your ruler is at the moment. So a device with a battery notices that the battery is getting weak, and can correct all other measurements.
:::

::: wondering
**Why 4096 and not 4095 when converting?** With 12 bits, there are 4096 steps of the same size, and the number says in which one the voltage lies. So one divides by 4096. The difference is tiny, and you will see both in real programs. Much larger is the error of the reference voltage, often 1 percent or more.

**How exact is the internal temperature sensor?** Not very. Without calibration, it can be wrong by several degrees. And it measures the chip, which is warmer than the room.
:::

## Offset, gain and calibration [Deeper]

If one compares many ADCs, each one is wrong in its own way, but mostly in a simple one: it is shifted a little (*offset*), and its scale is a little too long or too short (*gain*). Both can be corrected with two known points. If the raw value is 20 at 0 mV, and 3920 at 3000 mV, everything between them lies on the straight line through these two:

```c file=calibrate.c std=gnu17
#include <stdio.h>

enum { RAW_LOW = 20, RAW_HIGH = 3920, MV_LOW = 0, MV_HIGH = 3000 };

static int to_millivolts(int raw)
{
    return MV_LOW + (raw - RAW_LOW) * (MV_HIGH - MV_LOW) / (RAW_HIGH - RAW_LOW);
}

int main(void)
{
    printf("%d %d %d\n", to_millivolts(20), to_millivolts(1970), to_millivolts(3920));
    return 0;
}
```

```output for=calibrate.c
0 1500 3000
```

In a factory, one measures these two points for each device, and stores them in its memory. Many chip makers have already done so for their ADC: the numbers are at a fixed address, and the manual says how to use them.

After this correction, a small error is still left, because the real curve is not a perfectly straight line. (In the data sheet, this is called *INL*.) To correct it as well, one would need a table with many points.

## Exercises [Core]

Save your answers in `my-work/17-07/`.

::: exercise 1 Eight bits
Here, an ADC with only 8 bits and a reference of 5000 mV is used. What does the program print?

```c file=ex1.c std=gnu17
#include <stdio.h>

int main(void)
{
    const int raw[] = {0, 1, 51, 128, 255};

    for (int i = 0; i < 5; i++) {
        printf("%d\n", raw[i] * 5000 / 256);
    }
    return 0;
}
```

How large is one step? And why does it never print 5000?

::: hint
5000 / 256 is about 19.5.
:::

::: solution
```output for=ex1.c
0
19
996
2500
4980
```

One step is 19.5 mV. The largest number, 255, stands for everything from 4980 mV up to 5000 mV and above. So a reading of 255 also means: "perhaps it is more, and I cannot see it." Whoever gets the largest number should always be suspicious.
:::
:::

::: exercise 2 How full is the battery?
The voltage of a battery (up to 4.2 V) is too high for the ADC (3.3 V). So two equal resistors halve it. Complete `battery_percent`. The ADC has 12 bits, and the reference is 3300 mV. At 3300 mV or less, the battery is empty (0), and at 4200 mV or more, it is full (100). In between, the percentage grows in proportion to the voltage, rounded down. First calculate the voltage of the battery in whole millivolts, rounded down.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static int battery_percent(uint32_t raw)
{
    /* TODO */
    (void)raw;
    return -1;
}

int main(void)
{
    const uint32_t raw[] = {0, 2048, 2100, 2327, 2606, 2607, 4095};

    for (int i = 0; i < 7; i++) {
        printf("%u: %d %%\n", (unsigned)raw[i], battery_percent(raw[i]));
    }
    return 0;
}
```

::: hint
The battery has twice the voltage at the pin: `raw * 3300 * 2 / 4096`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

enum { REFERENCE = 3300, STEPS = 4096, EMPTY = 3300, FULL = 4200 };

static int battery_percent(uint32_t raw)
{
    int mv = (int)(raw * REFERENCE * 2 / STEPS);

    if (mv <= EMPTY) {
        return 0;
    }
    if (mv >= FULL) {
        return 100;
    }
    return (mv - EMPTY) * 100 / (FULL - EMPTY);
}

int main(void)
{
    const uint32_t raw[] = {0, 2048, 2100, 2327, 2606, 2607, 4095};

    for (int i = 0; i < 7; i++) {
        printf("%u: %d %%\n", (unsigned)raw[i], battery_percent(raw[i]));
    }
    return 0;
}
```

```output for=ex2.c
0: 0 %
2048: 0 %
2100: 9 %
2327: 49 %
2606: 99 %
2607: 100 %
4095: 100 %
```

A real battery does not become empty evenly. It stays at about 3.7 volts for a long time, and then drops quickly. That is why some phones jump from 20 percent to 5. A better program uses a table with ten points of the real curve.
:::
:::

::: exercise 3 The filter that never arrives
This low-pass filter is to approach 1000, but it stops at 993. Repair `filter`, so that it reaches the end. The factor of 1/8 must remain.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>

static int value;

static int filter(int raw)
{
    value += (raw - value) / 8;
    return value;
}

int main(void)
{
    int result = 0;

    for (int i = 0; i < 200; i++) {
        result = filter(1000);
    }
    printf("%d\n", result);
    return 0;
}
```

::: hint
What is `(1000 - 993) / 8` in whole numbers?
:::

::: hint
Remember the value multiplied by 8, as in `lowpass.c`. When returning it, round.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>

static int state;                               /* 8 times the value */

static int filter(int raw)
{
    state += raw - state / 8;
    return state / 8;
}

int main(void)
{
    int result = 0;

    for (int i = 0; i < 200; i++) {
        result = filter(1000);
    }
    printf("%d\n", result);
    return 0;
}
```

```output for=ex3.c
1000
```

7 / 8 is 0, so the old filter never took the last seven steps. Here, a temperature would always have been a little too low, and always in the same direction. Such errors are worse than noise, because they do not disappear in the average.
:::
:::

::: exercise 4 Comparing filters
Write `ex4.c`. `./ex4 KIND N` reads whole numbers from standard input (one per line, 0 to 65535), and prints a filtered value for each one. KIND is `average` or `median`, N is the number of the last values that are used, 1 to 15 (for `median` only odd ones). At the beginning, when there are fewer than N values, it uses all that are there. With an even number of values, the median is the *lower* one of the two in the middle. The average is rounded to the nearest number.

At the end, there is a line `largest jump M`: the largest difference between two results that follow each other (0 if there are fewer than two). Wrong use: `Usage: ex4 average|median N` on stderr and exit status 2. A line that is not exactly one such number: `line N: wrong` on stderr and 2.

::: hint
Keep the last N values in an array that is written in a circle: `values[count % n] = new;`.
:::

::: solution
```c file=ex4.c std=gnu17 args="median 3" input="100\n102\n4000\n101\n99\n200\n200\n200\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 15, LARGEST = 65535 };

static int by_value(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

static int average(const int *v, int n)
{
    int sum = 0;

    for (int i = 0; i < n; i++) {
        sum += v[i];
    }
    return (sum + n / 2) / n;
}

static int median(const int *v, int n)
{
    int copy[MOST];

    memcpy(copy, v, (size_t)n * sizeof copy[0]);
    qsort(copy, (size_t)n, sizeof copy[0], by_value);
    return copy[(n - 1) / 2];
}

int main(int argc, char *argv[])
{
    int values[MOST] = {0};
    char line[50];
    char *end = NULL;
    long n = argc == 3 ? strtol(argv[2], &end, 10) : 0;
    bool use_median = argc == 3 && strcmp(argv[1], "median") == 0;
    int count = 0;
    int before = 0;
    int largest = 0;

    if (argc != 3 || (!use_median && strcmp(argv[1], "average") != 0) || end == argv[2]
        || *end != '\0' || n < 1 || n > MOST || (use_median && n % 2 == 0)) {
        fprintf(stderr, "Usage: ex4 average|median N\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        int raw = 0;
        char rest[2] = "";

        if (sscanf(line, "%d %1s", &raw, rest) != 1 || raw < 0 || raw > LARGEST) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        values[count % n] = raw;
        count++;

        int used = count < n ? count : (int)n;
        int result = use_median ? median(values, used) : average(values, used);

        printf("%d\n", result);
        if (count > 1 && abs(result - before) > largest) {
            largest = abs(result - before);
        }
        before = result;
    }
    printf("largest jump %d\n", largest);
    return 0;
}
```

```output for=ex4.c stream=stdout
100
100
102
102
101
101
200
200
largest jump 99
```

```output for=ex4.c stream=stdout args="average 3" input="100\n102\n4000\n101\n99\n200\n200\n200\n" exit=0
100
101
1401
1401
1400
133
166
200
largest jump 1300
```

```output for=ex4.c args="median 4" input="" exit=2
Usage: ex4 average|median N
```

The spike of 4000 does not appear at all with the median. With the average, it spoils three results. But the real jump from 99 to 200 gets through the median as well, only one step later.
:::
:::

::: challenge 5 The number game in hardware
Write `ex5.c`, a simulation of a SAR ADC. `./ex5 BITS REFERENCE` gets the resolution (1 to 16) and the reference voltage in millivolts (1 to 100,000). Standard input contains one voltage per line, in millivolts, as a decimal number from 0 to 1,000,000.

For each voltage, the ADC tests one bit after the other, beginning with the highest one: it sets this bit in the result, calculates as a `double` which voltage this would be (result x REFERENCE / 2 to the power of BITS), and keeps the bit if the voltage at the pin is at least as large. Print the steps as `1` (kept) and `0` (not kept), the result, and the error in millivolts, that is, the voltage minus the calculated one:

`1650.5 mV: 100000000000 = 2048, error 0.50 mV` (for `./ex5 12 3300`)

(The voltage is printed with one decimal place.) If the voltage is equal to the reference or larger, append ` (too large)`. At the end, `worst error N mV` with two decimal places, only from those that were not too large (0.00 if there was none).

Wrong use: `Usage: ex5 BITS REFERENCE` on stderr and exit status 2. A wrong line: `line N: wrong` on stderr and 2.

Compare the worst error with the size of a step. What do you notice?

::: hint
`for (int bit = bits - 1; bit >= 0; bit--)`: `trial = result | 1u << bit`.
:::

::: solution
```c file=ex5.c std=gnu17 args="4 3200" input="0\n1000\n1599.9\n3199\n3200\n"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    char *end = NULL;
    char *end2 = NULL;
    long bits = argc == 3 ? strtol(argv[1], &end, 10) : 0;
    double reference = argc == 3 ? strtod(argv[2], &end2) : 0;
    char line[100];
    int number = 0;
    double worst = 0;

    if (argc != 3 || end == argv[1] || *end != '\0' || bits < 1 || bits > 16
        || end2 == argv[2] || *end2 != '\0' || !(reference >= 1 && reference <= 100000)) {
        fprintf(stderr, "Usage: ex5 BITS REFERENCE\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        double voltage = 0;
        char rest[2] = "";
        unsigned int result = 0;
        double steps = (double)(1u << bits);

        number++;
        if (sscanf(line, "%lf %1s", &voltage, rest) != 1
            || !(voltage >= 0 && voltage <= 1000000)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        printf("%.1f mV: ", voltage);
        for (long bit = bits - 1; bit >= 0; bit--) {
            unsigned int trial = result | 1u << bit;

            if (voltage >= trial * reference / steps) {
                result = trial;
                putchar('1');
            } else {
                putchar('0');
            }
        }

        double error = voltage - result * reference / steps;

        printf(" = %u, error %.2f mV", result, error);
        if (voltage >= reference) {
            printf(" (too large)");
        } else if (error > worst) {
            worst = error;
        }
        printf("\n");
    }
    printf("worst error %.2f mV\n", worst);
    return 0;
}
```

```output for=ex5.c stream=stdout
0.0 mV: 0000 = 0, error 0.00 mV
1000.0 mV: 0101 = 5, error 0.00 mV
1599.9 mV: 0111 = 7, error 199.90 mV
3199.0 mV: 1111 = 15, error 199.00 mV
3200.0 mV: 1111 = 15, error 200.00 mV (too large)
worst error 199.90 mV
```

```output for=ex5.c stream=stdout args="12 3300" input="1650.5\n" exit=0
1650.5 mV: 100000000000 = 2048, error 0.50 mV
worst error 0.50 mV
```

```output for=ex5.c args="17 3300" input="" exit=2
Usage: ex5 BITS REFERENCE
```

The error is always smaller than one step (200 mV with 4 bits, 0.8 mV with 12), and never negative, because the ADC always rounds down. Many real ones are shifted by half a step, so that the error lies between minus half and plus half. The one here is wrong by half a step on average.
:::
:::

## Quiz [Core]

```quiz
Q: An ADC with 10 bits and a reference of 3.3 V. How large is one step?
- [ ] 0.33 V :: This would be with 10 steps.
- [x] about 3.2 mV :: Yes. 3300 mV / 1024.
- [ ] 0.8 mV :: This is with 12 bits.
why: 2 to the power of the bits is the number of steps.

Q: A vibration of 900 Hz is measured 1000 times per second. What do you see?
- [ ] 900 Hz :: For this, more than 1800 measurements per second are necessary.
- [ ] nothing :: You see something, and this is what is so dangerous.
- [x] a vibration of 100 Hz that does not exist :: Yes. Aliasing.
why: Filter before the ADC. Afterwards, it is too late.

Q: Among good values, there is a single completely wrong one now and then. What helps best?
- [ ] the average :: A single spike pulls it far away.
- [x] the median :: Yes. After sorting, the spike stands at the edge, and nobody looks there.
- [ ] more bits :: They make the wrong value more exact.
why: Average against small noise, median against spikes.

Q: The motor starts, and all measured values become a little larger at the same moment. Why?
- [ ] The motor warms the chip :: This does not happen within a moment.
- [ ] The sampling rate is too low :: Then there would be false waves.
- [x] The supply drops, and it is the reference of the ADC :: Yes. The ruler has become shorter.
why: Measure the internal fixed voltage, and you know the length of the ruler.

Q: Why must a waiting loop in a driver have a limit?
- [x] If the flag never comes, the whole device would stand still :: Yes. One forgotten clock is enough.
- [ ] Without a limit, the compiler removes it :: Not if the register is `volatile`.
- [ ] so that the measurement becomes more exact :: The limit has no influence on it.
why: And the caller must learn about the failure, for example by `false`.
```

::: summary
- `millivolts = raw x reference / 2^bits`. The reference is the ruler. If it moves, everything moves.
- More than two measurements for each vibration, otherwise there are false slow waves. Fast interference must be filtered before the ADC.
- Average: against small noise. Median: against spikes. Low-pass: for a stream, with one variable. All of them cost time.
- If the sampling time is too short, a value still contains a part of the channel before.
- DAC: number to voltage. A table and a timer make a sound out of it.

| You see | Look at |
|---|---|
| values depend on the channel before | sampling time |
| all values wrong by the same factor | reference voltage |
| slow waves that nobody can explain | aliasing, 50 Hz |
| always 0 or always the largest number | wiring, range, mode "analog" of the pin |
| the program stands still | waiting loop without a limit, clock |
:::

Your chip can now measure and control. But it is alone. In order to talk to a sensor, a display or a PC, it needs a connection that both sides understand. The oldest and simplest one has only one wire for each direction, and you have been using it since Part 16: the [UART](17-08-uart.md).
