# Part 17 wrap-up

Around 1880, Warren Johnson was teaching at a small school in the American state of Wisconsin. His classroom was either too cold or too hot. Once per hour, the door opened, and the caretaker came in, right in the middle of the lesson. He looked at the thermometer on the wall, went down into the cellar, and opened or closed the flap of the furnace. An hour later, he came again.

Johnson did not like either of the two, the temperature or the interruption. So he built a device that looked at the temperature itself: a strip of metal that bent when it became warmer or colder. When it had bent far enough, it touched a wire, and so switched on an electric bell in the cellar. The caretaker heard it, and knew that he had to do something, without coming up. In 1883, Johnson got a patent for his electric thermostat. Later, he left the school, and founded a company that still builds such devices today.

Look at what his device had, and your thermostat did not have until now: **it felt the temperature.** Yours has calculated it itself since Part 3. In this chapter, this changes. It gets a real thermometer, two buttons, and a memory that still knows what was set after somebody has pulled the plug.

::: goals
- Combine several drivers into one device
- Extend a tested library without breaking what depends on it
- Decide what the device does when one of its parts fails
- Test a power failure, a bouncing button and a broken sensor on the PC
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| name the order in which a pin becomes an output? | [GPIO](17-01-gpio.md) |
| turn a bouncing button into one single event? | [Button debounce](17-02-button-debounce.md) |
| calculate prescaler and reload value for 50 Hz? | [Timers](17-03-timers.md) |
| say why a time from a handler is inexact? | [Input capture and encoders](17-04-input-capture-and-encoders.md) |
| choose between more frequency and more steps? | [PWM](17-05-pwm.md) |
| read time and date from the same moment? | [Real-time clock](17-06-real-time-clock.md) |
| recognise a false slow wave in measured values? | [ADC and DAC](17-07-adc-and-dac.md) |
| decode a UART frame by hand? | [UART](17-08-uart.md) |
| say who sends the first byte? | [UART with interrupts](17-09-uart-with-interrupts.md) |
| explain why one has to send in order to receive? | [SPI](17-10-spi.md) |
| free a blocked bus? | [I2C](17-11-i2c.md) |
| say which of two CAN messages wins? | [CAN](17-12-can.md) |
| process a stream without a gap? | [DMA](17-13-dma.md) |
| calculate how long a flash lasts? | [Flash and EEPROM](17-14-flash-and-eeprom.md) |
| take a message apart that consists of pieces with a length? | [Other buses](17-15-other-buses.md) |

## Project: thermostat, version 12 [Core]

This is the finished device, on the emulated Cortex-M3. Two chips are connected to it over I2C: a thermometer and an EEPROM. The content of the EEPROM lies in a file on the PC. So it survives when QEMU ends, like a real one when the plug is pulled:

```c file=print.h hidden
#ifndef PRINT_H
#define PRINT_H

/* A small printf for the board. Knows only:
   %d int   %u unsigned int   %s text   %c character   %% percent sign
   %T int in tenths: 215 becomes 21.5 */
void print(const char *format, ...);

#endif
```

```c file=print.c hidden part std=gnu17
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

```c file=button.c hidden part std=gnu17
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

```c file=history.c hidden part std=gnu17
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

```c file=ring.c hidden part std=gnu17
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

```c file=i2c.c hidden part std=gnu17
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

```c file=chip-wires.c hidden part std=gnu17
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

```c file=startup.c hidden part std=gnu17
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
    stack_top = ORIGIN(ram) + LENGTH(ram);
    ASSERT(stack_top - bss_end >= 2K, "less than 2 KB left for the stack")
}
```

```console needs="qemu-system-arm" setup="devices='-drive if=none,id=memory,file=eeprom.bin,format=raw -device tmp105,address=0x48,id=thermometer -device at24c-eeprom,address=0x50,rom-size=512,address-size=1,drive=memory'; build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles --specs=nano.specs -T chip.ld startup.c chip.c chip-wires.c i2c.c ex1.c app.c print.c keeper.c button.c device.c history.c ring.c $@; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -DMINUTE_MS=60000 -o thermostat.elf; head -c 512 /dev/zero | tr '\\0' '\\377' > eeprom.bin"
$ (sleep 0.3; printf 'target 22.5\r'; sleep 0.3; printf 'restart\r'; sleep 0.3; printf '\004') | board $devices -kernel thermostat.elf | tr -d '\r'
THERMOSTAT 12
target 22.5
ok
restart
saved
THERMOSTAT 12
Settings: target 22.5, mode auto
$ (sleep 0.3; printf 'status\r'; sleep 0.3; printf '\004') | board $devices -kernel thermostat.elf | tr -d '\r'
THERMOSTAT 12
Settings: target 22.5, mode auto
status
room 0.0, target 22.5, heating off, mode auto
```

(`board` is QEMU, as always, and `$devices` the options that connect the two chips. `printf` plays a person who types, and `\004`, Ctrl+D, ends the experiment.)

Between the two commands, QEMU was completely gone. And yet, the second one begins with `Settings: target 22.5`. (The room has 0 degrees, because this is what the simulated thermometer shows at first.)

### What is new

| Until now | Version 12 |
|---|---|
| the room is calculated | a thermometer over I2C |
| commands only over the serial port | also two buttons, debounced |
| settings survive a restart | settings survive a power failure |
| SysTick looks at the serial port | an interrupt for each received character |
| | the thermometer may fail |

Nearly everything for this has already been written. `button` is from [Button debounce](17-02-button-debounce.md), and `i2c` with its wires from [I2C](17-11-i2c.md). Both remain unchanged. The idea of the store comes from [Flash and EEPROM](17-14-flash-and-eeprom.md), and the interrupt from [UART with interrupts](17-09-uart-with-interrupts.md). So your main work is to put them together. This is not a small matter, as you will see.

```layers alt="ex1.c with main. app.c, print.c, keeper.c, button.c and the control library stand above the border board.h. Below it, chip.c with i2c.c and chip-wires.c, or sim.c for the PC, or the test board."
**`ex1.c`** | `main`, unchanged
**`app.c`** | commands, buttons, when to save, what to do without a thermometer
**`keeper.c`, `button.c`, `control`** | settings in the memory, debouncing, control
**`board.h`** | the border
**`chip.c`, `i2c.c`** or **`sim.c`** or the test | registers, or the PC
```

The border has grown. Here is the new `board.h`:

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

void board_start(void);
bool board_is_on(void);                 /* false: the experiment is over */

uint32_t board_ms(void);                /* since the start; overflows */
void board_sleep(void);                 /* until something could have happened */

bool board_read(char *c);               /* never waits. false: nothing there */
void board_write(char c);

void board_heating(bool on);
bool board_button(enum board_button which);     /* the raw level, may bounce */

/* In tenths of a degree. false: the thermometer does not answer. */
bool board_temperature(int *tenths);

/* Survives without power. Writing: at most to the end of one page of 8. */
bool board_memory_read(unsigned int place, void *data, size_t size);
bool board_memory_write(unsigned int place, const void *data, size_t size);

/* Starts the device anew. On the chip, it does not return. */
void board_restart(void);

#endif
```

Look at what it does *not* say. There is no I2C in it, no EEPROM and no address `0x48`. For `app.c`, there is "a thermometer that may not answer" and "a memory that survives". If the next version of the device has an SPI thermometer, nothing changes above this line.

### The library has to learn something

`thermostat_tick` does two things: it decides whether to heat, and it calculates how warm the room becomes. The second one is no longer wanted. But the PC programs from Part 9 to 15 still need it. So the library gets a second function *beside* the old one:

```c
/* The same with a real thermometer: room is what it shows at this moment. */
void thermostat_step(struct thermostat *t, int room);
```

`thermostat_step` does the following, in this order: it stores `room`, decides whether to heat, counts the minute and the heating minutes, and reports an event if the heating switches. Every ten minutes, it also stores a reading in the history, as before. The old function does the same, only that it calculates the room itself, between deciding and storing the reading.

So both share two pieces: deciding with counting, and storing the reading. Move these two into `static` functions, and call them from both. All old tests must still pass, without a change. This is the rule for every library that others use: **add new functions, but do not change what the old ones do.**

::: project 1 A thermostat that feels
Write version 12 in the folder `my-work/17-99/`, with the same three folders as in [Part 16](16-99-wrap-up.md): `ex1/` for everything that the PC version needs, `chip/`, and `test/`. Begin with your version 11, or with `code/16-99-wrap-up/`. Take `button.h` and `button.c`, `i2c.h`, `i2c.c`, `wires.h` and `chip-wires.c` from the chapters of this part. `button` belongs into `ex1/`, because the PC version needs it as well, and so do the new files `keeper.h` and `keeper.c`. The four files for I2C belong into `chip/`.

1. **`control`:** add `thermostat_step`.
2. **`keeper.h`, `keeper.c`:** `bool keeper_load(struct settings *s)` and `bool keeper_save(const struct settings *s)`. The memory has 256 bytes, so there are 32 entries of 8 bytes. An entry is exactly one page of the EEPROM:

   | Bytes | Content |
   |---|---|
   | 0, 1 | number: goes up by 1 with each save, beginning with 1 |
   | 2, 3 | target in tenths |
   | 4 | mode |
   | 5 | version of this format: 1 |
   | 6, 7 | check number over bytes 0 to 5. The way of calculating it is up to you |

   In all pairs, the lower byte comes first. Each save writes the entry behind the newest one, and after the last place, it begins at the front again. The newest entry is the *valid* one with the highest number. Valid means: check number and version are right, the mode exists, and the target is from 5 to 30 degrees. So a damaged entry is ignored, and the one before it counts.

   `keeper_load` returns `false` if there is no valid entry. `keeper_save` returns `true` if the settings are stored afterwards. If the newest entry already contains them, it writes nothing, and also returns `true`. It returns `false` if the memory does not answer.
3. **`app.c`, once per minute:** ask the thermometer. If it answers, call `thermostat_step`, and print the messages about switching, as before. (Readings are not printed.) If it does not answer, print `no thermometer: heating off` (once, not every minute). Switch the heating off at the device, and also set `heating` in the `struct thermostat` to `false`, so that `status` is right. The library is not called in such a minute, so it does not count. That is why the messages later go on with minute 16. If the thermometer comes back: `thermometer found`. In `status`, it says `room unknown` meanwhile.
4. **`app.c`, once per millisecond:** both buttons with `button_update`. Each press changes the target by 0.5 degrees, and prints `target 21.0`. At the limits, the target does not change.
5. **Saving:** only when the settings have not been changed for 5 seconds. Then print `saved`, or `not saved: no memory`. The command `restart` saves at once, if something is unsaved.
6. **At the start:** `THERMOSTAT 12`, and then, if there are any, `Settings: target 22.5, mode frost`. After that, ask the thermometer for the first time, and only store the temperature, so that `status` can show it. Nothing is decided until the first minute is over. That is why the heating is still off at the beginning, even in a cold room. If the thermometer does not answer, print the message from step 3.
7. **`sim.c`:** time stands still, as before, except for these lines, which the program does not see: `+30` lets 30 minutes pass. `=21.5` sets the thermometer, and `=broken` lets it fail. `!warmer` and `!colder` press a button for 150 milliseconds (with some bouncing at the beginning), and let 300 milliseconds pass all in all. At the start, the thermometer shows 18.0. The memory is an array. As in version 11, `board_restart` does nothing on the PC, and returns. The command `restart` in `app.c` then calls `app_start`. So the program begins anew, but the thermometer and the memory remain as they are.
8. **`chip.c`:** the thermometer has the address `0x48`, the EEPROM `0x50`. After writing, wait until the EEPROM answers again, at most 10 milliseconds. Received characters are fetched by the interrupt of the UART. It has the number 0, so its place in the vector table is 16. Add it to your `startup.c`, with the name `uart0_receive` and a weak default, as in [Timers](17-03-timers.md). The buttons are at `0x40028008`: bit 0 is "warmer", bit 1 "colder", and a 1 means pressed. At the start, call `i2c_recover`. In `chip.ld`, you no longer need `.noinit`.
9. **`test-app.c`:** test with a board that consists only of variables. Heating with the temperatures that you set, the failing thermometer, a held button, saving after quiet, a missing memory, and a power failure in the middle of an entry. For this last test, let the write function of your board store only the first N bytes, for each N from 0 to 7. Afterwards, the settings from before must still be found, and saving must work again.

Begin with 1 to 7 on the PC: `python3 tools/try.py 17-99 1`, in the folder of the book (the 1 is the number of the exercise). With these lines as input,

```text
status
+1
!warmer
!warmer
+3
target 22.5
status
+10
=23.1
+1
=broken
+2
status
=20.0
+2
mode frost
restart
status
```

the PC version should print this (a minute has 1000 milliseconds here):

```c file=ex1.c std=gnu17 hidden with="app.c print.c keeper.c button.c sim.c device.c history.c ring.c" input="status\n+1\n!warmer\n!warmer\n+3\ntarget 22.5\nstatus\n+10\n=23.1\n+1\n=broken\n+2\nstatus\n=20.0\n+2\nmode frost\nrestart\nstatus\n"
#include "app.h"
#include "board.h"

static struct app app;

int main(void)
{
    board_start();
    app_start(&app);
    while (board_is_on()) {
        if (!app_round(&app)) {
            board_sleep();
        }
    }
    return 0;
}
```

```output for=ex1.c stream=stdout
THERMOSTAT 12
room 18.0, target 20.0, heating off, mode auto
minute 1: heating on at 18.0
target 20.5
target 21.0
ok
room 18.0, target 22.5, heating on, mode auto
saved
minute 15: heating off at 23.1
no thermometer: heating off
room unknown, target 22.5, heating off, mode auto
thermometer found
minute 16: heating on at 20.0
ok
saved
THERMOSTAT 12
Settings: target 22.5, mode frost
room 20.0, target 22.5, heating off, mode frost
```

::: hint
Step 2: which entry is the newest one? The number has 16 bits, and overflows some day. You know the trick from the encoder: `(int16_t)(uint16_t)(a - b) > 0` means "a is newer than b".
:::

::: hint
Step 3: remember in `struct app` whether the thermometer answered last time. Print something only if this changes.
:::

::: hint
Step 4: `app_round` compares `board_ms()` with the last millisecond that it has dealt with. If they are different, `button_update` is called once, no matter how many milliseconds have passed.
:::

::: hint
Step 5: a flag `unsaved`, and the time of the last change. Every further change sets this time anew.
:::

::: solution
### The library

Only `device.c` has changed. The old function and the new one share `control` and `record`:

```c file=device.c part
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

### The memory

```c file=keeper.h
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

```c file=keeper.c std=gnu17 part
#include <stdint.h>
#include "board.h"
#include "keeper.h"

/* An entry fills exactly one page of the EEPROM:
   0, 1  number, goes up with each save    2, 3  target
   4     mode                              5     version of this format
   6, 7  check number, over the other six */
enum { ENTRY = MEMORY_PAGE, ENTRIES = MEMORY_SIZE / ENTRY, VERSION = 1 };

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
        || b[5] != VERSION || b[4] >= MODE_COUNT || le16(b + 2) < TARGET_MIN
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

This time, no page is ever erased, because an EEPROM does this by itself. So one ring of 32 places is enough. What happens if the power fails in the middle of an entry? It has a wrong check number, and the one before it is still there. And how long does it last? 32 places with 100,000 writes each are 3.2 million saves. With ten per day, this is enough for 800 years.

### The heart

```c file=app.h
#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>
#include "button.h"
#include "device.h"

enum { APP_LINE = 40 };

/* Everything that the program remembers. */
struct app {
    struct thermostat thermostat;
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

void app_start(struct app *a);

/* One round of the main loop. Never waits. false: there was nothing to do. */
bool app_round(struct app *a);

#endif
```

```c file=app.c std=gnu17 part
#include <string.h>
#include "app.h"
#include "board.h"
#include "keeper.h"
#include "print.h"

enum { ENTER = 13, NEW_LINE = 10, BACKSPACE = 8, DELETE = 127, RECENT = 5 };
enum { BUTTON_STEP = 5, QUIET_MS = 5000 };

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
    print(", target %T, heating %s, mode %s\n", t->settings.target, t->heating ? "on" : "off", mode_name(t->settings.mode));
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
    app_start(a);                       /* only the PC gets here */
}

static const struct command commands[] = {
    {"status", status}, {"target", target}, {"mode", mode},
    {"recent", recent}, {"restart", restart}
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
    print("status, target N, mode auto|frost|off, recent, restart\n");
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

/* Shows what has happened, and switches the heating. */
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
    board_heating(a->thermostat.heating);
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
        board_heating(false);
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

void app_start(struct app *a)
{
    uint32_t now = board_ms();
    struct settings *s = &a->thermostat.settings;

    *a = (struct app){
        .thermostat = {.settings = {.target = START_TARGET, .mode = MODE_AUTO}},
        .last_ms = now,
        .last_minute = now
    };
    board_heating(false);
    print("THERMOSTAT 12\n");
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
    return busy;
}
```

What to notice:

- **`one_minute` never heats blindly.** If the thermometer does not answer, the heating goes off, no matter what was wanted before. For a room, this is the safe side. For a greenhouse in winter, it could be the opposite. So this is not a question of programming. Somebody has to *decide* it, and write it down.
- **The buttons and the commands go through the same function** `changed`. So nobody can forget to save.
- **Nothing waits.** Not for quiet, not for a button, not for a character. Each of them is a small piece of memory in `struct app`, and one question per round.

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
   !warmer  somebody presses this button briefly (or !colder)
   The program itself never sees these lines. */

enum { PRESS_MS = 150, BOUNCE_MS = 5 };

static char line[200];
static size_t place;
static uint32_t now;
static uint32_t waiting;                /* so many ms are still to pass */
static bool ended;

static int tenths = 180;
static bool thermometer_ok = true;
static int pressed = -1;                /* the button, or -1 */
static uint32_t pressed_at;

static unsigned char memory[MEMORY_SIZE];

void board_start(void)
{
    memset(memory, 0xFF, sizeof memory);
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

void board_heating(bool on)
{
    (void)on;                           /* the messages are enough here */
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
#define RESET_CONTROL   (*(volatile uint32_t *)0xE000ED0C)

enum { SENDER_FULL = 1u << 0 };                         /* state */
enum { RECEIVED = 1u << 1 };                            /* interrupt */
enum { BOTH_ON = 3, RECEIVE_INTERRUPT = 1u << 3 };      /* control */
enum { CLOCK = 25000000, BAUD = 115200, LED0 = 1u << 0, END = 4 };
enum { INPUT = 64 };
enum { THERMOMETER = 0x48, MEMORY = 0x50 };             /* I2C addresses */

_Static_assert(RING_SIZE_OK(INPUT), "INPUT must be a power of two");

/* Shared with the interrupt. */
static volatile uint32_t ms;
static volatile char input[INPUT];
static struct ring input_ring;          /* only with interrupts locked */

static bool on = true;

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

void board_start(void)
{
    UART_DIVIDER = CLOCK / BAUD;
    UART_CONTROL = BOTH_ON | RECEIVE_INTERRUPT;
    NVIC_ISER = 1u << 0;                /* UART 0, receiving */
    SYSTICK_LOAD = CLOCK / 1000 - 1;
    SYSTICK_VALUE = 0;
    SYSTICK_CONTROL = 7;                /* on, interrupt, clock of the core */
    i2c_recover();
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

void board_heating(bool heating)
{
    if (heating) {
        LEDS |= LED0;
    } else {
        LEDS &= ~(uint32_t)LED0;
    }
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
    __asm__ volatile ("dsb");           /* finish all writing first */
    RESET_CONTROL = 0x05FA0004;         /* the key 05FA, and "reset, please" */
    for (;;) {
        /* it takes a few cycles */
    }
}
```

In `startup.c`, there is one more place in the vector table, for `uart0_receive`. In `chip.ld`, the section `.noinit` is gone. (Both are in `code/17-99-wrap-up/`.)

This is the command for building it, best kept in a Makefile. (Here, all files are in one folder. With yours, add `ex1/` and `chip/` in front of the names, and `-I ex1 -I chip`.)

```console
$ arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles --specs=nano.specs -DMINUTE_MS=60000 -T chip.ld startup.c chip.c chip-wires.c i2c.c ex1.c app.c print.c keeper.c button.c device.c history.c ring.c -o thermostat.elf
```

And these are the options of QEMU for the two chips, called `$devices` here:

```text
-device tmp105,address=0x48,id=thermometer
-drive if=none,id=memory,file=eeprom.bin,format=raw
-device at24c-eeprom,address=0x50,rom-size=512,address-size=1,drive=memory
```

The file `eeprom.bin` must exist before. QEMU only accepts files whose size is a multiple of 512 bytes, so we take 512, all of them `FF`, and use only the first 256: `head -c 512 /dev/zero | tr '\0' '\377' > eeprom.bin`.

`board_memory_write` waits until the EEPROM is ready again, up to 5 milliseconds. During this time, `main` stands still. This is allowed here: the interrupt goes on collecting characters, and it happens only a few times per day.

### Trying it out

A minute takes 200 milliseconds now. While the program is running, we change the temperature at the thermometer, through the monitor of QEMU:

```console needs="qemu-system-arm" setup="devices='-drive if=none,id=memory,file=eeprom.bin,format=raw -device tmp105,address=0x48,id=thermometer -device at24c-eeprom,address=0x50,rom-size=512,address-size=1,drive=memory'; build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles --specs=nano.specs -T chip.ld startup.c chip.c chip-wires.c i2c.c ex1.c app.c print.c keeper.c button.c device.c history.c ring.c $@; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -DMINUTE_MS=200 -o fast.elf; head -c 512 /dev/zero | tr '\\0' '\\377' > eeprom.bin"
$ cat > monitor.sh <<'END'
> set_temperature() { echo "qom-set /machine/peripheral/thermometer temperature $1"; }
> set_temperature 18500; echo cont; sleep 1
> set_temperature 24000; sleep 0.5; echo quit
> END
$ bash monitor.sh | qemu-system-arm -M mps2-an385 -display none -monitor stdio -serial file:out.txt -semihosting -S $devices -kernel fast.elf > /dev/null
$ grep -o 'heating.*' out.txt | tr -d '\r'
heating on at 18.5
heating off at 24.0
```

The heating reacts to a temperature that comes from outside. And what if somebody pulls the thermometer out? We leave both chips away:

```console needs="qemu-system-arm" setup="devices='-drive if=none,id=memory,file=eeprom.bin,format=raw -device tmp105,address=0x48,id=thermometer -device at24c-eeprom,address=0x50,rom-size=512,address-size=1,drive=memory'; build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles --specs=nano.specs -T chip.ld startup.c chip.c chip-wires.c i2c.c ex1.c app.c print.c keeper.c button.c device.c history.c ring.c $@; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -DMINUTE_MS=200 -o fast.elf"
$ (sleep 0.5; printf 'status\r'; sleep 0.3; printf '\004') | board -kernel fast.elf | tr -d '\r'
THERMOSTAT 12
no thermometer: heating off
status
room unknown, target 20.0, heating off, mode auto
$ arm-none-eabi-size fast.elf
   text	   data	    bss	    dec	    hex	filename
   7436	      4	    820	   8260	   2044	fast.elf
```

The device starts, says what is missing, and remains on the safe side. (The buttons cannot be pressed in QEMU. So they were tested only on the PC.)

### The tests

```c file=test-app.c std=gnu17 with="app.c print.c keeper.c button.c device.c history.c ring.c"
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
static bool heating;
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

void board_heating(bool on)
{
    heating = on;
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

static void new_board(struct app *a)
{
    memset(memory, 0xFF, sizeof memory);
    room = 180;
    thermometer_ok = true;
    memory_ok = true;
    fails_after = MEMORY_PAGE;
    writes = 0;
    app_start(a);
}

static void test_heating(void)
{
    static struct app a;

    now = 0u - 2 * MINUTE_MS - 500;             /* overflows in the third minute */
    new_board(&a);
    expect(&a, MINUTE_MS, "minute 1: heating on at 18.0\n");
    assert(heating);
    room = 206;
    expect(&a, MINUTE_MS, "minute 2: heating off at 20.6\n");
    room = 194;
    expect(&a, MINUTE_MS, "minute 3: heating on at 19.4\n");
    thermometer_ok = false;
    expect(&a, MINUTE_MS, "no thermometer: heating off\n");
    assert(!heating);
    expect(&a, 3 * MINUTE_MS, "");              /* only once */
    thermometer_ok = true;
    expect(&a, MINUTE_MS, "thermometer found\nminute 4: heating on at 19.4\n");
}

static void test_buttons(void)
{
    static struct app a;

    new_board(&a);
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

    new_board(&a);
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

        new_board(&a);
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

int main(void)
{
    test_heating();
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

The last test is worth a second look. 40 saves fill all places and begin again at the front. Then the power fails, in the middle of an entry, after 0, 1, ... 7 bytes. In all eight cases, the last complete settings must still be there. On a real device, one would need a very patient person at the plug for this.
:::
:::

::: mistake The device that hangs because of one sensor
**What you see:** the thermostat has worked for months. One day, it does not react to any button or command, and the heating is on all the time.

**Why:** the cable of the thermometer was loose. In the driver, there was `while (!ready) { }`, a loop without a limit. The answer never came, so the program never left this line. Because of a part for one euro, the main loop stood still, and with it everything else, in the state in which it happened to be.

**How to avoid it:** ask for *each* part of the device: "what happens if it does not answer?" There must be a limit, a message, and a decision for the safe side. In this project, you can unplug everything, and the main loop still runs.
:::

::: in-firmware What is still missing
- **Several things at once.** If more and more tasks are added, one main loop becomes confusing. Part 18 shows how to put order into it, with priorities, state machines and layers. Part 19 lets several tasks run side by side.
- **Somebody who watches over everything.** If the program hangs all the same, a watchdog has to restart it (Part 18).
- **An update.** At present, the new version gets into the device only over a debugger (Part 19).
:::

## A second task: how long does the battery last? [Core]

::: exercise 2 The energy plan
Somebody wants to build the thermostat without a cable. How long does a battery last? Each part of the device needs current, but most of them only for a short time.

Write `ex2.c`. `./ex2 CAPACITY` gets the capacity of the battery in milliampere hours (mAh, 1 to 1,000,000). A battery with 1000 mAh can deliver 1 milliampere for 1000 hours. Standard input contains one line for each part: `NAME MICROAMPS ACTIVE_MS EVERY_MS`: it needs so many microamperes (0 to 10,000,000) for ACTIVE_MS milliseconds, and this repeats every EVERY_MS milliseconds. (Both from 1 to 1,000,000,000, and ACTIVE_MS is at most EVERY_MS. A part that is always on has the same number twice.) At most 30 lines, names up to 15 characters.

For each part, print the average current in microamperes (uA). Then the sum, how long the battery lasts, and the part that needs the most. For `./ex2 1000` and the lines `core 5000 2 1000` and `radio 10000 3 1200`:

```text
core: 10.0 uA
radio: 25.0 uA
all: 35.0 uA
lasts 1190 days
most: radio (71%)
```
 The average is `MICROAMPS x ACTIVE_MS / EVERY_MS`. The days are rounded *down*, and the percentage to the nearest whole number. If two need the same, the first one counts. If all together need nothing (or there is no line), print only the lines of the parts and `all: 0.0 uA`.

Wrong use, also a CAPACITY that is not such a number: `Usage: ex2 CAPACITY` on stderr and exit status 2. A line that does not have exactly these four parts within the limits, or too many lines: `line N: wrong` on stderr and 2.

::: hint
Hours: `CAPACITY x 1000 / microamperes`. Days: divided by 24.
:::

::: solution
```c file=ex2.c std=gnu17 flags="-lm" args="1000" input="core 5000 2 1000\nsleeping 5 1 1\nthermometer 400 30 60000\nradio 10000 3 1200\n"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 30, NAME = 16 };

int main(int argc, char *argv[])
{
    char line[100];
    char *end = NULL;
    long capacity = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    char largest_name[NAME] = "";
    double largest = -1;
    double total = 0;
    int count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || capacity < 1 || capacity > 1000000) {
        fprintf(stderr, "Usage: ex2 CAPACITY\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[NAME] = "";
        char rest[2] = "";
        long microamps = 0;
        long active = 0;
        long every = 0;

        if (count == MOST
            || sscanf(line, "%15s %ld %ld %ld %1s", name, &microamps, &active, &every, rest) != 4
            || microamps < 0 || microamps > 10000000 || active < 1 || every > 1000000000
            || active > every) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;

        double average = (double)microamps * (double)active / (double)every;

        printf("%s: %.1f uA\n", name, average);
        total += average;
        if (average > largest) {
            largest = average;
            strcpy(largest_name, name);
        }
    }
    printf("all: %.1f uA\n", total);
    if (total > 0) {
        printf("lasts %.0f days\n", floor((double)capacity * 1000 / total / 24));
        printf("most: %s (%.0f%%)\n", largest_name, largest / total * 100);
    }
    return 0;
}
```

```output for=ex2.c stream=stdout
core: 10.0 uA
sleeping: 5.0 uA
thermometer: 0.2 uA
radio: 25.0 uA
all: 40.2 uA
lasts 1036 days
most: radio (62%)
```

```output for=ex2.c stream=stdout args="1000" input="core 5000 1 1\n" exit=0
core: 5000.0 uA
all: 5000.0 uA
lasts 8 days
most: core (100%)
```

```output for=ex2.c args="0" input="" exit=2
Usage: ex2 CAPACITY
```

Compare the two tests. A core that is always awake empties the battery in 8 days. If it sleeps nearly all the time, it lasts for almost three years, although a radio has been added. So with a battery, the question is not "how much does it need?", but "how long is it awake?". How to sleep properly comes in Part 18.
:::
:::

::: tip Make it yours
- **A display.** In the simulation, print the target and the room as a bar whenever one of them changes.
- **A schedule.** With an [RTC](17-06-real-time-clock.md), lower the temperature at night. What should happen if the clock has never been set?
- **Calm values.** Real thermometers jump by a tenth. Put a filter from [ADC and DAC](17-07-adc-and-dac.md) between `board_temperature` and `thermostat_step`. Does it belong into `app.c` or into `chip.c`?
- **Heating with PWM.** Let the heating run at half power when only half a degree is missing. For a slow heater, a period of ten seconds is enough.
- **With real parts.** A board with a Cortex-M, a TMP105 or a similar sensor and a 24C02 cost only a few euros. Everything above `board.h` runs on it without a change.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 17.

```quiz
Q: The thermometer does not answer. What should a driver do?
- [ ] wait until it answers :: Then the whole device stands still because of one part.
- [ ] return 0 degrees :: Then the heating runs at full power without an end.
- [x] return `false` after a limit, and let the program above decide :: Yes. Only there does one know what is safe.
why: An error that looks like a value is the most dangerous kind of error.

Q: `float f = 0.1f; if (f == 0.1) ...` Is the condition true?
- [ ] yes, always :: 0.1 is a `double` here, and is rounded differently.
- [x] no, with the usual formats :: Yes. The `float` is less exact, and the difference becomes visible when comparing.
- [ ] It is undefined behaviour :: It is completely defined, only surprising.
why: Compare with a tolerance, or calculate in whole tenths, as the thermostat does.

Q: Which variables must be `volatile`?
- [x] those that a handler or the hardware changes while `main` reads them :: Yes.
- [ ] all global ones :: This would only make the program slower.
- [ ] all in `struct app` :: Only `main` works with them.
why: `volatile` is for changes that the compiler cannot see.

Q: You want to write a new value into the memory so that a power failure can do no harm. What comes last?
- [ ] erasing the old value :: This can wait until much later.
- [ ] the value itself :: Then nobody could tell whether it is complete.
- [x] the sign that the new entry is complete, such as a check number :: Yes.
why: Until then, the old one is valid. After that, the new one is.

Q: `unsigned int a = 5, b = 7; if (a - b > 0) ...`
- [ ] false, because 5 - 7 is negative :: Unsigned numbers cannot be negative.
- [x] true, because the result is a very large number :: Yes. It wraps around.
- [ ] a compiler error :: The compiler does not even have to warn.
why: With times, this circle is useful. With amounts, it is a trap.

Q: An I2C sensor gives a NACK at its address, and an SPI sensor is not connected at all. Which one does the driver notice?
- [x] only the I2C one :: Yes. With SPI, one simply reads FF or 00.
- [ ] both :: SPI has no acknowledgement.
- [ ] neither :: The ninth beat of I2C is just what it is for.
why: With SPI, read a register with a known number first.

Q: What does `static` do in front of a function?
- [ ] It keeps its variables between the calls :: This is `static` in front of a local variable.
- [x] It hides the name from other files :: Yes. So each module can have its own `save`.
- [ ] It puts the function into the RAM :: This would be a section.
why: Hide everything that is not in the header.

Q: A button is pressed once, and the counter goes up by 6. What is the reason, and what helps?
- [ ] a race condition: lock the interrupts :: There is only one reader here.
- [x] bouncing: believe a new level only after some quiet milliseconds :: Yes.
- [ ] a missing pull-up: switch it on :: Then it would count without being touched, too.
why: One press consists of many edges.

Q: 25 MHz clock, prescaler 16, reload value 15,624. How often does the timer come?
- [ ] 1600 times per second :: This is the clock divided by 15,625, without the prescaler.
- [x] 100 times per second :: Yes. 25,000,000 / 16 / 15,625.
- [ ] 99.99 times per second :: With 15,624 + 1, it comes out even.
why: Do not forget the `+ 1`.

Q: A linked list and an array, both with 10,000 numbers. You go through all of them. Which is faster on a PC?
- [ ] the list :: Each element lies somewhere else in the memory.
- [x] the array :: Yes. The cache loads the neighbours along with each element.
- [ ] Both are equally fast, 10,000 steps are 10,000 steps :: The steps are not equally expensive.
why: Counting the steps is only half of the truth.

Q: Where does a DMA buffer belong?
- [ ] into a local variable of the function that starts the transfer :: It is gone when the function ends.
- [x] into a `static` variable, or memory that lives as long as the transfer :: Yes.
- [ ] into the flash :: This only works for sending.
why: The hardware goes on reading after your function has returned.

Q: In a header, there is `int counter = 0;`, and two `.c` files include it. What happens?
- [ ] Each file has its own counter :: This would be so with `static`.
- [ ] nothing, this is right :: The compiler is satisfied, but not the linker.
- [x] The linker reports that `counter` is defined twice :: Yes. In the header, there should be `extern int counter;`.
why: Declare in the header, define in exactly one `.c` file.
```

## Summary [Core]

::: summary
- A device consists of drivers, a border, and a program that knows nothing of registers.
- Extend a library by adding. What others use stays as it is.
- Ask for each part: what happens if it fails? Limit, message, safe side.
- Save after quiet, only if something has changed, and so that the old entry survives until the new one is complete.
- What is difficult to do with a real device (break a sensor, cut the power in the middle of a byte), one can test on the PC.

| Building block | Where it is in the solution |
|---|---|
| measured temperature | `board_temperature`, `thermostat_step` |
| failing sensor | `one_minute` in `app.c` |
| buttons | `one_millisecond`, `button_update` |
| saving after quiet | `changed`, `save` |
| settings without power | `keeper.c` |
| power failure in the middle | `test_power_failure` in `test-app.c` |
:::

Your thermostat can feel, listen and remember. All of it fits into one main loop. But look at `app_round` once more: with each new part, one more question comes in, and one more thing that must not wait. How does one keep order when there are twenty of them? When something urgent has to interrupt something less urgent? Part 18 is about the design of such programs. It begins with the part of the chip that decides who may speak first.
