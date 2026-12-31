# Part 18 wrap-up

Your thermostat says "heating on", and a lamp on the board lights up. Now connect a real gas burner to this wire, and think through a night in January:

- The valve opens, but the spark comes too late. For ten seconds, gas flows into the boiler. Then the spark comes.
- At three o'clock, the wind blows the flame out. The valve is still open, because the room is still cold.
- The program hangs, just while the valve is open.

With a lamp, all of this is harmless. With gas, each of these three is a disaster. A single `bool` with the name `heating` is not enough for this device. It needs an order of steps, a limit for each one, and somebody who notices when something goes wrong.

You have all of these building blocks now. In this chapter, you put them together.

::: goals
- Turn a switch into a state machine that is safe in every situation
- Prove this with a test that tries out *all* combinations
- Build in the nets: watchdog, notes about crashes, safe mode
- Change the format of stored data without losing the old ones
- Find out which chapters deserve a second look
:::

(A real gas burner has a separate, certified control unit for exactly this job. Please never connect a circuit of your own to gas. As an example for safe programs, it is ideal.)

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| say who interrupts whom, with priorities 64 and 128? | [The interrupt controller](18-01-the-interrupt-controller.md) |
| calculate the worst latency of an interrupt? | [Fast and safe handlers](18-02-fast-and-safe-handlers.md) |
| explain why `volatile` does not make `n++` safe? | [Sharing data with interrupts](18-03-sharing-data-with-interrupts.md) |
| choose between clean and invalidate? | [Barriers, DMA and cache](18-04-barriers-dma-and-cache.md) |
| write a main loop in which nobody waits? | [Polling, interrupts or DMA?](18-05-polling-interrupts-or-dma.md) |
| describe a device by a table of states and events? | [State machines](18-06-state-machines.md) |
| run the same driver with a real and a fake bus? | [Driver layers](18-07-driver-layers.md) |
| say how unprivileged code asks for something? | [Privilege and two stacks](18-08-privilege-and-two-stacks.md) |
| find out how much stack was never used? | [Memory without malloc](18-09-memory-without-malloc.md) |
| multiply two numbers in Q16.16? | [Fixed point](18-10-fixed-point.md) |
| name the six things that describe a CRC? | [CRC](18-11-crc.md) |
| say where a watchdog must be fed? | [Staying alive](18-12-staying-alive.md) |
| get from `pc` to a line in the source? | [Decoding a HardFault](18-13-decoding-a-hardfault.md) |
| forbid access through `NULL`? | [MPU and RISC-V](18-14-mpu-and-risc-v.md) |

## Project: thermostat, version 13 [Core]

```c file=print.h hidden
#ifndef PRINT_H
#define PRINT_H

/* A small printf for the board. Knows only:
   %d int   %u unsigned int   %s text   %c character   %% percent sign
   %T int in tenths: 215 becomes 21.5   %x uint32_t in hexadecimal */
void print(const char *format, ...);

#endif
```

```c file=print.c hidden std=gnu17 part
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

```c file=button.c hidden std=gnu17 part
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

```c file=device.c hidden std=gnu17 part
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

```c file=history.c hidden std=gnu17 part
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

```c file=ring.c hidden std=gnu17 part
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

```c file=i2c.c hidden std=gnu17 part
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

```c file=chip-wires.c hidden std=gnu17 part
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

```c file=crc16.c hidden std=gnu17 part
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

```c file=startup.c hidden std=gnu17 part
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
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 32K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 8K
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
    ASSERT(stack_top - noinit_end >= 2K, "less than 2 KB left for the stack")
}
```

This is the finished device in the emulator. A few extra commands have been built in only for this experiment. `hang` runs into an endless loop, and `crash` writes to an address at which there is nothing:

```console needs="qemu-system-arm" setup="devices='-drive if=none,id=memory,file=eeprom.bin,format=raw -device tmp105,address=0x48,id=thermometer -device at24c-eeprom,address=0x50,rom-size=512,address-size=1,drive=memory'; build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles --specs=nano.specs -T chip.ld startup.c chip.c chip-wires.c i2c.c ex1.c heater.c crc16.c app.c print.c keeper.c button.c device.c history.c ring.c $@; }; board() { timeout 15 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -DMINUTE_MS=60000 -DEXPERIMENT -o nets.elf; head -c 512 /dev/zero | tr '\\0' '\\377' > eeprom.bin"
$ (sleep 0.5; printf 'hang\r'; sleep 2.5; printf 'crash\r'; sleep 0.7; printf 'crash\r'; sleep 0.7; printf 'status\r'; sleep 0.3; printf '\004') | board $devices -kernel nets.elf | tr -d '\r'
THERMOSTAT 13
hang
THERMOSTAT 13
restarted by the watchdog
crash
THERMOSTAT 13
restarted after a crash at 00000858
crash
THERMOSTAT 13
restarted after a crash at 00000858
SAFE MODE: 3 restarts in a row, no heating
status
room 0.0, target 20.0, mode auto, heater off
```

Three times, the device got out of a hopeless situation by itself, and said why. After the third time, it no longer trusts itself, and leaves the burner off. (The room has 0 degrees, because the simulated thermometer shows this at first.)

### What is new

| Version 12 | Version 13 | From chapter |
|---|---|---|
| heating on or off | a burner with six states | 18-06 |
| `board_heating(bool)` | fan, valve, spark and a flame sensor | 18-07 |
| the program must not hang | the watchdog restarts it | 18-12 |
| a crash ends everything | note it, restart, report it | 18-13 |
| restarts for ever, if need be | safe mode after three in a row | 18-12 |
| check number of our own | CRC-16, and old entries remain readable | 18-11 |
| all interrupts equally important | receiving comes before the tick | 18-01 |

The control itself does not change: `device.c` still decides *whether* there should be heat. The new part decides *how* this happens.

### The burner

It has a fan, a valve for the gas, a spark, and a sensor that sees a flame. These are its six states:

| State | Fan | Valve | Spark | How long at most |
|---|---|---|---|---|
| off | - | - | - | for ever |
| purging | on | - | - | 5 s: blows old gas out |
| ignition | on | **open** | on | 4 s: the flame must be there by then |
| burning | on | **open** | - | for ever |
| cooling down | on | - | - | 20 s |
| locked | - | - | - | until a person has looked at it |

```flow alt="Off, heat wanted, purging, 5 seconds, ignition. Is there a flame? If yes: burning, no more heat wanted, cooling down, 20 seconds, back to off. If no: was it the third attempt? If yes: locked. If no: back to purging."
Off -heat wanted-> Purging -5 s-> Ignition -> Flame within 4 s? -yes-> Burning, until no more heat is wanted -> Cooling down for 20 s -> Off
Flame within 4 s? -no-> Third attempt? -yes-> Locked [bad]
Third attempt? -no-> Purging
```

The picture shows the normal way. These are the complete rules, in the order in which they count. If none of them fits, the state stays as it is:

| In state | If | Then |
|---|---|---|
| off | flame | locked: a flame without gas, so the sensor is broken |
| | heat wanted | purging |
| purging | flame | locked |
| | no more heat wanted | off |
| | time over | ignition |
| ignition | no more heat wanted | cooling down |
| | flame | burning |
| | time over | purging, or locked after the third attempt |
| burning | no more heat wanted | cooling down |
| | no flame | purging, or locked after the third attempt |
| cooling down | time over | off |
| locked | the command `unlock` | off |

An attempt is each entry into "ignition". Entering "off" or "cooling down" sets the count back to 0. "Burning" does not: if the flame goes out three times in the same heating period, something is wrong, too.

::: project 1 A burner that is safe
Write version 13 in the folder `my-work/18-99/`, with the three folders `ex1/`, `chip/` and `test/`, as before. Begin with your version 12, or with `code/17-99-wrap-up/`.

1. **`heater.h`, `heater.c`:** the state machine. The heart is a function without any memory: `enum heater_state heater_next(enum heater_state state, struct heater_input in)`. The input consists of four `bool`: heat wanted, flame, time over, last attempt. Around it, there is this (a `struct heater` contains the state, since when, the attempts, and a time limit for each state):

   - `struct heater_output heater_output(enum heater_state state)`: what fan, valve and spark do in this state
   - `const char *heater_name(enum heater_state state)`
   - `bool heater_update(struct heater *h, uint32_t now, bool wanted, bool flame)`: called in each round. It builds the input, and returns `true` if the state has changed.
   - `void heater_unlock(struct heater *h, uint32_t now)`: from "locked" to "off". This is not an input of `heater_next`, because no signal of the device may unlock it.
2. **`test-heater.c`:** go through all 6 x 16 combinations, and check these rules for each one. They are the reason for the whole exercise:
   - No heat wanted: the valve is closed afterwards.
   - "Ignition" is reached only from "purging", and only when its time is over.
   - Without a flame, the valve is open only if the *next* state is ignition.
   - Out of "locked", no input leads anywhere.
   - The valve is never open without the fan.
3. **`board.h`:** in place of `board_heating`, there are `void board_burner(bool fan, bool valve, bool spark)` and `bool board_flame(void)`. `board_start` returns a `struct board_past`: the cause of the start (`CAUSE_POWER`, `CAUSE_COMMAND`, `CAUSE_WATCHDOG` or `CAUSE_CRASH`), how many restarts in a row there were, and `pc` after a crash. `app_start` gets it as its second parameter. `board_running_well` deletes the count. `board_feed` feeds the watchdog.
4. **`app.c`:** the heater is asked once per millisecond. "Heat wanted" is `heating` from the `struct thermostat`. Print each change of the state: `heater purging`. The names are `off`, `purging`, `ignition`, `burning`, `cooling down` and `LOCKED`. In `status`, the heater replaces `heating on`. New command: `unlock`. If it is not locked: `not locked`. All times of the burner become shorter together with the minute: a second is `MINUTE_MS / 60`.
5. **The nets:** feed the watchdog at the end of `app_round`, but only if `one_minute` (the control) has run within the last two simulated minutes. After a restart, print the cause. After three restarts in a row by watchdog or crash: `SAFE MODE: 3 restarts in a row, no heating`. If the device has been running for two simulated minutes since its start, the count is deleted. (The device remains in safe mode until it is restarted. Somebody should look at it first.)
6. **`keeper.c`:** the check number is now the CRC-16 from [CRC](18-11-crc.md), and the version of the format is 2. Entries with version 1 must still be readable, with their old check number. Nobody should lose their settings because of an update.
7. **`sim.c`:** two new lines, `=noflame` and `=flame`: from now on, the burner does not ignite any more, or it does again. The flame appears 20 milliseconds after gas and spark. When the valve closes, it goes out. With `=noflame`, it also goes out at once.
8. **`chip.c`:** watchdog with one second, the handlers `nmi` and `fault`, the note in `.noinit` (so this section comes back into `chip.ld`), and priorities: 64 for receiving, 128 for the tick. Our board has no burner. Let two lamps stand for the valve and the fan, and play the flame: 5 milliseconds after opening the valve.

Begin with 1 to 7 on the PC, and try it out with `python3 tools/try.py 18-99 1`. With these lines as input,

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
```

it should print this:

```c file=ex1.c std=gnu17 hidden with="heater.c crc16.c app.c print.c keeper.c button.c device.c history.c ring.c sim.c" input="status\n+2\nstatus\n=noflame\n+1\nstatus\nunlock\n=flame\n+1\n=23.1\n+1\nstatus\nmode frost\nrestart\nstatus\nunlock\n"
#include "app.h"
#include "board.h"

static struct app app;

int main(void)
{
    app_start(&app, board_start());
    while (board_is_on()) {
        if (!app_round(&app)) {
            board_sleep();
        }
    }
    return 0;
}
```

```output for=ex1.c stream=stdout
THERMOSTAT 13
room 18.0, target 20.0, mode auto, heater off
minute 1: heating on at 18.0
heater purging
heater ignition
heater burning
room 18.0, target 20.0, mode auto, heater burning
heater purging
heater ignition
heater purging
heater ignition
heater LOCKED
room 18.0, target 20.0, mode auto, heater LOCKED
heater off
heater purging
heater ignition
heater burning
minute 5: heating off at 23.1
room 23.1, target 20.0, mode auto, heater burning
ok
saved
THERMOSTAT 13
Settings: target 20.0, mode frost
room 23.1, target 20.0, mode frost, heater off
not locked
```

(Look at the last `status` before the restart: the heating has just been switched off, but the heater is still burning. It gets its turn only in the next millisecond.)

::: hint
Step 1: write `heater_next` as a `switch`, with one `case` for each row of the table. Do not think of time in it. `time_over` and `last_attempt` come from `heater_update`.
:::

::: hint
Step 1: only *one* function may write `state`. In it, set `since`, and count the attempts: one more when entering ignition, 0 when entering "off" or "cooling down".
:::

::: hint
Step 5: On the PC, the cause is always "switched on" or "by command".
:::

::: hint
Step 6: which check number belongs to an entry is written in the entry itself: byte 5 (counted from 0) contains the version of the format.
:::

::: solution
### The state machine

```c file=heater.h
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

```c file=heater.c std=gnu17 part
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

And the test. It knows nothing about the *way* in which the burner works. It only knows what must never happen:

```c file=test-heater.c std=gnu17 with="heater.c"
#include <assert.h>
#include <stdio.h>
#include "heater.h"

/* All 6 x 16 combinations of state and input. */
static void test_all_transitions(void)
{
    for (enum heater_state s = HEATER_OFF; s < HEATER_STATES; s++) {
        for (unsigned int bits = 0; bits < 16; bits++) {
            struct heater_input in = {
                .wanted = bits & 1u, .flame = bits & 2u,
                .time_over = bits & 4u, .last_attempt = bits & 8u
            };
            enum heater_state next = heater_next(s, in);
            struct heater_output out = heater_output(next);

            assert(next < HEATER_STATES);
            /* 1. No heat wanted: no gas. */
            assert(in.wanted || !out.valve);
            /* 2. Gas and spark only after purging. */
            assert(next != HEATER_IGNITION || s == HEATER_IGNITION
                   || (s == HEATER_PURGE && in.time_over));
            /* 3. Without a flame, gas flows only during an ignition. */
            assert(in.flame || !out.valve || next == HEATER_IGNITION);
            /* 4. A flame that should not be there locks. */
            assert(!in.flame || (s != HEATER_OFF && s != HEATER_PURGE)
                   || next == HEATER_LOCKED);
            /* 5. Only a person unlocks. */
            assert(s != HEATER_LOCKED || next == HEATER_LOCKED);
            /* 6. Gas never without the fan. */
            assert(!out.valve || out.fan);
        }
    }
}

static struct heater new_heater(void)
{
    return (struct heater){
        .limits = {[HEATER_PURGE] = 50, [HEATER_IGNITION] = 40, [HEATER_COOLDOWN] = 200}
    };
}

/* How long does gas flow if it never ignites? */
static void test_no_flame(void)
{
    struct heater h = new_heater();
    int gas = 0;

    for (uint32_t now = 0; now < 10000; now++) {
        heater_update(&h, now, true, false);
        gas += heater_output(h.state).valve;
    }
    assert(h.state == HEATER_LOCKED);
    assert(gas == 3 * 40);
    heater_unlock(&h, 10000);
    assert(h.state == HEATER_OFF && h.attempts == 0);
}

static void test_normal_day(void)
{
    struct heater h = new_heater();
    uint32_t now = 0u - 60;                     /* overflows during purging */

    assert(heater_update(&h, now, true, false) && h.state == HEATER_PURGE);
    assert(!heater_update(&h, now + 49, true, false));
    assert(heater_update(&h, now + 50, true, false) && h.state == HEATER_IGNITION);
    assert(heater_update(&h, now + 60, true, true) && h.state == HEATER_BURNING);
    assert(!heater_update(&h, now + 100000, true, true));       /* no limit here */
    assert(heater_update(&h, now + 100001, false, true) && h.state == HEATER_COOLDOWN);
    assert(!heater_update(&h, now + 100002, true, false));      /* first cool down */
    assert(heater_update(&h, now + 100201, true, false) && h.state == HEATER_OFF);
}

int main(void)
{
    test_all_transitions();
    test_no_flame();
    test_normal_day();
    printf("the burner is safe\n");
    return 0;
}
```

```output for=test-heater.c
the burner is safe
```

`test_all_transitions` is a proof, and not a sample: there are no other inputs than these 96. If somebody changes a row in `heater_next` in three years, and forgets something, one of the six rules reports it. `test_no_flame` calculates the largest amount of gas that can flow without a flame: three times four seconds. Somebody has to say whether this is acceptable, and now the number is there.

### The border

```c file=board.h
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* What the program wants from the device. chip.c is for the Cortex-M3, and
   sim.c for the PC. */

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
bool board_is_on(void);                 /* false: the experiment is over */

uint32_t board_ms(void);                /* since the start; overflows */
void board_sleep(void);                 /* until something could have happened */

bool board_read(char *c);               /* never waits. false: nothing there */
void board_write(char c);

/* The burner. */
void board_burner(bool fan, bool valve, bool spark);
bool board_flame(void);

bool board_button(enum board_button which);     /* the raw level, may bounce */

/* In tenths of a degree. false: the thermometer does not answer. */
bool board_temperature(int *tenths);

/* Survives without power. Writing: at most to the end of one page of 8. */
bool board_memory_read(unsigned int place, void *data, size_t size);
bool board_memory_write(unsigned int place, const void *data, size_t size);

/* At least once per second, but only if everything is all right. */
void board_feed(void);

/* It has been running well for a while: forget the restarts in a row. */
void board_running_well(void);

/* Starts the device anew. On the chip, it does not return. */
void board_restart(void);

#endif
```

### The heart

```c file=app.h
#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>
#include "board.h"
#include "button.h"
#include "device.h"
#include "heater.h"

enum { APP_LINE = 40 };

/* Everything that the program remembers. */
struct app {
    struct thermostat thermostat;
    struct heater heater;
    bool safe_mode;                     /* too many restarts: no heating */
    bool forgotten;                     /* the past does not count any more */
    uint32_t started;
    bool sensor_ok;                     /* the thermometer has answered last time */
    struct button warmer;
    struct button colder;
    uint32_t last_ms;                   /* up to here, the buttons were looked at */
    uint32_t last_minute;               /* when the last minute began, in ms */
    uint32_t last_change;               /* of the settings */
    bool unsaved;
    char line[APP_LINE + 1];
    int length;
    bool too_long;
};

void app_start(struct app *a, struct board_past past);

/* One round of the main loop. Never waits. false: there was nothing to do. */
bool app_round(struct app *a);

#endif
```

```c file=app.c std=gnu17 part
#include <string.h>
#include "app.h"
#include "board.h"
#include "heater.h"
#include "keeper.h"
#include "print.h"

enum { ENTER = 13, NEW_LINE = 10, BACKSPACE = 8, DELETE = 127, RECENT = 5 };
enum { BUTTON_STEP = 5, QUIET_MS = 5000, TOO_MANY = 3 };

/* All times of the burner become shorter together with the minute. */
#define SECONDS(n) ((uint32_t)(n) * MINUTE_MS / 60)

struct command {
    const char *name;
    void (*run)(struct app *a, const char *rest);
};

/* The settings are different now. They are saved when it has been quiet. */
static void changed(struct app *a)
{
    a->unsaved = true;
    a->last_change = board_ms();
}

static void save(struct app *a)
{
    if (a->unsaved) {
        a->unsaved = false;
        print(keeper_save(&a->thermostat.settings) ? "saved\n" : "not saved: no memory\n");
    }
}

static void status(struct app *a, const char *rest)
{
    const struct thermostat *t = &a->thermostat;

    (void)rest;
    if (a->sensor_ok) {
        print("room %T", t->room);
    } else {
        print("room unknown");
    }
    print(", target %T, mode %s, heater %s\n", t->settings.target,
          mode_name(t->settings.mode), heater_name(a->heater.state));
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

static void target(struct app *a, const char *rest)
{
    int tenths = parse_tenths(rest);

    if (tenths == -1 || !settings_set_target(&a->thermostat.settings, tenths / 10.0)) {
        print("not possible\n");
        return;
    }
    changed(a);
    print("ok\n");
}

static void mode(struct app *a, const char *rest)
{
    for (int m = 0; m < MODE_COUNT; m++) {
        if (strcmp(rest, mode_name((enum mode)m)) == 0) {
            a->thermostat.settings.mode = (enum mode)m;
            changed(a);
            print("ok\n");
            return;
        }
    }
    print("not possible\n");
}

static void recent(struct app *a, const char *rest)
{
    const struct history *h = &a->thermostat.history;
    int count = history_count(h);

    (void)rest;
    if (count == 0) {
        print("no readings yet\n");
        return;
    }
    for (int i = count > RECENT ? count - RECENT : 0; i < count; i++) {
        print("%T ", history_get(h, i));
    }

    struct summary s = history_summary(h);

    print("(%d readings, average %T)\n", count, s.average);
}

static void restart(struct app *a, const char *rest)
{
    (void)rest;
    save(a);
    board_restart();
    app_start(a, (struct board_past){.cause = CAUSE_COMMAND});   /* only the PC gets here */
}

static void show_heater(struct app *a)
{
    struct heater_output out = heater_output(a->heater.state);

    board_burner(out.fan, out.valve, out.spark);
    print("heater %s\n", heater_name(a->heater.state));
}

static void unlock(struct app *a, const char *rest)
{
    (void)rest;
    if (a->heater.state != HEATER_LOCKED) {
        print("not locked\n");
        return;
    }
    heater_unlock(&a->heater, board_ms());
    show_heater(a);
}

#ifdef EXPERIMENT
/* Only for trying out the safety nets. Never in a real device. */
static void hang(struct app *a, const char *rest)
{
    (void)a;
    (void)rest;
    for (;;) {
        /* the watchdog should help us */
    }
}

static void crash(struct app *a, const char *rest)
{
    (void)a;
    (void)rest;
    *(volatile uint32_t *)0x60000000 = 1;       /* there is nothing */
}
#endif

static const struct command commands[] = {
    {"status", status}, {"target", target}, {"mode", mode},
    {"recent", recent}, {"restart", restart}, {"unlock", unlock},
#ifdef EXPERIMENT
    {"hang", hang}, {"crash", crash},
#endif
};

static void execute(struct app *a)
{
    char *rest = a->line;

    if (a->line[0] == '\0') {
        return;
    }
    while (*rest != '\0' && *rest != ' ') {
        rest++;
    }
    if (*rest == ' ') {
        *rest = '\0';
        rest++;
    }
    for (size_t i = 0; i < sizeof commands / sizeof commands[0]; i++) {
        if (strcmp(a->line, commands[i].name) == 0) {
            commands[i].run(a, rest);
            return;
        }
    }
    print("status, target N, mode auto|frost|off, recent, restart, unlock\n");
}

static void take(struct app *a, char c)
{
    if (c == ENTER || c == NEW_LINE) {
        a->line[a->length] = '\0';
        a->length = 0;
        if (a->too_long) {
            a->too_long = false;
            print("too long\n");
        } else {
            execute(a);
        }
    } else if (c == BACKSPACE || c == DELETE) {
        if (a->length > 0) {
            a->length--;
        }
    } else if (c < ' ') {
        return;
    } else if (a->length == APP_LINE) {
        a->too_long = true;
    } else {
        a->line[a->length] = c;
        a->length++;
    }
}

/* Shows what has happened. The heater looks at t->heating by itself. */
static void handle_events(struct app *a)
{
    struct event e;

    while (thermostat_next_event(&a->thermostat, &e)) {
        if (e.kind == EVENT_READING) {
            continue;
        }
        print("minute %d: heating %s at %T\n", e.minute,
              e.kind == EVENT_HEATING_ON ? "on" : "off", e.room);
    }
}

static void one_minute(struct app *a)
{
    int room = 0;
    bool ok = board_temperature(&room);

    if (ok != a->sensor_ok) {
        print(ok ? "thermometer found\n" : "no thermometer: heating off\n");
    }
    a->sensor_ok = ok;
    if (ok) {
        thermostat_step(&a->thermostat, room);
        handle_events(a);
    } else {
        a->thermostat.heating = false;          /* never heat blindly */
    }
}

static void press(struct app *a, int step)
{
    struct settings *s = &a->thermostat.settings;

    if (settings_set_target(s, (s->target + step) / 10.0)) {
        changed(a);
    }
    print("target %T\n", s->target);
}

static void one_millisecond(struct app *a)
{
    bool wanted = a->thermostat.heating && !a->safe_mode;

    if (heater_update(&a->heater, board_ms(), wanted, board_flame())) {
        show_heater(a);
    }
    if (button_update(&a->warmer, board_button(BUTTON_WARMER)) == BUTTON_PRESSED) {
        press(a, BUTTON_STEP);
    }
    if (button_update(&a->colder, board_button(BUTTON_COLDER)) == BUTTON_PRESSED) {
        press(a, -BUTTON_STEP);
    }
    if (a->unsaved && board_ms() - a->last_change >= QUIET_MS) {
        save(a);
    }
}

/* Has every important job done its work lately? The minute comes late if the
   main loop is blocked or the control does not get its turn. */
static bool healthy(const struct app *a, uint32_t now)
{
    return now - a->last_minute < 2 * MINUTE_MS;
}

static void tell_past(struct app *a, struct board_past past)
{
    if (past.cause == CAUSE_WATCHDOG) {
        print("restarted by the watchdog\n");
    } else if (past.cause == CAUSE_CRASH) {
        print("restarted after a crash at %x\n", past.pc);
    }
    a->safe_mode = past.in_a_row >= TOO_MANY;
    if (a->safe_mode) {
        print("SAFE MODE: %u restarts in a row, no heating\n", past.in_a_row);
    }
}

void app_start(struct app *a, struct board_past past)
{
    uint32_t now = board_ms();
    struct settings *s = &a->thermostat.settings;

    *a = (struct app){
        .thermostat = {.settings = {.target = START_TARGET, .mode = MODE_AUTO}},
        .heater = {
            .since = now,
            .limits = {
                [HEATER_PURGE] = SECONDS(5),
                [HEATER_IGNITION] = SECONDS(4),
                [HEATER_COOLDOWN] = SECONDS(20)
            }
        },
        .started = now,
        .last_ms = now,
        .last_minute = now
    };
    board_burner(false, false, false);
    print("THERMOSTAT 13\n");
    tell_past(a, past);
    if (keeper_load(s)) {
        print("Settings: target %T, mode %s\n", s->target, mode_name(s->mode));
    }
    a->sensor_ok = board_temperature(&a->thermostat.room);
    if (!a->sensor_ok) {
        print("no thermometer: heating off\n");
    }
}

bool app_round(struct app *a)
{
    uint32_t now = board_ms();
    bool busy = false;
    char c = 0;

    if (now != a->last_ms) {
        a->last_ms = now;
        one_millisecond(a);
        busy = true;
    }
    if (now - a->last_minute >= MINUTE_MS) {
        a->last_minute += MINUTE_MS;
        one_minute(a);
        busy = true;
    }
    if (board_read(&c)) {
        take(a, c);
        busy = true;
    }
    if (healthy(a, now)) {
        board_feed();
    }
    if (!a->forgotten && now - a->started >= 2 * MINUTE_MS) {
        a->forgotten = true;
        board_running_well();
    }
    return busy;
}
```

What to notice:

- **Two parts with different tasks.** `one_minute` decides whether heat is wanted. `one_millisecond` lets the burner do it. Between them, there is only a single `bool`.
- **All roads lead to a closed valve.** Thermometer missing, mode "off", safe mode: each of them only makes `wanted` false. The state machine then knows by itself how to stop properly, with the fan running on.
- **`healthy` asks for the result.** The main loop could be running nicely, while the control never gets its turn, for example because of a mistake in the calculation with `last_minute`. Then nobody would switch off the burner any more. So there is no food in this case.

### The memory, with two formats

```c file=keeper.c std=gnu17 part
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

Only `check_of` and one condition have changed. Reading understands both versions, and writing only the new one. After 32 saves, the last old entry has disappeared by itself. This is the usual way when a format changes in the field: **first learn to read the new one, never forget the old one.**

### The boards

```c file=sim.c std=gnu17 part
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"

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
    memset(memory, 0xFF, sizeof memory);
    return (struct board_past){.cause = CAUSE_POWER};
}

bool board_is_on(void)
{
    return !ended;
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

void board_sleep(void)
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

bool board_read(char *c)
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

void board_feed(void)
{
}

void board_running_well(void)
{
}

void board_restart(void)
{
}
```

```c file=chip.c std=gnu17 part
#include "board.h"
#include "i2c.h"
#include "ring.h"

#define UART_DATA       (*(volatile uint32_t *)0x40004000)
#define UART_STATE      (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL    (*(volatile uint32_t *)0x40004008)
#define UART_INTERRUPT  (*(volatile uint32_t *)0x4000400C)
#define UART_DIVIDER    (*(volatile uint32_t *)0x40004010)
#define LEDS            (*(volatile uint32_t *)0x40028000)
#define BUTTONS         (*(volatile uint32_t *)0x40028008)
#define SYSTICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD    (*(volatile uint32_t *)0xE000E014)
#define SYSTICK_VALUE   (*(volatile uint32_t *)0xE000E018)
#define NVIC_ISER       (*(volatile uint32_t *)0xE000E100)
#define NVIC_PRIORITIES ((volatile uint8_t *)0xE000E400)
#define TICK_PRIORITY   (*(volatile uint8_t *)0xE000ED23)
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
enum { INPUT = 64 };
enum { THERMOMETER = 0x48, MEMORY = 0x50 };             /* I2C addresses */

_Static_assert(RING_SIZE_OK(INPUT), "INPUT must be a power of two");

/* Shared with the interrupt. */
static volatile uint32_t ms;
static volatile char input[INPUT];
static struct ring input_ring;          /* only with interrupts locked */

static bool on = true;

/* Survives a restart, but not a power failure. */
static struct note {
    uint32_t valid;
    struct board_past past;
} note __attribute__((section(".noinit")));

enum { NOTE_VALID = 0x7E57ED13 };

static uint32_t lock(void)
{
    uint32_t before = 0;

    __asm__ volatile ("mrs %0, primask\n\tcpsid i" : "=r" (before) : : "memory");
    return before;
}

static void unlock(uint32_t before)
{
    __asm__ volatile ("msr primask, %0" : : "r" (before) : "memory");
}

/* 1000 times per second. */
void systick(void);
void systick(void)
{
    ms++;
}

void uart0_receive(void);
void uart0_receive(void)
{
    unsigned int place = 0;
    char c = 0;

    UART_INTERRUPT = RECEIVED;          /* first delete the flag */
    c = (char)UART_DATA;
    if (ring_put(&input_ring, INPUT, &place)) {
        input[place] = c;
    }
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

/* There is only one stack here, so the frame is always at msp. */
__attribute__((naked)) void fault(void);
__attribute__((naked)) void fault(void)
{
    __asm__ volatile ("mrs r0, msp\n\tb crashed");
}

struct board_past board_start(void)
{
    if (note.valid != NOTE_VALID) {     /* the power was off */
        note = (struct note){.valid = NOTE_VALID, .past = {.cause = CAUSE_POWER}};
    }
    UART_DIVIDER = CLOCK / BAUD;
    UART_CONTROL = BOTH_ON | RECEIVE_INTERRUPT;
    NVIC_PRIORITIES[0] = 64;            /* a character is lost after 87 us ... */
    TICK_PRIORITY = 128;                /* ... a tick only after 1 ms */
    NVIC_ISER = 1u << 0;                /* UART 0, receiving */
    SYSTICK_LOAD = CLOCK / 1000 - 1;
    SYSTICK_VALUE = 0;
    SYSTICK_CONTROL = 7;                /* on, interrupt, clock of the core */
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

bool board_is_on(void)
{
    return on;
}

uint32_t board_ms(void)
{
    return ms;
}

void board_sleep(void)
{
    __asm__ volatile ("wfi");           /* at the latest, the next tick wakes us */
}

/* A terminal does not show what is typed. The device has to send it back. */
static void echo(char c)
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

bool board_read(char *c)
{
    unsigned int place = 0;
    uint32_t before = lock();
    bool any = ring_take(&input_ring, INPUT, &place);

    if (any) {
        *c = input[place];
    }
    unlock(before);
    if (any && *c == END) {             /* Ctrl+D: only for our experiments */
        on = false;
        return false;
    }
    if (any) {
        echo(*c);
    }
    return any;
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
        gas_since = ms;
    }
    LEDS = (valve ? LED_VALVE : 0u) | (fan ? LED_FAN : 0u);
}

/* Played: it burns a moment after the valve was opened. */
bool board_flame(void)
{
    return (LEDS & LED_VALVE) && ms - gas_since >= FLAME_MS;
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

    if (!i2c_write_read(THERMOMETER, &number, 1, raw, sizeof raw)) {
        return false;
    }
    value = (int16_t)(raw[0] << 8 | raw[1]) / 16;
    *tenths = value * 10 / 16;
    return true;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    const uint8_t from = (uint8_t)place;

    return i2c_write_read(MEMORY, &from, 1, data, size);
}

/* Up to 5 ms after a write, the EEPROM is busy, and does not answer. */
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
    while (!i2c_write(MEMORY, 0, 0)) {
        if (ms - start > 10) {
            return false;
        }
    }
    return true;
}

void board_restart(void)
{
    restart(CAUSE_COMMAND, 0);
}
```

Three things in `chip.c` deserve a second look:

- **`nmi` does not wait for the second time-out.** It writes the note, and restarts at once. If even this did not work any more, the reset of the watchdog would come one second later. Two nets, one below the other.
- **`fault` contains only two instructions,** because there is only one stack here. With tasks, it would have to look which one was used, as in [Decoding a HardFault](18-13-decoding-a-hardfault.md).
- **What happens to the valve in a restart?** All pins become inputs. On a real board, a resistor must pull the control line of the valve to "closed". No line of this program can do that.

In `chip.ld`, there is the section `.noinit` again. In `print.c`, `%x` is new. `startup.c` has not changed: `nmi` and `fault` were weak names there from the beginning. (All files are in `code/18-99-wrap-up/`.)

### The tests

```c file=test-app.c std=gnu17 with="heater.c crc16.c app.c print.c keeper.c button.c device.c history.c ring.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "board.h"
#include "keeper.h"

/* A board that consists only of variables. */
static char out[4000];
static size_t out_length;
static const char *in = "";
static uint32_t now;
static bool gas;
static uint32_t gas_since;
static bool flame_ok = true;
static int fed;
static bool forgotten;
static bool down[2];
static int room = 180;
static bool thermometer_ok = true;

static unsigned char memory[MEMORY_SIZE];
static bool memory_ok = true;
static size_t fails_after = MEMORY_PAGE;        /* so many bytes still arrive */
static int writes;

uint32_t board_ms(void)
{
    return now;
}

bool board_read(char *c)
{
    if (*in == '\0') {
        return false;
    }
    *c = *in;
    in++;
    return true;
}

void board_write(char c)
{
    assert(out_length + 1 < sizeof out);
    out[out_length] = c;
    out_length++;
    out[out_length] = '\0';
}

void board_burner(bool fan, bool valve, bool spark)
{
    assert(!valve || fan);                      /* never gas without the fan */
    (void)spark;
    if (valve && !gas) {
        gas_since = now;
    }
    gas = valve;
}

bool board_flame(void)
{
    return gas && flame_ok && now - gas_since >= 20;
}

void board_feed(void)
{
    fed++;
}

void board_running_well(void)
{
    forgotten = true;
}

bool board_button(enum board_button which)
{
    return down[which];
}

bool board_temperature(int *tenths)
{
    if (thermometer_ok) {
        *tenths = room;
    }
    return thermometer_ok;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    assert(place + size <= sizeof memory);
    if (memory_ok) {
        memcpy(data, memory + place, size);
    }
    return memory_ok;
}

bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    assert(place % MEMORY_PAGE + size <= MEMORY_PAGE);
    if (memory_ok) {
        memcpy(memory + place, data, size < fails_after ? size : fails_after);
        writes++;
    }
    return memory_ok;
}

void board_restart(void)
{
}

/* Lets so many milliseconds pass, and checks what is printed meanwhile. */
static void expect(struct app *a, uint32_t ms, const char *answer)
{
    out_length = 0;
    out[0] = '\0';
    for (uint32_t i = 0; i <= ms; i++) {
        while (app_round(a)) {
            /* until there is nothing left to do */
        }
        now += i < ms;
    }
    if (strcmp(out, answer) != 0) {
        printf("expected: %s\ngot:      %s\n", answer, out);
    }
    assert(strcmp(out, answer) == 0);
}

static void new_board(struct app *a, struct board_past past)
{
    out_length = 0;
    memset(memory, 0xFF, sizeof memory);
    room = 180;
    thermometer_ok = true;
    memory_ok = true;
    fails_after = MEMORY_PAGE;
    writes = 0;
    flame_ok = true;
    forgotten = false;
    app_start(a, past);
}

static const struct board_past switched_on = {.cause = CAUSE_POWER};

static void test_heating(void)
{
    static struct app a;

    now = 0u - 2 * MINUTE_MS - 500;             /* overflows in the third minute */
    new_board(&a, switched_on);
    expect(&a, MINUTE_MS, "minute 1: heating on at 18.0\n");
    assert(!gas);                               /* first the old gas must go */
    room = 206;
    expect(&a, MINUTE_MS, "heater purging\nheater ignition\nheater burning\n"
                          "minute 2: heating off at 20.6\n");
    room = 194;
    expect(&a, MINUTE_MS, "heater cooling down\nheater off\nminute 3: heating on at 19.4\n");
    assert(!gas);
    thermometer_ok = false;
    expect(&a, MINUTE_MS, "heater purging\nheater ignition\nheater burning\n"
                          "no thermometer: heating off\n");
    expect(&a, 3 * MINUTE_MS, "heater cooling down\nheater off\n");
    assert(!gas);
}

static void test_no_flame(void)
{
    static struct app a;

    new_board(&a, switched_on);
    flame_ok = false;
    expect(&a, MINUTE_MS, "minute 1: heating on at 18.0\n");
    expect(&a, MINUTE_MS, "heater purging\nheater ignition\n"
                          "heater purging\nheater ignition\n"
                          "heater purging\nheater ignition\nheater LOCKED\n");
    flame_ok = true;
    expect(&a, 5 * MINUTE_MS, "");              /* it does not try again by itself */
    assert(!gas);
    in = "unlock\n";
    expect(&a, 50, "heater off\nheater purging\n");
}

/* The main loop runs, but the control does not get its turn. */
static void test_watchdog(void)
{
    static struct app a;

    new_board(&a, switched_on);
    fed = 0;
    now += 1;
    app_round(&a);
    assert(fed == 1);
    a.last_minute = now - 5 * MINUTE_MS;        /* as if it had been forgotten */
    now += 1;
    app_round(&a);
    assert(fed == 1);
}

static void test_past(void)
{
    static struct app a;

    new_board(&a, (struct board_past){.cause = CAUSE_WATCHDOG, .in_a_row = 2});
    assert(strcmp(out, "THERMOSTAT 13\nrestarted by the watchdog\n") == 0);
    new_board(&a, (struct board_past){.cause = CAUSE_CRASH, .in_a_row = 3, .pc = 0x1ba});
    assert(strcmp(out, "THERMOSTAT 13\nrestarted after a crash at 000001ba\n"
                       "SAFE MODE: 3 restarts in a row, no heating\n") == 0);
    expect(&a, MINUTE_MS, "minute 1: heating on at 18.0\n");
    assert(!forgotten);
    expect(&a, 3 * MINUTE_MS, "");              /* wanted, but not allowed */
    assert(!gas && forgotten);
}

static void test_buttons(void)
{
    static struct app a;

    new_board(&a, switched_on);
    room = 200;                                 /* so that no messages disturb */
    down[BUTTON_WARMER] = true;
    expect(&a, 300, "target 20.5\n");           /* held down: counts once */
    down[BUTTON_WARMER] = false;
    expect(&a, 100, "");
    down[BUTTON_COLDER] = true;
    expect(&a, 100, "target 20.0\n");
    down[BUTTON_COLDER] = false;
    expect(&a, 100, "");
}

static void test_saving(void)
{
    static struct app a;
    struct settings s = {0};

    new_board(&a, switched_on);
    room = 200;
    in = "target 21\ntarget 22\ntarget 20.5\n";
    expect(&a, 4900, "ok\nok\nok\n");
    assert(writes == 0);                        /* not quiet for long enough */
    expect(&a, 200, "saved\n");
    assert(writes == 1);
    assert(keeper_load(&s) && s.target == 205);
    memory_ok = false;
    in = "mode frost\n";
    expect(&a, 5100, "ok\nnot saved: no memory\n");
}

/* The power fails after 0 to 7 bytes of an entry. */
static void test_power_failure(void)
{
    static struct app a;

    for (size_t bytes = 0; bytes < MEMORY_PAGE; bytes++) {
        struct settings s = {.target = 210, .mode = MODE_AUTO};

        new_board(&a, switched_on);
        for (int i = 0; i < 40; i++) {          /* once round the memory */
            s.target = 210 + i % 2;
            assert(keeper_save(&s));
        }
        fails_after = bytes;
        s = (struct settings){.target = 0x1234 % 250, .mode = MODE_FROST};
        keeper_save(&s);
        fails_after = MEMORY_PAGE;
        assert(keeper_load(&s) && s.target == 211 && s.mode == MODE_AUTO);
        s.target = 150;
        assert(keeper_save(&s) && keeper_load(&s) && s.target == 150);
    }
}

/* Settings that thermostat 12 has written are still valid. */
static void test_old_entry(void)
{
    static struct app a;
    struct settings s = {0};
    unsigned char old[8] = {7, 0, 0xE1, 0, MODE_FROST, 1};
    unsigned int check = 0x7E57;

    new_board(&a, switched_on);
    for (int i = 0; i < 6; i++) {
        check = check * 31 + old[i];
    }
    old[6] = (unsigned char)check;
    old[7] = (unsigned char)(check >> 8);
    memcpy(memory + 24, old, sizeof old);
    assert(keeper_load(&s) && s.target == 225 && s.mode == MODE_FROST);
    s.target = 230;
    assert(keeper_save(&s));
    assert(memory[32 + 5] == 2 && keeper_load(&s) && s.target == 230);
}

int main(void)
{
    test_heating();
    test_no_flame();
    test_watchdog();
    test_past();
    test_old_entry();
    test_buttons();
    test_saving();
    test_power_failure();
    printf("all tests passed\n");
    return 0;
}
```

```output for=test-app.c
all tests passed
```

Compare it with the test of version 12. The buttons, the saving and the power failure are tested in the same way as before. What is new are the four functions `test_no_flame`, `test_watchdog`, `test_past` and `test_old_entry`. For the last one, the test builds an entry by hand, byte by byte, as the old version would have written it. So it remains true even if nobody has a device with version 12 any more.

### On the chip

A minute takes 600 milliseconds here. The simulated thermometer shows 0 degrees, so the heating is needed:

```console needs="qemu-system-arm" setup="devices='-drive if=none,id=memory,file=eeprom.bin,format=raw -device tmp105,address=0x48,id=thermometer -device at24c-eeprom,address=0x50,rom-size=512,address-size=1,drive=memory'; build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles --specs=nano.specs -T chip.ld startup.c chip.c chip-wires.c i2c.c ex1.c heater.c crc16.c app.c print.c keeper.c button.c device.c history.c ring.c $@; }; board() { timeout 15 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -DMINUTE_MS=600 -o fast.elf; head -c 512 /dev/zero | tr '\\0' '\\377' > eeprom.bin"
$ (sleep 1.2; printf '\004') | board $devices -kernel fast.elf | tr -d '\r' | head -n 5
THERMOSTAT 13
minute 1: heating on at 0.0
heater purging
heater ignition
heater burning
$ arm-none-eabi-size fast.elf
   text	   data	    bss	    dec	    hex	filename
   8744	      4	    884	   9632	   25a0	fast.elf
```

The whole program needs less than 9 kilobytes of flash, and less than 1 kilobyte of RAM besides the stack.
:::
:::

::: mistake The safety net that switches off the safety
**What you see:** the watchdog restarts the device again and again. Perhaps the bad ignition itself disturbs the electronics, so the program hangs each time. After every restart, the burner begins with "off", and forgets that three ignitions have already failed. So it tries three more times, for ever. The lock never works.

**Why:** the counter for the attempts is in the RAM, and a restart deletes it. Two safety functions, each of them right on its own, cancel each other out.

**How to avoid it:** for each safety function, ask: "what happens if there is a restart just now?" Here, the safe mode helps in most cases: after three restarts in a row, no heating at all. But if the restarts are more than two minutes apart, it does not, because the count is deleted by then. A real burner control even writes the lock into the EEPROM, so that pulling the plug does not delete it, either. (Try to build this in. `keeper.c` still has room in its format, and you know how to raise the version.)
:::

::: in-firmware What is still missing
- **One long job would stop everything.** `app_round` works because all pieces are short. If a radio module with a large library is added, this no longer works. Part 19 lets several tasks run side by side, each with its own stack.
- **An update from a distance.** The devices are at the customers' homes. How does version 14 get there, without a power failure in the middle making them useless for ever? This is the topic of the bootloader in Part 19.
- **Rules for the code itself.** For devices on which lives depend, a good test is not enough. MISRA C, too, comes in Part 19.
:::

## A second task: messages from the sensor [Core]

::: exercise 2 A receiver that finds its way again
A sensor sends its values over a serial cable. The cable is bad, and sometimes bytes are missing or wrong. Each message looks like this:

| Bytes | Content |
|---|---|
| 1 | `7E`, the start |
| 1 | the number of the sensor, 1 to 8 |
| 2 | the temperature in Q8.8, upper byte first, with sign |
| 2 | CRC-16 over number and temperature, so over 3 bytes without the start (polynomial `1021`, start `FFFF`), upper byte first |

Write `ex2.c`. Standard input contains the received bytes as hexadecimal numbers with two digits each (capital or small letters), separated by spaces or new lines. Take them one after the other, with a state machine that needs no array for the whole input.

- Outside of a message, skip everything that is not `7E`. Count these bytes.
- After the start, collect five more bytes. A `7E` among them is a normal byte.
- If the CRC and the number of the sensor are right, print `sensor 3: 21.50`, rounded to hundredths. (Calculate with integers. If it lies exactly in the middle, take the value that is further away from 0.)
- Otherwise, print `damaged`. Then go on with the next byte, outside of a message.

For `00 7E 03 15 80 F8 C2 11`, the output is:

```text
sensor 3: 21.50
1 good, 0 damaged, 2 skipped
```


At the end: `2 good, 1 damaged, 3 skipped`. If the input ends in the middle of a message, it counts as damaged (print `damaged` as well). A word that is not such a number: `wrong input` on stderr and exit status 2. Otherwise, the exit status is 0.

::: hint
Two states are enough if you count the collected bytes.
:::

::: hint
Rounded hundredths: `raw * 100 / 256`, with 128 added before dividing (or subtracted for negative numbers). -0.25 has no sign in its whole part, so print the sign yourself.
:::

::: solution
```c file=ex2.c std=gnu17 with="crc16.c" input="7E 03 15 80 F8 C2 00 7E 01\nFF C0 21 1F 11 7E 02 15 80 00 00 7E 03 15\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "crc16.h"

enum { START = 0x7E, BODY = 5, SENSORS = 8 };

struct receiver {
    enum { WAITING, COLLECTING } state;
    uint8_t body[BODY];
    int count;
    int good;
    int damaged;
    int skipped;
};

static void finish(struct receiver *r)
{
    /* over the content and its CRC together, the result is 0 */
    if (r->count < BODY || crc16(CRC16_START, r->body, BODY) != 0 || r->body[0] < 1
        || r->body[0] > SENSORS) {
        printf("damaged\n");
        r->damaged++;
    } else {
        int raw = (int16_t)(r->body[1] << 8 | r->body[2]);
        int hundredths = (raw * 100 + (raw >= 0 ? 128 : -128)) / 256;
        int positive = hundredths < 0 ? -hundredths : hundredths;

        printf("sensor %d: %s%d.%02d\n", r->body[0], hundredths < 0 ? "-" : "", positive / 100,
               positive % 100);
        r->good++;
    }
    r->state = WAITING;
}

static void receive(struct receiver *r, uint8_t byte)
{
    switch (r->state) {
    case WAITING:
        if (byte == START) {
            r->state = COLLECTING;
            r->count = 0;
        } else {
            r->skipped++;
        }
        break;
    case COLLECTING:
        r->body[r->count] = byte;
        r->count++;
        if (r->count == BODY) {
            finish(r);
        }
        break;
    }
}

int main(void)
{
    struct receiver r = {0};
    char word[4] = "";

    while (scanf("%3s", word) == 1) {
        unsigned int byte = 0;

        if (strlen(word) != 2 || !isxdigit((unsigned char)word[0])
            || !isxdigit((unsigned char)word[1]) || sscanf(word, "%x", &byte) != 1) {
            fprintf(stderr, "wrong input\n");
            return 2;
        }
        receive(&r, (uint8_t)byte);
    }
    if (r.state == COLLECTING) {
        finish(&r);
    }
    printf("%d good, %d damaged, %d skipped\n", r.good, r.damaged, r.skipped);
    return 0;
}
```

```output for=ex2.c stream=stdout
sensor 3: 21.50
sensor 1: -0.25
damaged
damaged
2 good, 2 damaged, 2 skipped
```

```output for=ex2.c stream=stdout input="7E 7E 03 15 80 F8 C2\n" exit=0
damaged
0 good, 1 damaged, 1 skipped
```

```output for=ex2.c input="7E 3\n" exit=2
7E 3
wrong input
```

Look at the second test. One wrong `7E` in front, and a completely right message behind it is lost, because the receiver took its start for a normal byte. It finds its way again only with the next message. One can do better: after `damaged`, look for another `7E` in the bytes that have already been collected, and go on from there. If you like, build this in. Many professional protocols avoid the problem: they make sure that the start byte can never appear inside a message.
:::
:::

::: tip Make it yours
- **Remember the lock.** Store "locked" in the EEPROM, as described in the box about the safety net.
- **Protect it with the MPU.** The RAM is never executed, and `NULL` is forbidden: two lines in `board_start`, and `mpu.c` from [MPU and RISC-V](18-14-mpu-and-risc-v.md).
- **Watch the stack.** Paint it at the start, and show in `status` how much was never used.
- **A gentle burner.** Many burners can heat with half power. Which states and events does this need? Write the table first.
- **Statistics.** Count the ignitions. A burner that starts 100 times a day has a control with too little hysteresis.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 18.

```quiz
Q: The flame goes out, and heat is still wanted. What must happen first?
- [ ] a new spark at once :: Unburnt gas may be in the boiler.
- [ ] print a message, and wait for an answer :: Gas would be flowing meanwhile.
- [x] close the valve, and purge :: Yes. Only then may it be ignited again.
why: Each state says what the outputs do. "Purging" has a closed valve.

Q: Why can `heater_next` be tested completely?
- [x] It depends only on its parameters, and there are only 96 combinations :: Yes.
- [ ] It is short :: A short function with a hidden memory could not be tested like this.
- [ ] It runs on the PC :: This helps, but it is not enough.
why: No memory, no time, no hardware.

Q: `for (size_t i = n - 1; i >= 0; i--)` runs for ever. Why?
- [ ] `n` is too large :: It also happens with 1.
- [x] A `size_t` is never negative, so the condition is always true :: Yes. After 0 comes a very large number.
- [ ] `i--` must be `--i` :: There is no difference here.
why: Count upwards, or write `for (size_t i = n; i-- > 0;)`.

Q: A handler with priority 128 and `main` share a structure. A handler with priority 0 does not know it. Which lock disturbs the least?
- [ ] `cpsid i` :: It also locks the most important handler.
- [ ] no lock, `volatile` is enough :: A structure is not read in one step.
- [x] `BASEPRI` with 128 (or 1 to 127) :: Yes. Priority 0 still gets through.
why: Lock only those who share the data.

Q: What is the difference between `const char *p` and `char *const p`?
- [x] With the first one, the characters are protected, with the second one the pointer :: Yes.
- [ ] none :: The place of `const` decides.
- [ ] The first one is for the flash, the second one for the RAM :: Where something lies is decided by the object, not by the pointer.
why: Read it from right to left.

Q: After a restart by the watchdog, a variable still has its value from before. Which one?
- [ ] a `static` one in a function :: It is set to its starting value again.
- [ ] a local one of `main` :: Nobody guarantees anything about it.
- [x] one in the section `.noinit` :: Yes. The startup code does not touch it.
why: Check before using it whether its content is valid.

Q: The format of the settings changes with an update. What must the new program be able to do?
- [ ] only the new format :: Then all customers lose their settings.
- [x] read both, and write the new one :: Yes. For this, each entry contains its version number.
- [ ] write both :: Only the old program would need this.
why: Put a version number into every format, from the first day.

Q: `double` numbers in a control loop with 10,000 rounds per second, on a Cortex-M3 with 25 MHz. What do you think?
- [ ] No problem, the compiler does it :: It does, with many function calls per calculation.
- [ ] `float` instead, then the hardware calculates it :: This core has no unit for `float`, either.
- [x] There are only 2500 cycles per round, so rather take fixed point :: Yes. Then a multiplication needs only a few instructions.
why: First calculate how much time there is.

Q: Which mistake does a CRC-16 not find for certain?
- [ ] a single wrong bit :: It finds each one.
- [ ] 16 wrong bits in a row :: It finds every burst of up to 16 bits.
- [x] a message that somebody has changed on purpose, with a new CRC :: Yes. It protects only from accidents.
why: Against intention, only a secret helps.

Q: `free(p); if (p != NULL) use(p);` What is wrong?
- [x] `p` still contains the old address after `free` :: Yes. The question says nothing about whether the memory is still valid.
- [ ] nothing, it is checked :: `free` cannot change your variable.
- [ ] `free` must come after `use`, otherwise all is right :: The order is the mistake, but then the check is not needed, either.
why: Set the pointer to `NULL` after `free`, or better, do not use it any more.

Q: In a crash report, you see `pc` in `memcpy`, and the address `0x20005000`. The RAM ends there. What do you do next?
- [ ] report a mistake in `memcpy` to the makers of the library :: It has done what it was asked to do.
- [x] look with `lr` at who called it, and with which size :: Yes. Somebody has copied beyond the end.
- [ ] make the RAM larger in the linker script :: This does not create any memory.
why: `pc` shows the victim.

Q: The main loop has 12 jobs, and one of them takes 80 ms. A button must react within 50. What do you try first?
- [ ] an operating system :: This is the largest of all steps.
- [ ] a higher clock :: 80 ms become 60, and it is still too slow.
- [x] cut the long job into pieces, with a state machine :: Yes. It remembers where it has to go on.
why: Nobody waits, nobody lets others wait.
```

## Summary [Core]

::: summary
- A dangerous device needs an order of steps, with a limit for each one and a safe state for everything unexpected.
- Write down what must *never* happen, and test it with all combinations.
- Decide in one place, carry it out in another. In between, there is only a small border.
- The nets: watchdog, note about crashes, counting restarts, safe mode. Ask for each one whether it cancels out another one.
- Formats have a version number. Read the old ones, write the new one.

| Building block | Where it is in the solution |
|---|---|
| state machine of the burner | `heater_next` in `heater.c` |
| what must never happen | `test_all_transitions` |
| feeding honestly | `healthy`, at the end of `app_round` |
| cause of the restart | `note`, `nmi`, `fault` in `chip.c`, `tell_past` in `app.c` |
| safe mode | `safe_mode` in `app.c` |
| two formats | `check_of` in `keeper.c` |
:::

Part 18 was about order in a program that has only *one* loop. In Part 19, the loop is divided up: several tasks, each with its own `main` so to speak, and a small operating system that lets them take turns. It begins with a question that sounds simple: what does "in time" really mean?
