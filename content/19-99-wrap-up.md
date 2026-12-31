# Part 19 wrap-up

Your thermostat has one loop. In each round, it looks at the burner, the buttons, the thermometer and the serial port. Now three wishes arrive on the same morning:

- A radio module is to be added. Its library contains a function that connects to the network, and this takes up to four seconds. It cannot be cut into pieces, because it comes from somebody else.
- The table with the last 128 temperatures is to be printed, each with its date and time. Over the serial port, this takes a quarter of a second.
- The settings are to be written to a larger, slower memory.

Each of these three would stop the loop. And during this time, nobody would look at the flame. With a gas burner, four seconds are a very long time.

So the program must be divided. What controls the burner gets a task of its own, and nothing else may ever hold it up. In this chapter, you do this: thermostat 14 runs under FreeRTOS. And you will see that the difficult part is not FreeRTOS. It is the question of *who owns what*.

::: goals
- Divide a program with one loop into tasks, along the right borders
- Let the parts talk to each other only through messages
- Run the same parts on the PC without tasks, and test them there
- Let a supervisor feed the watchdog only if every task is alive
- Find out which chapters deserve a second look
:::

(As in Part 18: a real gas burner has a certified control unit of its own. Never connect your own circuit to gas.)

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| say what a response time contains, and what a hard deadline is? | [What real time means](19-01-what-real-time-means.md) |
| explain what PendSV does when tasks change? | [Build a tiny scheduler](19-02-build-a-tiny-scheduler.md) |
| create a task, and give it its own data? | [First FreeRTOS program](19-03-first-freertos-program.md) |
| calculate whether all tasks will be in time? | [Will it meet its deadline?](19-04-will-it-meet-its-deadline.md) |
| say who owns a buffer that was sent through a queue? | [Queues](19-05-queues.md) |
| explain what happened on Mars? | [Locks and priority inversion](19-06-locks-and-priority-inversion.md) |
| say which interrupts may call FreeRTOS? | [Events, timers and ISR-safe calls](19-07-events-timers-and-isr-safe-calls.md) |
| choose the size of a stack, and give a reason? | [Watching task stacks](19-08-watching-task-stacks.md) |
| jump from one program into another? | [Bootloader](19-09-bootloader.md) |
| update a device so that it survives a power failure? | [Firmware update](19-10-firmware-update.md) |
| say why a CRC does not protect from attackers? | [Trusted firmware](19-11-trusted-firmware.md) |
| find out why a running device hangs? | [Hardware debugging](19-12-hardware-debugging.md) |
| write a deviation from a rule? | [MISRA C](19-13-misra-c.md) |

## Project: thermostat, version 14 [Core]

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

```c file=keeper.h hidden
#ifndef KEEPER_H
#define KEEPER_H

#include <stdbool.h>
#include "device.h"

/* Keeps the settings in the memory of the board, with wear levelling. */

/* false: there are none yet, or they make no sense. *s stays as it is. */
bool keeper_load(struct settings *s);

/* false: the memory does not answer. */
bool keeper_save(const struct settings *s);

#endif
```

```c file=keeper.c hidden part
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

### Where are the borders?

One could make a task of each function: one for the buttons, one for the thermometer, one for the burner, one for the lamp. This is the most frequent mistake. All of them would need the same data, and you would need a lock at every corner.

A better question is: **what has a different deadline, and what may block?**

| Part | Must react within | May it wait for something? | Owns |
|---|---|---|---|
| **control**: thermometer, burner, buttons | 1 ms | never for a message, only for a moment for the bus | the temperatures, the settings, the burner |
| **talk**: the command line | what a person notices, some 100 ms | yes, for the slow serial port | the input line, and all printing |
| **saver**: the EEPROM | seconds | yes, for the memory | nothing |

These are three tasks. A fourth one, the **supervisor**, feeds the watchdog.

The last column is the most important one. *Each piece of data belongs to exactly one part.* The command line wants to know the temperature? It may not look. It sends a question, and gets an answer. So there is no shared data, and no lock for it.

```flow alt="The messages between the parts. Serial port to talk: characters. Talk to control: questions and orders. Control to talk: answers and news. Control to saver: settings. Saver to talk: saved."
Serial port (interrupt) -characters-> Talk
Talk -questions, orders-> Control
Control -settings-> Saver
```

(In the other direction, control and saver send answers and news to *talk*: "ok", "heater burning", "saved".)

### What stays, what changes

The whole logic remains as it was: `heater.c`, `device.c`, `history.c`, `keeper.c`, `button.c`. You do not have to touch a single line in them. They have never known anything about loops or tasks. This is the reward for the borders that you have drawn since Part 9.

`app.c`, in which everything came together, is taken apart. The new files are:

| File | What it contains |
|---|---|
| `post.h` | the messages, and two functions: `post_send`, `post_receive` |
| `post-pc.c`, `post-rtos.c` | the same two functions, once with rings, once with queues of FreeRTOS |
| `control.c`, `talk.c`, `saver.c` | the three parts |
| `ex1.c` | `main` for the PC: calls the three parts in turn |
| `main.c` | `main` for the chip: creates the tasks |

So the three parts do not know whether they are tasks. On the PC, they run in a loop, one after the other, and everything can be tested there. This is the same trick as with `board.h`: a small border, and two versions behind it.

These are the messages, and the border for sending them:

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
    NEWS_TARGET                         /* value: changed with a button */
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
        } status;
        struct {
            int count;                  /* of all readings that are kept */
            int average;
            int last[RECENT];           /* the oldest first */
        } recent;
    } as;
};

/* Never waits. false: the box is full, and the message is lost. */
bool post_send(enum box box, const struct message *m);

/* Waits at most so long. On the PC, never. false: nothing has come. */
bool post_receive(enum box box, struct message *m, uint32_t wait_ms);

#endif
```

Most commands lead to one question or order, and to one answer: `status` to `ASK_STATUS` and `NEWS_STATUS`, `recent` to `ASK_RECENT` and `NEWS_RECENT`, `target` and `mode` to `SET_...` and `OK` or `NOT_POSSIBLE`. `unlock` is answered by `NEWS_HEATER` or `NOT_LOCKED`. The texts are the same as in version 13.

Sending never waits. If the box is full, the message is lost, and `post_send` says so. For the control, this is a must: it may not stop only because nobody is reading its news.

::: project 1 The thermostat gets its tasks
Write version 14 in the folder `my-work/19-99/ex1/`. Begin with your version 13, or with `code/18-99-wrap-up/`. Steps 1 to 7 are for the PC. Step 8 is for the chip and can wait: also without it, the project is finished. `post.h` from above and this `main` for the PC are given:

```c file=ex1.c std=gnu17 with="control.c talk.c saver.c post-pc.c heater.c crc16.c print.c keeper.c button.c device.c history.c ring.c sim.c" input="status\n+2\nstatus\n=noflame\n+1\nstatus\nunlock\n=flame\n+1\n=23.1\n+1\nstatus\nmode frost\nrestart\nstatus\nunlock\ntarget 99\ntasks\n"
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

1. **`board.h`:** `board_is_on`, `board_sleep`, `board_read`, `board_feed` and `board_running_well` disappear from it. They are the business of `main`, and `main` is different on both sides. New are two functions. `board_echo(char c)` sends a typed character back to the terminal. On the chip, it does what was hidden in `board_read` before, and on the PC nothing. `bool board_task(int i, const char **name, unsigned int *words_left)` gives the name of task number i (from 0 on) and its high water mark. It returns `false` if there is no such task, so on the PC always. `board_restart` returns on the PC.
2. **`post-pc.c`:** one ring for each box, with 32 places.
3. **`control.h`, `control.c`:** everything that was in `one_millisecond` and `one_minute`, and the orders from the command line. It prints nothing. In place of it, it sends messages to `BOX_TALK`. Three functions: `control_start`, `control_step(c, now)` once per millisecond, and `control_answer(c, now)`, which works on all waiting messages. It also measures by how many milliseconds a call of `control_step` was late at most.
4. **`talk.h`, `talk.c`:** the input line and all printing. `talk_start` prints the title, the cause of a restart and the settings that were found. `talk_round(t, wait_ms)` waits for *one* message, a character or an answer, and works on it. New command: `tasks`. If there are none: `no tasks here`. `status` also shows the delay of the control.
5. **`saver.h`, `saver.c`:** `saver_round(wait_ms)` waits for settings, writes them if they are different from the stored ones, and reports `SAVED` or `NOT_SAVED`.
6. **`restart`:** now three parts take part in it. The control closes the valve *first*, then sends `SAVE_AND_RESTART` to the saver. The saver restarts the device after it has tried to store them, also if this did not work. If the order cannot even be sent because the box is full, the control prints `not possible` over `NOT_POSSIBLE` and goes on as before.
7. **`sim.c`, `sim.h`:** the simulated board. The special lines `+30`, `=21.5`, `=noflame` and so on work as before. The functions that only the loop of the PC needs get new names: `board_is_on`, `board_sleep` and `board_read` become `sim_is_on`, `sim_sleep` and `sim_read`. New is `sim_has_restarted`: `true` from `board_restart` until the next `board_start`. The simulated memory must keep its contents during a restart.

Try it with `python3 tools/try.py 19-99 1`. The input is nearly the same as in version 13:

```text
status
+2
status
=noflame
+1
status
unlock
=flame
+1
=23.1
+1
status
mode frost
restart
status
unlock
target 99
tasks
```

```output for=ex1.c stream=stdout
THERMOSTAT 14
room 18.0, target 20.0, mode auto, heater off, control at most 0 ms late
minute 1: heating on at 18.0
heater purging
heater ignition
heater burning
room 18.0, target 20.0, mode auto, heater burning, control at most 0 ms late
heater purging
heater ignition
heater purging
heater ignition
heater LOCKED
room 18.0, target 20.0, mode auto, heater LOCKED, control at most 0 ms late
heater off
heater purging
heater ignition
heater burning
minute 5: heating off at 23.1
room 23.1, target 20.0, mode auto, heater burning, control at most 0 ms late
ok
saved
THERMOSTAT 14
Settings: target 20.0, mode frost
room 23.1, target 20.0, mode frost, heater off, control at most 0 ms late
not locked
not possible
no tasks here
```

(As in version 13: when `status` says "heater burning" after "heating off", no millisecond has passed yet. The burner gets its turn only when time goes on. And the restart comes before that.)

8. **For the chip** (without `try.py`): `post-rtos.c`, `main.c` with four tasks, a `FreeRTOSConfig.h`, and a new `chip.c`. In it, the character from the serial port goes from the handler directly into `BOX_TALK`. `post_send` may not be called there, so `post-rtos.c` gets a second function for handlers, with `xQueueSendFromISR`. As priorities, take 3 for the control, 2 for talk, 1 for the saver and 4 for the supervisor, and 256 words for each stack to begin with. `build.sh` from chapter 19-03 shows how to build it. The thermometer and the EEPROM are at the same two wires, so the bus needs a mutex. And the supervisor feeds the watchdog only if all three tasks have reported.

::: hint
Begin with the messages. Go through `app.c`, and write behind each `print` which message it becomes, and behind each command which question.
:::

::: hint
Step 3: a control that waits is no control. In `control.c`, there is no `post_receive` with a waiting time, and no loop that waits for something.
:::

::: hint
Step 6: until the restart really comes, the control goes on running. So that it does not switch the burner on again in this time, set `safe_mode`.
:::

::: hint
Step 8, supervisor: an event group with one bit per task. Each task sets its bit in every round. The supervisor waits for *all* bits, deletes them, feeds the watchdog, and sleeps for a while. A task that waits for messages must therefore not wait forever, but for example 200 milliseconds at most.
:::

::: solution
### The control

```c file=control.h
#ifndef CONTROL_H
#define CONTROL_H

#include <stdbool.h>
#include <stdint.h>
#include "button.h"
#include "device.h"
#include "heater.h"

/* The important part: thermometer, burner and buttons. It prints nothing and
   never waits. Nobody else may touch what is in here. */
struct control {
    struct thermostat thermostat;
    struct heater heater;
    bool safe_mode;                     /* too many restarts: no heating */
    bool sensor_ok;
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

enum { BUTTON_STEP = 5, QUIET_MS = 5000 };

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

static void one_minute(struct control *c)
{
    struct event e;
    int room = 0;
    bool ok = board_temperature(&room);

    if (ok != c->sensor_ok) {
        tell(NEWS_THERMOMETER, ok);
    }
    c->sensor_ok = ok;
    if (!ok) {
        c->thermostat.heating = false;          /* never heat blindly */
        return;
    }
    thermostat_step(&c->thermostat, room);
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
    c->sensor_ok = board_temperature(&c->thermostat.room);
    if (!c->sensor_ok) {
        tell(NEWS_THERMOMETER, 0);
    }
}

void control_step(struct control *c, uint32_t now)
{
    bool wanted = c->thermostat.heating && !c->safe_mode;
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
    m.as.status.room_known = c->sensor_ok;
    m.as.status.heater = c->heater.state;
    m.as.status.late = c->late;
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

Look for a place at which this part could stand still. There is none. `post_send` returns at once, `post_receive` gets 0 as the waiting time. Only `board_temperature` may take a moment, because of the bus. We will come back to this.

`send_status` puts a *copy* of the values into the message. When the command line prints them, 20 milliseconds later, the control has perhaps already changed them. But the printed line is consistent: all values are from the same moment. With shared variables, one would have needed a lock for this.

### The command line

```c file=talk.h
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

```c file=talk.c part
#include <string.h>
#include "post.h"
#include "print.h"
#include "talk.h"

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
    print("status, target N, mode auto|frost|off, recent, restart, unlock, tasks\n");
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
    print(", control at most %u ms late\n", (unsigned int)m->as.status.late);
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
    print("THERMOSTAT 14\n");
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
    default:
        break;                                  /* not for us */
    }
    return true;
}
```

This is the *only* file that calls `print`. It is the gatekeeper for the serial port. And it is one loop around one box, although it has two sources: characters and news. This is why a character is a message, too.

### The saver

```c file=saver.h
#ifndef SAVER_H
#define SAVER_H

#include <stdbool.h>
#include <stdint.h>

/* Writes the settings into the slow EEPROM, whenever there is time. */

/* false: nothing has come in this time. */
bool saver_round(uint32_t wait_ms);

#endif
```

```c file=saver.c part
#include "board.h"
#include "keeper.h"
#include "post.h"
#include "saver.h"

bool saver_round(uint32_t wait_ms)
{
    struct message m;
    struct settings old;

    if (!post_receive(BOX_SAVER, &m, wait_ms)) {
        return false;
    }
    /* Do not wear out the memory if nothing has changed. */
    if (!keeper_load(&old) || old.target != m.as.settings.target
        || old.mode != m.as.settings.mode) {
        bool ok = keeper_save(&m.as.settings);

        post_send(BOX_TALK, &(struct message){.kind = ok ? SAVED : NOT_SAVED});
    }
    if (m.kind == SAVE_AND_RESTART) {
        board_restart();
    }
    return true;
}
```

### On the PC

```c file=board.h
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

```c file=sim.h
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

```c file=sim.c part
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

### The tests

The control can be tested without any task. The test program is the board, and it looks into the boxes:

```c file=test-control.c std=gnu17 with="control.c saver.c post-pc.c heater.c crc16.c keeper.c button.c device.c history.c ring.c"
/* Tests the control and the saver without tasks: a fake board, and the boxes
   of the PC. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "board.h"
#include "control.h"
#include "keeper.h"
#include "post.h"
#include "saver.h"

static bool valve;
static bool flame_ok;
static int room;
static unsigned char memory[MEMORY_SIZE];
static int writes;
static int restarts;

void board_burner(bool fan, bool v, bool spark)
{
    assert(fan || !v);                          /* never gas without the fan */
    (void)spark;
    valve = v;
}

bool board_flame(void)
{
    return valve && flame_ok;
}

bool board_button(enum board_button which)
{
    (void)which;
    return false;
}

bool board_temperature(int *tenths)
{
    *tenths = room;
    return true;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    memcpy(data, memory + place, size);
    return true;
}

bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    memcpy(memory + place, data, size);
    writes++;
    return true;
}

void board_restart(void)
{
    restarts++;
}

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

static uint32_t now;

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
    now = 0;
    room = 180;
    flame_ok = true;
    memset(memory, 0xFF, sizeof memory);
    writes = 0;
    restarts = 0;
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
    assert(c.heater.state == HEATER_BURNING && valve && c.late == 0);
    flame_ok = false;
    run(&c, MINUTE_MS);
    assert(c.heater.state == HEATER_LOCKED && !valve);
}

/* Nobody reads the news. The control must go on all the same. */
static void test_full_box(void)
{
    static struct control c;

    begin(&c);
    while (post_send(BOX_TALK, &(struct message){.kind = OK})) {
        /* until it is full */
    }
    run(&c, 2 * MINUTE_MS);
    assert(c.heater.state == HEATER_BURNING && valve);
}

static void test_saving(void)
{
    static struct control c;

    begin(&c);
    post_send(BOX_CONTROL, &(struct message){.kind = SET_TARGET, .as.value = 215});
    run(&c, 4900);
    assert(!saver_round(0));                    /* not yet: perhaps more is coming */
    run(&c, 200);
    assert(saver_round(0) && writes == 1 && !saver_round(0));
    post_send(BOX_SAVER, &(struct message){.kind = SAVE, .as.settings = c.thermostat.settings});
    assert(saver_round(0) && writes == 1);      /* the same again: nothing to write */
}

/* First the valve, then saving, then the restart. */
static void test_restart(void)
{
    static struct control c;
    struct settings s = {0};

    begin(&c);
    run(&c, 2 * MINUTE_MS);
    assert(valve);
    post_send(BOX_CONTROL, &(struct message){.kind = SET_MODE, .as.value = MODE_FROST});
    post_send(BOX_CONTROL, &(struct message){.kind = ASK_RESTART});
    run(&c, 1);
    assert(!valve && restarts == 0);
    run(&c, 100);
    assert(!valve);
    assert(saver_round(0) && restarts == 1);
    assert(keeper_load(&s) && s.mode == MODE_FROST);
}

static void test_late(void)
{
    static struct control c;

    begin(&c);
    run(&c, 10);
    now += 300;                                 /* somebody has held us up */
    control_step(&c, now + 1);
    assert(c.late == 300);
}

int main(void)
{
    test_burner();
    test_full_box();
    test_saving();
    test_restart();
    test_late();
    printf("all tests passed\n");
    return 0;
}
```

```output for=test-control.c
all tests passed
```

The most important one is `test_full_box`. Nobody reads the news, the box is full, and the burner is still controlled. If somebody one day replaces the 0 by a waiting time, because "messages must not get lost", this test fails. (`test-heater.c` from version 13 with its 96 combinations remains valid, without a change.)

### The tasks

```c file=post-rtos.h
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

```c file=post-rtos.c part
#include "post-rtos.h"
#include "queue.h"

static QueueHandle_t queues[BOXES];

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
    return xQueueSend(queues[box], m, 0) == pdPASS;
}

void post_send_from_handler(enum box box, const struct message *m, BaseType_t *change)
{
    xQueueSendFromISR(queues[box], m, change);  /* full: the character is lost */
}

bool post_receive(enum box box, struct message *m, uint32_t wait_ms)
{
    return xQueueReceive(queues[box], m, pdMS_TO_TICKS(wait_ms)) == pdPASS;
}
```

```c file=chip.h
#ifndef CHIP_H
#define CHIP_H

/* Only on the chip, for the supervisor in main.c. */

/* At least once per second, but only if everything is all right. */
void board_feed(void);

/* It has been running well for a while: forget the restarts in a row. */
void board_running_well(void);

#endif
```

```c file=main.c part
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

`plan` is the whole plan of the device in one table: name, function, stack, priority. The control has the highest priority of the three, because it has the shortest deadline. The supervisor stands above it, but it does nearly nothing.

The supervisor is worth a second look. In version 13, *one* place fed the watchdog, at the end of the loop, and this was honest: if the loop hung, nobody fed. With four tasks, this is no longer enough. If only the command line hangs, the control goes on. So each task must report, and the supervisor feeds only if *all* have done so.

### The chip

```c file=FreeRTOSConfig.h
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

```c file=chip.c part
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

Three things have changed compared with version 13:

- **`uart0_receive`** has no ring any more. It sends each character as a message, and wakes up the command line. Its priority is 64, so it may just call FreeRTOS.
- **The bus** has a mutex. The saver writes 8 bytes, and gives the bus back *before* it waits for the memory. So the control has to wait for one short transfer at most, not for the 5 milliseconds of the EEPROM. This is the only place at which it ever waits for somebody less important, and the time is known: 10 bytes with 9 bits each at 100 kHz are 0.9 milliseconds. (In the emulator, the bus is faster.) It is the "longest lock" of the calculation. And because it is a mutex and not a binary semaphore, the saver inherits the priority of the control during this time. It is the Pathfinder, in small.
- **`fault`** must first find out on which stack the frame lies: a task uses PSP, a handler MSP.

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
    main.c startup.c chip.c chip-wires.c i2c.c post-rtos.c control.c talk.c saver.c \
    heater.c keeper.c crc16.c print.c button.c device.c history.c ring.c \
    "$KERNEL/tasks.c" "$KERNEL/queue.c" "$KERNEL/list.c" "$KERNEL/event_groups.c" \
    "$PORT/port.c" "$KERNEL/portable/MemMang/heap_4.c" \
    -o "$name"
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 match="heater burning" setup="export devices='-drive if=none,id=memory,file=eeprom.bin,format=raw -device tmp105,address=0x48,id=thermometer -device at24c-eeprom,address=0x50,rom-size=512,address-size=1,drive=memory'; board() { timeout 12 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@ 2>/dev/null | tr -d '\r'; }; head -c 512 /dev/zero | tr '\\0' '\\377' > eeprom.bin"
$ bash build.sh fast.elf -DMINUTE_MS=600 -DEXPERIMENT
$ (sleep 1.5; printf 'status\r'; sleep 1) | board $devices -kernel fast.elf | head -n 7
THERMOSTAT 14
minute 1: heating on at 0.0
heater purging
heater ignition
heater burning
status
room 0.0, target 20.0, mode auto, heater burning, control at most 0 ms late
```

(A minute takes 600 milliseconds here, and the simulated thermometer shows 0 degrees. `status` in the output is the echo of what was typed.)

### Does it keep its promise?

With `-DEXPERIMENT`, there is a command `busy`. It calculates for 300 milliseconds without a pause, in the task of the command line. It plays the library of the radio module. Afterwards, `status` tells how late the control was at most:

```console continue timeout=60 match="at most [01] ms late"
$ (sleep 1.5; printf 'busy\r'; sleep 0.8; printf 'status\r'; sleep 0.6) | board $devices -kernel fast.elf | grep -A 2 busy
busy
finished
status
$ (sleep 1.5; printf 'busy\r'; sleep 0.8; printf 'status\r'; sleep 0.6) | board $devices -kernel fast.elf | grep -o 'control at most.*'
control at most 0 ms late
```

For 300 milliseconds, somebody has used the processor without a pause, and the control has not missed a single millisecond. In version 13, it would have been 300.

And the nets? `crash` writes to a forbidden address, and `hang` goes into an endless loop:

```console continue timeout=60 match="restarted by the watchdog"
$ (sleep 1; printf 'crash\r'; sleep 1; printf 'hang\r'; sleep 3) | board $devices -kernel fast.elf | grep -E 'THERMO|restarted'
THERMOSTAT 14
THERMOSTAT 14
restarted after a crash at 00000c78
THERMOSTAT 14
restarted by the watchdog
```

While the command line hangs, the control still works, because it is more important. The burner is under control until the last moment. But the saver, which is less important, does not get its turn any more. Two of three tasks are silent. So the supervisor does not feed, and a second later, the device starts anew.

### What does it cost?

```console continue timeout=60 match="stack never used"
$ arm-none-eabi-size fast.elf
   text	   data	    bss	    dec	    hex	filename
  17512	      4	  13400	  30916	   78c4	fast.elf
$ (sleep 1.5; printf 'tasks\r'; sleep 0.6) | board $devices -kernel fast.elf | grep never
supervisor: 80 words of stack never used
control: 197 words of stack never used
talk: 206 words of stack never used
saver: 190 words of stack never used
```

| | Version 13 | Version 14 |
|---|---|---|
| flash | 8.7 KB | about 17 KB |
| RAM without the main stack | 0.9 KB | about 13 KB, of these 12 for the heap of FreeRTOS |

Twice the flash, and fifteen times the RAM. On a chip with 8 KB of RAM, version 13 would be the only possibility. And without the three wishes from the beginning, it would also be the *better* one: smaller, simpler, and easier to understand. An RTOS is not progress in itself. It is a tool for the moment when something has to wait, and something else must not.

(The stacks could be much smaller. By the rule from [Watching task stacks](19-08-watching-task-stacks.md), first go through all ways, also the errors, then calculate.)
:::
:::

::: mistake The answer that never comes
**What you see:** a colleague finds the messages between command line and control too complicated, and writes a function `ask_and_wait`: send the question, then wait with `portMAX_DELAY` until the answer is there. The command line uses it for `status`, and it works. One day, somebody uses the same function in the control, to ask the command line: "is somebody typing at the moment? Then keep the display bright." A week later, the device stands still, with an open valve, until the watchdog comes.

**Why:** both have asked at the same moment. The command line waits for the answer of the control and does not read any questions in the meantime. The control waits for the answer of the command line and does not read any either. This is a deadlock, without a single mutex.

**How to avoid it:** decide in which direction one may *wait*. Here, the rule is: the less important one may wait for the more important one, never the other way round. The control waits for no answer from anybody. Write such a rule at the beginning of `post.h`, where everybody sees it.
:::

::: in-firmware What is still missing for a product
You know all the parts by now. A device that can be sold would also have:

- the bootloader with two places from [Firmware update](19-10-firmware-update.md), and as confirmation "the control has run for ten minutes, and the server was reached"
- a signature on each image
- a `status` that also shows lost messages and the causes of the last restarts, so that one sees problems before the customers do
- a document with the plan of the tasks, the calculated response times and the deviations from the coding rules

The final project of this book puts such a device together.
:::

## A second task: the plan under the microscope [Core]

::: exercise 2 Does the plan work?
Before the device is built, the table of its tasks is to be checked: are all of them in time, and are the stacks large enough? Write `ex2.c`. `./ex2 LOCK` reads one task per line, the most important one first: `NAME PERIOD WORK DEADLINE WORDS LEFT`. The times are in microseconds. WORDS is the size of the stack, LEFT the high water mark, both in words. For `./ex2 700` and

```text
supervisor 200000 50 200000 112 80
control 1000 150 1000 256 190
talk 100000 30000 100000 256 196
saver 1000000 20000 1000000 256 10
```

it prints

```text
supervisor: 750 of 200000 us, stack 48 of 112 words
control: 900 of 1000 us, stack 82 of 256 words
talk: 36300 of 100000 us, stack 76 of 256 words
saver: 58900 of 1000000 us, stack TOO SMALL
3520 bytes of stacks, NOT READY
```

- For each task, the line shows the response time and the *deadline*. The response time is calculated as in [Will it meet its deadline?](19-04-will-it-meet-its-deadline.md). LOCK is added for every task except the last one, because nobody less important can hold it up. If the deadline is missed, the line looks like this: `control: LATE, stack 82 of 256 words`.
- A stack needs the used words (WORDS minus LEFT) plus 16. This sum is printed, and behind it WORDS. If it is more than WORDS: `stack TOO SMALL`.
- The last line contains the sum of all WORDS in bytes (4 per word), and `ready` if everything is all right, otherwise `NOT READY`.

The exit status is 0 for `ready`, otherwise 1. NAME has at most 15 characters. PERIOD is from 1 to 1,000,000, WORK and DEADLINE from 1 to PERIOD, WORDS from 1 to 100,000, LEFT from 0 to WORDS, LOCK from 0 to 1,000,000. There are at most 20 tasks. A line that breaks these rules, or one too many: `line N: wrong` on stderr and exit status 2. If LOCK is missing or not in its range: `Usage: ex2 LOCK` on stderr and 2. Without any task: `0 bytes of stacks, ready`.

::: hint
You have both calculations already: exercise 4 of chapter 19-04, and exercise 4 of chapter 19-08.
:::

::: solution
```c file=ex2.c std=gnu17 args="700" input="supervisor 200000 50 200000 112 80\ncontrol 1000 150 1000 256 190\ntalk 100000 30000 100000 256 196\nsaver 1000000 20000 1000000 256 10\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 20, LARGEST = 1000000 };

struct task {
    char name[17];
    long period;
    long work;
    long deadline;
    long words;
    long left;
};

static bool in_range(long n, long least, long most)
{
    return n >= least && n <= most;
}

static bool parse(const char *line, struct task *t)
{
    char rest[2] = "";

    return sscanf(line, "%16s %ld %ld %ld %ld %ld %1s", t->name, &t->period, &t->work,
                  &t->deadline, &t->words, &t->left, rest) == 6
           && strlen(t->name) <= 15 && in_range(t->period, 1, LARGEST)
           && in_range(t->work, 1, t->period) && in_range(t->deadline, 1, t->period)
           && in_range(t->words, 1, 100000) && in_range(t->left, 0, t->words);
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
    long lock = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    int count = 0;
    long bytes = 0;
    bool ready = true;

    if (argc != 2 || end == argv[1] || *end != '\0' || !in_range(lock, 0, LARGEST)) {
        fprintf(stderr, "Usage: ex2 LOCK\n");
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
        const struct task *t = &tasks[i];
        long r = response_of(tasks, i, i < count - 1 ? lock : 0);
        long needed = t->words - t->left + 16;

        if (r < 0) {
            printf("%s: LATE", t->name);
        } else {
            printf("%s: %ld of %ld us", t->name, r, t->deadline);
        }
        if (needed > t->words) {
            printf(", stack TOO SMALL\n");
        } else {
            printf(", stack %ld of %ld words\n", needed, t->words);
        }
        ready = ready && r >= 0 && needed <= t->words;
        bytes += 4 * t->words;
    }
    printf("%ld bytes of stacks, %s\n", bytes, ready ? "ready" : "NOT READY");
    return ready ? 0 : 1;
}
```

```output for=ex2.c stream=stdout
supervisor: 750 of 200000 us, stack 48 of 112 words
control: 900 of 1000 us, stack 82 of 256 words
talk: 36300 of 100000 us, stack 76 of 256 words
saver: 58900 of 1000000 us, stack TOO SMALL
3520 bytes of stacks, NOT READY
```

```output for=ex2.c stream=stdout args="900" input="control 1000 150 1000 256 190\ntalk 100000 30000 100000 256 196\n" exit=1
control: LATE, stack 82 of 256 words
talk: 35400 of 100000 us, stack 76 of 256 words
2048 bytes of stacks, NOT READY
```

```output for=ex2.c stream=stdout args="0" input="control 1000 150 1000 256 190\n" exit=0
control: 150 of 1000 us, stack 82 of 256 words
1024 bytes of stacks, ready
```

```output for=ex2.c stream=stdout args="0" input="" exit=0
0 bytes of stacks, ready
```

```output for=ex2.c args="0" input="control 1000 1500 1000 256 190\n" exit=2
control 1000 1500 1000 256 190
line 1: wrong
```

In the first example, the control still has 100 microseconds left. This is not much. The lock of 700 microseconds is one transfer over the I2C bus. If somebody one day writes 16 bytes at once in place of 8, the control is late, as the second example shows. So such a program belongs into the automatic build, together with the table.
:::
:::

::: tip Make it yours
- **The radio module.** Add a fifth task that "connects" for four seconds from time to time (`vTaskDelay` and `busy`), and sends the temperature. Which priority does it get?
- **Less power.** The control wakes up 1000 times per second. While the burner is off and no button is pressed, 10 times would be enough. What has to change in the measurement of the delay?
- **Put it behind the bootloader.** `chip.ld` begins at 0x4100 then, and the confirmation comes from the supervisor.
- **Lost messages.** Count in `post_send` how many were lost for each box, and show the numbers in `tasks`.
- **Check the rules.** Let `cppcheck --addon=misra` look at `control.c`. Which three violations would you correct, and for which ones would you write a deviation?
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 19.

```quiz
Q: The command line wants to print the temperature. In version 14, how does it get it?
- [ ] It reads `control.thermostat.room` directly. :: Then two tasks would share data without protection.
- [x] It sends a question, and gets a message with a copy. :: Yes. The data belong to the control alone.
- [ ] It takes a mutex, and then reads it. :: This would work, but the control might have to wait for it.
why: Each piece of data has exactly one owner.

Q: `char *p = "hello"; p[0] = 'H';` What happens?
- [x] The behaviour is undefined, often a crash. :: Yes. A string literal must not be changed.
- [ ] The text becomes "Hello". :: Perhaps on some chip, but nobody promises it.
- [ ] The compiler refuses it. :: Without `-Wwrite-strings`, not even a warning comes.
why: Write `const char *p`, and the compiler helps you.

Q: Two tasks have to be in time. A needs 2 of every 10 ms, B 5 of every 12. Which one gets the higher priority?
- [ ] B, because it has more work :: Then A would have to wait for 5 ms each time.
- [x] A, because it has the shorter period :: Yes, rate monotonic.
- [ ] It does not matter, the load is below 100 percent. :: The load alone does not say this.
why: Who can wait the least comes first.

Q: What does `sizeof` give for an array that is a parameter of a function?
- [ ] the size of the array of the caller :: The function does not know it.
- [x] the size of a pointer :: Yes. So the length must be passed as well.
- [ ] an error :: At most a warning.
why: An array becomes the address of its first element when it is passed.

Q: Why does the bus in `chip.c` need a mutex, and not a binary semaphore?
- [ ] A semaphore is slower. :: The difference is tiny.
- [ ] Two tasks may use a semaphore at the same time. :: A binary one lets only one in, too.
- [x] With a mutex, the saver inherits the priority of the control while it has the bus. :: Yes. Otherwise, the command line could hold up both.
why: This was the mistake on the Pathfinder.

Q: A supervisor task feeds the watchdog every 200 ms, whatever the others are doing. What is this worth?
- [ ] It is ideal, because it is so regular. :: It only proves that the supervisor is alive.
- [x] Little: the control may hang, and nobody notices. :: Yes. It may feed only if all have reported.
- [ ] It is forbidden by FreeRTOS. :: FreeRTOS knows nothing about the watchdog.
why: Feeding must mean "everything important works".

Q: What prints `printf("%d\n", 7 / 2 * 2);`?
- [ ] 7 :: This would be right with numbers with a fraction.
- [x] 6 :: Yes. 7 / 2 is 3, and 3 × 2 is 6.
- [ ] 8 :: Nothing is rounded up here.
why: Division of whole numbers cuts off.

Q: A new firmware has a right signature, but the device refuses it. What is the most sensible reason?
- [x] Its version is smaller than the smallest allowed one. :: Yes. This prevents going back to a version with a known hole.
- [ ] The CRC was not signed. :: The signature covers the whole content anyway.
- [ ] The device does not know the private key. :: It must not know it.
why: A signature never expires, so one needs an additional limit.

Q: In a handler with priority 32, `xQueueSendFromISR` is called, and `configMAX_SYSCALL_INTERRUPT_PRIORITY` is 64. What happens?
- [ ] It works, because the function ends with `FromISR`. :: The name is not enough.
- [ ] The compiler reports it. :: It does not know the priorities.
- [x] With `configASSERT`, there is a message. Without it, the lists of the kernel are damaged some day. :: Yes. FreeRTOS cannot lock this interrupt.
why: 0 to 63 are more important than the kernel, and must leave it alone.

Q: `realloc` returns `NULL`. What about the old block?
- [ ] It has been freed. :: Only if `realloc` is successful.
- [x] It is still there, and still belongs to you. :: Yes. So never write `p = realloc(p, n)`.
- [ ] It has been made smaller. :: Nothing at all has happened to it.
why: First store the result in a second pointer.

Q: The high water mark of a task shows 30 words. What does this mean for its stack?
- [ ] It can be made smaller by 30 words. :: Then nothing would be left at all.
- [ ] It must be made larger by 30 words. :: This cannot be concluded from it.
- [x] It is large enough for now: 16 of them may be needed for a change of tasks, and the other 14 are the reserve. :: Yes, if all ways, also the errors, have been tried.
why: The mark shows the worst moment so far, not the worst possible one.

Q: Which mistake can a debugger with a watchpoint find best?
- [x] A variable changes, and nobody knows who does it. :: Yes. The hardware stops at the guilty instruction.
- [ ] A task is sometimes 2 ms late. :: Stopping changes the time.
- [ ] A byte does not reach the other chip. :: This needs a logic analyser.
why: Choose the tool by the question.
```

## Summary [Core]

::: summary
- Divide a program by deadlines and by "may it wait?", not by functions.
- Each piece of data has one owner. The others ask with messages.
- The important part never waits for a less important one, not even for a full box.
- If the parts do not know whether they are tasks, they can be tested on the PC.
- The supervisor feeds the watchdog only if every task has reported.
- An RTOS costs flash, RAM and care. Take it if something has to wait, and something else must not.

| Building block | Where it is in the solution |
|---|---|
| border between the parts | `post.h` |
| two versions behind it | `post-pc.c`, `post-rtos.c` |
| a part that never waits | `control.c` |
| gatekeeper of the serial port | `talk.c` |
| priorities and stacks | `plan` in `main.c` |
| honest feeding | `run_supervisor` in `main.c` |
| mutex with inheritance | `bus` in `chip.c` |
:::

With this, you have covered the whole way from the first `printf` to a device with several tasks. What is still missing is not a new part of the language, but the craft: how one handles errors, writes code that others like to read, protects it against attackers, and measures before making it faster. This is Part 20.
