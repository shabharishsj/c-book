# Part 20 wrap-up

Your thermostat has been running since the third part. It has a state machine for the burner, tasks, a watchdog, and settings that survive a power failure. All tests are green. Is it finished?

In this part, you have learned to ask unpleasant questions. So we do not build in anything new today. We *inspect* the device, as if a stranger had written it. We go through it with the questions of the last eight chapters.

This inspection was really done for this book, with the code of version 14 from the last part. It has found several weak points. One of them is a real mistake that has been in the thermostat since version 12. It has survived three versions, all tests and all reviews:

> The target is 21.5 degrees. The user sets it back to 20, and the device answers "ok". A few seconds later, it should store the new value, and print "saved". But this word does not come, and nobody notices. After the next power failure, the device heats to 21.5 again.

It happens only if a single reading of the memory chip goes wrong at exactly the right moment. You will find this place with a test that lets every access fail once.

::: goals
- Inspect a finished program with a list of questions
- Find a mistake that nobody has seen, by letting each access to the memory fail
- Protect the device against a thermometer that tells nonsense
- Check everything with a single command, from the static analysis to the complete device
- Find out which chapters deserve a second look
:::

(As before: a real gas burner has a certified control unit of its own. Never connect your own circuit to gas.)

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| name four answers to an error, and clean up in the right order? | [Error handling](20-01-error-handling.md) |
| change old code without breaking it? | [Clean code](20-02-clean-code-and-documentation.md) |
| find the border of a program, and ask five questions there? | [Secure code](20-03-secure-code.md) |
| say when you need a fake, and when a mock? | [Mocking hardware](20-04-mocking-hardware.md) |
| put all checks into one command? | [Automatic testing](20-05-automatic-testing.md) |
| calculate what an improvement can gain at most? | [Profiling](20-06-profiling-and-optimising.md) |
| find your way in 2,000 lines by a stranger? | [Reading other people's code](20-07-reading-other-peoples-code.md) |

## The inspection [Core]

First the map, as in [Reading other people's code](20-07-reading-other-peoples-code.md). The thermostat has three parts that send messages to each other:

```flow alt="Serial port sends characters to talk. Talk sends questions and orders to control. Control sends settings to saver. The saver uses the keeper, which reads and writes the memory chip."
Serial port -characters-> talk.c
talk.c -questions, orders-> control.c
control.c -settings-> saver.c -> keeper.c -> Memory chip
```

Then the questions. Each one means going through the code once, and looking only for this:

| Question | What was found |
|---|---|
| 20-01: Is there an error that nobody answers? | `post_send` returns false if a box is full. In 13 places, nobody looks at this result, and nobody can ever find out that something was lost |
| 20-01: Is "nothing there" the same as "I cannot see it"? | in `keeper.c`, yes! An entry that cannot be read counts as an empty one |
| 20-01: Is there a reaction to an error that is stronger than necessary? | one single missing answer of the thermometer switches the burner off, and starts it anew a minute later |
| 20-03: What is the worst that can come from outside? | a thermometer that shows 18 degrees for ever. The target is 20, so the burner runs for ever |
| 20-04: What was never tested? | the memory never fails in our tests |
| 20-05: How many commands does a complete check need? | seven, and they are written down nowhere |

### The mistake in the keeper

The keeper stores each change in a new place of the memory chip, so that no place wears out. When loading, the entry with the highest number wins. When saving, it first looks for the newest entry. If it already contains the same settings, nothing is written: "The best write is none at all."

Now suppose this is in the memory, and the user wants 20.0 again:

| Place | Number | Target |
|---|---|---|
| 0 | 1 | 20.0 |
| 1 | 2 | 21.5 |

1. The keeper reads place 0: number 1, target 20.0.
2. It reads place 1. In this moment, there is a disturbance on the bus. The reading fails. The old code treats this like an empty place, and goes on.
3. The other places are empty. So the "newest" entry is the one in place 0: 20.0.
4. The user wants 20.0. "It is there already", thinks the keeper, and writes nothing. It returns `true` to the saver: everything is fine.
5. After a restart, all readings succeed. Number 2 wins: 21.5.

Nobody finds this by looking at the device. And nobody finds it by reading, unless they ask exactly the right question. But a test that lets access 1 fail, then access 2, then access 3, finds it in milliseconds. This is the pattern from [Error handling](20-01-error-handling.md).

## Project: thermostat, version 15 [Core]

```c file=ring.h hidden
#ifndef RING_H
#define RING_H

#include <stdbool.h>

/* The arithmetic of a ring buffer. The array belongs to the caller, and its
   size must be a power of two. Begin with {0}. */
struct ring {
    unsigned int in;            /* how many were ever put in */
    unsigned int out;           /* how many were ever taken out or given up */
    unsigned int lost;          /* how many were refused or given up */
};

/* For a _Static_assert at each array. */
#define RING_SIZE_OK(size) ((size) > 0 && ((size) & ((size) - 1)) == 0)

unsigned int ring_count(const struct ring *r);

/* The place for a new entry. If the ring is full, false, and it counts as lost. */
bool ring_put(struct ring *r, unsigned int size, unsigned int *place);

/* The same, but it always succeeds: if the ring is full, the oldest is given up. */
unsigned int ring_put_over(struct ring *r, unsigned int size);

/* The place of the oldest entry, which is taken out. false if there is none. */
bool ring_take(struct ring *r, unsigned int size, unsigned int *place);

/* The place of an entry. 0 is the oldest. It must be below ring_count. */
unsigned int ring_place(const struct ring *r, unsigned int size, unsigned int number);

#endif
```

```c file=ring.c hidden part
#include <assert.h>
#include "ring.h"

unsigned int ring_count(const struct ring *r)
{
    return r->in - r->out;
}

bool ring_put(struct ring *r, unsigned int size, unsigned int *place)
{
    if (ring_count(r) == size) {
        r->lost++;
        return false;
    }
    *place = r->in % size;
    r->in++;
    return true;
}

unsigned int ring_put_over(struct ring *r, unsigned int size)
{
    if (ring_count(r) == size) {
        r->out++;
        r->lost++;
    }

    unsigned int place = r->in % size;

    r->in++;
    return place;
}

bool ring_take(struct ring *r, unsigned int size, unsigned int *place)
{
    if (ring_count(r) == 0) {
        return false;
    }
    *place = r->out % size;
    r->out++;
    return true;
}

unsigned int ring_place(const struct ring *r, unsigned int size, unsigned int number)
{
    assert(number < ring_count(r));
    return (r->out + number) % size;
}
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

```c file=history.h hidden
#ifndef HISTORY_H
#define HISTORY_H

#include "ring.h"

enum { HISTORY = 128 };         /* so many readings are kept */

_Static_assert(RING_SIZE_OK(HISTORY), "HISTORY must be a power of two");

/* The last HISTORY readings. Start with {0}. */
struct history {
    int readings[HISTORY];
    struct ring ring;
};

struct summary {
    int lowest;
    int highest;
    int average;
};

void history_add(struct history *h, int value);
int history_count(const struct history *h);

/* All since the start, also those that were given up. */
unsigned int history_total(const struct history *h);

/* i = 0 is the oldest reading that is still there. */
int history_get(const struct history *h, int i);

/* There must be at least one reading. */
struct summary history_summary(const struct history *h);

#endif
```

```c file=history.c hidden part
#include <assert.h>
#include "history.h"

void history_add(struct history *h, int value)
{
    h->readings[ring_put_over(&h->ring, HISTORY)] = value;
}

int history_count(const struct history *h)
{
    return (int)ring_count(&h->ring);
}

unsigned int history_total(const struct history *h)
{
    return h->ring.in;
}

int history_get(const struct history *h, int i)
{
    assert(i >= 0);
    return h->readings[ring_place(&h->ring, HISTORY, (unsigned int)i)];
}

struct summary history_summary(const struct history *h)
{
    int count = history_count(h);
    int total = 0;
    struct summary s = {0};

    assert(count > 0);
    s.lowest = s.highest = history_get(h, 0);
    for (int i = 0; i < count; i++) {
        int value = history_get(h, i);

        s.lowest = value < s.lowest ? value : s.lowest;
        s.highest = value > s.highest ? value : s.highest;
        total += value;
    }
    s.average = (total + count / 2) / count;
    return s;
}
```

```c file=device.h hidden
#ifndef DEVICE_H
#define DEVICE_H

#include <stdbool.h>
#include "history.h"
#include "ring.h"

/* Minutes between two readings. The build can choose another value. */
#ifndef THERMOSTAT_INTERVAL
#define THERMOSTAT_INTERVAL 10
#endif

_Static_assert(THERMOSTAT_INTERVAL >= 1 && THERMOSTAT_INTERVAL <= 60,
               "THERMOSTAT_INTERVAL must be from 1 to 60");

/* All temperatures are in tenths of a degree. */
enum {
    START_ROOM = 180,
    START_TARGET = 200,
    TARGET_MIN = 50,
    TARGET_MAX = 300,
    FROST_TARGET = 80,
    HYSTERESIS = 5,             /* this much above and below the target */
    WARMING = 2,                /* per minute, with the heating on */
    COOLING = 1,                /* per minute, with the heating off */
    COLDEST = 50,               /* the room never gets colder */
    INTERVAL = THERMOSTAT_INTERVAL
};

enum mode { MODE_AUTO, MODE_FROST, MODE_OFF, MODE_COUNT };

/* What the user has chosen. This part survives a restart. */
struct settings {
    int target;
    enum mode mode;
};

enum event_kind { EVENT_HEATING_ON, EVENT_HEATING_OFF, EVENT_READING };

struct event {
    enum event_kind kind;
    int minute;                 /* since the start */
    int room;                   /* on or off: before switching. Reading: its value */
};

enum { EVENTS = 8 };            /* so many can wait */

_Static_assert(RING_SIZE_OK(EVENTS), "EVENTS must be a power of two");

struct thermostat {
    struct settings settings;
    int room;
    int minutes_on;
    int elapsed;                /* minutes since the start */
    bool heating;
    struct history history;
    struct event events[EVENTS];
    struct ring events_ring;
};

/* Lets one minute pass. What happens is put into t->events. If nobody takes
   the events out in time, new ones are lost, and events_ring.lost counts them. */
void thermostat_tick(struct thermostat *t);

/* The same with a real thermometer: room is what it shows at this moment. */
void thermostat_step(struct thermostat *t, int room);

/* Takes out the oldest event. false if there is none. */
bool thermostat_next_event(struct thermostat *t, struct event *e);

/* false if the wish is not from 5 to 30 degrees. Then, *s stays as it is. */
bool settings_set_target(struct settings *s, double degrees);

/* "auto", "frost" or "off". */
const char *mode_name(enum mode mode);

#endif
```

```c file=device.c hidden part
#include <assert.h>
#include "device.h"

/* Should the heating be on now? Between the limits, nothing changes. */
static bool decide(int room, int target, bool heating)
{
    if (room < target - HYSTERESIS) {
        return true;
    }
    if (room > target + HYSTERESIS) {
        return false;
    }
    return heating;
}

/* The temperature of the room one minute later. */
static int next_room(int room, bool heating)
{
    int next = heating ? room + WARMING : room - COOLING;

    return next < COLDEST ? COLDEST : next;
}

static bool wants_heat(const struct thermostat *t)
{
    switch (t->settings.mode) {
    case MODE_AUTO:
        return decide(t->room, t->settings.target, t->heating);
    case MODE_FROST:
        return decide(t->room, FROST_TARGET, t->heating);
    case MODE_OFF:
    case MODE_COUNT:
        return false;
    }
    return false;
}

static void report_event(struct thermostat *t, enum event_kind kind)
{
    unsigned int place = 0;

    if (ring_put(&t->events_ring, EVENTS, &place)) {
        t->events[place] = (struct event){
            .kind = kind, .minute = t->elapsed, .room = t->room
        };
    }
}

/* Decides, and counts the minutes. */
static void control(struct thermostat *t)
{
    bool wanted = wants_heat(t);

    t->elapsed++;
    if (wanted != t->heating) {
        t->heating = wanted;
        report_event(t, wanted ? EVENT_HEATING_ON : EVENT_HEATING_OFF);
    }
    if (t->heating) {
        t->minutes_on++;
    }
}

static void record(struct thermostat *t)
{
    if (t->elapsed % INTERVAL == 0) {
        history_add(&t->history, t->room);
        report_event(t, EVENT_READING);
    }
}

void thermostat_tick(struct thermostat *t)
{
    control(t);
    t->room = next_room(t->room, t->heating);
    record(t);
}

void thermostat_step(struct thermostat *t, int room)
{
    t->room = room;
    control(t);
    record(t);
}

bool thermostat_next_event(struct thermostat *t, struct event *e)
{
    unsigned int place = 0;

    if (!ring_take(&t->events_ring, EVENTS, &place)) {
        return false;
    }
    *e = t->events[place];
    return true;
}

bool settings_set_target(struct settings *s, double degrees)
{
    if (!(degrees >= TARGET_MIN / 10.0 && degrees <= TARGET_MAX / 10.0)) {
        return false;                           /* also for NaN */
    }
    s->target = (int)(degrees * 10.0 + 0.5);
    return true;
}

const char *mode_name(enum mode mode)
{
    static const char *const names[MODE_COUNT] = {
        [MODE_AUTO] = "auto",
        [MODE_FROST] = "frost",
        [MODE_OFF] = "off"
    };

    assert(mode < MODE_COUNT);
    return names[mode];
}
```

```c file=heater.h hidden
#ifndef HEATER_H
#define HEATER_H

#include <stdbool.h>
#include <stdint.h>

/* A gas burner as a state machine. It knows no pins and no clock. */

enum heater_state {
    HEATER_OFF,
    HEATER_PURGE,               /* the fan blows old gas out */
    HEATER_IGNITION,            /* gas and spark, waiting for the flame */
    HEATER_BURNING,
    HEATER_COOLDOWN,            /* the fan runs on */
    HEATER_LOCKED,              /* something is wrong: a person has to look */
    HEATER_STATES
};

enum { HEATER_ATTEMPTS = 3 };

struct heater_input {
    bool wanted;                /* it should be warm */
    bool flame;                 /* the sensor sees a flame */
    bool time_over;             /* the state has lasted as long as it may */
    bool last_attempt;          /* no further ignition is allowed */
};

struct heater_output {
    bool fan;
    bool valve;                 /* gas flows */
    bool spark;
};

/* Begin with {0} and the limits. */
struct heater {
    enum heater_state state;
    uint32_t since;
    int attempts;               /* ignitions since the heating was switched on */
    uint32_t limits[HEATER_STATES];     /* in ms. 0: for ever */
};

/* The next state. Has no memory, so it can be tested completely. */
enum heater_state heater_next(enum heater_state state, struct heater_input in);

struct heater_output heater_output(enum heater_state state);
const char *heater_name(enum heater_state state);

/* Call it in each round. true: the state has changed. */
bool heater_update(struct heater *h, uint32_t now, bool wanted, bool flame);

/* Somebody has looked at it. Only does something if it is locked. */
void heater_unlock(struct heater *h, uint32_t now);

#endif
```

```c file=heater.c hidden part
#include "heater.h"

enum heater_state heater_next(enum heater_state state, struct heater_input in)
{
    switch (state) {
    case HEATER_OFF:
        return in.flame    ? HEATER_LOCKED      /* a flame without gas? */
               : in.wanted ? HEATER_PURGE
                           : HEATER_OFF;
    case HEATER_PURGE:
        return in.flame       ? HEATER_LOCKED
               : !in.wanted   ? HEATER_OFF
               : in.time_over ? HEATER_IGNITION
                              : HEATER_PURGE;
    case HEATER_IGNITION:
        if (!in.wanted) {
            return HEATER_COOLDOWN;
        }
        if (in.flame) {
            return HEATER_BURNING;
        }
        if (!in.time_over) {
            return HEATER_IGNITION;
        }
        return in.last_attempt ? HEATER_LOCKED : HEATER_PURGE;
    case HEATER_BURNING:
        if (!in.wanted) {
            return HEATER_COOLDOWN;
        }
        if (in.flame) {
            return HEATER_BURNING;
        }
        return in.last_attempt ? HEATER_LOCKED : HEATER_PURGE;
    case HEATER_COOLDOWN:
        return in.time_over ? HEATER_OFF : HEATER_COOLDOWN;
    case HEATER_LOCKED:
    case HEATER_STATES:
        break;
    }
    return HEATER_LOCKED;                       /* also for a broken value */
}

struct heater_output heater_output(enum heater_state state)
{
    static const struct heater_output outputs[HEATER_STATES] = {
        [HEATER_OFF] = {.fan = false},
        [HEATER_PURGE] = {.fan = true},
        [HEATER_IGNITION] = {.fan = true, .valve = true, .spark = true},
        [HEATER_BURNING] = {.fan = true, .valve = true},
        [HEATER_COOLDOWN] = {.fan = true},
        [HEATER_LOCKED] = {.fan = false}
    };

    return outputs[state < HEATER_STATES ? state : HEATER_LOCKED];
}

const char *heater_name(enum heater_state state)
{
    static const char *const names[HEATER_STATES] = {
        "off", "purging", "ignition", "burning", "cooling down", "LOCKED"
    };

    return state < HEATER_STATES ? names[state] : "?";
}

/* The only place that changes the state. */
static void enter(struct heater *h, enum heater_state next, uint32_t now)
{
    h->state = next;
    h->since = now;
    if (next == HEATER_IGNITION) {
        h->attempts++;
    } else if (next == HEATER_OFF || next == HEATER_COOLDOWN) {
        h->attempts = 0;
    }
}

bool heater_update(struct heater *h, uint32_t now, bool wanted, bool flame)
{
    uint32_t limit = h->state < HEATER_STATES ? h->limits[h->state] : 0;
    enum heater_state next = heater_next(h->state, (struct heater_input){
        .wanted = wanted,
        .flame = flame,
        .time_over = limit != 0 && now - h->since >= limit,
        .last_attempt = h->attempts >= HEATER_ATTEMPTS
    });

    if (next == h->state) {
        return false;
    }
    enter(h, next, now);
    return true;
}

void heater_unlock(struct heater *h, uint32_t now)
{
    if (h->state == HEATER_LOCKED) {
        enter(h, HEATER_OFF, now);
    }
}
```

```c file=button.h hidden
#ifndef BUTTON_H
#define BUTTON_H

#include <stdbool.h>

enum { BUTTON_QUIET = 20 };             /* so many ms without a change */

enum button_event { BUTTON_NOTHING, BUTTON_PRESSED, BUTTON_RELEASED };

/* One for each button. Begin with {0}: it is released. */
struct button {
    bool down;                          /* what we believe */
    int different;                      /* for so long, the wire has said otherwise */
};

/* Call it once per millisecond. raw: is the button down at this moment? */
enum button_event button_update(struct button *b, bool raw);

#endif
```

```c file=button.c hidden part
#include "button.h"

enum button_event button_update(struct button *b, bool raw)
{
    if (raw == b->down) {
        b->different = 0;                       /* all as before */
        return BUTTON_NOTHING;
    }
    b->different++;
    if (b->different < BUTTON_QUIET) {
        return BUTTON_NOTHING;                  /* perhaps it only bounces */
    }
    b->down = raw;
    b->different = 0;
    return raw ? BUTTON_PRESSED : BUTTON_RELEASED;
}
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

```c file=board.h hidden
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* What the program wants from the device. chip.c is for the Cortex-M3 with
   FreeRTOS, and sim.c for the PC. */

/* A simulated minute takes so many milliseconds. A real device: 60000. */
#ifndef MINUTE_MS
#define MINUTE_MS 1000
#endif

enum { MEMORY_SIZE = 256, MEMORY_PAGE = 8 };    /* the EEPROM */

enum board_button { BUTTON_WARMER, BUTTON_COLDER };

/* Why has the device started? */
enum board_cause { CAUSE_POWER, CAUSE_COMMAND, CAUSE_WATCHDOG, CAUSE_CRASH };

struct board_past {
    enum board_cause cause;
    unsigned int in_a_row;              /* restarts by watchdog or crash */
    uint32_t pc;                        /* after a crash: where it was */
};

/* Also starts the watchdog. */
struct board_past board_start(void);

uint32_t board_ms(void);                /* since the start; overflows */

void board_write(char c);
void board_echo(char c);                /* shows what somebody has typed */

/* Task number i: its name, and how many words of its stack were never used.
   false: there is no such task. */
bool board_task(int i, const char **name, unsigned int *words_left);

/* The burner. */
void board_burner(bool fan, bool valve, bool spark);
bool board_flame(void);

bool board_button(enum board_button which);     /* the raw level, may bounce */

/* In tenths of a degree. false: the thermometer does not answer. */
bool board_temperature(int *tenths);

/* Survives without power. Slow. Writing: at most to the end of one page of 8. */
bool board_memory_read(unsigned int place, void *data, size_t size);
bool board_memory_write(unsigned int place, const void *data, size_t size);

/* Starts the device anew. On the PC, it returns, and main begins again. */
void board_restart(void);

#endif
```

```c file=sim.h hidden
#ifndef SIM_H
#define SIM_H

#include <stdbool.h>

/* Only on the PC: what main needs from the simulated board. */
bool sim_is_on(void);                   /* false: the input is at its end */
bool sim_has_restarted(void);
void sim_sleep(void);                   /* a millisecond passes, or a line is read */
bool sim_read(char *c);                 /* never waits. false: nothing there */

#endif
```

```c file=sim.c hidden part
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"
#include "sim.h"

/* The board on the PC. The input comes from stdin. Time stands still, except
   for lines that begin with a special character:
   +30      30 minutes pass
   =21.5    the thermometer shows 21.5 degrees from now on
   =broken  it does not answer any more
   =noflame the burner does not ignite any more (=flame: it does)
   !warmer  somebody presses this button briefly (or !colder)
   The program itself never sees these lines. */

enum { PRESS_MS = 150, BOUNCE_MS = 5, FLAME_MS = 20 };

static char line[200];
static size_t place;
static uint32_t now;
static uint32_t waiting;                /* so many ms are still to pass */
static bool ended;
static bool restarted;

static int tenths = 180;
static bool thermometer_ok = true;
static bool gas;                        /* the valve is open */
static bool burns;
static bool flame_ok = true;
static uint32_t gas_since;

static int pressed = -1;                /* the button, or -1 */
static uint32_t pressed_at;

static unsigned char memory[MEMORY_SIZE];

struct board_past board_start(void)
{
    static bool before;                 /* it was already running */

    if (!before) {
        memset(memory, 0xFF, sizeof memory);
        before = true;
        return (struct board_past){.cause = CAUSE_POWER};
    }
    restarted = false;
    return (struct board_past){.cause = CAUSE_COMMAND};
}

bool sim_is_on(void)
{
    return !ended;
}

bool sim_has_restarted(void)
{
    return restarted;
}

uint32_t board_ms(void)
{
    return now;
}

/* true: the line was for the board, and not for the program. */
static bool special_line(void)
{
    switch (line[0]) {
    case '+':
        waiting = (uint32_t)strtoul(line + 1, NULL, 10) * MINUTE_MS;
        return true;
    case '=':
        if (strcmp(line, "=flame\n") == 0 || strcmp(line, "=noflame\n") == 0) {
            flame_ok = line[1] == 'f';
            return true;
        }
        thermometer_ok = strncmp(line, "=broken", 7) != 0;
        if (thermometer_ok) {
            tenths = (int)(strtod(line + 1, NULL) * 10 + 0.5);
        }
        return true;
    case '!':
        pressed = line[1] == 'w' ? BUTTON_WARMER : BUTTON_COLDER;
        pressed_at = now;
        waiting = 2 * PRESS_MS;
        return true;
    default:
        return false;
    }
}

void sim_sleep(void)
{
    if (waiting > 0) {
        waiting--;
        now++;
        return;
    }
    if (fgets(line, sizeof line, stdin) == NULL) {
        ended = true;
        return;
    }
    place = 0;
    if (special_line()) {
        line[0] = '\0';
    }
}

bool sim_read(char *c)
{
    if (waiting > 0 || line[place] == '\0') {
        return false;
    }
    *c = line[place];
    place++;
    return true;
}

void board_write(char c)
{
    putchar(c);
}

void board_burner(bool fan, bool valve, bool spark)
{
    (void)fan;                          /* the messages are enough here */
    if (valve && !gas) {
        gas_since = now;
    }
    gas = valve;
    burns = burns && valve;
    burns = burns || (spark && flame_ok);
}

/* It takes a moment until the sensor sees the flame. */
bool board_flame(void)
{
    burns = burns && flame_ok;
    return burns && gas && now - gas_since >= FLAME_MS;
}

/* Bounces at the beginning, as a real one does. */
bool board_button(enum board_button which)
{
    uint32_t since = now - pressed_at;

    if (pressed != (int)which || since >= PRESS_MS) {
        return false;
    }
    return since >= BOUNCE_MS || since % 2 == 1;
}

bool board_temperature(int *t)
{
    if (thermometer_ok) {
        *t = tenths;
    }
    return thermometer_ok;
}

bool board_memory_read(unsigned int from, void *data, size_t size)
{
    if (from + size > sizeof memory) {
        return false;
    }
    memcpy(data, memory + from, size);
    return true;
}

bool board_memory_write(unsigned int to, const void *data, size_t size)
{
    if (to + size > sizeof memory || to % MEMORY_PAGE + size > MEMORY_PAGE) {
        return false;
    }
    memcpy(memory + to, data, size);
    return true;
}

void board_echo(char c)
{
    (void)c;                            /* the terminal does it */
}

bool board_task(int i, const char **name, unsigned int *words_left)
{
    (void)i;
    (void)name;
    (void)words_left;
    return false;
}

void board_restart(void)
{
    restarted = true;
}
```

```c file=talk.h hidden
#ifndef TALK_H
#define TALK_H

#include <stdbool.h>
#include "board.h"
#include "device.h"

/* The command line. The only part that prints. */

enum { TALK_LINE = 40 };

struct talk {
    char line[TALK_LINE + 1];
    int length;
    bool too_long;
};

/* saved: the settings that were found, or NULL. */
void talk_start(struct talk *t, struct board_past past, const struct settings *saved,
                bool safe_mode);

/* Waits for a message and works on it. false: nothing has come in this time. */
bool talk_round(struct talk *t, uint32_t wait_ms);

#endif
```

```c file=saver.h hidden
#ifndef SAVER_H
#define SAVER_H

#include <stdbool.h>
#include <stdint.h>

/* Writes the settings into the slow EEPROM, whenever there is time. */

/* false: nothing has come in this time. */
bool saver_round(uint32_t wait_ms);

#endif
```

```c file=chip.h hidden
#ifndef CHIP_H
#define CHIP_H

/* Only on the chip, for the supervisor in main.c. */

/* At least once per second, but only if everything is all right. */
void board_feed(void);

/* It has been running well for a while: forget the restarts in a row. */
void board_running_well(void);

#endif
```

```c file=chip.c hidden part
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "board.h"
#include "chip.h"
#include "i2c.h"
#include "post-rtos.h"

#define UART_DATA       (*(volatile uint32_t *)0x40004000)
#define UART_STATE      (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL    (*(volatile uint32_t *)0x40004008)
#define UART_INTERRUPT  (*(volatile uint32_t *)0x4000400C)
#define UART_DIVIDER    (*(volatile uint32_t *)0x40004010)
#define LEDS            (*(volatile uint32_t *)0x40028000)
#define BUTTONS         (*(volatile uint32_t *)0x40028008)
#define NVIC_ISER       (*(volatile uint32_t *)0xE000E100)
#define NVIC_PRIORITIES ((volatile uint8_t *)0xE000E400)
#define RESET_CONTROL   (*(volatile uint32_t *)0xE000ED0C)
#define WATCHDOG_LOAD   (*(volatile uint32_t *)0x40008000)
#define WATCHDOG_MODE   (*(volatile uint32_t *)0x40008008)
#define WATCHDOG_CLEAR  (*(volatile uint32_t *)0x4000800C)
#define WATCHDOG_LOCK   (*(volatile uint32_t *)0x40008C00)

enum { SENDER_FULL = 1u << 0 };                         /* state */
enum { RECEIVED = 1u << 1 };                            /* interrupt */
enum { BOTH_ON = 3, RECEIVE_INTERRUPT = 1u << 3 };      /* control */
enum { CLOCK = 25000000, BAUD = 115200, END = 4 };
enum { LED_VALVE = 1u << 0, LED_FAN = 1u << 1 };
enum { WATCHDOG_KEY = 0x1ACCE551, WATCHDOG_MS = 1000 };
enum { FLAME_MS = 5 };                                  /* see board_flame */
enum { THERMOMETER = 0x48, MEMORY = 0x50 };             /* I2C addresses */

/* Thermometer and memory are at the same two wires. Whoever has this may use
   them. The control may have to wait here for one transfer of the saver. */
static SemaphoreHandle_t bus;

/* Survives a restart, but not a power failure. */
static struct note {
    uint32_t valid;
    struct board_past past;
} note __attribute__((section(".noinit")));

enum { NOTE_VALID = 0x7E57ED13 };

void uart0_receive(void);
void uart0_receive(void)
{
    struct message m = {.kind = CHARACTER};
    BaseType_t change = pdFALSE;

    UART_INTERRUPT = RECEIVED;          /* first delete the flag */
    m.as.value = (char)UART_DATA;
    post_send_from_handler(BOX_TALK, &m, &change);
    portYIELD_FROM_ISR(change);
}

/* Writes down why, and starts anew. */
_Noreturn static void restart(enum board_cause cause, uint32_t pc)
{
    note.past.cause = cause;
    note.past.pc = pc;
    if (cause == CAUSE_COMMAND) {
        note.past.in_a_row = 0;
    } else {
        note.past.in_a_row++;
    }
    __asm__ volatile ("dsb");           /* finish all writing first */
    RESET_CONTROL = 0x05FA0004;         /* the key 05FA, and "reset, please" */
    for (;;) {
        /* it takes a few cycles */
    }
}

/* The warning of the watchdog. It cannot be locked. */
void nmi(void);
void nmi(void)
{
    restart(CAUSE_WATCHDOG, 0);
}

__attribute__((used)) static void crashed(const uint32_t *frame)
{
    restart(CAUSE_CRASH, frame[6]);
}

/* A task uses psp, a handler msp. Bit 2 of lr says which one it was. */
__attribute__((naked)) void fault(void);
__attribute__((naked)) void fault(void)
{
    __asm__ volatile ("tst lr, #4\n\t"
                      "ite eq\n\t"
                      "mrseq r0, msp\n\t"
                      "mrsne r0, psp\n\t"
                      "b crashed");
}

struct board_past board_start(void)
{
    if (note.valid != NOTE_VALID) {     /* the power was off */
        note = (struct note){.valid = NOTE_VALID, .past = {.cause = CAUSE_POWER}};
    }
    UART_DIVIDER = CLOCK / BAUD;
    UART_CONTROL = BOTH_ON | RECEIVE_INTERRUPT;
    NVIC_PRIORITIES[0] = 64;            /* may call FreeRTOS, but before the tick */
    NVIC_ISER = 1u << 0;                /* UART 0, receiving */
    bus = xSemaphoreCreateMutex();
    configASSERT(bus != NULL);
    i2c_recover();
    WATCHDOG_LOCK = WATCHDOG_KEY;
    WATCHDOG_LOAD = WATCHDOG_MS * (CLOCK / 1000);
    WATCHDOG_MODE = 3;                  /* warn first, then reset */
    WATCHDOG_LOCK = 0;
    return note.past;
}

void board_feed(void)
{
    WATCHDOG_LOCK = WATCHDOG_KEY;
    WATCHDOG_CLEAR = 1;
    WATCHDOG_LOCK = 0;
}

void board_running_well(void)
{
    note.past.in_a_row = 0;
}

uint32_t board_ms(void)
{
    return xTaskGetTickCount();         /* one tick is one millisecond */
}

/* A terminal does not show what is typed. The device has to send it back. */
void board_echo(char c)
{
    if (c == '\r' || c == '\n') {
        board_write('\n');
    } else if (c == 8 || c == 127) {    /* one back, overwrite, one back */
        board_write(8);
        board_write(' ');
        board_write(8);
    } else if (c >= ' ') {
        board_write(c);
    }
}

void board_write(char c)
{
    if (c == '\n') {
        board_write('\r');
    }
    while (UART_STATE & SENDER_FULL) {
        /* wait until there is room */
    }
    UART_DATA = (unsigned char)c;
}

/* Our board has no burner. Two lamps stand for the valve and the fan. */
static uint32_t gas_since;

void board_burner(bool fan, bool valve, bool spark)
{
    uint32_t before = LEDS;

    (void)spark;
    if (valve && !(before & LED_VALVE)) {
        gas_since = board_ms();
    }
    LEDS = (valve ? LED_VALVE : 0u) | (fan ? LED_FAN : 0u);
}

/* Played: it burns a moment after the valve was opened. */
bool board_flame(void)
{
    return (LEDS & LED_VALVE) && board_ms() - gas_since >= FLAME_MS;
}

bool board_button(enum board_button which)
{
    return (BUTTONS >> which & 1u) != 0;
}

bool board_temperature(int *tenths)
{
    const uint8_t number = 0;           /* the register for the temperature */
    uint8_t raw[2] = {0};
    int value = 0;
    bool ok = false;

    xSemaphoreTake(bus, portMAX_DELAY);
    ok = i2c_write_read(THERMOMETER, &number, 1, raw, sizeof raw);
    xSemaphoreGive(bus);
    if (!ok) {
        return false;
    }
    value = (int16_t)(raw[0] << 8 | raw[1]) / 16;
    *tenths = value * 10 / 16;
    return true;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    const uint8_t from = (uint8_t)place;
    bool ok = false;

    xSemaphoreTake(bus, portMAX_DELAY);
    ok = i2c_write_read(MEMORY, &from, 1, data, size);
    xSemaphoreGive(bus);
    return ok;
}

static bool write_memory(const uint8_t *message, size_t size)
{
    bool ok = false;

    xSemaphoreTake(bus, portMAX_DELAY);
    ok = i2c_write(MEMORY, message, size);
    xSemaphoreGive(bus);
    return ok;
}

/* Up to 5 ms after a write, the EEPROM is busy, and does not answer. We sleep
   in between, and the others can use the bus. */
bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    const uint8_t *bytes = data;
    uint8_t message[1 + MEMORY_PAGE] = {(uint8_t)place};

    if (size > MEMORY_PAGE) {
        return false;
    }
    for (size_t i = 0; i < size; i++) {
        message[1 + i] = bytes[i];
    }
    if (!write_memory(message, 1 + size)) {
        return false;
    }
    for (int i = 0; i < 10; i++) {
        if (write_memory(0, 0)) {
            return true;
        }
        vTaskDelay(1);
    }
    return false;
}

void board_restart(void)
{
    restart(CAUSE_COMMAND, 0);
}

/* FreeRTOS has found a mistake of ours. Without a note, nobody would know. */
void rtos_failed(const char *file, int line)
{
    (void)file;
    restart(CAUSE_CRASH, (uint32_t)line);
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name);
void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    restart(CAUSE_CRASH, (uint32_t)name);
}
```

```c file=chip.ld hidden part
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 24K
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
    ASSERT(stack_top - noinit_end >= 1K, "less than 1 KB left for the main stack")
}
```

```c file=main.c hidden part
/* The device: each part of the program is a task. */
#include "FreeRTOS.h"
#include "event_groups.h"
#include "task.h"

#include "board.h"
#include "chip.h"
#include "control.h"
#include "keeper.h"
#include "post-rtos.h"
#include "saver.h"
#include "talk.h"

enum { TOO_MANY = 3, PATIENCE_MS = 200 };

/* Each task reports with its bit that it is alive. */
enum { CONTROL_ALIVE = 1u << 0, TALK_ALIVE = 1u << 1, SAVER_ALIVE = 1u << 2 };
enum { ALL_ALIVE = CONTROL_ALIVE | TALK_ALIVE | SAVER_ALIVE };

static EventGroupHandle_t alive;
static struct control control;
static struct talk talk;

static void run_control(void *context)
{
    TickType_t due = xTaskGetTickCount();

    (void)context;
    for (;;) {
        xTaskDelayUntil(&due, 1);
        control_step(&control, board_ms());
        control_answer(&control, board_ms());
        xEventGroupSetBits(alive, CONTROL_ALIVE);
    }
}

static void run_talk(void *context)
{
    (void)context;
    for (;;) {
        talk_round(&talk, PATIENCE_MS);
        xEventGroupSetBits(alive, TALK_ALIVE);
    }
}

static void run_saver(void *context)
{
    (void)context;
    for (;;) {
        saver_round(PATIENCE_MS);
        xEventGroupSetBits(alive, SAVER_ALIVE);
    }
}

/* The only one that feeds the watchdog, and only if all others have reported. */
static void run_supervisor(void *context)
{
    bool forgotten = false;

    (void)context;
    for (;;) {
        EventBits_t bits = xEventGroupWaitBits(alive, ALL_ALIVE, pdTRUE, pdTRUE, portMAX_DELAY);

        if ((bits & ALL_ALIVE) == ALL_ALIVE) {
            board_feed();
        }
        if (!forgotten && board_ms() >= 2 * MINUTE_MS) {
            forgotten = true;
            board_running_well();
        }
        vTaskDelay(pdMS_TO_TICKS(PATIENCE_MS));
    }
}

static const struct {
    const char *name;
    TaskFunction_t run;
    configSTACK_DEPTH_TYPE words;
    UBaseType_t priority;
} plan[] = {
    {"supervisor", run_supervisor, 112, 4},
    {"control", run_control, 256, 3},
    {"talk", run_talk, 256, 2},
    {"saver", run_saver, 256, 1}
};

enum { TASKS = sizeof plan / sizeof plan[0] };

static TaskHandle_t handles[TASKS];

bool board_task(int i, const char **name, unsigned int *words_left)
{
    if (i >= TASKS) {
        return false;
    }
    *name = plan[i].name;
    *words_left = (unsigned int)uxTaskGetStackHighWaterMark(handles[i]);
    return true;
}

int main(void)
{
    struct settings settings = {.target = START_TARGET, .mode = MODE_AUTO};
    bool ok = post_start();
    struct board_past past = board_start();
    bool safe_mode = past.in_a_row >= TOO_MANY;
    bool found = keeper_load(&settings);

    alive = xEventGroupCreate();
    ok = ok && alive != NULL;
    talk_start(&talk, past, found ? &settings : NULL, safe_mode);
    control_start(&control, settings, safe_mode, 0);
    for (int i = 0; i < TASKS; i++) {
        ok = ok && xTaskCreate(plan[i].run, plan[i].name, plan[i].words, NULL, plan[i].priority,
                               &handles[i]) == pdPASS;
    }
    configASSERT(ok);
    vTaskStartScheduler();
    return 1;
}
```

```c file=post-rtos.h hidden
#ifndef POST_RTOS_H
#define POST_RTOS_H

#include "FreeRTOS.h"
#include "post.h"

/* Creates the boxes. Before the scheduler and before the first interrupt.
   false: not enough memory. */
bool post_start(void);

/* For interrupt handlers. */
void post_send_from_handler(enum box box, const struct message *m, BaseType_t *change);

#endif
```

```c file=FreeRTOSConfig.h hidden
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* The chip */
#define configCPU_CLOCK_HZ                      25000000
#define configTICK_RATE_HZ                      1000        /* one tick is 1 ms */
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS
#define configKERNEL_INTERRUPT_PRIORITY         255
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    64

/* The scheduler */
#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configMAX_PRIORITIES                    5           /* 0 to 4 */
#define configMAX_TASK_NAME_LEN                 12
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configUSE_TIMERS                        0
#define configUSE_EVENT_GROUPS                  1
#define configUSE_MUTEXES                       1

/* Memory */
#define configMINIMAL_STACK_SIZE                128         /* words, not bytes */
#define configTOTAL_HEAP_SIZE                   12288       /* bytes */
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0

/* Which functions are wanted */
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_uxTaskGetStackHighWaterMark     1

#define configCHECK_FOR_STACK_OVERFLOW          2

/* If FreeRTOS finds something wrong, it calls this. */
void rtos_failed(const char *file, int line);
#define configASSERT(x) do { if (!(x)) { rtos_failed(__FILE__, __LINE__); } } while (0)

/* The names in our startup.c */
#define vPortSVCHandler     svc
#define xPortPendSVHandler  pendsv
#define xPortSysTickHandler systick

#endif
```

```c file=keeper14.c hidden part
#include <stdint.h>
#include "board.h"
#include "crc16.h"
#include "keeper.h"

/* An entry fills exactly one page of the EEPROM:
   0, 1  number, goes up with each save    2, 3  target
   4     mode                              5     version of this format
   6, 7  check number, over the other six: a CRC-16 since version 2 */
enum { ENTRY = MEMORY_PAGE, ENTRIES = MEMORY_SIZE / ENTRY, VERSION = 2 };

struct entry {
    uint16_t number;
    struct settings settings;
};

static unsigned int le16(const uint8_t *b)
{
    return b[0] | (unsigned)b[1] << 8;
}

static void put16(uint8_t *b, unsigned int value)
{
    b[0] = (uint8_t)value;
    b[1] = (uint8_t)(value >> 8);
}

static unsigned int check_of(const uint8_t *bytes)
{
    if (bytes[5] != 1) {
        return crc16(CRC16_START, bytes, 6);
    }

    /* An entry of thermostat 12. We still read it, but never write it. */
    unsigned int check = 0x7E57;

    for (int i = 0; i < 6; i++) {
        check = check * 31 + bytes[i];
    }
    return check & 0xFFFF;
}

static bool read_entry(unsigned int i, struct entry *e)
{
    uint8_t b[ENTRY];

    if (!board_memory_read(i * ENTRY, b, sizeof b) || le16(b + 6) != check_of(b)
        || b[5] < 1 || b[5] > VERSION || b[4] >= MODE_COUNT || le16(b + 2) < TARGET_MIN
        || le16(b + 2) > TARGET_MAX) {
        return false;
    }
    e->number = (uint16_t)le16(b);
    e->settings.target = (int)le16(b + 2);
    e->settings.mode = (enum mode)b[4];
    return true;
}

/* The place of the newest entry, or -1. The numbers may overflow: a is newer
   than b if the way from b to a is the shorter one. */
static int find_newest(struct entry *newest)
{
    int place = -1;

    for (unsigned int i = 0; i < ENTRIES; i++) {
        struct entry e = {0};

        if (read_entry(i, &e)
            && (place == -1 || (int16_t)(uint16_t)(e.number - newest->number) > 0)) {
            *newest = e;
            place = (int)i;
        }
    }
    return place;
}

bool keeper_load(struct settings *s)
{
    struct entry newest = {0};

    if (find_newest(&newest) == -1) {
        return false;
    }
    *s = newest.settings;
    return true;
}

bool keeper_save(const struct settings *s)
{
    struct entry newest = {0};
    uint8_t b[ENTRY];
    int place = find_newest(&newest);

    if (place != -1 && newest.settings.target == s->target
        && newest.settings.mode == s->mode) {
        return true;                            /* the best write is none at all */
    }
    put16(b, newest.number + 1u);
    put16(b + 2, (unsigned)s->target);
    b[4] = (uint8_t)s->mode;
    b[5] = VERSION;
    put16(b + 6, check_of(b));
    return board_memory_write((unsigned)(place + 1) % ENTRIES * ENTRY, b, sizeof b);
}
```

The files that do not change are those of [version 14](19-99-wrap-up.md). You find all files of the new version in the folder `code/20-99-wrap-up`.

You get two tools for this project. The first one is a board that belongs to the test. It takes the place of `chip.c` and `sim.c`:

```c file=board-mock.h
#ifndef BOARD_MOCK_H
#define BOARD_MOCK_H

#include "board.h"

/* A board that belongs to the test. It takes the place of chip.c and sim.c. */
struct board_mock {
    /* The test decides: */
    int room;                   /* tenths of a degree */
    bool is_thermometer_broken;
    bool is_gas_off;            /* the burner does not ignite */
    int memory_fails_at;        /* this access to the memory fails. 0: none */
    bool memory_stays_broken;   /* and all accesses after it, too */
    /* The test looks at: */
    bool fan;
    bool valve;
    int memory_calls;
    int memory_writes;
    int restarts;
    unsigned char memory[MEMORY_SIZE];
};

extern struct board_mock board;

/* A new board: 18 degrees, everything works, the memory is empty (0xFF). */
void board_reset(void);

/* Counts the accesses from 0 again, and lets one of them fail. */
void board_fail(int call, bool stays_broken);

#endif
```

```c file=board-mock.c part
#include "board-mock.h"

#include <assert.h>
#include <string.h>

struct board_mock board;

void board_reset(void)
{
    board = (struct board_mock){.room = 180};
    memset(board.memory, 0xFF, sizeof board.memory);
}

void board_fail(int call, bool stays_broken)
{
    board.memory_calls = 0;
    board.memory_fails_at = call;
    board.memory_stays_broken = stays_broken;
}

static bool memory_works(void)
{
    board.memory_calls++;
    if (board.memory_fails_at == 0 || board.memory_calls < board.memory_fails_at) {
        return true;
    }
    return board.memory_calls > board.memory_fails_at && !board.memory_stays_broken;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    assert(place + size <= MEMORY_SIZE);
    if (!memory_works()) {
        return false;
    }
    memcpy(data, board.memory + place, size);
    return true;
}

bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    assert(place + size <= MEMORY_SIZE && place % MEMORY_PAGE + size <= MEMORY_PAGE);
    if (!memory_works()) {
        return false;
    }
    memcpy(board.memory + place, data, size);
    board.memory_writes++;
    return true;
}

void board_burner(bool fan, bool valve, bool spark)
{
    assert(fan || !valve);                      /* never gas without the fan */
    assert(valve || !spark);
    board.fan = fan;
    board.valve = valve;
}

bool board_flame(void)
{
    return board.valve && !board.is_gas_off;
}

bool board_button(enum board_button which)
{
    (void)which;
    return false;
}

bool board_temperature(int *tenths)
{
    if (board.is_thermometer_broken) {
        return false;
    }
    *tenths = board.room;
    return true;
}

void board_restart(void)
{
    board.restarts++;
}
```

And this is the test for the keeper. It is quite strict: whatever fails, the keeper must never *lie*. Before each attempt, the memory contains two entries: first 20.0, then 21.5. Now 20.0 should be stored again. If the keeper says "saved", then after a restart, it must be 20.0. If it says "not saved", 20.0 or 21.5 are both allowed, but nothing else.

```c file=test-keeper.c with="board-mock.c keeper.c crc16.c" std=gnu17
/* Lets every single access to the memory fail once, and asks each time:
   does the keeper tell the truth? */
#include <stdio.h>

#include "board-mock.h"
#include "keeper.h"

static const struct settings first = {.target = 200, .mode = MODE_AUTO};
static const struct settings second = {.target = 215, .mode = MODE_FROST};

static bool same(struct settings a, struct settings b)
{
    return a.target == b.target && a.mode == b.mode;
}

/* The memory contains first, then second. Now first is to be saved again.
   Returns 1 if the keeper has lied. */
static int try_failure(int call, bool stays_broken, bool *was_reached)
{
    struct settings found = {0};

    board_reset();
    keeper_save(&first);
    keeper_save(&second);

    board_fail(call, stays_broken);
    bool says_saved = keeper_save(&first);

    *was_reached = board.memory_calls >= call;
    board_fail(0, false);                       /* a restart: everything works again */
    if (!keeper_load(&found)) {
        printf("access %d fails: nothing can be loaded any more\n", call);
        return 1;
    }
    if (says_saved && !same(found, first)) {
        printf("access %d fails: \"saved\", but after a restart: %d\n", call, found.target);
        return 1;
    }
    if (!same(found, first) && !same(found, second)) {
        printf("access %d fails: something new: %d\n", call, found.target);
        return 1;
    }
    return 0;
}

int main(void)
{
    int tried = 0;
    int lies = 0;

    for (int stays_broken = 0; stays_broken <= 1; stays_broken++) {
        bool was_reached = true;

        for (int call = 1; was_reached; call++) {
            lies += try_failure(call, stays_broken == 1, &was_reached);
            tried++;
        }
    }
    printf("%d failures tried, %d lies\n", tried, lies);
    return lies == 0 ? 0 : 1;
}
```

```output for=test-keeper.c
68 failures tried, 0 lies
```

This is the result with the new keeper, which you will write. With the old one, it looks like this:

```console
$ gcc -std=gnu17 -Wall -Wextra test-keeper.c board-mock.c keeper14.c crc16.c -o old
$ ./old
access 2 fails: "saved", but after a restart: 215
access 2 fails: "saved", but after a restart: 215
68 failures tried, 2 lies
```

There is our mistake: the second access fails, and this is the reading of place 1 (the places are counted from 0). It appears twice, because the test tries everything in two ways. In the first round, only this one access fails. In the second round, all later ones fail, too.

(Why 68? Saving reads all 32 places, and then writes once. These are 33 accesses. For each of the two rounds, the test tries them all, and once more without any failure: 2 × 34.)

So that your files fit the tests, two headers are given. The first one has new messages at its end, and `post_lost`:

```c file=post.h
#ifndef POST_H
#define POST_H

#include <stdbool.h>
#include <stdint.h>
#include "device.h"
#include "heater.h"

/* The only connection between the parts of the program. Each part has a box
   for its messages. post-pc.c uses rings, post-rtos.c queues of FreeRTOS. */

enum box { BOX_CONTROL, BOX_TALK, BOX_SAVER, BOXES };

enum kind {
    /* to the control */
    ASK_STATUS, ASK_RECENT, ASK_UNLOCK, ASK_RESTART,
    SET_TARGET,                         /* value: tenths of a degree */
    SET_MODE,                           /* value: enum mode */
    /* to the saver */
    SAVE, SAVE_AND_RESTART,             /* settings */
    /* to the command line */
    CHARACTER,                          /* value: from the serial port */
    OK, NOT_POSSIBLE, NOT_LOCKED, SAVED, NOT_SAVED,
    NEWS_STATUS,                        /* status */
    NEWS_RECENT,                        /* recent */
    NEWS_HEATING,                       /* event */
    NEWS_HEATER,                        /* value: enum heater_state */
    NEWS_THERMOMETER,                   /* value: 1 found, 0 lost */
    NEWS_TARGET,                        /* value: changed with a button */
    NEWS_NO_EFFECT                      /* the guard has switched the heating off */
};

enum { RECENT = 5 };

struct message {
    enum kind kind;
    union {
        int value;
        struct settings settings;
        struct event event;
        struct {
            struct settings settings;
            int room;
            bool room_known;
            enum heater_state heater;
            uint32_t late;              /* the control, at most, in ms */
            bool no_effect;             /* the guard has tripped */
        } status;
        struct {
            int count;                  /* of all readings that are kept */
            int average;
            int last[RECENT];           /* the oldest first */
        } recent;
    } as;
};

/* Never waits. false: the box is full, and the message is lost. Whoever cannot
   do anything about it may ignore the result, because it is counted here. */
bool post_send(enum box box, const struct message *m);

/* So many messages were lost since the start, in all boxes together. */
unsigned int post_lost(void);

/* Waits at most so long. On the PC, never. false: nothing has come. */
bool post_receive(enum box box, struct message *m, uint32_t wait_ms);

#endif
```

The second one belongs to a new module:

```c file=guard.h
#ifndef GUARD_H
#define GUARD_H

#include <stdbool.h>

/* Notices if heating has no effect: a thermometer that has fallen off the wall,
   an open window, or a radiator that stays cold. It knows no pins and no clock. */

enum {
    GUARD_MINUTES = 240,        /* so long without any effect: that is too long */
    GUARD_RISE = 5              /* tenths of a degree that count as an effect */
};

/* Begin with {0}. */
struct guard {
    int minutes;                /* since the last effect. 0: not heating */
    int from;                   /* the temperature at that time, in tenths */
    bool tripped;               /* stays true until guard_reset */
};

/**
 * @brief Call this once per minute.
 *
 * @param g        the guard, not NULL
 * @param heating  is the heating on?
 * @param room     in tenths of a degree
 * @return true if the guard has tripped with exactly this call
 */
bool guard_minute(struct guard *g, bool heating, int room);

/** Somebody has looked at it. */
void guard_reset(struct guard *g);

#endif
```

::: project 1 Thermostat 15
Copy the folder `code/19-99-wrap-up` to `my-work/20-99/ex1`. This is your starting point. Replace `post.h` by the new one, and add `guard.h`, `board-mock.h`, `board-mock.c`, `test-keeper.c`, and `test-control.c` (it stands below the project). Then improve the program in these five points:

1. **`keeper.c`:** make `test-keeper` pass. Reading an entry must have *three* possible answers: found, empty, unreadable. Unreadable means that the chip did not answer. A place with a wrong check number was read, so it counts as empty, as before. If any place is unreadable, `keeper_save` returns false. (When *loading*, an older entry is still better than none.)
2. **`saver.c`:** if saving fails, try again, at most three times altogether. After that, send exactly one message, `SAVED` or `NOT_SAVED`.
3. **`control.c`, the thermometer:** it is asked once per minute. If it does not answer, go on with the last value. Only after three missing answers in a row, switch the heating off, and send `NEWS_THERMOMETER` with 0. When it answers again, send it with 1, and go on as usual. If the device starts without a thermometer, there is no last value: then report it at once.
4. **`guard.h`, `guard.c`:** write `guard.c` for the header above. When the heating is switched on, the guard remembers the temperature. Whenever the room is half a degree warmer than the remembered value, it remembers the new one, and counts from the beginning. If this does not happen for more than 240 minutes, it trips. When the heating goes off, the counting ends. The control calls the guard once per minute. If it trips, the control sends `NEWS_NO_EFFECT`, and the heating stays off until somebody types `unlock`. `status` shows `(NO EFFECT)`.
5. **`post-pc.c`, `post-rtos.c`:** write `post_lost`. If any messages were lost, the line of `status` ends with `, 3 messages lost`.

In addition, there is a command `version`, which prints `version 15`. The build can set another text with `-DFIRMWARE_VERSION=...`. For the program on the PC, `ex1.c`, you do not have to change anything. It is built with all files that do not belong to the chip:

```text
gcc -std=gnu17 -Wall -Wextra ex1.c control.c guard.c talk.c saver.c post-pc.c heater.c \
    crc16.c print.c keeper.c button.c device.c history.c ring.c sim.c -o ex1
```

The input

```text
version
=broken
+2
status
+1
=18
+2
status
+241
status
unlock
target 21.5
+1
restart
status
```

should give this output. (`+2` lets two minutes pass, `=broken` breaks the thermometer, and `=18` sets it to 18 degrees. At the end, the heater is off, because the device has just started again, and looks at the room only after a minute.)

```output for=ex1.c stream=stdout
THERMOSTAT 15
version 15
minute 1: heating on at 18.0
heater purging
heater ignition
heater burning
room 18.0, target 20.0, mode auto, heater burning, control at most 0 ms late
no thermometer: heating off
heater cooling down
heater off
thermometer found
minute 3: heating on at 18.0
heater purging
heater ignition
heater burning
room 18.0, target 20.0, mode auto, heater burning, control at most 0 ms late
NO EFFECT: the room does not get warmer. Heating off until unlock
heater cooling down
heater off
room 18.0, target 20.0, mode auto, heater off (NO EFFECT), control at most 0 ms late
ok
ok
heater purging
heater ignition
heater burning
saved
THERMOSTAT 15
Settings: target 21.5, mode auto
room 18.0, target 21.5, mode auto, heater off, control at most 0 ms late
```

::: hint
Begin with the keeper, because there is a test already. An `enum` with three values takes the place of the `bool`. Remember in `find_newest` whether everything could be read.
:::

::: hint
The guard needs three things: for how many minutes has nothing happened, from which temperature did we start, and has it tripped? It needs no clock and no board. So you can test it with a simple loop.
:::

::: hint
In `control.c`, a counter `missing` replaces the `bool sensor_ok`. "The room is known" means `missing < 3`. At the start without a thermometer, set it to 3 at once.
:::

::: solution
The main program for the PC is the same as in version 14. Only its input is new:

```c file=ex1.c std=gnu17 with="control.c guard.c talk.c saver.c post-pc.c heater.c crc16.c print.c keeper.c button.c device.c history.c ring.c sim.c" input="version\n=broken\n+2\nstatus\n+1\n=18\n+2\nstatus\n+241\nstatus\nunlock\ntarget 21.5\n+1\nrestart\nstatus\n" timeout=20
#include "board.h"
#include "control.h"
#include "keeper.h"
#include "post.h"
#include "saver.h"
#include "sim.h"
#include "talk.h"

enum { TOO_MANY = 3 };

/* On the PC, there are no tasks. One loop calls the three parts in turn. */
int main(void)
{
    static struct control control;
    static struct talk talk;

    while (sim_is_on()) {
        struct board_past past = board_start();
        struct settings settings = {.target = START_TARGET, .mode = MODE_AUTO};
        bool found = keeper_load(&settings);
        bool safe_mode = past.in_a_row >= TOO_MANY;

        talk_start(&talk, past, found ? &settings : 0, safe_mode);
        control_start(&control, settings, safe_mode, board_ms());
        while (sim_is_on() && !sim_has_restarted()) {
            char c = 0;
            bool busy = false;

            control_step(&control, board_ms());
            busy = control_answer(&control, board_ms());
            busy = talk_round(&talk, 0) || busy;
            busy = saver_round(0) || busy;
            if (!busy && sim_read(&c)) {
                post_send(BOX_TALK, &(struct message){.kind = CHARACTER, .as.value = c});
                busy = true;
            }
            if (!busy) {
                sim_sleep();
            }
        }
        while (talk_round(&talk, 0)) {
            /* print what is still in the box */
        }
    }
    return 0;
}
```

**The keeper.** The most important change is the new type `look`. "Nothing there" and "I cannot see it" are different answers now:

```c file=keeper.h
#ifndef KEEPER_H
#define KEEPER_H

#include <stdbool.h>
#include "device.h"

/* Keeps the settings in the memory of the board, with wear levelling. */

/* false: there are none yet, or they make no sense. *s stays as it is. */
bool keeper_load(struct settings *s);

/* true: exactly these settings are now in the memory. (If they were there already,
   nothing is written.) false: the memory does not answer. The old settings are
   still there, and one can try again. */
bool keeper_save(const struct settings *s);

#endif
```

```c file=keeper.c part
#include <stdint.h>
#include "board.h"
#include "crc16.h"
#include "keeper.h"

/* An entry fills exactly one page of the EEPROM:
   0, 1  number, goes up with each save    2, 3  target
   4     mode                              5     version of this format
   6, 7  check number, over the other six: a CRC-16 since version 2 */
enum { ENTRY = MEMORY_PAGE, ENTRIES = MEMORY_SIZE / ENTRY, VERSION = 2 };

struct entry {
    uint16_t number;
    struct settings settings;
};

static unsigned int le16(const uint8_t *b)
{
    return b[0] | (unsigned)b[1] << 8;
}

static void put16(uint8_t *b, unsigned int value)
{
    b[0] = (uint8_t)value;
    b[1] = (uint8_t)(value >> 8);
}

static unsigned int check_of(const uint8_t *bytes)
{
    if (bytes[5] != 1) {
        return crc16(CRC16_START, bytes, 6);
    }

    /* An entry of thermostat 12. We still read it, but never write it. */
    unsigned int check = 0x7E57;

    for (int i = 0; i < 6; i++) {
        check = check * 31 + bytes[i];
    }
    return check & 0xFFFF;
}

/* "Nothing there" and "I cannot see it" are different answers. */
enum look { LOOK_FOUND, LOOK_EMPTY, LOOK_UNREADABLE };

static enum look read_entry(unsigned int i, struct entry *e)
{
    uint8_t b[ENTRY];

    if (!board_memory_read(i * ENTRY, b, sizeof b)) {
        return LOOK_UNREADABLE;
    }
    if (le16(b + 6) != check_of(b) || b[5] < 1 || b[5] > VERSION || b[4] >= MODE_COUNT
        || le16(b + 2) < TARGET_MIN || le16(b + 2) > TARGET_MAX) {
        return LOOK_EMPTY;
    }
    e->number = (uint16_t)le16(b);
    e->settings.target = (int)le16(b + 2);
    e->settings.mode = (enum mode)b[4];
    return LOOK_FOUND;
}

/* The place of the newest entry, or -1. *complete becomes false if a place could
   not be read: then there may be a newer one. The numbers may overflow: a is newer
   than b if the way from b to a is the shorter one. */
static int find_newest(struct entry *newest, bool *complete)
{
    int place = -1;

    *complete = true;

    for (unsigned int i = 0; i < ENTRIES; i++) {
        struct entry e = {0};

        enum look look = read_entry(i, &e);

        if (look == LOOK_UNREADABLE) {
            *complete = false;
        }
        if (look == LOOK_FOUND
            && (place == -1 || (int16_t)(uint16_t)(e.number - newest->number) > 0)) {
            *newest = e;
            place = (int)i;
        }
    }
    return place;
}

bool keeper_load(struct settings *s)
{
    struct entry newest = {0};
    bool complete = false;

    /* An older entry is still better than none, so complete does not matter. */
    if (find_newest(&newest, &complete) == -1) {
        return false;
    }
    *s = newest.settings;
    return true;
}

bool keeper_save(const struct settings *s)
{
    struct entry newest = {0};
    uint8_t b[ENTRY];
    bool complete = false;
    int place = find_newest(&newest, &complete);

    if (!complete) {
        return false;                           /* we could overlook the newest one */
    }
    if (place != -1 && newest.settings.target == s->target
        && newest.settings.mode == s->mode) {
        return true;                            /* the best write is none at all */
    }
    put16(b, newest.number + 1u);
    put16(b + 2, (unsigned)s->target);
    b[4] = (uint8_t)s->mode;
    b[5] = VERSION;
    put16(b + 6, check_of(b));
    return board_memory_write((unsigned)(place + 1) % ENTRIES * ENTRY, b, sizeof b);
}
```

Compare `read_entry` with the old version in `code/19-99-wrap-up/keeper.c`. The mistake was the operator `||`: "cannot be read" and "wrong check number" stood in the same condition. Each half was right by itself.

**The saver** has become simpler. It no longer compares anything by itself, because the keeper does that already. In the old version, both did it, and so the same mistake was there twice:

```c file=saver.c part
#include "board.h"
#include "keeper.h"
#include "post.h"
#include "saver.h"

enum { TRIES = 3 };

bool saver_round(uint32_t wait_ms)
{
    struct message m;
    bool ok = false;

    if (!post_receive(BOX_SAVER, &m, wait_ms)) {
        return false;
    }
    for (int i = 0; i < TRIES && !ok; i++) {
        ok = keeper_save(&m.as.settings);       /* writes only if something is new */
    }
    post_send(BOX_TALK, &(struct message){.kind = ok ? SAVED : NOT_SAVED});
    if (m.kind == SAVE_AND_RESTART) {
        board_restart();
    }
    return true;
}
```

**The guard** knows no pins, no clock and no messages:

```c file=guard.c part
#include "guard.h"

bool guard_minute(struct guard *g, bool heating, int room)
{
    if (!heating) {
        g->minutes = 0;
        return false;
    }
    if (g->minutes == 0 || room >= g->from + GUARD_RISE) {
        g->from = room;                         /* it has an effect: begin again */
        g->minutes = 1;
        return false;
    }
    g->minutes++;
    if (g->minutes <= GUARD_MINUTES || g->tripped) {
        return false;
    }
    g->tripped = true;
    return true;
}

void guard_reset(struct guard *g)
{
    *g = (struct guard){0};
}
```

**The control.** New are `is_room_known`, `read_room`, the call of the guard, and `unlock` for both locks:

```c file=control.h
#ifndef CONTROL_H
#define CONTROL_H

#include <stdbool.h>
#include <stdint.h>
#include "button.h"
#include "device.h"
#include "guard.h"
#include "heater.h"

/* The important part: thermometer, burner and buttons. It prints nothing and
   never waits. Nobody else may touch what is in here. */
struct control {
    struct thermostat thermostat;
    struct heater heater;
    struct guard guard;
    bool safe_mode;                     /* too many restarts: no heating */
    int missing;                        /* answers of the thermometer, in a row */
    struct button warmer;
    struct button colder;
    uint32_t last_ms;                   /* up to here, everything is done */
    uint32_t last_minute;
    uint32_t last_change;               /* of the settings */
    bool unsaved;
    uint32_t late;                      /* longest time that a round was late */
};

void control_start(struct control *c, struct settings settings, bool safe_mode, uint32_t now);

/* Once per millisecond, or as soon as possible after it. */
void control_step(struct control *c, uint32_t now);

/* All requests that are waiting. false: there was none. */
bool control_answer(struct control *c, uint32_t now);

#endif
```

```c file=control.c part
#include "board.h"
#include "control.h"
#include "post.h"

enum {
    BUTTON_STEP = 5,
    QUIET_MS = 5000,
    MISSING_MAX = 3             /* so many minutes without the thermometer: heating off */
};

/* All times of the burner become shorter together with the minute. */
#define SECONDS(n) ((uint32_t)(n) * MINUTE_MS / 60)

static void tell(enum kind kind, int value)
{
    post_send(BOX_TALK, &(struct message){.kind = kind, .as.value = value});
}

static void changed(struct control *c, uint32_t now)
{
    c->unsaved = true;
    c->last_change = now;
}

static void show_heater(struct control *c)
{
    struct heater_output out = heater_output(c->heater.state);

    board_burner(out.fan, out.valve, out.spark);
    tell(NEWS_HEATER, (int)c->heater.state);
}

static bool is_room_known(const struct control *c)
{
    return c->missing < MISSING_MAX;
}

/* A single missing answer is no reason to switch the burner off. For a short
   time, the last value is good enough. false: the thermometer is gone. */
static bool read_room(struct control *c, int *room)
{
    if (board_temperature(room)) {
        if (!is_room_known(c)) {
            tell(NEWS_THERMOMETER, 1);
        }
        c->missing = 0;
        return true;
    }
    if (is_room_known(c)) {
        c->missing++;
        if (!is_room_known(c)) {
            tell(NEWS_THERMOMETER, 0);
        }
    }
    *room = c->thermostat.room;
    return is_room_known(c);
}

static void one_minute(struct control *c)
{
    struct event e;
    int room = 0;

    if (!read_room(c, &room)) {
        c->thermostat.heating = false;          /* never heat blindly */
        return;
    }
    thermostat_step(&c->thermostat, room);
    if (guard_minute(&c->guard, c->thermostat.heating, room)) {
        tell(NEWS_NO_EFFECT, 0);
    }
    while (thermostat_next_event(&c->thermostat, &e)) {
        if (e.kind != EVENT_READING) {
            post_send(BOX_TALK, &(struct message){.kind = NEWS_HEATING, .as.event = e});
        }
    }
}

static void press(struct control *c, int step, uint32_t now)
{
    struct settings *s = &c->thermostat.settings;

    if (settings_set_target(s, (s->target + step) / 10.0)) {
        changed(c, now);
    }
    tell(NEWS_TARGET, s->target);
}

void control_start(struct control *c, struct settings settings, bool safe_mode, uint32_t now)
{
    *c = (struct control){
        .thermostat = {.settings = settings},
        .heater = {
            .since = now,
            .limits = {
                [HEATER_PURGE] = SECONDS(5),
                [HEATER_IGNITION] = SECONDS(4),
                [HEATER_COOLDOWN] = SECONDS(20)
            }
        },
        .safe_mode = safe_mode,
        .last_ms = now,
        .last_minute = now
    };
    board_burner(false, false, false);
    if (!board_temperature(&c->thermostat.room)) {
        c->missing = MISSING_MAX;               /* there is no last value yet */
        tell(NEWS_THERMOMETER, 0);
    }
}

void control_step(struct control *c, uint32_t now)
{
    bool wanted = c->thermostat.heating && !c->safe_mode && !c->guard.tripped;
    uint32_t late = now - c->last_ms - 1;       /* 0 if we come every millisecond */

    if (now == c->last_ms) {
        return;
    }
    c->late = late > c->late ? late : c->late;
    c->last_ms = now;
    if (heater_update(&c->heater, now, wanted, board_flame())) {
        show_heater(c);
    }
    if (button_update(&c->warmer, board_button(BUTTON_WARMER)) == BUTTON_PRESSED) {
        press(c, BUTTON_STEP, now);
    }
    if (button_update(&c->colder, board_button(BUTTON_COLDER)) == BUTTON_PRESSED) {
        press(c, -BUTTON_STEP, now);
    }
    if (now - c->last_minute >= MINUTE_MS) {
        c->last_minute += MINUTE_MS;
        one_minute(c);
    }
    if (c->unsaved && now - c->last_change >= QUIET_MS) {
        /* If the box is full, we try again in the next millisecond. */
        c->unsaved = !post_send(BOX_SAVER, &(struct message){
            .kind = SAVE, .as.settings = c->thermostat.settings});
    }
}

static void send_status(const struct control *c)
{
    const struct thermostat *t = &c->thermostat;
    struct message m = {.kind = NEWS_STATUS};

    m.as.status.settings = t->settings;
    m.as.status.room = t->room;
    m.as.status.room_known = is_room_known(c);
    m.as.status.heater = c->heater.state;
    m.as.status.late = c->late;
    m.as.status.no_effect = c->guard.tripped;
    post_send(BOX_TALK, &m);
}

static void send_recent(const struct control *c)
{
    const struct history *h = &c->thermostat.history;
    struct message m = {.kind = NEWS_RECENT};
    int count = history_count(h);

    m.as.recent.count = count;
    if (count > 0) {
        m.as.recent.average = history_summary(h).average;
    }
    for (int i = 0; i < RECENT && i < count; i++) {
        m.as.recent.last[i] = history_get(h, count > RECENT ? count - RECENT + i : i);
    }
    post_send(BOX_TALK, &m);
}

static void execute(struct control *c, const struct message *m, uint32_t now)
{
    struct settings *s = &c->thermostat.settings;

    switch (m->kind) {
    case ASK_STATUS:
        send_status(c);
        break;
    case ASK_RECENT:
        send_recent(c);
        break;
    case ASK_UNLOCK:
        if (c->heater.state == HEATER_LOCKED) {
            heater_unlock(&c->heater, now);
            show_heater(c);
        } else if (c->guard.tripped) {
            guard_reset(&c->guard);
            tell(OK, 0);
        } else {
            tell(NOT_LOCKED, 0);
        }
        break;
    case ASK_RESTART:
        if (!post_send(BOX_SAVER, &(struct message){
                .kind = SAVE_AND_RESTART, .as.settings = *s})) {
            tell(NOT_POSSIBLE, 0);              /* box full: go on as before */
            break;
        }
        /* The saver is less important, so it runs only after these lines. */
        board_burner(false, false, false);
        c->safe_mode = true;                    /* no gas until the restart */
        c->unsaved = false;
        break;
    case SET_TARGET:
        if (settings_set_target(s, m->as.value / 10.0)) {
            changed(c, now);
            tell(OK, 0);
        } else {
            tell(NOT_POSSIBLE, 0);
        }
        break;
    case SET_MODE:
        s->mode = (enum mode)m->as.value;
        changed(c, now);
        tell(OK, 0);
        break;
    default:
        break;                                  /* not for us */
    }
}

bool control_answer(struct control *c, uint32_t now)
{
    struct message m;
    bool any = false;

    while (post_receive(BOX_CONTROL, &m, 0)) {
        execute(c, &m, now);
        any = true;
    }
    return any;
}
```

**The messages** get a counter for losses, in both versions:

```c file=post-pc.c part
#include "post.h"
#include "ring.h"

enum { PLACES = 32 };

_Static_assert(RING_SIZE_OK(PLACES), "PLACES must be a power of two");

static struct message messages[BOXES][PLACES];
static struct ring rings[BOXES];

bool post_send(enum box box, const struct message *m)
{
    unsigned int place = 0;

    if (!ring_put(&rings[box], PLACES, &place)) {
        return false;
    }
    messages[box][place] = *m;
    return true;
}

unsigned int post_lost(void)
{
    unsigned int lost = 0;

    for (int i = 0; i < BOXES; i++) {
        lost += rings[i].lost;
    }
    return lost;
}

bool post_receive(enum box box, struct message *m, uint32_t wait_ms)
{
    unsigned int place = 0;

    (void)wait_ms;
    if (!ring_take(&rings[box], PLACES, &place)) {
        return false;
    }
    *m = messages[box][place];
    return true;
}
```

```c file=post-rtos.c part
#include "post-rtos.h"
#include "queue.h"
#include "task.h"

static QueueHandle_t queues[BOXES];
static volatile unsigned int lost;          /* several tasks and a handler count here */

bool post_start(void)
{
    /* The command line gets the characters, too, so its box is the largest. */
    static const UBaseType_t places[BOXES] = {
        [BOX_CONTROL] = 8, [BOX_TALK] = 48, [BOX_SAVER] = 2
    };

    for (int i = 0; i < BOXES; i++) {
        queues[i] = xQueueCreate(places[i], sizeof(struct message));
        if (queues[i] == NULL) {
            return false;
        }
    }
    return true;
}

bool post_send(enum box box, const struct message *m)
{
    if (xQueueSend(queues[box], m, 0) == pdPASS) {
        return true;
    }
    taskENTER_CRITICAL();
    lost++;
    taskEXIT_CRITICAL();
    return false;
}

void post_send_from_handler(enum box box, const struct message *m, BaseType_t *change)
{
    if (xQueueSendFromISR(queues[box], m, change) != pdPASS) {
        UBaseType_t before = taskENTER_CRITICAL_FROM_ISR();

        lost++;
        taskEXIT_CRITICAL_FROM_ISR(before);
    }
}

unsigned int post_lost(void)
{
    return lost;
}

bool post_receive(enum box box, struct message *m, uint32_t wait_ms)
{
    return xQueueReceive(queues[box], m, pdMS_TO_TICKS(wait_ms)) == pdPASS;
}
```

In `post-rtos.c`, three tasks and an interrupt handler may count at the same moment. `lost++` is reading, adding and writing. Without the critical section, a loss could get lost.

**The command line** shows the news:

```c file=talk.c part
#include <string.h>
#include "post.h"
#include "print.h"
#include "talk.h"

/* The build can pass its own, for example the Git commit. */
#ifndef FIRMWARE_VERSION
#define FIRMWARE_VERSION "15"
#endif

enum { ENTER = 13, NEW_LINE = 10, BACKSPACE = 8, DELETE = 127 };

struct command {
    const char *name;
    void (*run)(const char *rest);
};

static void ask(enum kind kind, int value)
{
    if (!post_send(BOX_CONTROL, &(struct message){.kind = kind, .as.value = value})) {
        print("busy, please try again\n");
    }
}

static void status(const char *rest)
{
    (void)rest;
    ask(ASK_STATUS, 0);
}

static void recent(const char *rest)
{
    (void)rest;
    ask(ASK_RECENT, 0);
}

static void restart(const char *rest)
{
    (void)rest;
    ask(ASK_RESTART, 0);
}

static void unlock(const char *rest)
{
    (void)rest;
    ask(ASK_UNLOCK, 0);
}

/* "21" or "21.5" in tenths, or -1. At most two digits before the point. */
static int parse_tenths(const char *text)
{
    int value = 0;
    int digits = 0;

    for (; *text >= '0' && *text <= '9' && digits < 3; text++) {
        value = value * 10 + (*text - '0');
        digits++;
    }
    if (digits < 1 || digits > 2) {
        return -1;
    }
    value *= 10;
    if (*text == '.' && text[1] >= '0' && text[1] <= '9') {
        value += text[1] - '0';
        text += 2;
    }
    return *text == '\0' ? value : -1;
}

static void target(const char *rest)
{
    ask(SET_TARGET, parse_tenths(rest));        /* the control refuses -1 */
}

static void mode(const char *rest)
{
    for (int m = 0; m < MODE_COUNT; m++) {
        if (strcmp(rest, mode_name((enum mode)m)) == 0) {
            ask(SET_MODE, m);
            return;
        }
    }
    print("not possible\n");
}

static void version(const char *rest)
{
    (void)rest;
    print("version %s\n", FIRMWARE_VERSION);
}

static void tasks(const char *rest)
{
    const char *name = NULL;
    unsigned int left = 0;

    (void)rest;
    for (int i = 0; board_task(i, &name, &left); i++) {
        print("%s: %u words of stack never used\n", name, left);
    }
    if (name == NULL) {
        print("no tasks here\n");
    }
}

#ifdef EXPERIMENT
/* Only for trying out. Never in a real device. */
static void hang(const char *rest)
{
    (void)rest;
    for (;;) {
        /* the watchdog should help us */
    }
}

static void crash(const char *rest)
{
    (void)rest;
    *(volatile uint32_t *)0x60000000 = 1;       /* there is nothing */
}

static void busy(const char *rest)
{
    uint32_t start = board_ms();

    (void)rest;
    while (board_ms() - start < 300) {
        /* plays a long calculation */
    }
    print("finished\n");
}
#endif

static const struct command commands[] = {
    {"status", status}, {"target", target}, {"mode", mode}, {"recent", recent},
    {"restart", restart}, {"unlock", unlock}, {"tasks", tasks},
    {"version", version},
#ifdef EXPERIMENT
    {"hang", hang}, {"crash", crash}, {"busy", busy},
#endif
};

static void execute(char *line)
{
    char *rest = line + strcspn(line, " ");

    if (line[0] == '\0') {
        return;
    }
    if (*rest == ' ') {
        *rest = '\0';
        rest++;
    }
    for (size_t i = 0; i < sizeof commands / sizeof commands[0]; i++) {
        if (strcmp(line, commands[i].name) == 0) {
            commands[i].run(rest);
            return;
        }
    }
    print("status, target N, mode auto|frost|off, recent, restart, unlock, tasks, version\n");
}

static void take(struct talk *t, char c)
{
    board_echo(c);
    if (c == ENTER || c == NEW_LINE) {
        t->line[t->length] = '\0';
        t->length = 0;
        if (t->too_long) {
            t->too_long = false;
            print("too long\n");
        } else {
            execute(t->line);
        }
    } else if (c == BACKSPACE || c == DELETE) {
        t->length -= t->length > 0;
    } else if (c < ' ') {
        return;
    } else if (t->length == TALK_LINE) {
        t->too_long = true;
    } else {
        t->line[t->length] = c;
        t->length++;
    }
}

static void show_status(const struct message *m)
{
    if (m->as.status.room_known) {
        print("room %T", m->as.status.room);
    } else {
        print("room unknown");
    }
    print(", target %T, mode %s, heater %s", m->as.status.settings.target,
          mode_name(m->as.status.settings.mode), heater_name(m->as.status.heater));
    if (m->as.status.no_effect) {
        print(" (NO EFFECT)");
    }
    print(", control at most %u ms late", (unsigned int)m->as.status.late);
    if (post_lost() > 0) {
        print(", %u messages lost", post_lost());
    }
    print("\n");
}

static void show_recent(const struct message *m)
{
    int count = m->as.recent.count;

    if (count == 0) {
        print("no readings yet\n");
        return;
    }
    for (int i = 0; i < RECENT && i < count; i++) {
        print("%T ", m->as.recent.last[i]);
    }
    print("(%d readings, average %T)\n", count, m->as.recent.average);
}

void talk_start(struct talk *t, struct board_past past, const struct settings *saved,
                bool safe_mode)
{
    *t = (struct talk){0};
    print("THERMOSTAT 15\n");
    if (past.cause == CAUSE_WATCHDOG) {
        print("restarted by the watchdog\n");
    } else if (past.cause == CAUSE_CRASH) {
        print("restarted after a crash at %x\n", past.pc);
    }
    if (safe_mode) {
        print("SAFE MODE: %u restarts in a row, no heating\n", past.in_a_row);
    }
    if (saved != NULL) {
        print("Settings: target %T, mode %s\n", saved->target, mode_name(saved->mode));
    }
}

bool talk_round(struct talk *t, uint32_t wait_ms)
{
    struct message m;

    if (!post_receive(BOX_TALK, &m, wait_ms)) {
        return false;
    }
    switch (m.kind) {
    case CHARACTER:
        take(t, (char)m.as.value);
        break;
    case OK:
        print("ok\n");
        break;
    case NOT_POSSIBLE:
        print("not possible\n");
        break;
    case NOT_LOCKED:
        print("not locked\n");
        break;
    case SAVED:
        print("saved\n");
        break;
    case NOT_SAVED:
        print("not saved: no memory\n");
        break;
    case NEWS_STATUS:
        show_status(&m);
        break;
    case NEWS_RECENT:
        show_recent(&m);
        break;
    case NEWS_HEATING:
        print("minute %d: heating %s at %T\n", m.as.event.minute,
              m.as.event.kind == EVENT_HEATING_ON ? "on" : "off", m.as.event.room);
        break;
    case NEWS_HEATER:
        print("heater %s\n", heater_name((enum heater_state)m.as.value));
        break;
    case NEWS_THERMOMETER:
        print(m.as.value ? "thermometer found\n" : "no thermometer: heating off\n");
        break;
    case NEWS_TARGET:
        print("target %T\n", m.as.value);
        break;
    case NEWS_NO_EFFECT:
        print("NO EFFECT: the room does not get warmer. Heating off until unlock\n");
        break;
    default:
        break;                                  /* not for us */
    }
    return true;
}
```

:::
:::

### The tests

The old test for the control had a board of its own. Now it uses `board-mock.c`. New are `test_thermometer`, `test_no_effect` and `test_slow_room`, and in `test_saving`, the memory fails now.

```c file=test-control.c std=gnu17 with="board-mock.c control.c guard.c saver.c keeper.c post-pc.c heater.c crc16.c button.c device.c history.c ring.c" timeout=20
/* Tests control, guard and saver without tasks, on a played board. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "board-mock.h"
#include "control.h"
#include "keeper.h"
#include "post.h"
#include "saver.h"

static uint32_t now;

/* Takes everything out of a box. Returns how many messages of this kind. */
static int empty(enum box box, enum kind kind)
{
    struct message m;
    int count = 0;

    while (post_receive(box, &m, 0)) {
        count += m.kind == kind;
    }
    return count;
}

static void send(enum kind kind, int value)
{
    assert(post_send(BOX_CONTROL, &(struct message){.kind = kind, .as.value = value}));
}

static void run(struct control *c, uint32_t ms)
{
    for (uint32_t i = 0; i < ms; i++) {
        now++;
        control_step(c, now);
        control_answer(c, now);
    }
}

static void begin(struct control *c)
{
    board_reset();
    now = 0;
    for (int b = 0; b < BOXES; b++) {
        empty((enum box)b, OK);
    }
    control_start(c, (struct settings){.target = 200, .mode = MODE_AUTO}, false, now);
}

static void test_burner(void)
{
    static struct control c;

    begin(&c);
    run(&c, 2 * MINUTE_MS);
    assert(c.heater.state == HEATER_BURNING && board.valve && c.late == 0);
    board.is_gas_off = true;
    run(&c, MINUTE_MS);
    assert(c.heater.state == HEATER_LOCKED && !board.valve);
}

/* Nobody reads the news. The control must go on all the same, and count. */
static void test_full_box(void)
{
    static struct control c;
    unsigned int before;

    begin(&c);
    while (post_send(BOX_TALK, &(struct message){.kind = OK})) {
        /* until it is full */
    }
    before = post_lost();
    run(&c, 2 * MINUTE_MS);
    assert(c.heater.state == HEATER_BURNING && board.valve);
    assert(post_lost() > before);
}

/* One or two missing answers are no reason to switch off. Three are. */
static void test_thermometer(void)
{
    static struct control c;

    begin(&c);
    run(&c, 2 * MINUTE_MS);
    board.is_thermometer_broken = true;
    run(&c, 2 * MINUTE_MS);
    assert(c.heater.state == HEATER_BURNING);
    assert(empty(BOX_TALK, NEWS_THERMOMETER) == 0);
    run(&c, MINUTE_MS + 1);
    assert(!board.valve);
    assert(empty(BOX_TALK, NEWS_THERMOMETER) == 1);
    board.is_thermometer_broken = false;
    run(&c, 2 * MINUTE_MS);
    assert(c.heater.state == HEATER_BURNING);
}

/* The thermometer lies in ice water: 18 degrees for ever. */
static void test_no_effect(void)
{
    static struct control c;
    int news = 0;

    begin(&c);
    for (int minute = 0; minute <= GUARD_MINUTES + 1; minute++) {
        run(&c, MINUTE_MS);
        news += empty(BOX_TALK, NEWS_NO_EFFECT);
    }
    assert(news == 1 && !board.valve);
    send(ASK_UNLOCK, 0);
    run(&c, 2 * MINUTE_MS);
    assert(board.valve);
}

/* An old house: a tenth of a degree every ten minutes is enough. */
static void test_slow_room(void)
{
    static struct control c;

    begin(&c);
    board.room = 100;
    for (int minute = 0; minute < 900; minute++) {
        run(&c, MINUTE_MS);
        board.room += minute % 10 == 9;
        assert(empty(BOX_TALK, NEWS_NO_EFFECT) == 0);
    }
    assert(board.room == 190 && board.valve);
}

static void test_saving(void)
{
    static struct control c;

    begin(&c);
    send(SET_TARGET, 215);
    run(&c, 4900);
    assert(!saver_round(0));                    /* not yet: perhaps more is coming */
    run(&c, 200);
    empty(BOX_TALK, OK);
    board_fail(2, false);                       /* one access fails: try again */
    assert(saver_round(0) && board.memory_writes == 1);
    assert(empty(BOX_TALK, SAVED) == 1);
    board_fail(1, true);                        /* the memory is dead: say so */
    post_send(BOX_SAVER, &(struct message){.kind = SAVE, .as.settings = c.thermostat.settings});
    assert(saver_round(0) && empty(BOX_TALK, NOT_SAVED) == 1);
}

/* First the valve, then saving, then the restart. */
static void test_restart(void)
{
    static struct control c;
    struct settings s = {0};

    begin(&c);
    run(&c, 2 * MINUTE_MS);
    assert(board.valve);
    send(SET_MODE, MODE_FROST);
    send(ASK_RESTART, 0);
    run(&c, 1);
    assert(!board.valve && board.restarts == 0);
    run(&c, 100);
    assert(!board.valve);
    assert(saver_round(0) && board.restarts == 1);
    assert(keeper_load(&s) && s.mode == MODE_FROST);
}

int main(void)
{
    test_burner();
    test_full_box();
    test_thermometer();
    test_no_effect();
    test_slow_room();
    test_saving();
    test_restart();
    printf("all tests passed\n");
    return 0;
}
```

```output for=test-control.c
all tests passed
```

`test_slow_room` checks the opposite of `test_no_effect`. A guard that trips too easily would switch off the heating in an old, cold house on the coldest day of the year. That would be worse than the problem that it should solve. So one tests not only that an alarm comes, but also that it does *not* come.

What do these tests not reach? The coverage tells you:

```console match="Lines executed"
$ gcc -std=gnu17 --coverage test-control.c board-mock.c control.c guard.c saver.c keeper.c \
>     post-pc.c heater.c crc16.c button.c device.c history.c ring.c -o covered
$ ./covered > /dev/null
$ gcov covered-control.c | grep -A 1 "File 'control.c'"
File 'control.c'
Lines executed:65.69% of 137
$ grep '#####' control.c.gcov | grep 'missing = '
    #####:  107:        c->missing = MISSING_MAX;               /* there is no last value yet */
```

(`gcov` calls the file `covered-control.c`, because the program is called `covered`.) A third of `control.c` was never run in this test. Most of it are the functions that collect data for `status` and `recent`. They run in `ex1.c`. But the last line above runs *nowhere*: the start without a thermometer. This is a gap.

Close it with a test of your own, `test_start_without_thermometer`. You cannot use `begin`, because it starts the control at once. So take its lines, and set `board.is_thermometer_broken = true;` before `control_start`. Then check two things: exactly one message `NEWS_THERMOMETER` was sent, and after five minutes, the valve is still closed.

### One command for everything

The test bench speaks to the complete firmware over its serial port. It even pulls out the plug: `device_off` ends the emulator without any warning. The second start uses the same memory file. So the bench proves what users care about: after a power failure, the device still knows its target.

```c file=bench.c std=gnu17 part
/* The test bench: talks to the complete device over its serial port. */
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

struct device {
    pid_t pid;
    int to;
    int from;
};

static bool device_on(struct device *d, char *command[])
{
    int down[2];
    int up[2];

    if (pipe(down) != 0 || pipe(up) != 0) {
        return false;
    }
    d->pid = fork();
    if (d->pid == 0) {
        dup2(down[0], STDIN_FILENO);
        dup2(up[1], STDOUT_FILENO);
        close(down[0]);
        close(down[1]);
        close(up[0]);
        close(up[1]);
        execvp(command[0], command);
        _exit(127);
    }
    close(down[0]);
    close(up[1]);
    d->to = down[1];
    d->from = up[0];
    return d->pid > 0;
}

/* Pulls out the plug, without asking. */
static void device_off(struct device *d)
{
    kill(d->pid, SIGKILL);
    waitpid(d->pid, NULL, 0);
    close(d->to);
    close(d->from);
}

static long now_ms(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

/* Reads until a line contains this text. false: not within the limit. */
static bool wait_for(struct device *d, const char *text, int limit_ms)
{
    long end = now_ms() + limit_ms;
    char line[200];
    size_t length = 0;

    for (;;) {
        struct pollfd source = {.fd = d->from, .events = POLLIN};
        long left = end - now_ms();
        char c = '\0';

        if (left <= 0 || poll(&source, 1, (int)left) <= 0 || read(d->from, &c, 1) != 1) {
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

struct step {
    const char *name;
    const char *send;           /* NULL: only wait */
    const char *want;
    int limit_ms;
};

/* Returns how many steps have failed: 0 or 1, because then it stops. */
static int run(struct device *d, const struct step *steps, int count)
{
    for (int i = 0; i < count; i++) {
        if (steps[i].send != NULL) {
            dprintf(d->to, "%s\r", steps[i].send);
        }
        if (!wait_for(d, steps[i].want, steps[i].limit_ms)) {
            printf("FAILED: %s (no \"%s\" within %d ms)\n", steps[i].name, steps[i].want,
                   steps[i].limit_ms);
            return 1;
        }
        printf("ok: %s\n", steps[i].name);
    }
    return 0;
}

int main(int argc, char *argv[])
{
    static const struct step before[] = {
        {"it starts", NULL, "THERMOSTAT 15", 3000},
        {"it is the right version", "version", "version bench", 1000},
        {"it is cold, so the burner starts", NULL, "heater burning", 3000},
        {"a new target", "target 21.5", "ok", 1000},
        {"nonsense is refused", "target 99", "not possible", 1000},
        {"the target is stored", NULL, "saved", 8000},
    };
    static const struct step after[] = {
        {"it starts after a power failure", NULL, "THERMOSTAT 15", 3000},
        {"it still knows the target", NULL, "target 21.5", 1000},
    };
    struct device d;
    int failed = 0;

    signal(SIGPIPE, SIG_IGN);
    if (argc < 2 || !device_on(&d, argv + 1)) {
        fprintf(stderr, "usage: bench COMMAND...\n");
        return 2;
    }
    failed = run(&d, before, sizeof before / sizeof before[0]);
    device_off(&d);
    if (failed == 0 && device_on(&d, argv + 1)) {
        failed = run(&d, after, sizeof after / sizeof after[0]);
        device_off(&d);
    }
    printf("%s\n", failed == 0 ? "the device is all right" : "STOPPED");
    return failed == 0 ? 0 : 1;
}
```

```bash file=board.sh
# bash board.sh FIRMWARE.elf MEMORY.bin
# The "cable" to the device. Here, QEMU plays the board. MEMORY.bin is its EEPROM.
if [ ! -f "$2" ]; then
    head -c 512 /dev/zero | tr '\0' '\377' > "$2"
fi
exec qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting \
    -drive if=none,id=memory,file="$2",format=raw \
    -device tmp105,address=0x48,id=thermometer \
    -device at24c-eeprom,address=0x50,rom-size=512,address-size=1,drive=memory \
    -kernel "$1" 2>/dev/null
```

```bash file=build.sh
# bash build.sh NAME.elf [-D...]
set -e
KERNEL=${FREERTOS:-../../../FreeRTOS-LTS/FreeRTOS/FreeRTOS-Kernel}
PORT=$KERNEL/portable/GCC/ARM_CM3
name=$1
shift
arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -g -Wall -Wextra \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -nostartfiles --specs=nano.specs --specs=nosys.specs -T chip.ld \
    -I. -isystem "$KERNEL/include" -isystem "$PORT" "$@" \
    main.c startup.c chip.c chip-wires.c i2c.c post-rtos.c control.c guard.c talk.c saver.c \
    heater.c keeper.c crc16.c print.c button.c device.c history.c ring.c \
    "$KERNEL/tasks.c" "$KERNEL/queue.c" "$KERNEL/list.c" "$KERNEL/event_groups.c" \
    "$PORT/port.c" "$KERNEL/portable/MemMang/heap_4.c" \
    -o "$name"
```

And `check.sh` calls everything, one after the other. It also watches the size of the firmware, so that it does not grow without anybody noticing:

```bash file=check.sh
#!/bin/bash
# All checks of the thermostat. Ends with 0 only if everything is all right.
set -euo pipefail

LIMIT_FLASH=20000               # bytes. Chosen by us: today's size plus a reserve
WARNINGS="-std=gnu17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror"
SANITIZERS="-g -fsanitize=address,undefined -fno-sanitize-recover=all"
LOGIC="control.c guard.c saver.c keeper.c heater.c crc16.c button.c device.c history.c ring.c"

out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT

echo "== static analysis"
cppcheck --quiet --error-exitcode=1 --enable=warning,portability $LOGIC talk.c

echo "== tests on the PC, with sanitizers"
for test in test-keeper test-control; do
    gcc $WARNINGS $SANITIZERS $test.c board-mock.c post-pc.c $LOGIC -o "$out/$test"
    "$out/$test"
done

echo "== firmware"
bash build.sh "$out/fast.elf" -Werror -DMINUTE_MS=600 '-DFIRMWARE_VERSION="bench"'
flash=$(arm-none-eabi-size "$out/fast.elf" | awk 'NR == 2 { print $1 + $2 }')
echo "$flash bytes of flash, at most $LIMIT_FLASH"
[ "$flash" -le "$LIMIT_FLASH" ]

echo "== the whole device"
gcc $WARNINGS bench.c -o "$out/bench"
"$out/bench" bash board.sh "$out/fast.elf" "$out/memory.bin"

echo "ALL CHECKS PASSED"
```

```console needs="qemu-system-arm FreeRTOS cppcheck" timeout=120 match="ALL CHECKS PASSED"
$ bash check.sh
== static analysis
== tests on the PC, with sanitizers
68 failures tried, 0 lies
all tests passed
== firmware
17908 bytes of flash, at most 20000
== the whole device
ok: it starts
ok: it is the right version
ok: it is cold, so the burner starts
ok: a new target
ok: nonsense is refused
ok: the target is stored
ok: it starts after a power failure
ok: it still knows the target
the device is all right
ALL CHECKS PASSED
```

This took a quarter of a minute. If the project is to be checked by a CI as well, it needs one more file, which calls the same script:

```yaml file=checks.yml
name: checks
on: [push, pull_request]
jobs:
  thermostat:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
        with:
          submodules: true        # the FreeRTOS kernel
      - run: sudo apt-get update
      - run: sudo apt-get install -y cppcheck gcc-arm-none-eabi libnewlib-arm-none-eabi qemu-system-arm
      - run: bash check.sh
```

(NOT TESTED: the book has no access to such a server. A *submodule* is a second Git project inside of your own one. In this way, you do not have to copy the kernel into your project.)

::: mental-model The inspection of a car
Your car runs. Every two years, it has to be inspected all the same. Nobody waits for the brakes to fail. Somebody with a list looks at places that you never see, and presses the pedal harder than you ever would.

Most things are in order. But the one brake line that is nearly rusted through can only be found in this way.

**Where this breaks down:** for cars, somebody else has written the list, after a hundred years of accidents. For your program, you write it yourself, and you add something after each mistake.
:::

::: mistake "This was tested"
**What you see:** thermostat 12, 13 and 14 had tests for saving: store a new target, load it again, an entry of an older version, a power failure in the middle of writing. All of them passed. And still, there was a mistake.

**Why:** all tests were about the *content* of the memory. Nobody had asked: what if the chip simply does not *answer*? `board_memory_read` returns a `bool`. This `bool` is a promise that something can go wrong, and no test had ever let it be false.

**How to avoid it:** go through your border, here `board.h`, function by function. For each one that can report a failure, there must be at least one test in which it does. This is a list that one can tick off.
:::

::: in-firmware What an inspection looks like in companies
For devices on which lives depend, there is a method with the name FMEA: *failure mode and effects analysis*. One makes a table with one row for each part: how can it fail? What happens then? How would we notice? How bad is it? Our table with the questions was a small one of this kind. The row "thermometer: shows the same value for ever" would have been in it on the first day.
:::

## A second task: who guards the tests? [Core]

::: exercise 2 Find all mutants
A test is only good if it notices mistakes. You can check this by building in mistakes on purpose. Such a changed program is called a *mutant*. The test should "kill" each one: it should fail.

`alarm` is right: if the value is at least 5 above the limit, the alarm goes on. If it is at least 5 below, it goes off. In between, it stays as it was. Below it, there are six mutants. The table `cases` contains the tests. With the three cases of the starter, the program prints

```
mutant 1 lives
mutant 2 lives
mutant 4 lives
mutant 5 lives
2 of 6 found
```

Add as few cases as possible, so that it prints `6 of 6 found`. Do not change anything else. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>

typedef bool alarm_function(int value, int limit, bool on);

static bool alarm(int v, int limit, bool on)
{
    return v >= limit + 5 || (on && v > limit - 5);
}

static bool m1(int v, int l, bool on) { return v > l + 5 || (on && v > l - 5); }
static bool m2(int v, int l, bool on) { return v >= l + 5 || (on && v >= l - 5); }
static bool m3(int v, int l, bool on) { (void)on; return v >= l + 5; }
static bool m4(int v, int l, bool on) { return v >= l + 5 || v > l - 5 || (on && v > l); }
static bool m5(int v, int l, bool on) { (void)l; return v >= 105 || (on && v > 95); }
static bool m6(int v, int l, bool on) { return !(v >= l + 5 || (on && v > l - 5)); }

struct test_case {
    int value;
    int limit;
    bool on;
    bool expected;
};

static const struct test_case cases[] = {
    {110, 100, false, true},
    {100, 100, true, true},
    {90, 100, true, false},
    /* your cases here */
};

static bool passes(alarm_function *f)
{
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        const struct test_case *c = &cases[i];

        if (f(c->value, c->limit, c->on) != c->expected) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    alarm_function *const mutants[] = {m1, m2, m3, m4, m5, m6};
    int found = 0;

    if (!passes(alarm)) {
        printf("the right function fails: a case is wrong\n");
        return 1;
    }
    for (int i = 0; i < 6; i++) {
        if (passes(mutants[i])) {
            printf("mutant %d lives\n", i + 1);
        } else {
            found++;
        }
    }
    printf("%d of 6 found\n", found);
    return found == 6 ? 0 : 1;
}
```

::: hint
Compare each mutant with the original, character by character. For which input do they give different answers? For `m1`, it is exactly one value.
:::

::: hint
`m5` has the limit 100 built in. All cases so far have the limit 100, too.
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdio.h>

typedef bool alarm_function(int value, int limit, bool on);

static bool alarm(int v, int limit, bool on)
{
    return v >= limit + 5 || (on && v > limit - 5);
}

static bool m1(int v, int l, bool on) { return v > l + 5 || (on && v > l - 5); }
static bool m2(int v, int l, bool on) { return v >= l + 5 || (on && v >= l - 5); }
static bool m3(int v, int l, bool on) { (void)on; return v >= l + 5; }
static bool m4(int v, int l, bool on) { return v >= l + 5 || v > l - 5 || (on && v > l); }
static bool m5(int v, int l, bool on) { (void)l; return v >= 105 || (on && v > 95); }
static bool m6(int v, int l, bool on) { return !(v >= l + 5 || (on && v > l - 5)); }

struct test_case {
    int value;
    int limit;
    bool on;
    bool expected;
};

static const struct test_case cases[] = {
    {110, 100, false, true},
    {100, 100, true, true},
    {90, 100, true, false},
    {105, 100, false, true},            /* exactly at the upper border: m1 */
    {95, 100, true, false},             /* exactly at the lower border: m2 */
    {200, 200, false, false},           /* off stays off: m4. Another limit: m5 */
};

static bool passes(alarm_function *f)
{
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        const struct test_case *c = &cases[i];

        if (f(c->value, c->limit, c->on) != c->expected) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    alarm_function *const mutants[] = {m1, m2, m3, m4, m5, m6};
    int found = 0;

    if (!passes(alarm)) {
        printf("the right function fails: a case is wrong\n");
        return 1;
    }
    for (int i = 0; i < 6; i++) {
        if (passes(mutants[i])) {
            printf("mutant %d lives\n", i + 1);
        } else {
            found++;
        }
    }
    printf("%d of 6 found\n", found);
    return found == 6 ? 0 : 1;
}
```

```output for=ex2.c
6 of 6 found
```

Three cases are enough: the two borders, and one with another limit in which the alarm is off and stays off. The borders are nearly always the place where mutants survive.
:::
:::

If you want to go on with the thermostat:

- **Use the counter of lost messages.** The supervisor could restart the device if more than 100 messages were lost. Is this a good idea? What would you answer to somebody who suggests it?
- **A power failure while writing.** Let `test-keeper` also fail *in the middle* of writing: only the first 3 of 8 bytes arrive. Does the keeper still tell the truth?
- **Ice water for the thermometer.** QEMU can change the temperature of its simulated thermometer while the firmware is running. In the final project, you will see how. Then the bench can test the guard, too.

## Mixed quiz [Core]

These questions come from all twenty parts.

```quiz
Q: A function that reads from a chip returns `false`. What does this mean?
- [ ] The place is empty. :: This was the mistake in the keeper.
- [x] We do not know what is there. :: Yes. "Not seen" is a third answer beside "something" and "nothing".
- [ ] The chip is broken for ever. :: Mostly it was only a short disturbance. Try again.
why: Two different facts need two different values.

Q: What does `printf("%zu\n", strlen("ab\0cd"));` print?
- [x] 2 :: Yes. `strlen` stops at the first `'\0'`.
- [ ] 5 :: These are the characters that were written, but `strlen` never sees the last ones.
- [ ] 6 :: This is `sizeof "ab\0cd"`.
why: A string ends at the first zero character, whatever comes after it.

Q: Somebody wants to make the thermostat faster, and optimises `print`. What do you ask first?
- [ ] Which compiler option do you use? :: Later, perhaps.
- [ ] Can it be written in assembly? :: The last step of the ladder.
- [x] What is too slow, and what have you measured? :: Yes. Without a goal and a measurement, nobody knows whether it is worth it.
why: The control runs in its own task. The speed of `print` does not disturb it at all.

Q: `unsigned int a = 1; int b = -2;` What about `a + b > 0`?
- [ ] It is false, because 1 - 2 = -1. :: This would be right with two signed numbers.
- [x] It is true, because `b` is converted to `unsigned int`. :: Yes. The result is a very large number.
- [ ] It is undefined. :: The conversion and the unsigned addition are well defined.
why: If signed and unsigned meet, unsigned wins (at the same size).

Q: Why does the guard get a test in which it must *not* trip?
- [x] A false alarm in a cold winter is also a failure. :: Yes. People would switch the guard off after the second time.
- [ ] To reach a coverage of 100 percent. :: That may happen, but it is not the reason.
- [ ] Because tests must come in pairs. :: There is no such rule.
why: An alarm has two ways of being wrong.

Q: In `post-rtos.c`, `lost++` stands in a critical section. Why?
- [ ] `lost` is `volatile`. :: `volatile` does not make it one step.
- [x] It is reading, adding and writing, and somebody could come in between. :: Yes. Then one of two losses would not be counted.
- [ ] `xQueueSend` demands it. :: It has nothing to do with it.
why: As soon as several tasks change the same value, one needs protection.

Q: What is the output of `for (int i = 3; i--; ) printf("%d", i);`?
- [ ] 321 :: `i--` has already happened when the body runs.
- [x] 210 :: Yes. The condition tests the old value, and the body sees the new one.
- [ ] 3210 :: At 0, the condition is false, so there are three rounds.
why: `i--` returns the old value.

Q: The bench starts QEMU with a memory file, kills it, and starts it again with the same file. What does this test?
- [ ] That QEMU works. :: This is assumed.
- [x] That the settings survive a power failure. :: Yes, in the complete firmware, with the real driver.
- [ ] That the watchdog bites. :: Nothing hangs here.
why: A test from the outside asks what the user asks.

Q: `free(p); free(p);` What happens?
- [ ] The second call does nothing. :: Only if `p` were `NULL`.
- [ ] The memory is freed twice as thoroughly. :: Memory cannot be freed twice.
- [x] The behaviour is undefined. :: Yes. glibc often stops the program, but nobody promises it.
why: After `free(p)`, write `p = NULL;` if `p` lives on.

Q: `check.sh` uses `set -o pipefail`. In which case does it help?
- [x] `./test | tee log.txt`: the test fails, but `tee` succeeds. :: Yes. Without it, the pipe would count as a success.
- [ ] If a file name contains a space. :: This is what the quotation marks are for.
- [ ] If the script takes too long. :: It knows no limit of time.
why: Normally, only the last command of a pipe decides.

Q: A structure has the members `char a; int b; char c;`. How large is it on a PC?
- [ ] 6 bytes :: This would be the sum. But `b` needs an address that can be divided by 4.
- [x] Usually 12 bytes :: Yes: 1 + 3 empty, 4, 1 + 3 empty.
- [ ] Always 8 bytes :: This is possible with another order: `int b; char a; char c;`.
why: The large members first, then there are fewer gaps.

Q: A stranger sends the order `target 99`. Who refuses it?
- [ ] `talk.c`, because it reads the line :: It checks the *form*: is this a number with at most two digits? What the number may be, the owner knows.
- [x] `control.c`, because it owns the settings :: Yes. It calls `settings_set_target`, which checks the limits, whichever way the order came: by a line, or by a button.
- [ ] Nobody has to, it is not a danger. :: 99 degrees would be one.
why: Form at the border, meaning with the owner. Each rule stands in exactly one place.
```

## Summary [Core]

::: summary
- "All tests are green" only means: what was asked was answered well. Keep asking new questions.
- Go through the border: for each function that can fail, there is a test in which it fails.
- "Nothing there" and "I cannot see it" are two answers.
- Repair a short disturbance, with a limit. Notice a long one, and go into a safe state.
- Protect the device against sensors that tell nonsense, and test that the alarm does not come too often.
- One command checks everything, up to the pulled plug.

| Building block | Where it is in the solution |
|---|---|
| three answers | `enum look` in `keeper.c` |
| let each access fail | `board_fail`, `test-keeper.c` |
| repair with a limit | `read_room` in `control.c`, `TRIES` in `saver.c` |
| a guard without hardware | `guard.c` |
| a power failure on command | `device_off` in `bench.c` |
| everything at once | `check.sh` |
:::

This was the last of the twenty parts. One chapter is left: the final project. There, you do not improve a device. You build one, from the first sentence of the order to the last test.
