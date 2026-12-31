# Real-time clock

On 25 December 1969, a wristwatch went on sale in Tokyo that cost as much as a car: 450,000 yen. Its maker, Seiko, called it the *Quartz Astron*. There was no spring in it that had to be wound up. Instead, a battery made a tiny piece of quartz (a crystal) vibrate 8192 times per second. An electronic circuit counted the vibrations, and moved the second hand on after each 8192 of them.

A good mechanical watch was wrong by several seconds each day at that time. This one was wrong by at most five seconds in a *month*. So the most exact watch that one could wear was suddenly one that was full of electronics.

Today, a quartz of this kind costs a few cents, and it is in nearly every device that has to know what time it is. Usually, it vibrates 32,768 times per second. Why this strange number? This chapter answers it, and also this one: how does a device know after a power failure what time it is, although it was switched off?

::: goals
- Explain how a clock can go on running while the device is off
- Read time and date from registers, without mixing two moments
- Convert between the format of the registers (BCD) and numbers
- Calculate how wrong a clock becomes, and correct it
- Recognise that the clock has never been set
:::

## A clock that never sleeps [Core]

The milliseconds from SysTick begin at 0 after every start. For "it is 7:30, switch on the heating", this is useless. For this, many chips have a **real-time clock** (**RTC**). It is a small, independent part of the chip, with three peculiarities:

- **Its own supply.** An additional pin, often called `VBAT`, is connected to a button cell (a small round battery). If the main supply fails, only the clock and a few registers go on living from it.
- **Its own crystal,** with 32,768 Hz. It needs very little current. The RTC of a typical chip takes about one *millionth* of an ampere. So a button cell lasts for years.
- **Protection against writing.** So that a crashed program does not change the clock by accident, one must first write a certain key into a register.

And why 32,768? It is 2 to the power of 15. If one halves it 15 times, exactly 1 is left:

```c file=halve.c std=gnu17
#include <stdio.h>

int main(void)
{
    int hz = 32768;
    int steps = 0;

    while (hz > 1) {
        hz /= 2;
        steps++;
    }
    printf("%d steps\n", steps);
    return 0;
}
```

```output for=halve.c predict
15 steps
```

Halving is the simplest thing that an electronic circuit can do. It is a small switch that changes its position at every beat: on, off, on, off. So it is "on" only at every second beat, and passes on half as many. Such a circuit is called a *flip-flop*. With 15 of them in a row, one after the other, only one beat per second is left of the 32,768. (The Astron, with 8192, needed 13.) Lower frequencies need a larger quartz, and higher ones more current. In between, 32,768 has become the standard.

```layers alt="The main supply feeds the core, the memory and the peripherals. The button cell at VBAT feeds only the quartz, the clock and the backup registers."
**Main supply** | core | RAM | peripherals | off when the device is off
**Button cell at `VBAT`** | quartz | clock | backup registers | always on
```

::: mental-model The night watchman
In the evening, everybody in the factory goes home, and the lights go out. Only one person remains: the night watchman, with a small lamp and a clock. They do nothing all night except look after the clock. In the morning, when the others come back, nobody has to guess what time it is. They ask the watchman.

**Where this breaks down:** a watchman whose lamp has gone out says: "I do not know what time it is." The RTC simply shows *some* time after an empty battery, and it looks completely normal.
:::

## Counter or calendar? [Core]

There are two kinds. The simple RTC is only a counter with 32 bits that counts seconds. You know what this means from [Time](10-07-time.md): seconds since a fixed day, and `gmtime` makes a date out of it.

The other kind is a complete calendar in hardware. It has registers for hours, minutes, seconds, day, month and year, and even knows leap years. The numbers in it are usually stored as **BCD** (*binary-coded decimal*): each decimal digit gets 4 bits of its own. So 59 is stored as `0x59`. (As an ordinary number, 59 would be `0x3B`.) If one prints a BCD value in hexadecimal, one sees the decimal digits.

This comes from the time when such chips were connected directly to a display. For us, it means: convert it when reading, and convert it when writing.

```c file=bcd.h
#ifndef BCD_H
#define BCD_H

#include <stdint.h>

/* 0x59 becomes 59. */
static inline unsigned int from_bcd(uint32_t bcd)
{
    return (bcd >> 4 & 0xFu) * 10 + (bcd & 0xFu);
}

/* 59 becomes 0x59. Only for 0 to 99. */
static inline uint32_t to_bcd(unsigned int n)
{
    return n / 10 << 4 | n % 10;
}

#endif
```

The registers of our simulated calendar look like those of many chips. All fields are BCD:

| Register | Bits 23 to 16 | Bits 15 to 8 | Bits 7 to 0 |
|---|---|---|---|
| `TIME` | hours, 0 to 23 | minutes | seconds |
| `DATE` | year, only 00 to 99 | month, 1 to 12 | day, 1 to 31 |

## Two registers, two moments [Core]

Do you see the danger? Time and date are in two registers. They are read one after the other, and the clock goes on in between.

The fake below makes the worst case visible. Its time stands one second before midnight, and moves on exactly after the first read:

```c file=rtc.h
#ifndef RTC_H
#define RTC_H

#include <stdbool.h>
#include <stdint.h>

/* The registers. On the PC, fake-rtc.c answers. */
uint32_t rtc_read_time(void);
uint32_t rtc_read_date(void);

struct moment {
    unsigned int year;                  /* 2000 to 2099 */
    unsigned int month;
    unsigned int day;
    unsigned int hour;
    unsigned int minute;
    unsigned int second;
};

/* All six values from the same moment. */
struct moment rtc_now(void);

#endif
```

```c file=fake-rtc.c std=gnu17 part
#include "rtc.h"

/* 31 December 2026, 23:59:59. After the first read, a second passes. */
static bool new_year;

static void after_read(void)
{
    new_year = true;
}

uint32_t rtc_read_time(void)
{
    uint32_t value = new_year ? 0x000000 : 0x235959;

    after_read();
    return value;
}

uint32_t rtc_read_date(void)
{
    uint32_t value = new_year ? 0x270101 : 0x261231;

    after_read();
    return value;
}
```

```c file=torn.c std=gnu17 with="fake-rtc.c"
#include <stdio.h>
#include "bcd.h"
#include "rtc.h"

int main(void)
{
    uint32_t time = rtc_read_time();            /* BROKEN - do not copy */
    uint32_t date = rtc_read_date();

    printf("20%02u-%02u-%02u %02u:%02u:%02u\n", from_bcd(date >> 16), from_bcd(date >> 8),
           from_bcd(date), from_bcd(time >> 16), from_bcd(time >> 8), from_bcd(time));
    return 0;
}
```

```output for=torn.c
2027-01-01 23:59:59
```

This moment is almost 24 hours in the future. If somebody calculates with it, the heating pauses for a day, or a log is full of nonsense. And it happens only if somebody asks at exactly this second. During a year of testing, probably never.

You know this problem from [Interrupt basics](16-13-interrupt-basics.md). There, we locked the interrupts. This does not help here, because nobody can lock the clock. The solution is: **read, and check whether anything has changed in between.** If `TIME` is the same before and after reading `DATE`, no second has passed in between. So the date belongs to this time:

```c file=rtc.c std=gnu17 part
#include "bcd.h"
#include "rtc.h"

struct moment rtc_now(void)
{
    uint32_t time = 0;
    uint32_t date = 0;

    do {
        time = rtc_read_time();
        date = rtc_read_date();
    } while (rtc_read_time() != time);          /* it has moved on: once more */

    return (struct moment){
        .year = 2000 + from_bcd(date >> 16),
        .month = from_bcd(date >> 8),
        .day = from_bcd(date),
        .hour = from_bcd(time >> 16),
        .minute = from_bcd(time >> 8),
        .second = from_bcd(time)
    };
}
```

```c file=whole.c std=gnu17 with="rtc.c fake-rtc.c"
#include <stdio.h>
#include "rtc.h"

int main(void)
{
    struct moment m = rtc_now();

    printf("%u-%02u-%02u %02u:%02u:%02u\n", m.year, m.month, m.day, m.hour, m.minute,
           m.second);
    return 0;
}
```

```output for=whole.c
2027-01-01 00:00:00
```

The three reads take only a few microseconds. So if a second has just passed, the next one is far away, and the second attempt succeeds.

Some chips solve it in hardware: reading `TIME` freezes `DATE` until it has been read as well. There, one needs no loop, and must not use this one, because its last read would leave the date frozen. One simply reads first `TIME` and then `DATE`, always both, and always in this order. The manual says which kind you have.

```quiz
Q: Why does locking the interrupts not help when reading the RTC?
- [ ] It does help :: The program is not interrupted then, but the clock goes on.
- [x] The change comes from the clock itself, and not from another part of the program :: Yes. The hardware does not care about `cpsid i`.
- [ ] The RTC has no interrupts :: Most can report an alarm.
why: Read twice, and compare.
```

## Has anybody ever set it? [Core]

A new device, or one with an empty battery, shows any time, often `2000-01-01 00:00:00`. It *runs* from there on, and looks completely normal. How does the program notice?

Together with the RTC, a few **backup registers** live from the battery. When the clock is set, the program writes a number into one of them that hardly appears by chance, for example `0x5E7C10C5`. At the start, it looks: if the number is there, the battery has held, and the time can be trusted. If not, somebody has to set the clock.

```c
enum { CLOCK_IS_SET = 0x5E7C10C5 };

backup[0] = CLOCK_IS_SET;               /* after setting the clock */

if (backup[0] != CLOCK_IS_SET) {        /* at every start */
    show("--:--");
}
```

You know this pattern from the kept settings in the [last project](16-99-wrap-up.md). And here is what a program should do if the time is not valid: say so. A display that shows `--:--` is better than a wrong time. A heating should go on with a fixed temperature, and not with a night programme in the middle of the day.

::: mistake The clock that begins at 00:00 again and again
**What you see:** after every power failure, the device shows 00:00, and wants to have its clock set again, although a new battery is in it.

**Why:** the setup code runs at *every* start, and it contains lines such as "switch on the crystal, set the time to 0". So the program itself destroys what the battery has kept.

**How to avoid it:** at the start, first check the backup register. Only if the number is missing, set up the RTC anew. Otherwise, do not touch it.
:::

## How wrong is it? [Core]

No quartz vibrates at exactly 32,768 Hz. The error is given in **ppm** (*parts per million*). 1 ppm is one second in a million seconds, and a day has 86,400. How much is that in a month?

```c file=drift.c std=gnu17
#include <stdio.h>

int main(void)
{
    const int ppm[] = {1, 20, 100, 10000};
    const char *const names[] = {
        "very good, corrected by the chip", "ordinary quartz", "quartz in the cold",
        "oscillator without a quartz"
    };

    for (int i = 0; i < 4; i++) {
        double day = 86400.0 * ppm[i] / 1e6;

        printf("%5d ppm: %7.1f s per day, %8.0f s in 30 days (%s)\n", ppm[i], day, day * 30,
               names[i]);
    }
    return 0;
}
```

```output for=drift.c
    1 ppm:     0.1 s per day,        3 s in 30 days (very good, corrected by the chip)
   20 ppm:     1.7 s per day,       52 s in 30 days (ordinary quartz)
  100 ppm:     8.6 s per day,      259 s in 30 days (quartz in the cold)
10000 ppm:   864.0 s per day,    25920 s in 30 days (oscillator without a quartz)
```

An ordinary quartz is wrong by up to a minute per month. Many chips also have a simple clock source without a quartz inside (an *oscillator*). It is wrong by about a quarter of an hour per day. This is good enough for the program itself, but not for the time of day.

Because the error of a certain device hardly changes, one can *measure and correct* it. Compare the RTC with an exact clock for a week. If it is 6 seconds slow, the error is 6 of 604,800 seconds. Multiplied by a million, this is about 10 ppm. Most RTCs have a **calibration register**. One writes there how many beats the hardware should add or leave out now and then, so that a slow clock gets faster, or a fast one slower. In which steps, the manual says. (Exercise 4 calculates it.)

Temperature is also important: these quartzes are most exact at 25 degrees, and go slower when it is warmer *or* colder. A clock on the balcony is slow in winter and in summer.

::: tip Store in UTC
Set the RTC to UTC, and never to the local time. Twice a year, the local time jumps. If the RTC contains local time, the program must know whether it has already changed the clock this time. If the power is off during this night, it does not know. With UTC, the clock never jumps, and only the *display* calculates the local time.
:::

::: in-firmware Waking up at a certain time
An RTC can do one more thing: an **alarm**. When the time is equal to the one in the alarm register, it reports an interrupt, and this can wake the chip even from its deepest sleep. So a sensor sleeps for 15 minutes with a millionth of an ampere, wakes up, measures for 20 milliseconds, sets the next alarm, and goes back to sleep. In this way, it lives on two small batteries for years.
:::

::: wondering
**Why does the year have only two digits?** It saved a few flip-flops. The hardware counts to 99 and begins at 00 again. The program decides which century is meant. In the year 2100, there will be one more problem: the simple rule "divisible by 4" in the hardware makes it a leap year, but it is not one. So after February 2100, these clocks will be wrong by a day.

**Do I need an RTC if the device is on the internet?** It can ask a server there what time it is. But until the connection stands, it does not know, and without a network, never. Many devices have both: the network sets the RTC, and the RTC bridges the gaps.
:::

## Setting it without losing a second [Deeper]

A person sets the clock with buttons, and does not care about half a second. But if a device sets it from the network, it wants to be exact. Two things to know:

- When one writes the seconds, most RTCs also set their 15 flip-flops to 0. (Together, they are called the *divider*.) So a new second begins at exactly this moment. The best time for writing is therefore the *beginning* of a second. If the network says 12:00:07.6, one waits for 0.4 seconds, and writes 12:00:08.
- Some chips let you read the content of the divider (*subseconds*). It counts from 32,767 down to 0 during each second. So if it shows 16,384, half of the second is over. With it, you know the time to about 30 microseconds.

And one more trap: the registers of the RTC live in the slow world with 32,768 Hz, and the core in the fast one. After writing, it takes up to two slow beats, about 60 microseconds, until a value has arrived. With a core at 25 MHz, these are 1500 clock cycles, in which the program goes on. There is a flag for this ("synchronised", "write finished"). Whoever does not wait for it reads the old value directly after writing.

## Exercises [Core]

Save your answers in `my-work/17-06/`.

::: exercise 1 Reading BCD
What does this program print?

```c file=ex1.c std=gnu17
#include <stdio.h>

int main(void)
{
    const unsigned int bcd = 0x45;

    printf("%u\n", bcd);
    printf("%x\n", bcd);
    printf("%u\n", (bcd >> 4) * 10 + (bcd & 0xF));
    printf("%x\n", bcd + 1);
    printf("%x\n", 0x49 + 1);
    return 0;
}
```

What does the last line show about calculating with BCD numbers?

::: hint
`%u` prints the number as decimal, and `%x` as hexadecimal.
:::

::: solution
```output for=ex1.c
69
45
45
46
4a
```

After 49 should come 50, but `0x49 + 1` is `0x4A`. This is not a valid BCD number. So never calculate with BCD. First convert, then calculate, then convert back.
:::
:::

::: exercise 2 Setting the clock
Complete `encode`. It turns hours, minutes and seconds into the content of `TIME`, and returns `false` without changing `*reg` if the time does not exist. Write the conversion to BCD yourself.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool encode(unsigned int hour, unsigned int minute, unsigned int second, uint32_t *reg)
{
    /* TODO */
    (void)hour;
    (void)minute;
    (void)second;
    (void)reg;
    return false;
}

static void show(unsigned int hour, unsigned int minute, unsigned int second)
{
    uint32_t reg = 0;

    if (encode(hour, minute, second, &reg)) {
        printf("%06X\n", (unsigned)reg);
    } else {
        printf("wrong\n");
    }
}

int main(void)
{
    show(7, 30, 0);
    show(23, 59, 59);
    show(24, 0, 0);
    show(12, 60, 0);
    show(0, 0, 9);
    return 0;
}
```

::: hint
Each part first becomes BCD, and is then shifted: hours by 16, minutes by 8.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t to_bcd(unsigned int n)
{
    return n / 10 << 4 | n % 10;
}

static bool encode(unsigned int hour, unsigned int minute, unsigned int second, uint32_t *reg)
{
    if (hour > 23 || minute > 59 || second > 59) {
        return false;
    }
    *reg = to_bcd(hour) << 16 | to_bcd(minute) << 8 | to_bcd(second);
    return true;
}

static void show(unsigned int hour, unsigned int minute, unsigned int second)
{
    uint32_t reg = 0;

    if (encode(hour, minute, second, &reg)) {
        printf("%06X\n", (unsigned)reg);
    } else {
        printf("wrong\n");
    }
}

int main(void)
{
    show(7, 30, 0);
    show(23, 59, 59);
    show(24, 0, 0);
    show(12, 60, 0);
    show(0, 0, 9);
    return 0;
}
```

```output for=ex2.c
073000
235959
wrong
wrong
000009
```

If you write a time such as 24:00 into a real RTC, anything can happen. Some count on to 25, and some begin at 0. The hardware does not check.
:::
:::

::: exercise 3 One minute too few
This program reads a counter for the minutes and one for the seconds, and should print the full number of seconds. But if the minute changes between the two reads, the result is wrong. Repair `total`. The functions `read_minutes` and `read_seconds` play the hardware: at each call, a second passes.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>

static int now = 118;                           /* 1:58 */

static int read_minutes(void)
{
    now++;
    return now / 60;
}

static int read_seconds(void)
{
    now++;
    return now % 60;
}

static int total(void)
{
    int minutes = read_minutes();
    int seconds = read_seconds();

    return minutes * 60 + seconds;
}

int main(void)
{
    int before = now;
    int result = total();

    printf("%s\n", result > before && result <= now ? "right" : "wrong");
    return 0;
}
```

::: hint
Here, the *seconds* change at every read. So which of the two do you have to compare before and after?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>

static int now = 118;                           /* 1:58 */

static int read_minutes(void)
{
    now++;
    return now / 60;
}

static int read_seconds(void)
{
    now++;
    return now % 60;
}

static int total(void)
{
    int minutes = 0;
    int seconds = 0;

    do {
        minutes = read_minutes();
        seconds = read_seconds();
    } while (read_minutes() != minutes);
    return minutes * 60 + seconds;
}

int main(void)
{
    int before = now;
    int result = total();

    printf("%s\n", result > before && result <= now ? "right" : "wrong");
    return 0;
}
```

```output for=ex3.c
right
```

If the minute is the same before and after, the seconds in the middle belong to it. If both registers belong to one number, as here, one compares the *upper* part, the one that changes rarely. (The lower one would be different nearly every time, and the loop would never end.) The same method works for a 64-bit counter that consists of two registers with 32 bits.
:::
:::

::: exercise 4 The calibration
A device was compared with an exact clock at two times. Write `ex4.c`. `./ex4 DAYS DEVIATION` gets the number of days between the two comparisons (1 to 1000), and how many seconds the device was wrong afterwards (a decimal number, from -3600 to 3600; positive: it goes fast). It prints three lines. For `./ex4 7 6`, so 6 seconds too fast in a week:

```text
error 9.9 ppm
in one year 313 s
correction -10
```

The correction is for a calibration register with steps of 0.954 ppm (this is how it is in many chips: one beat in 1,048,576). It has the opposite sign, is rounded to a whole number, and limited to -511 to 512. If it has to be limited, a line `not enough` follows. A year has 365 days. For a slow clock, the first two numbers are negative. The error is rounded to one decimal place, and the year to whole seconds. Wrong use: `Usage: ex4 DAYS DEVIATION` on stderr and exit status 2.

::: hint
`ppm = deviation / (days * 86400) * 1e6`. One step is `1e6 / 1048576` ppm.
:::

::: solution
```c file=ex4.c std=gnu17 flags="-lm" args="7 6"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

enum { DAY = 86400, YEAR = 365, LEAST = -511, MOST = 512 };

int main(int argc, char *argv[])
{
    char *end = NULL;
    char *end2 = NULL;
    long days = argc == 3 ? strtol(argv[1], &end, 10) : 0;
    double deviation = argc == 3 ? strtod(argv[2], &end2) : 0;

    if (argc != 3 || end == argv[1] || *end != '\0' || days < 1 || days > 1000
        || end2 == argv[2] || *end2 != '\0' || !(fabs(deviation) <= 3600)) {
        fprintf(stderr, "Usage: ex4 DAYS DEVIATION\n");
        return 2;
    }

    double error = deviation / ((double)days * DAY);
    long steps = lround(-error * 1048576);
    long limited = steps < LEAST ? LEAST : steps > MOST ? MOST : steps;

    printf("error %.1f ppm\n", error * 1e6);
    printf("in one year %.0f s\n", error * DAY * YEAR);
    printf("correction %ld\n", limited);
    if (limited != steps) {
        printf("not enough\n");
    }
    return 0;
}
```

```output for=ex4.c
error 9.9 ppm
in one year 313 s
correction -10
```

```output for=ex4.c args="30 -45.5"
error -17.6 ppm
in one year -554 s
correction 18
```

```output for=ex4.c args="1 900"
error 10416.7 ppm
in one year 328500 s
correction -511
not enough
```

```output for=ex4.c args="7 fast" exit=2
Usage: ex4 DAYS DEVIATION
```

In the factory, one does not wait for a week. One lets the RTC put out its beat at a pin, and measures it with an exact counter within a second. This is input capture, as in [the chapter about it](17-04-input-capture-and-encoders.md).
:::
:::

::: challenge 5 When does it ring?
An alarm clock has one alarm time and a list of weekdays. Write `ex5.c`. `./ex5 "YYYY-MM-DD HH:MM" HH:MM DAYS` gets the present moment, the alarm time, and the weekdays as digits, `1` for Monday to `7` for Sunday, for example `12345`. It prints when it rings next, and how long this will be. For `./ex5 "2027-01-01 06:45" 06:30 12345`, this is

`Monday, 2027-01-04 06:30, in 2 days 23 h 45 min`

If the alarm time is exactly now, it rings in 7 days or on the next chosen day, and not at once. Years from 2000 to 2099. Do not use any function from `time.h`, because the chip has none. Dates that do not exist, wrong times, and wrong or repeated digits: `Usage: ex5 "YYYY-MM-DD HH:MM" HH:MM DAYS` on stderr and exit status 2.

::: hint
For the weekday, count the days since a known Monday: 3 January 2000 was a Monday.
:::

::: hint
Try the days one after the other: today, tomorrow, and so on, up to 7 days ahead. A function `next_day(struct date *)` moves on by one day, also across the end of a year.
:::

::: solution
```c file=ex5.c std=gnu17 args="'2027-01-01 06:45' 06:30 12345"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct date {
    int year;
    int month;
    int day;
};

static int days_in_month(int year, int month)
{
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    /* From 2000 to 2099, every fourth year is a leap year. */
    return days[month - 1] + (month == 2 && year % 4 == 0);
}

static void next_day(struct date *d)
{
    d->day++;
    if (d->day > days_in_month(d->year, d->month)) {
        d->day = 1;
        d->month++;
        if (d->month > 12) {
            d->month = 1;
            d->year++;
        }
    }
}

/* 0 for Monday to 6 for Sunday. */
static int weekday(struct date d)
{
    int days = d.day - 3;                       /* 3 January 2000 was a Monday */

    for (int y = 2000; y < d.year; y++) {
        days += 365 + (y % 4 == 0);
    }
    for (int m = 1; m < d.month; m++) {
        days += days_in_month(d.year, m);
    }
    return (days + 7) % 7;
}

static bool parse_days(const char *text, bool chosen[7])
{
    for (const char *c = text; *c != '\0'; c++) {
        if (*c < '1' || *c > '7' || chosen[*c - '1']) {
            return false;
        }
        chosen[*c - '1'] = true;
    }
    return *text != '\0';
}

int main(int argc, char *argv[])
{
    static const char *const names[7] = {
        "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"
    };
    struct date d = {0};
    bool chosen[7] = {false};
    int hour = 0;
    int minute = 0;
    int ring_hour = 0;
    int ring_minute = 0;
    char rest = 0;

    if (argc != 4
        || sscanf(argv[1], "%4d-%2d-%2d %2d:%2d%c", &d.year, &d.month, &d.day, &hour, &minute,
                  &rest) != 5
        || sscanf(argv[2], "%2d:%2d%c", &ring_hour, &ring_minute, &rest) != 2
        || d.year < 2000 || d.year > 2099 || d.month < 1 || d.month > 12 || d.day < 1
        || d.day > days_in_month(d.year, d.month) || hour < 0 || hour > 23 || minute < 0
        || minute > 59 || ring_hour < 0 || ring_hour > 23 || ring_minute < 0
        || ring_minute > 59 || !parse_days(argv[3], chosen)) {
        fprintf(stderr, "Usage: ex5 \"YYYY-MM-DD HH:MM\" HH:MM DAYS\n");
        return 2;
    }

    int wait = ring_hour * 60 + ring_minute - (hour * 60 + minute);     /* in minutes */

    while (wait <= 0 || !chosen[weekday(d)]) {
        next_day(&d);
        wait += 24 * 60;
    }
    printf("%s, %d-%02d-%02d %02d:%02d, in %d days %d h %d min\n", names[weekday(d)], d.year,
           d.month, d.day, ring_hour, ring_minute, wait / 1440, wait / 60 % 24, wait % 60);
    return 0;
}
```

```output for=ex5.c
Monday, 2027-01-04 06:30, in 2 days 23 h 45 min
```

```output for=ex5.c args="'2028-02-28 22:00' 21:00 2"
Tuesday, 2028-02-29 21:00, in 0 days 23 h 0 min
```

```output for=ex5.c args="'2027-01-04 06:30' 06:30 1"
Monday, 2027-01-11 06:30, in 7 days 0 h 0 min
```

```output for=ex5.c args="'2027-02-29 06:30' 06:30 1" exit=2
Usage: ex5 "YYYY-MM-DD HH:MM" HH:MM DAYS
```

In the second test, 28 February 2028 is a Monday, and the alarm rings on Tuesday, the 29th, because 2028 is a leap year. The date that is found can go directly into the alarm register. After that, the chip may go to sleep.
:::
:::

## Quiz [Core]

```quiz
Q: Why do clock quartzes vibrate at 32,768 Hz?
- [ ] It is the most exact frequency :: Other quartzes are more exact, but they need more current.
- [x] One halves it 15 times, and gets exactly one beat per second :: Yes. 2 to the power of 15.
- [ ] A quartz cannot vibrate faster :: Others vibrate many million times per second.
why: Each halving is a single flip-flop.

Q: The register contains `0x23` for the hour, in BCD. What time is it?
- [ ] 35 o'clock :: This is the number that one gets without converting.
- [ ] 2:03 :: Both digits belong to the hour.
- [x] 23 o'clock :: Yes. Each digit has 4 bits of its own.
why: In BCD, the hexadecimal form can be read as decimal.

Q: You read `TIME`, then `DATE`, and shortly before midnight, the result is a day in the future. What helps?
- [ ] reading `DATE` first :: Then it is a day in the past.
- [ ] `volatile` :: Every access already happens.
- [x] reading `TIME` once more, and beginning again if it has changed :: Yes.
why: Two registers are two moments, unless one checks.

Q: A quartz is wrong by 20 ppm. How much is this in a day?
- [x] about 1.7 seconds :: Yes. 86,400 times 20, divided by a million.
- [ ] 20 seconds :: ppm means per million, and a day has only 86,400 seconds.
- [ ] 20 microseconds :: This is the error in one second.
why: So nearly a minute per month.

Q: How does a program notice that the battery was empty?
- [ ] The RTC stands still :: As soon as there is current again, it runs, with any time.
- [x] A certain number is missing in the backup register :: Yes. It was written when the clock was set.
- [ ] The year is 2000 :: This is often so, but not guaranteed.
why: A clock that runs is not necessarily right.
```

::: summary
- An RTC has its own supply, its own quartz with 32,768 Hz, and goes on while the chip is off.
- Calendar registers contain BCD: `0x59` is 59. Convert before calculating.
- Time and date from two registers: read, and check the time once more.
- A number in a backup register says whether the clock was ever set.
- 20 ppm are nearly a minute per month. Measure it, and correct it with the calibration register.
- Store UTC. Calculate the local time only for the display.

| You want | Way |
|---|---|
| time since the start | SysTick |
| the time of day | RTC |
| exactly the right time | RTC, set from the network now and then |
| wake up in an hour | alarm of the RTC |
:::

Until now, everything at the pins was either 0 or 1. But the world outside is not like that. A temperature, a brightness, the voltage of a battery: they can have any value in between. How does this get into a program? The [next chapter](17-07-adc-and-dac.md) measures it.
