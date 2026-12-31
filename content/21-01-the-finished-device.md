# The finished device

In January 2021, vaccines against Covid were still scarce. In a hospital in Boston, 1,900 doses were stored in a freezer. On a Tuesday, the staff opened it, and it was warm.

Somebody had cleaned the room, and in doing so had pulled the plug a little way out of the wall. The freezer had gone off, and all 1,900 doses had to be thrown away. This could happen to anybody. But the freezer had an alarm, made for exactly this case. It should have called for help at once. It said nothing. Later, it was tested several times, and it worked. Why it had been silent when it mattered, nobody could say at first. The hospital screwed the plug to the wall, and began to test the alarm regularly.

There are two lessons in this. An alarm must be tested as a whole, again and again, and not only its parts. And it must also notice when something is wrong with itself. In this last chapter, you build such a guard: a small device that watches the temperature of a refrigerator, and makes noise in time. You build it from the first sentence of the order to the last test, in which somebody pulls out its plug.

Everything in it is known to you. There is not a single new idea in this chapter. What is new is that nobody tells you any more in which chapter to look.

::: goals
- Turn an order into requirements that can be tested
- Divide a device into parts, before you write the first line
- Build a ring buffer, a state machine, a command line and drivers, and connect them
- Build everything with CMake, for the PC and for the chip, from the same source
- Prove that the finished device does what was ordered
:::

::: tip How to use this chapter
You get the order, the plan, all headers, and all tests. The `.c` files are your work. For each one, there is a solution, in case you are stuck. There are six steps. Plan one or two evenings for each. Whoever only reads the solutions has seen a device. Whoever writes them has built one.

Take a new folder, `my-work/21-01`, and put it under Git from the first minute on.
:::

## The order [Core]

A hospital writes to you:

> "We need a device for our vaccine refrigerators. Vaccines must stay between 2 and 8 degrees. If it is too warm or too cold for longer than ten minutes, a siren should howl, and a lamp should be on. Opening the door for a short time is all right. If somebody comes, they must be able to switch the siren off. We must also be able to see in the morning whether something happened during the night. For some vaccines, the upper limit is different, so one must be able to change it. And please: it must work. Our old one did not."

This is a good order. And still, half of it is missing. Before you go on, write down your questions. What would you ask the hospital?

Here are the questions that we have asked, and the answers:

| Question | Answer |
|---|---|
| What if the thermometer is broken? | This is as bad as too warm. Alarm. |
| It was too warm in the night, and is all right again in the morning. Siren? | No siren. But the lamp stays on until somebody has confirmed that they have seen it. |
| May the limit be set to any value? | Only from 4 to 12 degrees. |
| What happens after a power failure? | It goes on by itself. The limit must still be known. |
| How do people operate it? | A computer on the serial port is enough for now. |

From this, **requirements** are made. Each one gets a number, and is written in such a way that one can test it with yes or no:

| | Requirement | Tested by |
|---|---|---|
| R1 | Once per second, the temperature is measured. | `test-app` |
| R2 | Wrong is: below 2.0 degrees, above the limit, or three missing answers in a row. | `test-app` |
| R3 | If it is wrong for 10 minutes without a break, siren and lamp go on. Before that, neither. | `test-alarm`, `test-app` |
| R4 | `ack` switches the siren off. The lamp stays on as long as it is still wrong. | `test-alarm`, `test-app` |
| R5 | If all is right again without an `ack`, the siren goes off, and the lamp stays on until `ack`. | `test-alarm`, `test-app` |
| R6 | `status` shows the temperature, the lowest and the highest one, the limits and the state. `log` shows the last 8 measurements. | `test-app` |
| R7 | `max N` sets the upper limit, from 4.0 to 12.0. Everything else is refused. | `test-command`, `test-app` |
| R8 | The limit survives a power failure, at any moment, also while it is being stored. | `test-settings`, bench |
| R9 | If the program hangs, the device starts again within 2 seconds. | bench |
| R10 | At most 16 KB of flash, and 4 KB of RAM. | linker script |

Look at R5. This is the sentence that decides whether the device is good for anything. In the order, there was only a hint of it: "We must also be able to see in the morning ...".

## The plan [Core]

First the border, then the parts. Which parts know the hardware? As few as possible:

```layers alt="Four layers. On top: app, which connects everything. Below it: alarm, command, samples, settings, which know no hardware. Then the border board.h. At the bottom: chip.c with the drivers, or board-fake.c on the PC."
app.c | connects the parts, prints
alarm.c, command.c, samples.c, settings.c | one task each, no hardware
board.h | the border: 10 functions
chip.c, i2c.c, ring.c \| board-fake.c | the real device \| the played one
```

| File | Task | Comes from |
|---|---|---|
| `ring.c` | characters from the interrupt to the program | [Ring buffer](14-06-ring-buffer.md) |
| `samples.c` | the last 8 measurements, lowest and highest | also a ring, but it writes over the oldest |
| `alarm.c` | the state machine | [State machines](18-06-state-machines.md) |
| `command.c` | collects a line, and understands it | [Secure code](20-03-secure-code.md) |
| `settings.c` | stores the limit in the EEPROM | [Part 20 wrap-up](20-99-wrap-up.md) |
| `app.c` | connects everything | |
| `print.c`, `crc16.c`, `i2c.c`, `chip-wires.c`, `startup.c` | helpers | you take them over from the folder `code/21-01-the-finished-device` |
| `chip.c` | the drivers: UART, timer, thermometer, memory, watchdog | [Part 17](17-99-wrap-up.md), [Part 18](18-99-wrap-up.md) |

Does it need an RTOS? Ask the question from [Part 19](19-99-wrap-up.md): does something have to wait while something else must not? The longest job is storing the limit, about 5 milliseconds. The most urgent one has a second. So no. One loop is enough, with an interrupt for the characters. This is the smaller, simpler and better solution here.

This is the border:

```c file=board.h
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The border. Everything that the program wants from the device.
   chip.c is the real one, and board-fake.c the one for the tests. */

enum { MEMORY_SIZE = 256, MEMORY_PAGE = 8 };

/** Starts the hardware. @return true if the watchdog has restarted us. */
bool board_start(void);

/** Milliseconds since the start. Begins again at 0 after 49 days. */
uint32_t board_ms(void);

/** Sleeps until something could have happened, at most 1 ms. */
void board_sleep(void);

/** Everything is all right. Must come at least once per second. */
void board_feed(void);

/** In tenths of a degree. @return false if the thermometer does not answer. */
bool board_temperature(int *tenths);

void board_outputs(bool siren, bool lamp);

/** Never waits. @return false if nobody has typed anything. */
bool board_read(char *c);
void board_write(char c);

/** The EEPROM. Writing: not over the border of a page. @return false: no answer. */
bool board_memory_read(unsigned int place, void *data, size_t size);
bool board_memory_write(unsigned int place, const void *data, size_t size);

#endif
```

Compare it with the thermostat. It is the same idea, but smaller. For each function that can fail, there is a sentence that says how it reports this.

## Step 1: the ring buffer and the measurements [Core]

Two rings with two different tasks. The first one is between an interrupt and the main program. If it is full, the *new* character is lost, because the old ones are already part of a command. The second one is a memory for the last measurements. If it is full, the *oldest* one drops out.

```c file=ring.h
#ifndef RING_H
#define RING_H

#include <stdbool.h>
#include <stdint.h>

enum { RING_SIZE = 64 };                /* must be a power of two */

/**
 * Characters on their way from the interrupt to the main program.
 * Begin with {0}. Exactly one side puts in, and exactly one takes out.
 * Then no lock is needed, because each counter is changed by one side only.
 */
struct ring {
    volatile char data[RING_SIZE];
    volatile uint32_t in;               /**< how many were ever put in */
    volatile uint32_t out;              /**< how many were ever taken out */
    volatile uint32_t lost;             /**< the ring was full */
};

/** @return false if the ring is full. Then c is lost, and counted. */
bool ring_put(struct ring *r, char c);

/** @return false if there is nothing. Then *c is unchanged. */
bool ring_take(struct ring *r, char *c);

#endif
```

```c file=samples.h
#ifndef SAMPLES_H
#define SAMPLES_H

#include <limits.h>

enum { SAMPLES = 8, SAMPLE_MISSING = INT_MIN };

/** The last measurements, in tenths of a degree. Begin with samples_clear. */
struct samples {
    int values[SAMPLES];
    unsigned int count;                 /**< how many were ever added */
    int lowest;                         /**< since samples_clear */
    int highest;
};

/** Forgets everything. */
void samples_clear(struct samples *s);

/** Adds a value or SAMPLE_MISSING. If it is full, the oldest one drops out. */
void samples_add(struct samples *s, int tenths);

/** How many are stored, at most SAMPLES. */
int samples_stored(const struct samples *s);

/** Number i, 0 is the oldest. i must be below samples_stored. */
int samples_get(const struct samples *s, int i);

#endif
```

For all tests, we use the small test tool from [Unit testing](12-05-unit-testing.md):

```c file=check.h
#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>
#include <string.h>

static int check_count = 0;
static int check_failures = 0;

/* Are the two whole numbers equal? Prints both if not. */
#define CHECK_INT(expected, actual) \
    do { \
        long long want_ = (expected); \
        long long got_ = (actual); \
        check_count++; \
        if (want_ != got_) { \
            check_failures++; \
            printf("%s:%d: %s is %lld, expected %lld\n", \
                   __FILE__, __LINE__, #actual, got_, want_); \
        } \
    } while (0)

/* Are the two texts equal? */
#define CHECK_TEXT(expected, actual) \
    do { \
        const char *want_ = (expected); \
        const char *got_ = (actual); \
        check_count++; \
        if (strcmp(want_, got_) != 0) { \
            check_failures++; \
            printf("%s:%d: %s is \"%s\", expected \"%s\"\n", \
                   __FILE__, __LINE__, #actual, got_, want_); \
        } \
    } while (0)

/* At the end of main: return check_result("name"); */
static inline int check_result(const char *name)
{
    printf("%s: %d checks, %d failed\n", name, check_count, check_failures);
    return check_failures == 0 ? 0 : 1;
}

#endif
```

```c file=test-ring.c with="ring.c samples.c"
#include "check.h"
#include "ring.h"
#include "samples.h"

static void test_ring(void)
{
    static struct ring r;
    char c = '?';

    CHECK_INT(false, ring_take(&r, &c));
    CHECK_INT('?', c);
    for (int i = 0; i < RING_SIZE; i++) {
        CHECK_INT(true, ring_put(&r, (char)('A' + i % 26)));
    }
    CHECK_INT(false, ring_put(&r, '!'));            /* full */
    CHECK_INT(1, r.lost);
    CHECK_INT(true, ring_take(&r, &c));
    CHECK_INT('A', c);                              /* the oldest is still there */
    CHECK_INT(true, ring_put(&r, 'z'));
    for (int i = 1; i < RING_SIZE; i++) {
        ring_take(&r, &c);
    }
    CHECK_INT('A' + (RING_SIZE - 1) % 26, c);
    CHECK_INT(true, ring_take(&r, &c));
    CHECK_INT('z', c);
    CHECK_INT(false, ring_take(&r, &c));
}

/* After many years, the counters begin again at 0. */
static void test_overflow(void)
{
    static struct ring r = {.in = UINT32_MAX, .out = UINT32_MAX};
    char c = '?';

    CHECK_INT(true, ring_put(&r, 'a'));
    CHECK_INT(true, ring_put(&r, 'b'));
    CHECK_INT(true, ring_take(&r, &c));
    CHECK_INT('a', c);
    CHECK_INT(true, ring_take(&r, &c));
    CHECK_INT('b', c);
    CHECK_INT(false, ring_take(&r, &c));
}

static void test_samples(void)
{
    struct samples s;

    samples_clear(&s);
    CHECK_INT(0, samples_stored(&s));
    samples_add(&s, 50);
    samples_add(&s, SAMPLE_MISSING);
    samples_add(&s, -12);
    CHECK_INT(3, samples_stored(&s));
    CHECK_INT(50, samples_get(&s, 0));
    CHECK_INT(SAMPLE_MISSING, samples_get(&s, 1));
    CHECK_INT(-12, s.lowest);
    CHECK_INT(50, s.highest);
    for (int i = 0; i < 100; i++) {
        samples_add(&s, i % 40);
    }
    CHECK_INT(SAMPLES, samples_stored(&s));
    CHECK_INT(12, samples_get(&s, 0));
    CHECK_INT(19, samples_get(&s, SAMPLES - 1));
    CHECK_INT(-12, s.lowest);                       /* not forgotten */
}

int main(void)
{
    test_ring();
    test_overflow();
    test_samples();
    return check_result("ring and samples");
}
```

```output for=test-ring.c
ring and samples: 92 checks, 0 failed
```

::: exercise 1 Write ring.c and samples.c
Write both files, until the test passes. You can build it by hand at first:

```text
gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow test-ring.c ring.c samples.c -o t && ./t
```

::: hint
`ring_put` does two things: it stores the character, and it raises `in`. Which one must come first? Imagine that the other side looks exactly between the two.
:::

::: hint
For the samples: `samples_clear` sets `lowest` to the largest possible number, and `highest` to the smallest (`SAMPLE_MISSING`). Then the first real value replaces both. A missing value is stored, but does not change them.
:::

::: hint
Let `in` and `out` run on for ever. The place in the array is `in % RING_SIZE`. `in - out` is then right even if `in` has already begun again at 0.
:::

::: solution
```c file=ring.c part
#include "ring.h"

_Static_assert((RING_SIZE & (RING_SIZE - 1)) == 0, "RING_SIZE must be a power of two");

bool ring_put(struct ring *r, char c)
{
    uint32_t in = r->in;

    if (in - r->out == RING_SIZE) {
        r->lost++;
        return false;
    }
    r->data[in % RING_SIZE] = c;        /* first the character ... */
    r->in = in + 1;                     /* ... and only then: "there is one more" */
    return true;
}

bool ring_take(struct ring *r, char *c)
{
    uint32_t out = r->out;

    if (out == r->in) {
        return false;
    }
    *c = r->data[out % RING_SIZE];
    r->out = out + 1;                   /* only now may the place be used again */
    return true;
}
```

```c file=samples.c part
#include "samples.h"

#include <assert.h>

void samples_clear(struct samples *s)
{
    *s = (struct samples){.lowest = INT_MAX, .highest = SAMPLE_MISSING};
}

void samples_add(struct samples *s, int tenths)
{
    s->values[s->count % SAMPLES] = tenths;
    s->count++;
    if (tenths == SAMPLE_MISSING) {
        return;
    }
    s->lowest = tenths < s->lowest ? tenths : s->lowest;
    s->highest = tenths > s->highest ? tenths : s->highest;
}

int samples_stored(const struct samples *s)
{
    return s->count < SAMPLES ? (int)s->count : SAMPLES;
}

int samples_get(const struct samples *s, int i)
{
    assert(i >= 0 && i < samples_stored(s));
    return s->values[(s->count - (unsigned int)samples_stored(s) + (unsigned int)i) % SAMPLES];
}
```

`ring_put` is called by the interrupt, and changes only `in` and `lost`. `ring_take` is called by the main program, and changes only `out`. So nobody can disturb the other one, and no lock is needed. This works because `volatile` keeps the order of the accesses, and because there is only one core. (See [Sharing data with interrupts](18-03-sharing-data-with-interrupts.md).)
:::
:::

## Step 2: the state machine [Core]

Draw it first. On paper, with circles and arrows. Then compare:

```flow alt="The five states. Ok goes to waiting if it is bad. Waiting goes to loud if the time is over, and back to ok if it is good. Loud goes to quiet with ack, and to past if it is good again. Quiet goes to ok when it is good. Past goes to ok with ack, and to loud if it is bad again."
OK -wrong-> Waiting -10 minutes over-> Loud: siren and lamp
Loud: siren and lamp -ack-> Quiet: lamp
Loud: siren and lamp -right again-> Past: lamp
```

These are the ways into an alarm. And these are the ways out of it, together with everything else:

| State | wrong | right again | `ack` |
|---|---|---|---|
| **ok** | waiting | - | - |
| **waiting** | loud, after 10 minutes | ok | - |
| **loud** | - | past | quiet (if still wrong), otherwise ok |
| **quiet** | - | ok | - |
| **past** | loud, at once | - | ok (or quiet, if it is wrong again at this moment) |

If two things come at the same time, `ack` wins: somebody is there.

Why does *past* go to *loud* at once, without waiting ten minutes? Because something was wrong already this night, and nobody has looked at it yet. This was a decision. Write it down, and ask the hospital.

```c file=alarm.h
#ifndef ALARM_H
#define ALARM_H

#include <stdbool.h>
#include <stdint.h>

/* When does the siren howl, and when is the lamp on? Knows no pins and no clock. */

enum alarm_state {
    ALARM_OK,                   /**< everything is all right */
    ALARM_WAITING,              /**< something is wrong, but not for long yet */
    ALARM_LOUD,                 /**< too long: siren and lamp */
    ALARM_QUIET,                /**< still wrong, but somebody knows: only the lamp */
    ALARM_PAST,                 /**< all right again, but nobody has noticed it: lamp */
    ALARM_STATES
};

struct alarm_input {
    bool bad;                   /**< the temperature is wrong right now */
    bool time_over;             /**< the state has lasted as long as it may */
    bool acknowledged;          /**< somebody has typed "ack" */
};

struct alarm {
    enum alarm_state state;
    uint32_t since_ms;
    uint32_t delay_ms;          /**< so long may it be wrong without an alarm */
};

/** The next state. Has no memory, so it can be tested completely. */
enum alarm_state alarm_next(enum alarm_state state, struct alarm_input in);

/** Call it in each round. @return true if the state has changed. */
bool alarm_update(struct alarm *a, uint32_t now_ms, bool bad, bool acknowledged);

bool alarm_siren(enum alarm_state state);
bool alarm_lamp(enum alarm_state state);

/** A word for people, for example "ALARM". */
const char *alarm_name(enum alarm_state state);

#endif
```

The test contains the whole table: 5 states with 8 possible inputs each. So there is no case that nobody has thought about.

```c file=test-alarm.c with="alarm.c"
#include "alarm.h"
#include "check.h"

#define O ALARM_OK
#define W ALARM_WAITING
#define L ALARM_LOUD
#define Q ALARM_QUIET
#define P ALARM_PAST

/* All 5 states with all 8 inputs. The columns count in binary:
   bad, time_over, acknowledged = 000, 001, 010 ... 111 */
static const enum alarm_state table[ALARM_STATES][8] = {
    /*                 good                | bad              */
    /*             -    ack  time both     | -  ack time both */
    [ALARM_OK]      = {O, O, O, O,           W, W, W, W},
    [ALARM_WAITING] = {O, O, O, O,           W, W, L, L},
    [ALARM_LOUD]    = {P, O, P, O,           L, Q, L, Q},
    [ALARM_QUIET]   = {O, O, O, O,           Q, Q, Q, Q},
    [ALARM_PAST]    = {P, O, P, O,           L, Q, L, Q},
};

static void test_table(void)
{
    for (int state = 0; state < ALARM_STATES; state++) {
        for (int i = 0; i < 8; i++) {
            struct alarm_input in = {
                .bad = (i & 4) != 0, .time_over = (i & 2) != 0, .acknowledged = (i & 1) != 0
            };

            CHECK_INT(table[state][i], alarm_next((enum alarm_state)state, in));
        }
    }
}

static void test_a_bad_night(void)
{
    struct alarm a = {.delay_ms = 600000, .since_ms = 5000};
    uint32_t t = 5000;

    CHECK_INT(true, alarm_update(&a, t, true, false));
    t += 599999;
    CHECK_INT(false, alarm_update(&a, t, true, false));
    CHECK_INT(false, alarm_siren(a.state));
    t += 1;
    CHECK_INT(true, alarm_update(&a, t, true, false));
    CHECK_INT(true, alarm_siren(a.state) && alarm_lamp(a.state));
    t += 1000;
    CHECK_INT(true, alarm_update(&a, t, true, true));       /* "ack" */
    CHECK_INT(true, !alarm_siren(a.state) && alarm_lamp(a.state));
    CHECK_INT(true, alarm_update(&a, t, false, false));
    CHECK_INT(false, alarm_lamp(a.state));
}

/* The clock in ms begins again at 0 after 49 days. */
static void test_overflow(void)
{
    struct alarm a = {.delay_ms = 1000};

    alarm_update(&a, UINT32_MAX - 499, true, false);
    CHECK_INT(false, alarm_update(&a, 499, true, false));
    CHECK_INT(true, alarm_update(&a, 500, true, false));
}

int main(void)
{
    test_table();
    test_a_bad_night();
    test_overflow();
    return check_result("alarm");
}
```

```output for=test-alarm.c
alarm: 51 checks, 0 failed
```

::: exercise 2 Write alarm.c
Write the state machine. `alarm_next` has no memory and no clock. `alarm_update` adds both: it asks `alarm_next`, and if the state changes, it stores the new state and the moment (`since_ms`). `alarm_name` returns one of the words `ok`, `waiting`, `ALARM`, `quiet` and `it was wrong`. Build it with

```text
gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow test-alarm.c alarm.c -o t && ./t
```

::: hint
One `switch` over the states. In each `case`, only the inputs that matter there.
:::

::: hint
For the time: `now_ms - a->since_ms >= a->delay_ms`. This stays correct when the clock begins again at 0. `now_ms >= a->since_ms + a->delay_ms` is not.
:::

::: solution
```c file=alarm.c part
#include "alarm.h"

enum alarm_state alarm_next(enum alarm_state state, struct alarm_input in)
{
    switch (state) {
    case ALARM_OK:
        return in.bad ? ALARM_WAITING : ALARM_OK;
    case ALARM_WAITING:
        return !in.bad        ? ALARM_OK
               : in.time_over ? ALARM_LOUD
                              : ALARM_WAITING;
    case ALARM_LOUD:
        return in.acknowledged ? (in.bad ? ALARM_QUIET : ALARM_OK)
               : in.bad        ? ALARM_LOUD
                               : ALARM_PAST;
    case ALARM_QUIET:
        return in.bad ? ALARM_QUIET : ALARM_OK;
    case ALARM_PAST:
        return in.acknowledged ? (in.bad ? ALARM_QUIET : ALARM_OK)
               : in.bad        ? ALARM_LOUD         /* it happens again: no waiting */
                               : ALARM_PAST;
    case ALARM_STATES:
        break;
    }
    return ALARM_LOUD;                              /* a broken value: make noise */
}

bool alarm_update(struct alarm *a, uint32_t now_ms, bool bad, bool acknowledged)
{
    enum alarm_state next = alarm_next(a->state, (struct alarm_input){
        .bad = bad,
        .time_over = now_ms - a->since_ms >= a->delay_ms,
        .acknowledged = acknowledged
    });

    if (next == a->state) {
        return false;
    }
    a->state = next;
    a->since_ms = now_ms;
    return true;
}

bool alarm_siren(enum alarm_state state)
{
    return state == ALARM_LOUD;
}

bool alarm_lamp(enum alarm_state state)
{
    return state == ALARM_LOUD || state == ALARM_QUIET || state == ALARM_PAST;
}

const char *alarm_name(enum alarm_state state)
{
    static const char *const names[ALARM_STATES] = {
        "ok", "waiting", "ALARM", "quiet", "it was wrong"
    };

    return state < ALARM_STATES ? names[state] : "?";
}
```

The last line of `alarm_next` is for a value that cannot occur, for example because a bit in the RAM has flipped. For *this* device, the safe answer is noise. For the gas burner, it was silence. The safe state is different for each device.
:::
:::

## Step 3: the command line [Core]

Here, strangers type. So the five questions from [Secure code](20-03-secure-code.md) apply: how long, how large, which characters, how often, who?

```c file=command.h
#ifndef COMMAND_H
#define COMMAND_H

#include <stdbool.h>

enum { LINE_LENGTH = 30 };

/** Collects characters until a line is complete. Begin with {0}. */
struct line {
    char text[LINE_LENGTH + 1];
    int length;
    bool too_long;
};

/**
 * @brief Adds a character. Knows backspace, and both kinds of Enter.
 * @return true if a line is complete. Then its text is in l->text, until the
 *         next call. If it was too long, the text is "?".
 */
bool line_add(struct line *l, char c);

enum command_kind {
    COMMAND_NONE,               /**< an empty line */
    COMMAND_STATUS,
    COMMAND_LOG,
    COMMAND_ACK,
    COMMAND_MAX,                /**< value: tenths of a degree, 0 to 999 */
    COMMAND_HANG,               /**< only for tests of the watchdog */
    COMMAND_UNKNOWN
};

struct command {
    enum command_kind kind;
    int value;
};

/** Understands a line such as "max 8.5". Whether 8.5 is sensible, the
    program must decide. */
struct command command_parse(const char *text);

#endif
```

```c file=test-command.c with="command.c"
#include "check.h"
#include "command.h"

/* Types a text. Returns the last complete line, or "(none)". */
static const char *type(struct line *l, const char *text)
{
    static char last[LINE_LENGTH + 1];

    strcpy(last, "(none)");
    for (; *text != '\0'; text++) {
        if (line_add(l, *text)) {
            strcpy(last, l->text);
        }
    }
    return last;
}

static void test_lines(void)
{
    struct line l = {0};

    CHECK_TEXT("(none)", type(&l, "sta"));
    CHECK_TEXT("status", type(&l, "tus\r"));
    CHECK_TEXT("", type(&l, "\n"));
    CHECK_TEXT("log", type(&l, "\b\bloh\bg\r"));
    CHECK_TEXT("ack", type(&l, "a\x01" "c\x1Bk\r"));
    CHECK_TEXT("123456789012345678901234567890", type(&l, "123456789012345678901234567890\r"));
    CHECK_TEXT("?", type(&l, "1234567890123456789012345678901\r"));
    CHECK_TEXT("status", type(&l, "status\r"));             /* and everything is fine again */
}

static void test_commands(void)
{
    static const struct {
        const char *text;
        enum command_kind kind;
        int value;
    } cases[] = {
        {"", COMMAND_NONE, 0}, {"status", COMMAND_STATUS, 0}, {"log", COMMAND_LOG, 0},
        {"ack", COMMAND_ACK, 0}, {"max 8", COMMAND_MAX, 80}, {"max 10.5", COMMAND_MAX, 105},
        {"max 0", COMMAND_MAX, 0}, {"max 99.9", COMMAND_MAX, 999},
        {"max", COMMAND_UNKNOWN, 0}, {"max ", COMMAND_UNKNOWN, 0}, {"max 100", COMMAND_UNKNOWN, 0},
        {"max -5", COMMAND_UNKNOWN, 0}, {"max 8.", COMMAND_UNKNOWN, 0},
        {"max 8.55", COMMAND_UNKNOWN, 0}, {"max 8x", COMMAND_UNKNOWN, 0},
        {"max  8", COMMAND_UNKNOWN, 0}, {"Status", COMMAND_UNKNOWN, 0},
        {"status ", COMMAND_UNKNOWN, 0}, {"?", COMMAND_UNKNOWN, 0},
        {"max 99999999999999999999", COMMAND_UNKNOWN, 0},
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        struct command c = command_parse(cases[i].text);

        CHECK_INT(cases[i].kind, c.kind);
        CHECK_INT(cases[i].value, c.value);
    }
}

int main(void)
{
    test_lines();
    test_commands();
    return check_result("command");
}
```

```output for=test-command.c
command: 48 checks, 0 failed
```

Most cases of this test are *wrong* inputs. That is right. There are four good commands, and infinitely many bad ones.

::: exercise 3 Write command.c
`line_add` collects characters. Characters that cannot be printed are ignored, except for Enter and backspace.

`command_parse` understands a complete line. The number behind `max ` has one or two digits, and then perhaps a point and exactly one more digit. For everything else, the kind is `COMMAND_UNKNOWN`, and the value 0. It checks only this *form*. Whether 99.9 degrees are allowed is decided by the one who owns the limit. The test needs only `command.c`.

::: hint
If a line is too long, do not cut it off. `max 10.5` must never become `max 1`. Remember that it was too long, and throw all of it away at Enter.
:::

::: hint
Count the digits in front of the point *while* you read them, and stop at the third one. Then the number can never overflow.
:::

::: solution
```c file=command.c part
#include "command.h"

#include <string.h>

enum { BACKSPACE = 8, DELETE = 127 };

bool line_add(struct line *l, char c)
{
    if (c == '\r' || c == '\n') {
        if (l->too_long) {
            l->text[0] = '?';
            l->length = 1;
        }
        l->text[l->length] = '\0';
        l->length = 0;
        l->too_long = false;
        return true;
    }
    if (c == BACKSPACE || c == DELETE) {
        l->length -= l->length > 0;
    } else if (l->length == LINE_LENGTH) {
        l->too_long = true;
    } else if (c >= ' ' && c <= '~') {
        l->text[l->length] = c;
        l->length++;
    }
    return false;
}

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

/* "8" or "8.5", at most two digits in front of the point. */
static bool parse_tenths(const char *text, int *tenths)
{
    int value = 0;
    int digits = 0;

    for (; is_digit(*text); text++) {
        digits++;
        if (digits > 2) {
            return false;
        }
        value = value * 10 + (*text - '0');
    }
    if (digits == 0) {
        return false;
    }
    value *= 10;
    if (text[0] == '.' && is_digit(text[1])) {
        value += text[1] - '0';
        text += 2;
    }
    if (*text != '\0') {
        return false;
    }
    *tenths = value;
    return true;
}

struct command command_parse(const char *text)
{
    static const struct {
        const char *name;
        enum command_kind kind;
    } names[] = {
        {"", COMMAND_NONE}, {"status", COMMAND_STATUS}, {"log", COMMAND_LOG},
        {"ack", COMMAND_ACK}, {"hang", COMMAND_HANG},
    };
    struct command c = {.kind = COMMAND_UNKNOWN};

    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
        if (strcmp(text, names[i].name) == 0) {
            c.kind = names[i].kind;
            return c;
        }
    }
    if (strncmp(text, "max ", 4) == 0 && parse_tenths(text + 4, &c.value)) {
        c.kind = COMMAND_MAX;
    }
    return c;
}
```

:::
:::

## Step 4: the settings [Core]

One single number has to survive a power failure, *at any moment*, also in the middle of writing. You know the principle from the [firmware update](19-10-firmware-update.md): never write over what is still needed. So there are two places, and we always write into the one that is not in use.

```c file=settings.h
#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>

/** The highest allowed temperature, in tenths of a degree. */
enum { UPPER_MIN = 40, UPPER_MAX = 120, UPPER_NORMAL = 80 };

/** @return UPPER_NORMAL if nothing sensible is stored. */
int settings_load(void);

/**
 * @brief Stores the value, so that it survives a power failure at any moment.
 * @param upper  from UPPER_MIN to UPPER_MAX
 * @return false if the memory does not answer. Then the old value is still there.
 */
bool settings_save(int upper);

#endif
```

```c file=crc16.h hidden
#ifndef CRC16_H
#define CRC16_H

#include <stddef.h>
#include <stdint.h>

/* CRC-16/CCITT-FALSE: polynomial 0x1021, begins with 0xFFFF, highest bit first,
   nothing at the end. The check value for "123456789" is 0x29B1. */
enum { CRC16_START = 0xFFFF };

/* For a message in several pieces, pass on the result of the piece before. */
uint16_t crc16(uint16_t crc, const void *data, size_t size);

#endif
```

```c file=crc16.c hidden part
#include "crc16.h"

uint16_t crc16(uint16_t crc, const void *data, size_t size)
{
    static const uint16_t table[16] = {
        0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
        0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF
    };
    const uint8_t *bytes = data;

    for (size_t i = 0; i < size; i++) {
        crc = (uint16_t)(crc << 4 ^ table[crc >> 12 ^ bytes[i] >> 4]);
        crc = (uint16_t)(crc << 4 ^ table[crc >> 12 ^ (bytes[i] & 15)]);
    }
    return crc;
}
```

(`crc16.h` and `crc16.c` are those from [CRC](18-11-crc.md).) For the test, we need the played device:

```c file=board-fake.h
#ifndef BOARD_FAKE_H
#define BOARD_FAKE_H

#include "board.h"

/* The played device. The tests may change and look at everything. */
struct fake {
    uint32_t ms;
    int tenths;
    bool is_thermometer_broken;
    const char *typed;                  /* what is still to be read */
    char printed[2000];                 /* what the program has written */
    bool siren;
    bool lamp;
    unsigned char memory[MEMORY_SIZE];
    int memory_calls;
    int memory_fails_at;                /* 0: never */
    int writes_only;                    /* a power failure: so many bytes arrive. 0: all */
};

extern struct fake fake;

/* 5 degrees, an empty memory, and nobody types. */
void fake_reset(void);

#endif
```

```c file=board-fake.c part
#include "board-fake.h"

#include <assert.h>
#include <string.h>

struct fake fake;

void fake_reset(void)
{
    fake = (struct fake){.tenths = 50, .typed = ""};
    memset(fake.memory, 0xFF, sizeof fake.memory);
}

bool board_start(void)
{
    return false;
}

uint32_t board_ms(void)
{
    return fake.ms;
}

void board_sleep(void)
{
    fake.ms++;
}

void board_feed(void)
{
}

bool board_temperature(int *tenths)
{
    if (!fake.is_thermometer_broken) {
        *tenths = fake.tenths;
    }
    return !fake.is_thermometer_broken;
}

void board_outputs(bool siren, bool lamp)
{
    fake.siren = siren;
    fake.lamp = lamp;
}

bool board_read(char *c)
{
    if (*fake.typed == '\0') {
        return false;
    }
    *c = *fake.typed;
    fake.typed++;
    return true;
}

void board_write(char c)
{
    size_t length = strlen(fake.printed);

    assert(length + 1 < sizeof fake.printed);
    fake.printed[length] = c;
    fake.printed[length + 1] = '\0';
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    assert(place + size <= MEMORY_SIZE);
    fake.memory_calls++;
    if (fake.memory_calls == fake.memory_fails_at) {
        return false;
    }
    memcpy(data, fake.memory + place, size);
    return true;
}

bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    assert(place + size <= MEMORY_SIZE && place % MEMORY_PAGE + size <= MEMORY_PAGE);
    fake.memory_calls++;
    if (fake.memory_calls == fake.memory_fails_at) {
        return false;
    }
    if (fake.writes_only > 0 && size > (size_t)fake.writes_only) {
        size = (size_t)fake.writes_only;
    }
    memcpy(fake.memory + place, data, size);
    return true;
}
```

```c file=test-settings.c with="settings.c crc16.c board-fake.c"
#include "board-fake.h"
#include "check.h"
#include "settings.h"

static void test_normal(void)
{
    fake_reset();
    CHECK_INT(UPPER_NORMAL, settings_load());       /* a new device */
    for (int upper = UPPER_MIN; upper <= UPPER_MAX; upper++) {
        CHECK_INT(true, settings_save(upper));
        CHECK_INT(upper, settings_load());
    }
}

/* After each failure: does it say the truth? */
static void test_failures(void)
{
    for (int call = 1; call <= 3; call++) {
        fake_reset();
        settings_save(60);
        settings_save(70);
        fake.memory_calls = 0;
        fake.memory_fails_at = call;
        CHECK_INT(false, settings_save(60));
        fake.memory_fails_at = 0;
        CHECK_INT(70, settings_load());
        CHECK_INT(true, settings_save(60));         /* the second attempt */
        CHECK_INT(60, settings_load());
    }
}

/* The power fails while writing: only the first bytes arrive. */
static void test_power_failure(void)
{
    for (int bytes = 1; bytes <= MEMORY_PAGE; bytes++) {
        fake_reset();
        settings_save(60);
        settings_save(70);
        fake.writes_only = bytes;
        settings_save(90);
        CHECK_INT(bytes == MEMORY_PAGE ? 90 : 70, settings_load());
    }
}

int main(void)
{
    test_normal();
    test_failures();
    test_power_failure();
    return check_result("settings");
}
```

```output for=test-settings.c
settings: 183 checks, 0 failed
```

`test_failures` lets each of the three accesses fail once. `test_power_failure` stops the writing after 1, 2, 3 ... bytes. For each of these moments, the old value must still be there.

::: exercise 4 Write settings.c
One entry fills a page of 8 bytes: in bytes 0 and 1 a number that goes up with each save, in 2 and 3 the value, 4 and 5 stay 0, and in 6 and 7 the CRC-16 over the first six. The CRC comes last. So if the power fails while writing, it does not fit. The two places are the first two pages of the memory. If both contain a valid entry, the one with the higher number wins.

If one place cannot be read while *loading*, take the other one. Build the test with `settings.c crc16.c board-fake.c`.

::: hint
"Cannot be read" and "contains nonsense" are two different answers. If one place cannot be read, do not store anything, and return false.
:::

::: hint
After 65,535, the number begins again at 0. Compare the *difference*, converted to `int16_t`: is it larger than 0?
:::

::: solution
```c file=settings.c part
#include "settings.h"

#include <assert.h>
#include <stdint.h>

#include "board.h"
#include "crc16.h"

/* There are two places, each one page of the EEPROM. We always write into the one
   that is not in use. A power failure can only destroy the new entry.
   0, 1 number of the entry   2, 3 value   4, 5 not used   6, 7 CRC over the first six */
enum { PLACES = 2, CRC_PLACE = 6 };

enum look { LOOK_FOUND, LOOK_EMPTY, LOOK_UNREADABLE };

struct entry {
    uint16_t number;
    int upper;
};

static unsigned int get16(const uint8_t *b)
{
    return b[0] | (unsigned int)b[1] << 8;
}

static void put16(uint8_t *b, unsigned int value)
{
    b[0] = (uint8_t)value;
    b[1] = (uint8_t)(value >> 8);
}

static enum look look_at(unsigned int place, struct entry *e)
{
    uint8_t b[MEMORY_PAGE];

    if (!board_memory_read(place * MEMORY_PAGE, b, sizeof b)) {
        return LOOK_UNREADABLE;
    }
    e->number = (uint16_t)get16(b);
    e->upper = (int)get16(b + 2);
    if (get16(b + CRC_PLACE) != crc16(CRC16_START, b, CRC_PLACE) || e->upper < UPPER_MIN
        || e->upper > UPPER_MAX) {
        return LOOK_EMPTY;
    }
    return LOOK_FOUND;
}

/* The place in use, or -1. */
static int find(struct entry *newest, bool *complete)
{
    int place = -1;

    *complete = true;
    for (unsigned int i = 0; i < PLACES; i++) {
        struct entry e = {0};
        enum look look = look_at(i, &e);

        if (look == LOOK_UNREADABLE) {
            *complete = false;
        } else if (look == LOOK_FOUND
                   && (place == -1 || (int16_t)(uint16_t)(e.number - newest->number) > 0)) {
            *newest = e;
            place = (int)i;
        }
    }
    return place;
}

int settings_load(void)
{
    struct entry e = {0};
    bool complete = false;

    return find(&e, &complete) == -1 ? UPPER_NORMAL : e.upper;
}

bool settings_save(int upper)
{
    struct entry old = {0};
    bool complete = false;
    int place = find(&old, &complete);
    uint8_t b[MEMORY_PAGE] = {0};

    assert(upper >= UPPER_MIN && upper <= UPPER_MAX);
    if (!complete) {
        return false;                           /* we do not know which one is in use */
    }
    if (place != -1 && old.upper == upper) {
        return true;
    }
    put16(b, old.number + 1u);
    put16(b + 2, (unsigned int)upper);
    put16(b + CRC_PLACE, crc16(CRC16_START, b, CRC_PLACE));
    return board_memory_write((unsigned int)(place + 1) % PLACES * MEMORY_PAGE, b, sizeof b);
}
```

:::
:::

## Step 5: everything together [Core]

`app.c` connects the parts. It is the only one that prints, and the only one that makes a decision out of a temperature: right or wrong? It never waits.

```c file=app.h
#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>

#include "alarm.h"
#include "command.h"
#include "samples.h"

/* A build for experiments can choose shorter times. */
#ifndef SAMPLE_MS
#define SAMPLE_MS 1000
#endif
#ifndef ALARM_MS
#define ALARM_MS 600000
#endif

enum {
    LOWER = 20,                 /**< tenths of a degree: vaccines must not freeze */
    MISSING_MAX = 3             /**< so many missing answers in a row are bad */
};

/** The whole device, without its hardware. */
struct app {
    struct samples samples;
    struct alarm alarm;
    struct line line;
    int upper;
    int missing;                /**< missing answers of the thermometer, in a row */
    uint32_t last_sample_ms;
};

void app_start(struct app *a, bool by_watchdog, uint32_t now_ms);

/** One round. Never waits. @return false if there was nothing to do. */
bool app_step(struct app *a, uint32_t now_ms);

#endif
```

```c file=print.h hidden
#ifndef PRINT_H
#define PRINT_H

/* A small printf for the board. Knows only:
   %d int   %u unsigned int   %s text   %c character   %% percent sign
   %T int in tenths: 215 becomes 21.5   %x uint32_t in hexadecimal */
void print(const char *format, ...);

#endif
```

```c file=print.c hidden part
#include <limits.h>
#include <stdarg.h>
#include "board.h"
#include "print.h"

static void put_text(const char *text)
{
    for (; *text != '\0'; text++) {
        board_write(*text);
    }
}

static void put_unsigned(unsigned int value)
{
    char digits[sizeof value * CHAR_BIT];
    int count = 0;

    do {
        digits[count] = (char)('0' + value % 10);
        count++;
        value /= 10;
    } while (value > 0);
    while (count > 0) {
        count--;
        board_write(digits[count]);
    }
}

static void put_hex(uint32_t value)
{
    for (int shift = 28; shift >= 0; shift -= 4) {
        board_write("0123456789abcdef"[value >> shift & 15]);
    }
}

/* Prints the sign, and returns the number without it. */
static unsigned int without_sign(int n)
{
    if (n >= 0) {
        return (unsigned int)n;
    }
    board_write('-');
    return 0u - (unsigned int)n;
}

void print(const char *format, ...)
{
    va_list rest;

    va_start(rest, format);
    for (; *format != '\0'; format++) {
        if (*format != '%') {
            board_write(*format);
            continue;
        }
        format++;
        if (*format == '\0') {
            break;
        }
        switch (*format) {
        case 'd':
            put_unsigned(without_sign(va_arg(rest, int)));
            break;
        case 'u':
            put_unsigned(va_arg(rest, unsigned int));
            break;
        case 's':
            put_text(va_arg(rest, const char *));
            break;
        case 'c':
            board_write((char)va_arg(rest, int));
            break;
        case 'T': {
            unsigned int tenths = without_sign(va_arg(rest, int));

            put_unsigned(tenths / 10);
            board_write('.');
            put_unsigned(tenths % 10);
            break;
        }
        case 'x':
            put_hex(va_arg(rest, uint32_t));
            break;
        case '%':
            board_write('%');
            break;
        default:
            board_write('?');
            break;
        }
    }
    va_end(rest);
}
```

The two times can be changed by the build. With `-DALARM_MS=2000`, one does not have to wait ten minutes for each experiment. (`print` is the small `printf` from the thermostat. `%T` prints tenths: 215 becomes `21.5`.)

The test reads like the order. For nearly each requirement, there is a small story:

```c file=test-app.c with="app.c alarm.c command.c samples.c settings.c crc16.c print.c board-fake.c" timeout=30
#include "app.h"
#include "board-fake.h"
#include "check.h"

static struct app app;

static void begin(void)
{
    fake_reset();
    app_start(&app, false, fake.ms);
}

/* Lets time pass, and forgets what was printed before. */
static void seconds(int count)
{
    uint32_t end = fake.ms + (uint32_t)count * 1000;

    fake.printed[0] = '\0';
    while (fake.ms != end) {
        app_step(&app, fake.ms);
        fake.ms++;
    }
}

static const char *type(const char *text)
{
    fake.printed[0] = '\0';
    fake.typed = text;
    while (app_step(&app, fake.ms)) {
        /* until there is nothing to do */
    }
    return fake.printed;
}

static void test_start(void)
{
    begin();
    CHECK_TEXT("FRIDGE GUARD 1.0\n", fake.printed);
    CHECK_TEXT("now 5.0 (5.0 to 5.0), allowed 2.0 to 8.0, ok\n", type("status\r"));
}

static void test_alarm(void)
{
    begin();
    fake.tenths = 81;
    seconds(600);
    CHECK_TEXT("waiting\n", fake.printed);
    CHECK_INT(false, fake.siren || fake.lamp);
    seconds(2);
    CHECK_TEXT("ALARM\n", fake.printed);
    CHECK_INT(true, fake.siren && fake.lamp);
    CHECK_TEXT("quiet\n", type("ack\r"));
    CHECK_INT(true, !fake.siren && fake.lamp);
    fake.tenths = 80;                               /* just allowed */
    seconds(2);
    CHECK_TEXT("ok\n", fake.printed);
    CHECK_INT(false, fake.lamp);
}

/* In the night, nobody is there. In the morning, somebody must notice it. */
static void test_nobody_there(void)
{
    begin();
    fake.tenths = 19;                               /* too cold */
    seconds(700);
    CHECK_INT(true, fake.siren);
    fake.tenths = 50;
    seconds(3600);
    CHECK_TEXT("it was wrong\n", fake.printed);
    CHECK_INT(true, !fake.siren && fake.lamp);
    CHECK_TEXT("now 5.0 (1.9 to 5.0), allowed 2.0 to 8.0, it was wrong\n", type("status\r"));
    CHECK_TEXT("ok\n", type("ack\r"));
}

/* The door is open for nine minutes. */
static void test_no_false_alarm(void)
{
    begin();
    fake.tenths = 150;
    seconds(540);
    fake.tenths = 60;
    seconds(5000);
    CHECK_TEXT("ok\n", fake.printed);
    CHECK_INT(false, fake.siren || fake.lamp);
}

static void test_thermometer(void)
{
    begin();
    seconds(3);
    fake.is_thermometer_broken = true;
    seconds(2);
    CHECK_TEXT("", fake.printed);
    seconds(610);
    CHECK_TEXT("waiting\nALARM\n", fake.printed);
    CHECK_TEXT("- - - - - - - -\n", type("log\r"));
}

static void test_limit(void)
{
    begin();
    CHECK_TEXT("stored\n", type("max 10.5\r"));
    CHECK_TEXT("refused: only 4.0 to 12.0\n", type("max 12.1\r"));
    CHECK_TEXT("refused: only 4.0 to 12.0\n", type("max 0\r"));
    CHECK_TEXT("status, log, ack, max N\n", type("max\r"));
    fake.memory_calls = 0;
    fake.memory_fails_at = 1;
    CHECK_TEXT("not stored, please try again\n", type("max 7\r"));
    app_start(&app, true, fake.ms);                 /* a restart */
    CHECK_TEXT("not stored, please try again\nFRIDGE GUARD 1.0\nrestarted by the watchdog\n",
               fake.printed);
    CHECK_INT(105, app.upper);
}

int main(void)
{
    test_start();
    test_alarm();
    test_nobody_there();
    test_no_false_alarm();
    test_thermometer();
    test_limit();
    return check_result("app");
}
```

```output for=test-app.c
app: 27 checks, 0 failed
```

::: exercise 5 Write app.c
`app_start` sets everything up: it loads the limit, sets the delay of the alarm to `ALARM_MS`, switches siren and lamp off, prints `FRIDGE GUARD 1.0`, and measures for the first time.

`app_step` does one round: measure if it is time, update the state machine, and take *one* character. If a line is complete, execute it. For `ack`, this means: update the state machine once more, now with `acknowledged`. The function returns whether there was anything to do.

- Whenever the state changes, print its name, and set siren and lamp.
- `status` shows the newest measurement, or `-` if it is missing. The part in parentheses is left out if there was never a real value.
- `log` prints the stored values with one space between them, the oldest first, and `-` for a missing one.
- An unknown command prints the list of commands. An empty line prints nothing.
- `hang` runs into an endless loop, but only if the program was built with `-DEXPERIMENT`. Otherwise, it does nothing. The test bench needs it, to see whether the watchdog bites.

All other texts are in the test. To build it, you need all `.c` files from steps 1 to 5 except the other tests, and `crc16.c`, `print.c` and `board-fake.c`.

::: hint
Is it wrong right now? Either three answers are missing, or the last *real* answer is outside of the limits. One single missing answer in between changes nothing. And if there was never a real one, wait for the third missing answer.
:::

::: hint
Write `a->last_sample_ms += SAMPLE_MS;`, and not `= now_ms`. Otherwise, each small delay adds up.
:::

::: hint
For `max`: first check, then store, and only if storing has worked, use the new limit. So the device never shows a value that is gone after the next power failure.
:::

::: solution
```c file=app.c part
#include "app.h"

#include "board.h"
#include "print.h"
#include "settings.h"

static bool is_bad(const struct app *a)
{
    const struct samples *s = &a->samples;
    int newest = SAMPLE_MISSING;

    if (a->missing >= MISSING_MAX) {
        return true;
    }
    for (int i = samples_stored(s) - 1; i >= 0 && newest == SAMPLE_MISSING; i--) {
        newest = samples_get(s, i);             /* the last real answer */
    }
    return newest != SAMPLE_MISSING && (newest < LOWER || newest > a->upper);
}

static void measure(struct app *a)
{
    int tenths = 0;

    if (board_temperature(&tenths)) {
        a->missing = 0;
        samples_add(&a->samples, tenths);
    } else {
        a->missing += a->missing < MISSING_MAX;
        samples_add(&a->samples, SAMPLE_MISSING);
    }
}

static void update(struct app *a, uint32_t now_ms, bool acknowledged)
{
    if (alarm_update(&a->alarm, now_ms, is_bad(a), acknowledged)) {
        print("%s\n", alarm_name(a->alarm.state));
        board_outputs(alarm_siren(a->alarm.state), alarm_lamp(a->alarm.state));
    }
}

static void print_sample(int tenths)
{
    if (tenths == SAMPLE_MISSING) {
        print("-");
    } else {
        print("%T", tenths);
    }
}

static void show_status(const struct app *a)
{
    const struct samples *s = &a->samples;
    int count = samples_stored(s);

    print("now ");
    print_sample(count > 0 ? samples_get(s, count - 1) : SAMPLE_MISSING);
    if (s->highest != SAMPLE_MISSING) {
        print(" (%T to %T)", s->lowest, s->highest);
    }
    print(", allowed %T to %T, %s\n", LOWER, a->upper, alarm_name(a->alarm.state));
}

static void show_log(const struct app *a)
{
    int count = samples_stored(&a->samples);

    for (int i = 0; i < count; i++) {
        print_sample(samples_get(&a->samples, i));
        print(i + 1 < count ? " " : "\n");
    }
}

static void set_upper(struct app *a, int tenths)
{
    if (tenths < UPPER_MIN || tenths > UPPER_MAX) {
        print("refused: only %T to %T\n", UPPER_MIN, UPPER_MAX);
        return;
    }
    if (!settings_save(tenths)) {
        print("not stored, please try again\n");
        return;
    }
    a->upper = tenths;
    print("stored\n");
}

static void hang(void)
{
#ifdef EXPERIMENT
    for (;;) {
        /* the watchdog should help us */
    }
#endif
}

static void execute(struct app *a, const char *text, uint32_t now_ms)
{
    struct command c = command_parse(text);

    switch (c.kind) {
    case COMMAND_NONE:
        break;
    case COMMAND_STATUS:
        show_status(a);
        break;
    case COMMAND_LOG:
        show_log(a);
        break;
    case COMMAND_ACK:
        update(a, now_ms, true);
        break;
    case COMMAND_MAX:
        set_upper(a, c.value);
        break;
    case COMMAND_HANG:
        hang();
        break;
    case COMMAND_UNKNOWN:
        print("status, log, ack, max N\n");
        break;
    }
}

void app_start(struct app *a, bool by_watchdog, uint32_t now_ms)
{
    *a = (struct app){
        .alarm = {.delay_ms = ALARM_MS, .since_ms = now_ms},
        .upper = settings_load(),
        .last_sample_ms = now_ms
    };
    samples_clear(&a->samples);
    board_outputs(false, false);
    print("FRIDGE GUARD 1.0\n");
    if (by_watchdog) {
        print("restarted by the watchdog\n");
    }
    measure(a);
}

bool app_step(struct app *a, uint32_t now_ms)
{
    char c = '\0';
    bool busy = false;

    if (now_ms - a->last_sample_ms >= SAMPLE_MS) {
        a->last_sample_ms += SAMPLE_MS;
        measure(a);
        busy = true;
    }
    update(a, now_ms, false);
    if (board_read(&c)) {
        if (line_add(&a->line, c)) {
            execute(a, a->line.text, now_ms);
        }
        busy = true;
    }
    return busy;
}
```

:::
:::

At this moment, the device is finished in a certain sense. It fulfils nearly all requirements. Only: it does not exist yet. Everything has run on the PC.

## Step 6: the chip [Core]

Now the lower side of the border. Our board is the Cortex-M3 from Parts 16 to 19, emulated by QEMU, with a real type of thermometer (TMP105) and an EEPROM on the I2C bus.

```c file=i2c.h hidden
#ifndef I2C_H
#define I2C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* address: 7 bits. false: nobody answered, or the bus is blocked.
   size may be 0: then only the address is sent, to see whether anybody is there. */
bool i2c_write(uint8_t address, const uint8_t *data, size_t size);
bool i2c_read(uint8_t address, uint8_t *data, size_t size);

/* First writes, then reads, without a stop in between. */
bool i2c_write_read(uint8_t address, const uint8_t *out, size_t out_size, uint8_t *in,
                    size_t in_size);

/* Frees a bus that is blocked by a slave. false: it did not work. */
bool i2c_recover(void);

#endif
```

```c file=i2c.c hidden part
#include "i2c.h"
#include "wires.h"

enum { PATIENCE = 1000, WRITE = 0, READ = 1 };

/* Lets go of SCL, and waits until it is really high. A slave may hold it. */
static bool raise_clock(void)
{
    scl(true);
    for (int i = 0; i < PATIENCE; i++) {
        if (scl_is_high()) {
            wires_wait();
            return true;
        }
        wires_wait();
    }
    return false;
}

static bool start(void)
{
    sda(true);
    wires_wait();
    if (!raise_clock() || !sda_is_high()) {
        return false;                           /* blocked */
    }
    sda(false);                                 /* falls while SCL is high */
    wires_wait();
    scl(false);
    wires_wait();
    return true;
}

static bool stop(void)
{
    bool ok = false;

    scl(false);                                 /* only now may SDA change */
    wires_wait();
    sda(false);
    wires_wait();
    ok = raise_clock();
    sda(true);                                  /* rises while SCL is high */
    wires_wait();
    return ok;
}

/* One beat. Writes a bit (1 also means: only listen), and returns what was
   on the wire. ok becomes false if SCL is blocked. */
static bool beat(bool bit, bool *ok)
{
    bool seen = false;

    sda(bit);
    wires_wait();
    if (!raise_clock()) {
        *ok = false;
    }
    seen = sda_is_high();
    scl(false);
    wires_wait();
    return seen;
}

/* true if somebody has acknowledged the byte. */
static bool send_byte(uint8_t byte)
{
    bool ok = true;

    for (int i = 7; i >= 0; i--) {
        beat((byte >> i & 1) != 0, &ok);
    }
    return !beat(true, &ok) && ok;              /* low means ACK */
}

static bool receive_byte(uint8_t *byte, bool more)
{
    bool ok = true;
    unsigned int value = 0;

    for (int i = 0; i < 8; i++) {
        value = value << 1 | beat(true, &ok);
    }
    beat(!more, &ok);                           /* ACK if we want another one */
    *byte = (uint8_t)value;
    return ok;
}

static bool send_all(uint8_t address, const uint8_t *data, size_t size)
{
    if (!start() || !send_byte((uint8_t)(address << 1 | WRITE))) {
        return false;
    }
    for (size_t i = 0; i < size; i++) {
        if (!send_byte(data[i])) {
            return false;
        }
    }
    return true;
}

static bool receive_all(uint8_t address, uint8_t *data, size_t size)
{
    if (!start() || !send_byte((uint8_t)(address << 1 | READ))) {
        return false;
    }
    for (size_t i = 0; i < size; i++) {
        if (!receive_byte(&data[i], i + 1 < size)) {
            return false;
        }
    }
    return true;
}

bool i2c_write(uint8_t address, const uint8_t *data, size_t size)
{
    bool ok = send_all(address, data, size);

    return stop() && ok;                        /* always stop, also after an error */
}

bool i2c_read(uint8_t address, uint8_t *data, size_t size)
{
    bool ok = receive_all(address, data, size);

    return stop() && ok;
}

bool i2c_write_read(uint8_t address, const uint8_t *out, size_t out_size, uint8_t *in,
                    size_t in_size)
{
    bool ok = send_all(address, out, out_size) && receive_all(address, in, in_size);

    return stop() && ok;
}

bool i2c_recover(void)
{
    sda(true);                                  /* let go: also means "no ACK" */
    for (int i = 0; i < 9; i++) {
        scl(false);
        wires_wait();
        raise_clock();
    }
    return stop() && sda_is_high();
}
```

```c file=wires.h hidden
#ifndef WIRES_H
#define WIRES_H

#include <stdbool.h>

/* true: let go, the pull-up makes it high. false: pull it down. */
void scl(bool high);
void sda(bool high);

/* What is really on the wire. */
bool scl_is_high(void);
bool sda_is_high(void);

/* About a third of a beat: 3 microseconds at 100 kHz. */
void wires_wait(void);

#endif
```

```c file=chip-wires.c hidden part
#include <stdint.h>
#include "wires.h"

#define LET_GO (*(volatile uint32_t *)0x4002A000)       /* reading: the level of SDA */
#define PULL   (*(volatile uint32_t *)0x4002A004)

enum { SCL = 1u << 0, SDA = 1u << 1 };

void scl(bool high)
{
    *(high ? &LET_GO : &PULL) = SCL;
}

void sda(bool high)
{
    *(high ? &LET_GO : &PULL) = SDA;
}

/* This board cannot see the real level of SCL. So nobody may hold it here. */
bool scl_is_high(void)
{
    return true;
}

bool sda_is_high(void)
{
    return (LET_GO & SDA) != 0;
}

void wires_wait(void)
{
    for (volatile int i = 0; i < 5; i++) {
        /* a few microseconds */
    }
}
```

```c file=startup.c hidden part
#include <stdint.h>

extern uint32_t stack_top;
extern uint32_t data_source;
extern uint32_t data_begin;
extern uint32_t data_end;
extern uint32_t bss_begin;
extern uint32_t bss_end;

int main(void);

/* Semihosting: ends the experiment. A finished device would restart here. */
_Noreturn static void stop(void)
{
    register int request __asm__("r0") = 0x18;
    register int reason __asm__("r1") = 0x20026;

    __asm__ volatile ("bkpt 0xAB" : "+r" (request) : "r" (reason) : "memory");
    for (;;) {
        /* without a debugger, we stay here */
    }
}

_Noreturn void reset(void);
_Noreturn void reset(void)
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
    stop();
}

void unexpected(void);
void unexpected(void)
{
    for (;;) {
        /* stay here, so that the debugger can find us */
    }
}

/* assert calls this function of the library. Ours is much smaller. */
_Noreturn void __assert_func(const char *file, int line, const char *function,
                             const char *condition);
_Noreturn void __assert_func(const char *file, int line, const char *function,
                             const char *condition)
{
    (void)file;
    (void)line;
    (void)function;
    (void)condition;
    for (;;) {
        /* the debugger shows who has called us */
    }
}

__attribute__((weak, alias("unexpected"))) void nmi(void);
__attribute__((weak, alias("unexpected"))) void fault(void);
__attribute__((weak, alias("unexpected"))) void svc(void);
__attribute__((weak, alias("unexpected"))) void pendsv(void);
__attribute__((weak, alias("unexpected"))) void systick(void);
__attribute__((weak, alias("unexpected"))) void uart0_receive(void);

__attribute__((section(".vectors"), used))
static const union {
    const void *stack;
    void (*function)(void);
} vectors[16 + 32] = {
    [0] = {.stack = &stack_top}, [1] = {.function = reset},
    [2] = {.function = nmi}, [3] = {.function = fault},
    [4] = {.function = fault}, [5] = {.function = fault}, [6] = {.function = fault},
    [11] = {.function = svc}, [14] = {.function = pendsv}, [15] = {.function = systick},
    [16 + 0] = {.function = uart0_receive}
};
```

```c file=chip.ld hidden part
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 16K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 4K
}
ENTRY(reset)
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash
    .data : { data_begin = .; *(.data*) . = ALIGN(4); data_end = .; } > ram AT > flash
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    .noinit (NOLOAD) : { *(.noinit*) . = ALIGN(4); noinit_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
    ASSERT(stack_top - noinit_end >= 1K, "less than 1 KB left for the stack")
}
```

You have already written most of it, and you may take it over: `i2c.c` and `chip-wires.c` from [I2C](17-11-i2c.md), `startup.c` from [Startup code](16-08-startup-code.md), and `chip.ld` from the thermostat, with 16 KB of flash and 4 KB of RAM. This is R10: if the program gets too large, the linker refuses it. What is left for you is `chip.c`. The `main` is very short, and given:

```c file=main.c part
#include "app.h"
#include "board.h"

int main(void)
{
    static struct app app;
    bool by_watchdog = board_start();

    app_start(&app, by_watchdog, board_ms());
    for (;;) {
        bool busy = app_step(&app, board_ms());

        board_feed();                   /* only here, after a complete round */
        if (!busy) {
            board_sleep();
        }
    }
}
```

The watchdog is fed at exactly one place: in the loop, after a complete round. Not in an interrupt, because that would go on running even if the loop hangs.

And this is how CMake builds everything:

```cmake file=CMakeLists.txt
cmake_minimum_required(VERSION 3.25)
project(fridge_guard VERSION 1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)

# The part that knows no hardware. It is the same for the PC and for the chip.
add_library(guard STATIC app.c alarm.c command.c samples.c settings.c crc16.c print.c ring.c)
target_include_directories(guard PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(CMAKE_CROSSCOMPILING)
    # The firmware: the same library, and the real board behind the border.
    add_executable(firmware main.c chip.c chip-wires.c i2c.c startup.c)
    set_target_properties(firmware PROPERTIES SUFFIX .elf C_EXTENSIONS ON
        LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/chip.ld)
    target_link_libraries(firmware PRIVATE guard)
    target_link_options(firmware PRIVATE -nostartfiles --specs=nano.specs --specs=nosys.specs
        -T ${CMAKE_CURRENT_SOURCE_DIR}/chip.ld -Wl,--gc-sections -Wl,--print-memory-usage)
else()
    # The PC: the tests, and the test bench.
    enable_testing()
    foreach(name ring alarm command settings app)
        add_executable(test-${name} test-${name}.c board-fake.c)
        target_link_libraries(test-${name} PRIVATE guard)
        add_test(NAME ${name} COMMAND test-${name})
    endforeach()
    add_executable(bench bench.c)
    set_target_properties(bench PROPERTIES C_EXTENSIONS ON)
endif()
```

```cmake file=cortex-m3.cmake
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m3 -mthumb -ffunction-sections -fdata-sections")
```

```json file=CMakePresets.json
{
  "version": 6,
  "configurePresets": [
    {
      "name": "host",
      "binaryDir": "build/host",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug",
        "CMAKE_C_FLAGS": "-fsanitize=address,undefined -fno-sanitize-recover=all"
      }
    },
    {
      "name": "chip",
      "binaryDir": "build/chip",
      "toolchainFile": "cortex-m3.cmake",
      "cacheVariables": { "CMAKE_BUILD_TYPE": "MinSizeRel" }
    },
    {
      "name": "experiment",
      "inherits": "chip",
      "binaryDir": "build/experiment",
      "cacheVariables": {
        "CMAKE_C_FLAGS_MINSIZEREL": "-Os -DEXPERIMENT -DSAMPLE_MS=100 -DALARM_MS=2000"
      }
    }
  ],
  "buildPresets": [
    { "name": "host", "configurePreset": "host" },
    { "name": "chip", "configurePreset": "chip" },
    { "name": "experiment", "configurePreset": "experiment" }
  ],
  "testPresets": [
    { "name": "host", "configurePreset": "host", "output": { "outputOnFailure": true } }
  ]
}
```

The most important line is `add_library(guard ...)`. The *same* library, from the same files, is linked with the tests on the PC, and with the drivers on the chip. What was tested is what runs.

There are three presets. `host` is the PC with sanitizers. `chip` is the product. `experiment` is the same firmware, but it measures ten times per second, waits only 2 seconds for the alarm, and knows the command `hang`.

### The test bench

The last test does not ask any single part. It treats the device as the hospital does: it changes the temperature, waits for the alarm, types `ack`, and pulls out the plug. QEMU has a *monitor* for this, a second connection over which one can change the simulated world:

```bash file=board.sh
# bash board.sh FIRMWARE.elf MEMORY.bin MONITOR.sock
# The device in the emulator. MEMORY.bin is its EEPROM. Over MONITOR.sock, one can
# change the temperature.
if [ ! -f "$2" ]; then
    head -c 512 /dev/zero | tr '\0' '\377' > "$2"
fi
exec qemu-system-arm -M mps2-an385 -display none -serial stdio \
    -monitor "unix:$3,server=on,wait=off" \
    -drive if=none,id=memory,file="$2",format=raw \
    -device tmp105,address=0x48,id=thermometer \
    -device at24c-eeprom,address=0x50,rom-size=512,address-size=1,drive=memory \
    -kernel "$1" 2>/dev/null
```

```c file=bench.c std=gnu17 part
/* The test bench for the complete device: bench BOARD.sh FIRMWARE.elf
   It types on the serial port, changes the temperature, and pulls out the plug. */
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static const char *const memory_file = "bench-memory.bin";
static const char *const monitor_file = "bench-monitor.sock";

static pid_t device;
static int to_device;
static int from_device;
static int monitor = -1;

static long now_ms(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static void pause_ms(long ms)
{
    nanosleep(&(struct timespec){.tv_sec = ms / 1000, .tv_nsec = ms % 1000 * 1000000}, NULL);
}

static bool monitor_connect(void)
{
    struct sockaddr_un address = {.sun_family = AF_UNIX};

    snprintf(address.sun_path, sizeof address.sun_path, "%s", monitor_file);
    for (long end = now_ms() + 3000; now_ms() < end;) {
        monitor = socket(AF_UNIX, SOCK_STREAM, 0);
        if (connect(monitor, (struct sockaddr *)&address, sizeof address) == 0) {
            return true;
        }
        close(monitor);                         /* QEMU is not ready yet */
        pause_ms(20);
    }
    return false;
}

static bool plug_in(const char *board, const char *firmware)
{
    int down[2];
    int up[2];

    unlink(monitor_file);
    if (pipe(down) != 0 || pipe(up) != 0) {
        return false;
    }
    device = fork();
    if (device == 0) {
        dup2(down[0], STDIN_FILENO);
        dup2(up[1], STDOUT_FILENO);
        close(down[0]);
        close(down[1]);
        close(up[0]);
        close(up[1]);
        execlp("bash", "bash", board, firmware, memory_file, monitor_file, (char *)NULL);
        _exit(127);
    }
    close(down[0]);
    close(up[1]);
    to_device = down[1];
    from_device = up[0];
    return device > 0 && monitor_connect();
}

static void pull_out(void)
{
    kill(device, SIGKILL);
    waitpid(device, NULL, 0);
    close(to_device);
    close(from_device);
    close(monitor);
}

/* Reads until a line contains this text. */
static bool wait_for(const char *text, int limit_ms)
{
    long end = now_ms() + limit_ms;
    char line[200];
    size_t length = 0;

    for (;;) {
        struct pollfd source = {.fd = from_device, .events = POLLIN};
        long left = end - now_ms();
        char c = '\0';

        if (left <= 0 || poll(&source, 1, (int)left) <= 0 || read(from_device, &c, 1) != 1) {
            return false;
        }
        if (c != '\n' && length + 1 < sizeof line) {
            line[length] = c;
            length++;
            continue;
        }
        line[length] = '\0';
        length = 0;
        if (strstr(line, text) != NULL) {
            return true;
        }
    }
}

/* One step. type and tenths are optional: NULL, and -1. */
static bool step(const char *name, const char *type, int tenths, const char *want, int limit_ms)
{
    long start = now_ms();
    bool ok;

    if (tenths >= 0) {
        dprintf(monitor, "qom-set /machine/peripheral/thermometer temperature %d\n",
                tenths * 100);
    }
    if (type != NULL) {
        dprintf(to_device, "%s\r", type);
    }
    ok = wait_for(want, limit_ms);
    printf("%s: %s\n", ok ? "ok" : "FAILED", name);
    if (!ok) {
        printf("no \"%s\" within %ld ms\n", want, now_ms() - start);
    }
    return ok;
}

static bool before_power_failure(void)
{
    if (!step("it starts", NULL, 50, "FRIDGE GUARD 1.0", 3000)) {
        return false;
    }
    pause_ms(300);                              /* until it has measured the 5 degrees */
    return step("it measures", "status", -1, "now 5.0", 1000)
        && step("too warm", NULL, 95, "waiting", 1000)
        && step("the alarm comes", NULL, -1, "ALARM", 4000)
        && step("somebody comes", "ack", -1, "quiet", 1000)
        && step("the door is closed", NULL, 60, "ok", 1000)
        && step("nonsense is refused", "max 99", -1, "refused", 1000)
        && step("a new limit", "max 10.5", -1, "stored", 1000);
}

static bool after_power_failure(void)
{
    return step("it starts again", NULL, 95, "FRIDGE GUARD 1.0", 3000)
        && step("it knows the limit", "status", -1, "to 10.5", 1000)
        && step("the program hangs, the watchdog helps", "hang", -1, "by the watchdog", 3000)
        && step("and it still knows the limit", "status", -1, "to 10.5", 1000);
}

int main(int argc, char *argv[])
{
    bool ok = false;

    signal(SIGPIPE, SIG_IGN);
    if (argc != 3) {
        fprintf(stderr, "usage: bench BOARD.sh FIRMWARE.elf\n");
        return 2;
    }
    unlink(memory_file);                        /* a new device */
    if (plug_in(argv[1], argv[2])) {
        ok = before_power_failure();
        pull_out();
        if (ok) {
            ok = plug_in(argv[1], argv[2]) && after_power_failure();
            pull_out();
        }
    }
    unlink(memory_file);
    unlink(monitor_file);
    printf("%s\n", ok ? "THE DEVICE IS ALL RIGHT" : "STOPPED");
    return ok ? 0 : 1;
}
```

And one script for everything:

```bash file=check-all.sh
#!/bin/bash
# From the source to the finished device. Ends with 0 only if everything is all right.
set -euo pipefail
for preset in host chip experiment; do
    cmake --preset $preset > /dev/null
done
echo "== the PC: build and tests"
cmake --build --preset host > /dev/null
ctest --preset host | grep 'tests passed'
echo "== the firmware"
cmake --build --preset chip | grep -E 'flash|ram'
cmake --build --preset experiment > /dev/null
echo "== the complete device"
./build/host/bench board.sh build/experiment/firmware.elf
echo "READY FOR DELIVERY"
```

::: project 6 The finished device
Write `chip.c` with the ten functions of `board.h`, the interrupt handlers `systick` and `uart0_receive`, and `nmi` for the watchdog. `board_read` also sends each character back, so that people see what they type. A terminal does not do this by itself. Then run

```text
bash check-all.sh
```

until the last line is `READY FOR DELIVERY`.

Go forward in small steps. Begin with all ten functions, but empty: those with a result return `false` or 0. Then the linker is content. Build and start each step like this (end QEMU with Ctrl+C):

```text
cmake --preset experiment
cmake --build --preset experiment
bash board.sh build/experiment/firmware.elf memory.bin monitor.sock
```

1. `board_write`, and a `board_start` that switches the UART on. Now `FRIDGE GUARD 1.0` appears.
2. `systick`, `board_ms` and `board_sleep`. Now time passes. After three missing answers, `waiting` appears, and 2 seconds later `ALARM`: there is no thermometer yet.
3. `board_temperature`. Now `waiting` comes at once, because the thermometer of QEMU begins at 0 degrees.
4. `uart0_receive` and `board_read`. Now you can talk to it.
5. The memory, the watchdog, and `board_outputs`.

::: hint
All registers are known from the thermostat. Open `code/18-99-wrap-up/chip.c` beside your own file, but write every line yourself, and only if you can say what it is good for.
:::

::: hint
How does the program know after a restart that it was the watchdog? A variable in `.noinit` keeps its value. Write a special number into it in `nmi`, and delete it in `board_start`.
:::

::: hint
If nothing at all appears: start QEMU with `-S -gdb tcp::1234`, and connect `gdb-multiarch`. Does the program reach `main`? In which handler does it stand?
:::

::: solution
```c file=chip.c part compiler=arm-none-eabi-gcc std=gnu17
/* The board mps2-an385: Cortex-M3 with 25 MHz. The addresses are from its manual. */
#include "board.h"
#include "i2c.h"
#include "ring.h"

#define UART_DATA       (*(volatile uint32_t *)0x40004000)
#define UART_STATE      (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL    (*(volatile uint32_t *)0x40004008)
#define UART_INTERRUPT  (*(volatile uint32_t *)0x4000400C)
#define UART_DIVIDER    (*(volatile uint32_t *)0x40004010)
#define LEDS            (*(volatile uint32_t *)0x40028000)
#define SYSTICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD    (*(volatile uint32_t *)0xE000E014)
#define SYSTICK_VALUE   (*(volatile uint32_t *)0xE000E018)
#define NVIC_ISER       (*(volatile uint32_t *)0xE000E100)
#define RESET_CONTROL   (*(volatile uint32_t *)0xE000ED0C)
#define WATCHDOG_LOAD   (*(volatile uint32_t *)0x40008000)
#define WATCHDOG_MODE   (*(volatile uint32_t *)0x40008008)
#define WATCHDOG_CLEAR  (*(volatile uint32_t *)0x4000800C)
#define WATCHDOG_LOCK   (*(volatile uint32_t *)0x40008C00)

enum { CLOCK = 25000000, BAUD = 115200 };
enum { SENDER_FULL = 1u << 0, RECEIVED = 1u << 1 };
enum { BOTH_ON = 3, RECEIVE_INTERRUPT = 1u << 3 };
enum { LED_SIREN = 1u << 0, LED_LAMP = 1u << 1 };
enum { WATCHDOG_KEY = 0x1ACCE551, WATCHDOG_MS = 1000 };
enum { THERMOMETER = 0x48, MEMORY = 0x50, MEMORY_BUSY_MS = 10 };

static volatile uint32_t ms;
static struct ring typed;               /* uart0_receive puts in, board_read takes out */

/* Survives a restart, but not a power failure. */
enum { BITTEN = 0x7E57ED13 };
static uint32_t note __attribute__((section(".noinit")));

void systick(void);
void systick(void)
{
    ms++;
}

void uart0_receive(void);
void uart0_receive(void)
{
    UART_INTERRUPT = RECEIVED;          /* first delete the flag, then read */
    ring_put(&typed, (char)UART_DATA);  /* if it is full, the ring counts it */
}

/* The warning of the watchdog: the program hangs. */
void nmi(void);
void nmi(void)
{
    note = BITTEN;
    __asm__ volatile ("dsb");
    RESET_CONTROL = 0x05FA0004;
    for (;;) {
        /* it takes a few cycles */
    }
}

/* A crash is treated in the same way. */
void fault(void);
void fault(void)
{
    nmi();
}

bool board_start(void)
{
    bool by_watchdog = note == BITTEN;

    note = 0;
    UART_DIVIDER = CLOCK / BAUD;
    UART_CONTROL = BOTH_ON | RECEIVE_INTERRUPT;
    NVIC_ISER = 1u << 0;                /* UART 0, receiving */
    SYSTICK_LOAD = CLOCK / 1000 - 1;
    SYSTICK_VALUE = 0;
    SYSTICK_CONTROL = 7;                /* on, interrupt, clock of the core */
    i2c_recover();
    WATCHDOG_LOCK = WATCHDOG_KEY;
    WATCHDOG_LOAD = WATCHDOG_MS * (CLOCK / 1000);
    WATCHDOG_MODE = 3;                  /* warn first, then reset */
    WATCHDOG_LOCK = 0;
    return by_watchdog;
}

uint32_t board_ms(void)
{
    return ms;
}

void board_sleep(void)
{
    __asm__ volatile ("wfi");           /* at the latest, the next tick wakes us */
}

void board_feed(void)
{
    WATCHDOG_LOCK = WATCHDOG_KEY;
    WATCHDOG_CLEAR = 1;
    WATCHDOG_LOCK = 0;
}

/* TMP105: register 0, two bytes, in sixteenths of a degree, shifted by 4. */
bool board_temperature(int *tenths)
{
    const uint8_t number = 0;
    uint8_t raw[2] = {0};

    if (!i2c_write_read(THERMOMETER, &number, 1, raw, sizeof raw)) {
        return false;
    }
    *tenths = (int16_t)(raw[0] << 8 | raw[1]) / 16 * 10 / 16;
    return true;
}

/* Our board has no siren. Two of its LEDs play siren and lamp. */
void board_outputs(bool siren, bool lamp)
{
    LEDS = (siren ? LED_SIREN : 0u) | (lamp ? LED_LAMP : 0u);
}

void board_write(char c)
{
    if (c == '\n') {
        board_write('\r');
    }
    while (UART_STATE & SENDER_FULL) {
        /* wait until there is room: at most 87 microseconds */
    }
    UART_DATA = (unsigned char)c;
}

/* A terminal does not show what is typed. The device sends it back. */
static void echo(char c)
{
    if (c == '\r') {
        board_write('\n');
    } else if (c == 8 || c == 127) {    /* one back, a space over it, one back */
        board_write(8);
        board_write(' ');
        board_write(8);
    } else if (c >= ' ') {
        board_write(c);
    }
}

bool board_read(char *c)
{
    if (!ring_take(&typed, c)) {
        return false;
    }
    echo(*c);
    return true;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    const uint8_t from = (uint8_t)place;

    return i2c_write_read(MEMORY, &from, 1, data, size);
}

/* After a write, the EEPROM is busy for up to 5 ms, and does not answer. */
bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    const uint8_t *bytes = data;
    uint8_t message[1 + MEMORY_PAGE] = {(uint8_t)place};
    uint32_t start = 0;

    if (size > MEMORY_PAGE) {
        return false;
    }
    for (size_t i = 0; i < size; i++) {
        message[1 + i] = bytes[i];
    }
    if (!i2c_write(MEMORY, message, 1 + size)) {
        return false;
    }
    start = ms;
    while (!i2c_write(MEMORY, NULL, 0)) {
        if (ms - start > MEMORY_BUSY_MS) {
            return false;
        }
    }
    return true;
}
```

:::
:::

```console needs="qemu-system-arm arm-none-eabi-gcc" timeout=120 match="READY FOR DELIVERY"
$ bash check-all.sh
== the PC: build and tests
100% tests passed, 0 tests failed out of 5
== the firmware
           flash:        4372 B        16 KB     26.68%
             ram:         192 B         4 KB      4.69%
== the complete device
ok: it starts
ok: it measures
ok: too warm
ok: the alarm comes
ok: somebody comes
ok: the door is closed
ok: nonsense is refused
ok: a new limit
ok: it starts again
ok: it knows the limit
ok: the program hangs, the watchdog helps
ok: and it still knows the limit
THE DEVICE IS ALL RIGHT
READY FOR DELIVERY
```

Twelve steps, with a power failure and a hanging program in between. And every single line of this output can be repeated tomorrow, and after every change.

You can also sit down in front of the device yourself:

```console needs="qemu-system-arm arm-none-eabi-gcc" continue timeout=60 match="quiet"
$ (sleep 0.5; printf 'status\r'; sleep 2.4; printf 'log\r'; sleep 0.3; printf 'ack\r'; sleep 0.3) |
>     timeout 5 bash board.sh build/experiment/firmware.elf memory.bin monitor.sock | tr -d '\r'
FRIDGE GUARD 1.0
waiting
status
now 0.0 (0.0 to 0.0), allowed 2.0 to 8.0, waiting
ALARM
log
0.0 0.0 0.0 0.0 0.0 0.0 0.0 0.0
ack
quiet
$ arm-none-eabi-size build/chip/firmware.elf
   text	   data	    bss	    dec	    hex	filename
   4372	      0	    192	   4564	   11d4	build/chip/firmware.elf
```

The whole device needs a bit more than 4 KB of flash, and about 200 bytes of RAM, without the stack. The text of this chapter alone would need more than ten times as much.

::: in-firmware From the emulator to the hospital
What is missing before this device could really hang on a wall? A real board, with a housing and a real siren. A battery, for when the *power* fails, because then the refrigerator gets warm! A test in a real refrigerator, for weeks. A second, independent way to call for help, such as a message to a telephone. The update of the firmware, with a signature. Tests of the electronics, a manual, a responsible person. And for a medical product, the official permission. The program is an important part of a product, but only one of many.
:::

## The delivery [Core]

Before you send something to a customer, go through the list of requirements once more, and put a tick behind each one. Not from memory, but with the name of the test beside it. This is what the third column in the table above was for.

Then write the README. It needs four parts: what the device does. How to build and test it (one command). How to use it (the four commands). And what it does *not* do. This last part is the most honest one, and protects both sides. (Look at the first point. The lamp "it was wrong" from R5 does not survive a power failure! We noticed this only while writing this list. Is it bad? Ask the hospital. The cure would be a second entry in the memory, and it is a good first task for version 2.)

```text
Known limits
- After a power failure, the ten minutes begin from the start. An alarm that was not
  yet confirmed is forgotten.
- The log and the lowest and highest values are lost with the power.
- If the serial port sends more than 64 characters at once, some may be lost.
- The clock is not calibrated: ten minutes can be a few seconds more or less.
```

::: mental-model The bridge
A bridge is not finished when the last stone is in place. It is finished when the engineer stands under it, and the heaviest truck drives over it. (It is often told that engineers had to do this in former times. Whether it is true or not: it is a good attitude.)

Your check script is the truck. Would you stand under your program?

**Where this breaks down:** a truck shows that a bridge holds *today*. A program can be tested with the heaviest load a thousand times each night, for free. Few engineers have it so good. Use it.
:::

::: mistake The last change before the delivery
**What you see:** everything is tested. On the last evening, somebody changes one small text: "ALARM" becomes "Alarm!". It is only a text, so nobody runs the tests again. Nobody knew that the hospital had connected a computer to the serial port, with a small program that looks for the word `ALARM` and calls the night nurse. From the next morning on, it calls nobody.

**Why:** there is no change that is "only". Each one can be the one that breaks something.

**How to avoid it:** what is delivered is exactly the commit for which `check-all.sh` was green. Give it a tag: `git tag v1.0`. If anything changes after that, it is version 1.1, and the whole check runs again.
:::

More things that go wrong at the end:

- **Tests with other settings than the product.** Our bench uses `experiment`, with short times. So at least once, let the *real* firmware run for ten minutes at 9 degrees.
- **Nobody knows which version is in which device.** The first line of the output says it. Never change the program without the number.
- **"We will write the documentation later."** Then nobody remembers why *past* goes to *loud* at once.

::: wondering
**My solution looks different from the one in the book. Is that bad?** No. The tests decide. Compare both, and ask for each difference: what is the advantage of the other one? Often, yours will be better in one place.

**Why not simply buy a ready-made device?** For a hospital, this would be sensible. But now you can judge whether a ready-made one is any good. Ask the seller: what happens if the thermometer breaks? If they have to think for a long time, you know enough.

**Is this what work as a firmware developer looks like?** Yes, except that there are more meetings. The questions to the customer, the plan, the tests, a day lost to a wrong register, and then this moment in which a small piece of plastic suddenly does what you thought up.
:::

## Go on building [Deeper]

Version 2 of your device. Each of these is one or two evenings:

- **A clock.** With the RTC from [Real-time clock](17-06-real-time-clock.md), `log` can say *when* it was too warm.
- **A flight recorder.** Store each change of the state in the EEPROM, in a ring, with a CRC.
- **A second thermometer.** What does the device do if the two do not agree?
- **An update.** Put it behind the bootloader from [Firmware update](19-10-firmware-update.md).
- **Real hardware.** Take a Nucleo board, a TMP102 or LM75 (they are close relatives of the TMP105), and an LED with its resistor. Only `chip.c`, `chip-wires.c`, `chip.ld` and the addresses change. If anything else has to change, your border was in the wrong place.

## The last quiz [Core]

```quiz
Q: The customer writes: "The device should react quickly." What do you do?
- [ ] Make it as fast as possible :: How fast is that, and when are you finished?
- [x] Ask: how many seconds after which event? :: Yes. Then there is a requirement that can be tested.
- [ ] Write it into the README :: It would be a promise that nobody can check.
why: What cannot be tested is a wish, and not a requirement.

Q: Why is `alarm.c` the same file on the PC and on the chip?
- [ ] To save space on the disk :: Nobody would notice this kilobyte.
- [x] So that exactly what was tested runs in the device :: Yes. With two versions, one would have tested the wrong one.
- [ ] Because the chip understands the machine code of the PC :: It is compiled anew for each.
why: One library, two worlds around it.

Q: Where is the watchdog fed, and why there?
- [ ] In the timer interrupt, because it is so regular :: It goes on even if the loop hangs.
- [ ] In `app.c`, after each command :: Without commands, the device would restart every second.
- [x] In the loop, after a complete round :: Yes. It proves that the whole round works.
why: Feeding must mean "the important part is alive".

Q: The ring buffer is full, and one more character arrives. What is right?
- [x] Refuse the new one, and count it :: Yes. The old ones are the beginning of a command that would otherwise be torn.
- [ ] Write over the oldest one :: This is right for measurements, but not for commands.
- [ ] Wait in the interrupt until there is room :: The main program cannot make room while the interrupt is waiting.
why: What may be lost depends on what is in it.

Q: Everything is tested. When is the device "finished"?
- [ ] When there are no mistakes left in it :: Nobody can ever know that.
- [x] When each requirement has a test that passes, and the known limits are written down :: Yes. Then both sides know what they get.
- [ ] When the time is over :: This is when it is delivered. It is not the same.
why: "Finished" is an agreement, and not a feeling.
```

## Summary [Core]

::: summary
- Ask before you build. The most important requirement is often half a sentence.
- Requirements with numbers, and a test for each one.
- First the border, then the parts, then the code. The logic knows no hardware.
- Small steps, each with a green test and a commit.
- One command builds and checks everything, up to the pulled plug.
- Deliver exactly the version that was checked, with its known limits.

| Part | Solved with |
|---|---|
| interrupt to program | `ring.c`: one side writes `in`, the other one `out` |
| when to make noise | `alarm.c`: 5 states, 40 tested cases |
| strangers at the keyboard | `command.c`: count while reading, refuse the rest |
| power failure while storing | `settings.c`: two places, number, CRC |
| the same logic twice | `add_library(guard ...)` with two presets |
| the whole device | `bench.c` with QEMU and its monitor |
:::

This was the last chapter.

Many pages ago, `printf("Hello, world!\n");` was a riddle. Now you have built a device: with its own startup code, drivers, a state machine, a memory that survives a power failure, and a test bench that pulls out the plug. You know what every byte in it is for.

The appendices follow, with tables to look things up. But the next real page is an empty file on your computer. What will you build?
