# Part 16 wrap-up

In November 2023, the space probe Voyager 1 suddenly sent only unreadable data. It was more than 24 billion kilometres away. A command from Earth needed over 22 hours to get there, and the answer just as long to come back.

After months, the engineers found the reason. One of the computers on board prepares all data before they are sent. In it, a single memory chip had failed. A part of the program of this computer was stored exactly there. So it no longer prepared the data properly. Nobody could replace the chip. So the lost code had to go somewhere else. But no other place in the memory was large enough for all of it.

So they cut the code into pieces, and put each piece into a different gap that was still free. Then they had to correct every place in the program that referred to the old addresses. In April 2024, they sent the most important part first, the code that reports the state of the probe. Then they had to wait for two days: one for the way there, and one for the way back. It worked. Voyager 1 reported its state in readable form, for the first time in five months. The code for the scientific data followed in the weeks after.

In a way, these people did by hand what a linker does: decide what lies where, and adapt the addresses. You now know what they were dealing with. In this chapter, a program of your own moves to a new place, too: **your thermostat leaves the PC, and goes onto the chip.** (There, the linker will do the hard part.)

::: goals
- Take a tested library from the PC to a chip without changing it
- Separate a program from its hardware, so that one can test it without the chip
- Write a firmware that is complete, from the vector table to the command line
- Find out who uses the flash and the RAM
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| say why the address of a register needs `volatile`? | [Blink a simulated LED](16-01-blink-a-simulated-led.md) |
| name three things that must be switched on before a peripheral works? | [Inside a microcontroller](16-02-inside-a-microcontroller.md) |
| change bits 4 to 7 of a register, and leave the others alone? | [Registers and bit masks](16-03-registers-and-bit-masks.md) |
| delete one flag in a register with "write 1 to clear"? | [Register hazards](16-04-register-hazards.md) |
| check a register structure with `offsetof`? | [Register structs and vendor headers](16-05-register-structs-and-vendor-headers.md) |
| say why an open input needs a pull-up? | [Datasheets and pins](16-06-datasheets-and-pins.md) |
| build a program for another processor? | [Cross compiling](16-07-cross-compiling.md) |
| name everything that happens before `main`? | [Startup code](16-08-startup-code.md) |
| explain `> ram AT > flash`? | [Linker scripts](16-09-linker-scripts.md) |
| put a function into the RAM, and keep it there? | [Attributes and placement](16-10-attributes-and-placement.md) |
| connect `printf` to a serial port? | [A small C library](16-11-a-small-c-library.md) |
| read a line of a HEX file? | [Images and flashing](16-12-images-and-flashing.md) |
| pass two numbers safely from an interrupt to `main`? | [Interrupt basics](16-13-interrupt-basics.md) |

## Project: thermostat, version 11 [Core]

The goal of this project is a thermostat that runs on the Cortex-M3, without an operating system, and understands commands over its serial port. This is what a conversation with the finished program looks like:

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

void thermostat_tick(struct thermostat *t)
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
    t->room = next_room(t->room, t->heating);
    if (t->elapsed % INTERVAL == 0) {
        history_add(&t->history, t->room);
        report_event(t, EVENT_READING);
    }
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

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles --specs=nano.specs -T chip.ld startup.c chip.c ex1.c app.c print.c device.c history.c ring.c $@; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -DMINUTE_MS=60000 -o thermostat.elf"
$ (printf 'status\ntarget 21.5\nmode frost\nrestart\n'; sleep 0.5; printf 'status\n\004') | board -kernel thermostat.elf | tr -d '\r'
THERMOSTAT 11
status
room 18.0, target 20.0, heating off, mode auto
target 21.5
ok
mode frost
ok
restart
THERMOSTAT 11
Settings kept: target 21.5, mode frost
status
room 18.0, target 21.5, heating off, mode frost
```

(`board` is again the abbreviation for QEMU. How `thermostat.elf` is built follows in the solution. Here, nobody types: `printf` sends the commands. The device sends back each character that it receives, so you see them. `\004` is Ctrl+D, and ends the experiment.)

Notice the last lines. After `restart`, the core begins again at the vector table, and all normal variables are set anew. But the device still knows the target and the mode.

### What moves, and what stays behind

Your version 10 consists of three libraries (`control`, `data`, `support`) and the program itself, in the folder `app`. What of it can go onto the chip?

| Part of version 10 | On the chip? |
|---|---|
| `control`: device, history, ring | yes, without a single change |
| `data`: settings file, journal, report | no, there are no files |
| `support`: log | no, it writes into a file |
| folder `app`: menu, commands, network | no, it needs `printf`, `fgets` and sockets |

That `control` can move is no accident. Since Part 9, this library has contained no `printf`, no file and no clock. It only calculates.

The rest is written anew, in two parts. The first part, everything above the border in this picture, knows what a thermostat does, but not on which device. The second part, below the border, knows the device, but nothing about heating:

```layers alt="ex1.c with the main loop. app.c with commands, print.c with formatting, and the control library. Below, board.h as the border. Then either chip.c with registers, or sim.c for the PC."
**`ex1.c`** | `main` with the main loop
**`app.c`, `print.c`** | commands, messages
**`control`** | `device.c`, `history.c`, `ring.c`, unchanged
**`board.h`** | the border: what we want from any device
**`chip.c`** or **`sim.c`** | registers and interrupt, or the PC
```

This is the idea from [Blink a simulated LED](16-01-blink-a-simulated-led.md), on a larger scale. You can test and debug everything above the border on the PC, with all its tools. Only what is below it needs the chip.

Here is the border:

```c file=board.h
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* What the program wants from the device. There are two versions of it:
   chip.c for the Cortex-M3, and sim.c for the PC. */

/* A simulated minute takes so many milliseconds. A real device: 60000. */
#ifndef MINUTE_MS
#define MINUTE_MS 100
#endif

enum { KEEP_MOST = 16 };                /* so many bytes survive a restart */

void board_start(void);

/* false: the experiment is over. On a finished device, always true. */
bool board_is_on(void);

uint32_t board_ms(void);                /* since the start; overflows */
void board_sleep(void);                 /* until something could have happened */

bool board_read(char *c);               /* never waits. false: nothing there */
void board_write(char c);

void board_heating(bool on);

/* A few bytes that survive a restart, but not switching off. */
void board_keep(const void *data, size_t size);
bool board_kept(void *data, size_t size);       /* false: nothing valid there */

/* Starts the device anew. On the chip, it does not return. */
void board_restart(void);

#endif
```

And here is the main program. It is the same for both:

```c file=ex1.c std=gnu17 with="app.c print.c sim.c device.c history.c ring.c" input="status\n+15\ntarget 21.5\n+30\nrecent\nmode frost\nmode x\ntarget 99\nhelp\nrestart\nstatus\n"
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

::: project 1 The thermostat moves onto the chip
Write version 11 in the folder `my-work/16-99/`. Make three folders in it:

   - `ex1/`: everything that the PC version needs: `ex1.c`, `app`, `print`, `sim.c`, `board.h`, `device`, `history`, `ring`. The chip uses most of these files, too, and takes them from here.
   - `chip/`: what only the chip needs: `chip.c`, `startup.c`, `chip.ld`.
   - `test/`: `test-app.c`.

   (They are separate because the script `try.py` compiles every `.c` file that it finds in `ex1/`.)
 
Copy `device`, `history` and `ring` (`.c` and `.h`) from version 10, or from `code/16-99-wrap-up/`, and do not change them. `board.h` and `ex1.c` are given above.

1. **`print.h` and `print.c`**: `void print(const char *format, ...)`, as in exercise 4 of [A small C library](16-11-a-small-c-library.md). It sends its characters with `board_write`. It knows `%d`, `%u`, `%s`, `%c`, `%%`, and a new one: `%T` prints tenths, so 215 becomes `21.5`.
2. **`app.h` and `app.c`**: `struct app` contains everything that the program remembers: the `struct thermostat`, the time at which the last minute began, and the line that is being typed. `void app_start(struct app *a)` sets *everything* anew, also after a restart, and prints `THERMOSTAT 11`. The start values are 18.0 degrees in the room, target 20.0, and mode auto, as before. The first minute begins at `board_ms()`. `bool app_round(struct app *a)` is one round of the main loop, and never waits. It does two things, in this order:
   - If a minute has passed (`MINUTE_MS`), it calls `thermostat_tick` *once*, takes out all events, and switches the heating.
   - If a character is there, it takes *one*.

   It returns `true` if it has done at least one of the two, and `false` if there was nothing to do. Then `main` calls `board_sleep`.
3. **Lines.** Character 13 or 10 ends a line, 8 or 127 deletes the last character, others below 32 are ignored. An empty line does nothing. A line has at most 40 characters. If it gets longer, the rest is ignored, and at the end of the line, the answer is `too long`.
4. **Commands:**

   | Line | Answer |
   |---|---|
   | `status` | `room 18.0, target 20.0, heating off, mode auto` |
   | `target 21.5` | `ok`, or `not possible`. One or two digits, and perhaps a point with one more digit. Everything else is `not possible`, also no number at all |
   | `mode frost` | `ok`, or `not possible` (only `auto`, `frost`, `off`) |
   | `recent` | the last 5 readings, and in brackets the number and the average of *all* that are kept (`history_summary`): `20.0 21.4 (2 readings, average 20.7)`. Or `no readings yet` |
   | `restart` | calls `board_restart`, and after it `app_start`, because on the PC, `board_restart` returns |
   | any other first word | `status, target N, mode auto\|frost\|off, recent, restart` |

5. **Messages.** When the heating switches: `minute 14: heating off at 20.6`. The number is the temperature before switching, from the event.
6. **Settings that survive.** After each change, `board_keep` stores the `struct settings`. `app_start` fetches them with `board_kept`. If they are there *and make sense* (a known mode, a target within the limits), it uses them, and prints `Settings kept: target 21.5, mode frost`.
7. **`sim.c`**, the board on the PC. The time is a variable that begins at 0. `board_read` delivers the characters of the present line, one after the other. All the rest happens in `board_sleep`, which is only called if there is nothing to do:
   - Normally, it reads the next line from standard input. At the end of the input, `board_is_on` returns `false` from then on.
   - If a line begins with `+`, such as `+30`, it is not passed on. Instead, the next 30 x `MINUTE_MS` calls of `board_sleep` each let *one* millisecond pass. Until this is over, `board_read` has nothing to deliver. So all 30 minutes are finished before the next command.

   `board_write` is `putchar`. `board_keep` copies the bytes into an array (at most `KEEP_MOST`, more are ignored), and `board_kept` copies them back. `board_start`, `board_heating` and `board_restart` have nothing to do here.
8. **`chip.c`**, the board on the Cortex-M3:
   - SysTick comes 1000 times per second. Its handler counts the milliseconds. It also looks at whether the serial port has received a character, and puts it into a ring buffer with 64 places (with your module `ring`). If the ring is full, the character is lost. The registers of the serial port are in `stubs.c` in [A small C library](16-11-a-small-c-library.md), and those of SysTick in [Interrupt basics](16-13-interrupt-basics.md).
   - `board_read` locks the interrupts, takes a character out of the ring, and unlocks. Then it sends the character back to the terminal, so that people see what they type.
   - For our experiments: if the character is 4 (Ctrl+D), `board_is_on` returns `false` from then on. Then `main` returns, and `reset` calls the function `stop`, which ends QEMU.
   - `board_sleep` is `wfi`. LED 0 shows the heating (bit 0 at `0x40028000`).
   - The kept settings lie in `.noinit`, with a check number.
   - `board_restart` writes `0x05FA0004` to the register at `0xE000ED0C`. This is how one asks a Cortex-M for a reset.
9. **`startup.c` and `chip.ld`** for 32 KB of flash and 8 KB of RAM. The linker must refuse if less than 2 KB are left for the stack.
10. **`test-app.c`**: tests with `assert` for `app.c`. For this, it contains a third version of all the functions in `board.h` that `app.c` and `print.c` use. They only read and write variables: `board_ms` returns the variable `now`, `board_write` appends to an array, and so on. So a test can set the time as it likes. One test begins with `now = 0u - MINUTE_MS`, so that the milliseconds overflow after one minute, and checks that the heating switches in minutes 1 and 14 all the same. Build it on the PC, in the folder `test`:

   ```
   gcc -std=gnu17 -Wall -Wextra -g -fsanitize=address,undefined -I ../ex1 test-app.c ../ex1/{app,print,device,history,ring}.c -o test-app
   ```

Begin with 1, 2 and 7, and test on the PC: in the folder of the book, `python3 tools/try.py 16-99 1`. (It compiles all `.c` files in `ex1/`.) Only when this works do you go on with the chip.

With these lines as input,

```text
status
+15
target 21.5
+30
recent
mode frost
mode x
target 99
help
restart
status
```

the version for the PC should print this:

```output for=ex1.c stream=stdout
THERMOSTAT 11
room 18.0, target 20.0, heating off, mode auto
minute 1: heating on at 18.0
minute 14: heating off at 20.6
ok
minute 16: heating on at 20.4
minute 25: heating off at 22.2
minute 38: heating on at 20.9
minute 44: heating off at 22.1
20.0 21.4 21.6 21.5 (4 readings, average 21.1)
ok
not possible
not possible
status, target N, mode auto|frost|off, recent, restart
THERMOSTAT 11
Settings kept: target 21.5, mode frost
room 18.0, target 21.5, heating off, mode frost
```

::: hint
Step 2: `board_ms() - a->last_minute >= MINUTE_MS`, and then `a->last_minute += MINUTE_MS`. You know this pattern from [Interrupt basics](16-13-interrupt-basics.md).
:::

::: hint
Step 4: `settings_set_target` wants a `double`. Read the digits by hand into tenths, and pass on `tenths / 10.0`. `strtod` would work, but it is large.
:::

::: hint
Step 8: the ring is changed by the handler *and* by `main`. In the handler, nobody can interrupt you. In `board_read`, lock the interrupts, take the character out, unlock.
:::

::: hint
Step 9: `device.c` uses `assert`. On the chip, this calls the function `__assert_func(const char *file, int line, const char *function, const char *condition)`. The one from the library brings `fprintf` with it. Write one of your own that only contains an endless loop.
:::

::: solution
### The part that runs everywhere

First `print`. It is nearly your `tiny_printf`:

```c file=print.h
#ifndef PRINT_H
#define PRINT_H

/* A small printf for the board. Knows only:
   %d int   %u unsigned int   %s text   %c character   %% percent sign
   %T int in tenths: 215 becomes 21.5 */
void print(const char *format, ...);

#endif
```

```c file=print.c part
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

Then the heart, `app`:

```c file=app.h
#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>
#include "device.h"

enum { APP_LINE = 40 };

/* Everything that the program remembers. */
struct app {
    struct thermostat thermostat;
    uint32_t last_minute;               /* when the last minute began, in ms */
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
#include "print.h"

enum { ENTER = 13, NEW_LINE = 10, BACKSPACE = 8, DELETE = 127, RECENT = 5 };

struct command {
    const char *name;
    void (*run)(struct app *a, const char *rest);
};

static void keep(const struct app *a)
{
    board_keep(&a->thermostat.settings, sizeof a->thermostat.settings);
}

static void status(struct app *a, const char *rest)
{
    const struct thermostat *t = &a->thermostat;

    (void)rest;
    print("room %T, target %T, heating %s, mode %s\n", t->room, t->settings.target,
          t->heating ? "on" : "off", mode_name(t->settings.mode));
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
    keep(a);
    print("ok\n");
}

static void mode(struct app *a, const char *rest)
{
    for (int m = 0; m < MODE_COUNT; m++) {
        if (strcmp(rest, mode_name((enum mode)m)) == 0) {
            a->thermostat.settings.mode = (enum mode)m;
            keep(a);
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

void app_start(struct app *a)
{
    struct settings kept;

    *a = (struct app){
        .thermostat = {
            .settings = {.target = START_TARGET, .mode = MODE_AUTO},
            .room = START_ROOM
        },
        .last_minute = board_ms()
    };
    print("THERMOSTAT 11\n");
    if (board_kept(&kept, sizeof kept) && kept.mode < MODE_COUNT
        && kept.target >= TARGET_MIN && kept.target <= TARGET_MAX) {
        a->thermostat.settings = kept;
        print("Settings kept: target %T, mode %s\n", kept.target, mode_name(kept.mode));
    }
    board_heating(false);
}

bool app_round(struct app *a)
{
    bool busy = false;
    char c = 0;

    if (board_ms() - a->last_minute >= MINUTE_MS) {
        a->last_minute += MINUTE_MS;
        thermostat_tick(&a->thermostat);
        handle_events(a);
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

- **Everything is in `struct app`.** There are no hidden variables in the file. So `app_start` can set everything anew with one assignment, and each test begins with a fresh one.
- **`app_round` takes one minute and one character at most.** If the program was late, `last_minute` grows by one minute only, and the next round catches up with the next one. Nothing is lost, and between two of them, a character still gets its turn.
- **The kept settings are checked, although a check number protects them.** A new version of the program could have a different `struct settings`. Then the check number would be right, and the content would be senseless.

### The board on the PC

```c file=sim.c std=gnu17 part
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"

/* The board on the PC. The input comes from stdin. Time stands still, until a
   line such as +30 lets 30 minutes pass. */

static char line[200];
static size_t place;
static uint32_t now;
static uint32_t waiting;                /* so many ms are still to pass */
static bool ended;

static unsigned char kept[KEEP_MOST];
static size_t kept_size;

void board_start(void)
{
}

bool board_is_on(void)
{
    return !ended;
}

uint32_t board_ms(void)
{
    return now;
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
    if (line[0] == '+') {
        waiting = (uint32_t)strtoul(line + 1, NULL, 10) * MINUTE_MS;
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

void board_keep(const void *data, size_t size)
{
    if (size <= sizeof kept) {
        memcpy(kept, data, size);
        kept_size = size;
    }
}

bool board_kept(void *data, size_t size)
{
    if (size != kept_size) {
        return false;
    }
    memcpy(data, kept, size);
    return true;
}

void board_restart(void)
{
}
```

### The board on the chip

```c file=chip.c std=gnu17 part
#include <string.h>
#include "board.h"
#include "ring.h"

#define UART_DATA       (*(volatile uint32_t *)0x40004000)
#define UART_STATE      (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL    (*(volatile uint32_t *)0x40004008)
#define UART_DIVIDER    (*(volatile uint32_t *)0x40004010)
#define LEDS            (*(volatile uint32_t *)0x40028000)
#define SYSTICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD    (*(volatile uint32_t *)0xE000E014)
#define SYSTICK_VALUE   (*(volatile uint32_t *)0xE000E018)
#define RESET_CONTROL   (*(volatile uint32_t *)0xE000ED0C)

enum { SENDER_FULL = 1u << 0, RECEIVED = 1u << 1, BOTH_ON = 3 };
enum { CLOCK = 25000000, BAUD = 115200, LED0 = 1u << 0, END = 4 };
enum { INPUT = 64 };

_Static_assert(RING_SIZE_OK(INPUT), "INPUT must be a power of two");

/* Shared with the interrupt. */
static volatile uint32_t ms;
static volatile char input[INPUT];
static struct ring input_ring;          /* only with interrupts locked */

static bool on = true;

/* Nobody clears this at the start. After switching on, it contains anything. */
__attribute__((section(".noinit"))) static struct {
    uint32_t size;
    uint32_t check;
    unsigned char data[KEEP_MOST];
} kept;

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
    if (UART_STATE & RECEIVED) {
        char c = (char)UART_DATA;
        unsigned int place = 0;

        if (ring_put(&input_ring, INPUT, &place)) {
            input[place] = c;
        }
    }
}

void board_start(void)
{
    UART_DIVIDER = CLOCK / BAUD;
    UART_CONTROL = BOTH_ON;
    SYSTICK_LOAD = CLOCK / 1000 - 1;
    SYSTICK_VALUE = 0;
    SYSTICK_CONTROL = 7;                /* on, interrupt, clock of the core */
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

/* A simple check number. It must also notice a RAM full of zeros. */
static uint32_t check_of(uint32_t size)
{
    uint32_t check = 0x7E57 + size;

    for (uint32_t i = 0; i < size; i++) {
        check = check * 31 + kept.data[i];
    }
    return check;
}

void board_keep(const void *data, size_t size)
{
    if (size <= KEEP_MOST) {
        memcpy(kept.data, data, size);
        kept.size = size;
        kept.check = check_of(size);
    }
}

bool board_kept(void *data, size_t size)
{
    if (kept.size != size || size > KEEP_MOST || kept.check != check_of(size)) {
        return false;
    }
    memcpy(data, kept.data, size);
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

Three places deserve a second look:

- **`input` and `input_ring` are shared** by the handler and `board_read`. `board_read` locks for a few instructions only. The echo comes after unlocking, because sending takes much longer.
- **Looking at the serial port once per millisecond** is enough for a person who types. A program that sends 115,200 bits per second delivers up to 11 characters in this time, and most of them would be lost. (QEMU waits politely until the last one has been fetched. A real cable does not.) For this, the port needs an interrupt of its own. This is a topic of Part 18.
- **The check number begins with `0x7E57 + size`,** and not with 0. Otherwise, a RAM full of zeros would look like valid settings.

```c file=startup.c std=gnu17 part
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

__attribute__((section(".vectors"), used))
static const union {
    const void *stack;
    void (*function)(void);
} vectors[16] = {
    [0] = {.stack = &stack_top}, [1] = {.function = reset},
    [2] = {.function = nmi}, [3] = {.function = fault},
    [4] = {.function = fault}, [5] = {.function = fault}, [6] = {.function = fault},
    [11] = {.function = svc}, [14] = {.function = pendsv}, [15] = {.function = systick}
};
```

```c file=chip.ld part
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

`.noinit` stands behind `.bss`. So the loop in `reset` ends before it, and does not touch it.

### Building and trying it

The first command is long, and best kept in a Makefile. (Here, all files lie in one folder. With the folders from above, add `ex1/` and `chip/` in front of the names, and `-I ex1` for the headers.) `-DMINUTE_MS=20` means that a minute takes only 20 milliseconds, so that we do not have to wait for long.

```console needs="qemu-system-arm" setup="board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles --specs=nano.specs -DMINUTE_MS=20 -T chip.ld startup.c chip.c ex1.c app.c print.c device.c history.c ring.c -o fast.elf
$ (sleep 1.5; printf '\004') | board -trace 'led_change*' -kernel fast.elf 2>&1 | grep -o -E 'minute.*[0-9]|USERLED0.*%' | tail -n +3 | head -6
minute 1: heating on at 18.0
USERLED0' color:green intensity 0% -> 100%
minute 14: heating off at 20.6
USERLED0' color:green intensity 100% -> 0%
minute 26: heating on at 19.4
USERLED0' color:green intensity 0% -> 100%
```

With `-trace`, QEMU reports each change of a lamp. It goes on and off together with the heating. (`tail` and `head` cut out the first six lines after the start.)

### The tests

```c file=test-app.c std=gnu17 with="app.c print.c device.c history.c ring.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "board.h"

/* A board that consists only of variables. */
static char out[4000];
static size_t out_length;
static const char *in = "";
static uint32_t now;
static bool heating;
static struct settings kept;
static bool any_kept;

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

void board_keep(const void *data, size_t size)
{
    assert(size == sizeof kept);
    memcpy(&kept, data, size);
    any_kept = true;
}

bool board_kept(void *data, size_t size)
{
    assert(size == sizeof kept);
    memcpy(data, &kept, size);
    return any_kept;
}

void board_restart(void)
{
}

/* Types the text, and checks the complete answer. */
static void expect(struct app *a, const char *text, const char *answer)
{
    in = text;
    out_length = 0;
    out[0] = '\0';
    while (app_round(a)) {
        /* until there is nothing left to do */
    }
    if (strcmp(out, answer) != 0) {
        printf("typed:    %s\nexpected: %s\ngot:      %s\n", text, answer, out);
    }
    assert(strcmp(out, answer) == 0);
}

static void test_lines(void)
{
    struct app a;

    any_kept = false;
    app_start(&a);
    expect(&a, "tarx\bget 21.5\r\n", "ok\n");
    assert(a.thermostat.settings.target == 215);
    expect(&a, "target 4.9\n", "not possible\n");
    expect(&a, "target 21.55\n", "not possible\n");
    expect(&a, "target\n", "not possible\n");
    expect(&a, "\b\b\x7f\n\n", "");
    expect(&a, "0123456789012345678901234567890123456789x\n", "too long\n");
    expect(&a, "mode off\n", "ok\n");
}

static void test_time(void)
{
    struct app a;

    any_kept = false;
    now = 0u - MINUTE_MS;                       /* overflows after one minute */
    app_start(&a);
    expect(&a, "", "");
    now += MINUTE_MS;
    expect(&a, "", "minute 1: heating on at 18.0\n");
    assert(heating);
    now += 12 * MINUTE_MS;                      /* nobody looked for so long */
    expect(&a, "", "");
    assert(a.thermostat.elapsed == 13);
    now += MINUTE_MS;
    expect(&a, "", "minute 14: heating off at 20.6\n");
    assert(!heating);
}

static void test_restart(void)
{
    struct app a;

    any_kept = false;
    app_start(&a);
    expect(&a, "mode frost\nrestart\n",
           "ok\nTHERMOSTAT 11\nSettings kept: target 20.0, mode frost\n");
    kept.target = 9999;                         /* damaged: do not believe it */
    app_start(&a);
    assert(a.thermostat.settings.target == START_TARGET);
}

int main(void)
{
    test_lines();
    test_time();
    test_restart();
    printf("all tests passed\n");
    return 0;
}
```

```output for=test-app.c
all tests passed
```

In `test_time`, the clock begins one minute before its overflow. A real device would reach this moment after 49 days. The test needs a few microseconds.
:::
:::

::: in-firmware What is still missing for a real device
- **The temperature is calculated, not measured.** A real one comes from a sensor, over a bus such as I2C (Part 18). And the heating needs a pin and behind it a switch for large currents.
- **The settings survive a restart, but not switching off.** For this, they must go into the flash (Part 19).
- **Nobody watches over the program.** If it hangs, it hangs for ever. A watchdog restarts it (Part 19).

None of these changes `app.c` or `control`. All of it happens below the border.
:::

## Who needs the room? [Core]

How much of the chip does the program need?

```console setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles --specs=nano.specs -T chip.ld startup.c chip.c ex1.c app.c print.c device.c history.c ring.c $@; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -DMINUTE_MS=60000 -o thermostat.elf"
$ arm-none-eabi-size thermostat.elf
   text	   data	    bss	    dec	    hex	filename
   6092	      4	    816	   6912	   1b00	thermostat.elf
$ arm-none-eabi-nm thermostat.elf | grep -c '__aeabi_d'
11
```

About 6 KB of flash and less than 1 KB of RAM, without the stack. The whole program is smaller than the few lines with `printf` in [A small C library](16-11-a-small-c-library.md).

And yet, there is a surprise in it. The second command counts functions whose names begin with `__aeabi_d`. These calculate with `double`, because this core can only calculate with whole numbers. Why are they there? Because of *one* line: `settings_set_target` takes its number as a `double`. On the PC, nobody noticed. Who takes how much? Let us write a tool for this.

::: exercise 2 The list of the largest
`arm-none-eabi-nm -S thermostat.elf` prints one line for each name: address, size, kind, name, for example `00000478 00000140 T app_round`. The first two numbers are hexadecimal.

Write `ex2.c`. `./ex2 N` reads this from standard input, and prints the N largest things, the largest one first: size (decimal, 6 places), memory (9 places, from the left), name, with one space between them. For equal sizes, the name decides, in the order of `strcmp`. At the end, there are two sums, over *all* things, also those that are not in the list:

```text
   712 ram       app
   634 flash     __aeabi_dsub
   320 flash     app_round
flash 958, ram 716
```

- The letter says where it lies: `T`, `R`, `W` and `V` mean flash, `B` means ram, and `D` means `flash+ram`, because its starting value needs flash as well. It counts in both sums. Small letters mean the same as capital ones (`nm` uses them for `static` things). Lines with other letters are skipped.
- Lines that do not consist of these four parts are skipped. (`nm` prints names without a size as well.)
- Several names can belong to the same address, for example with `alias`. Only the first of them that was not skipped counts.

At most 1000 things, names up to 60 characters (longer ones are cut off). N from 1 to 1000. Wrong use: `Usage: ex2 N` on stderr and 2. More than 1000 things: `too many` on stderr and 1.

::: hint
`sscanf(line, "%x %x %c %60s", ...) == 4`. For a line without a size, the second number is missing. But careful: in `00000040 B data`, `B` is a hexadecimal digit, too. Then the third part is `d`, and the name is `ata`! So also check that the second number has 8 digits, for example by reading it as text first.
:::

::: hint
`qsort` with a function that compares first the size, and then the name.
:::

::: solution
```c file=ex2.c std=gnu17 args="3" input="20002000 B stack_top\n00000964 0000027a T __aeabi_dsub\n00000964 0000027a T __subdf3\n20000054 000002c8 b app\n00000478 00000140 T app_round\n20000000 00000004 d on\n00000040 B data\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 1000, NAME = 61, DIGITS = 8 };

struct thing {
    unsigned int address;
    unsigned int size;
    bool in_flash;
    bool in_ram;
    char name[NAME];
};

/* false if the line is to be skipped. */
static bool parse(const char *line, struct thing *t)
{
    char size[DIGITS + 2] = "";
    char kind = 0;

    if (sscanf(line, "%x %9s %c %60s", &t->address, size, &kind, t->name) != 4
        || strlen(size) != DIGITS || sscanf(size, "%x", &t->size) != 1) {
        return false;
    }
    kind = (char)toupper((unsigned char)kind);
    t->in_flash = strchr("TRWVD", kind) != NULL;
    t->in_ram = strchr("BD", kind) != NULL;
    return t->in_flash || t->in_ram;
}

static bool known(const struct thing *things, int count, unsigned int address)
{
    for (int i = 0; i < count; i++) {
        if (things[i].address == address) {
            return true;
        }
    }
    return false;
}

static int by_size(const void *a, const void *b)
{
    const struct thing *x = a;
    const struct thing *y = b;

    if (x->size != y->size) {
        return x->size > y->size ? -1 : 1;
    }
    return strcmp(x->name, y->name);
}

int main(int argc, char *argv[])
{
    static struct thing things[MOST];
    char line[300];
    char *end = NULL;
    long wanted = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    unsigned int flash = 0;
    unsigned int ram = 0;
    int count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || wanted < 1 || wanted > MOST) {
        fprintf(stderr, "Usage: ex2 N\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        struct thing t = {0};

        if (!parse(line, &t) || known(things, count, t.address)) {
            continue;
        }
        if (count == MOST) {
            fprintf(stderr, "too many\n");
            return 1;
        }
        things[count] = t;
        count++;
        flash += t.in_flash ? t.size : 0;
        ram += t.in_ram ? t.size : 0;
    }
    qsort(things, (size_t)count, sizeof things[0], by_size);
    for (int i = 0; i < count && i < wanted; i++) {
        const struct thing *t = &things[i];

        printf("%6u %-9s %s\n", t->size,
               t->in_flash && t->in_ram ? "flash+ram" : t->in_ram ? "ram" : "flash", t->name);
    }
    printf("flash %u, ram %u\n", flash, ram);
    return 0;
}
```

```output for=ex2.c stream=stdout
   712 ram       app
   634 flash     __aeabi_dsub
   320 flash     app_round
flash 958, ram 716
```

```output for=ex2.c args="0" input="" exit=2
Usage: ex2 N
```

And now with the real file:

```console setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles --specs=nano.specs -T chip.ld startup.c chip.c ex1.c app.c print.c device.c history.c ring.c $@; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -DMINUTE_MS=60000 -o thermostat.elf; gcc -std=gnu17 ex2.c -o ex2"
$ arm-none-eabi-nm -S thermostat.elf | ./ex2 7
   712 ram       app
   634 flash     __aeabi_dsub
   630 flash     __adddf3
   596 flash     __aeabi_dmul
   464 flash     __aeabi_ddiv
   442 flash     strcmp
   320 flash     app_round
flash 6636, ram 817
```

Of the six largest things in the flash, four only exist because of the `double`: `__aeabi_dsub`, `__adddf3`, `__aeabi_dmul` and `__aeabi_ddiv`. Together with the smaller ones for comparing and converting, they need about 2 KB, a third of the whole program. (The sum is not exactly that of `size`: gaps, texts and constants without a name are missing. And the functions for adding and subtracting overlap a little.)
:::
:::

::: tip Make it yours
- **Without `double`.** Add a function `settings_set_tenths` to `control`, and use it on the chip. How much smaller does the program get? The linker removes the old one by itself, because of the option `-Wl,--gc-sections`.
- **A second lamp** that blinks once per second as a sign of life. Where does this belong: above or below the border?
- **The reason for the restart.** Keep a counter in `.noinit`, and show it in `status`.
- **How deep is the stack?** Paint it, as in [Startup code](16-08-startup-code.md), and add a command `stack`.
- **On a real board.** If you have one, only `chip.c` and `chip.ld` have to be written anew, and `reset` in `startup.c` perhaps has to set the clock. Expect most of the work at the serial port: clock, pins, speed.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 16.

```quiz
Q: The thermostat runs on the PC. On the chip, nothing at all appears. What do you check first?
- [ ] the calculation in `device.c` :: It is the same on both, and tested on the PC.
- [x] whether the program gets to `main` at all: vector table, `reset`, serial port :: Yes. Only the part below the border is new.
- [ ] whether the C standard is the same :: The compiler would have complained.
why: This is the use of a border: it divides the places at which you have to search.

Q: `static int count;` at the top of a file. What is its value when `main` begins?
- [ ] anything, as with local variables :: Static variables are different.
- [x] 0, on the chip only if the startup code clears `.bss` :: Yes. C promises it, and somebody has to do it.
- [ ] 0, as the RAM is empty after switching on :: It contains anything.
why: On the PC, the kernel and the library do this work.

Q: `uint8_t a = 200, b = 100;` What is `a + b`?
- [ ] 44 :: This is what you get when you store the sum in a `uint8_t` again.
- [ ] undefined :: Nothing overflows here.
- [x] 300 :: Yes. Both become `int` before adding.
why: Small types are converted to `int` in every calculation.

Q: Which line sets bit 5 of a normal control register, and leaves all other bits alone?
- [ ] `REG = 1u << 5;` :: This sets all others to 0.
- [ ] `REG &= 1u << 5;` :: This deletes all others.
- [ ] `REG ^= 1u << 5;` :: This inverts the bit. If it was 1, it is 0 now.
- [x] `REG |= 1u << 5;` :: Yes. As long as no interrupt changes the same register.
why: `|=` sets, `&= ~` deletes, `^=` inverts.

Q: In some registers, one deletes a flag by writing a 1 to it. How do you delete only flag 5 there?
- [x] `REG = 1u << 5;` :: Yes. The zeros do nothing here.
- [ ] `REG |= 1u << 5;` :: This writes back a 1 for every flag that is set, and deletes them all.
- [ ] `REG &= ~(1u << 5);` :: This deletes all the others, and not flag 5.
why: Look into the manual for how each register is meant (`rc_w1`).

Q: A struct with `uint8_t`, `uint32_t`, `uint8_t`, in this order. What is its `sizeof` on a Cortex-M3?
- [ ] 6 :: This would be so with `packed`.
- [ ] 8 :: Possible if the two small members stood next to each other.
- [x] 12 :: Yes. 1 + 3 padding + 4 + 1 + 3 padding.
why: Put the large members first, and it becomes 8.

Q: In a handler: `ticks++`. In `main`: `if (ticks > 100) ticks = 0;`. What can go wrong?
- [ ] nothing, `ticks` is `volatile` :: `volatile` does not protect against interruption.
- [x] A tick between the comparison and the assignment is lost :: Yes. Its `++` is overwritten by the 0.
- [ ] a stack overflow :: Nothing is called here.
why: Let only one side write, and calculate with differences.

Q: `const int table[1000]` and `int table[1000]`, both with starting values. What is the difference on a chip?
- [ ] none :: On the PC, one hardly notices it.
- [x] The first one needs 4000 bytes of flash, the second one 4000 bytes of flash and 4000 bytes of RAM :: Yes. `.rodata` and `.data`.
- [ ] The first one is faster :: This depends on the chip.
why: `const` is the cheapest way to save RAM.

Q: A linked list of 1000 elements, and a sorted array of 1000. Where do you find a certain value with the fewest comparisons?
- [ ] in the list :: There, one has to go from one to the next, on average 500.
- [ ] no difference :: The list cannot jump to its middle.
- [x] in the array, with binary search :: Yes. About 10 comparisons.
why: 2 to the power of 10 is 1024.

Q: `char *p = malloc(10); p = realloc(p, 20);` What is wrong with it?
- [ ] `realloc` always deletes the content :: It keeps it.
- [x] If `realloc` fails, `p` becomes `NULL`, and the old block can never be freed :: Yes. Take a second variable.
- [ ] The size must be a multiple of 8 :: Any size is allowed.
why: First check the result, then assign it.

Q: Two threads on the PC, or `main` and an interrupt on the chip. For which one can you *not* use a mutex?
- [ ] for the threads :: This is what it was made for.
- [x] for the interrupt :: Yes. The handler cannot wait: `main`, which holds the mutex, is standing still.
- [ ] for both :: Threads can wait.
why: On the chip, one locks the interrupts for a few instructions.

Q: The BIN file of your firmware is 512 MB large. What do you look at?
- [ ] the optimisation level :: It never makes such a difference.
- [ ] unused functions :: So much code does not exist.
- [x] the column PhysAddr in `readelf -l` :: Yes. A section is stored in the RAM, probably because `AT > flash` is missing.
why: A BIN file has to fill every gap.
```

## Summary [Core]

::: summary
- A library that only calculates runs everywhere. Keep hardware, files and output out of it.
- One header file is the border to the device. Below it, there are several versions: chip, PC, test.
- The main loop never waits. Each round does a little, and if there is nothing to do, it sleeps.
- `.noinit` with a check number survives a restart. But check the content all the same.
- `nm -S` and `size` show who needs the room. One `double` can cost about 2 KB.

| Building block | Where it is in the solution |
|---|---|
| border to the hardware | `board.h` |
| main loop that never waits | `app_round`, `main` |
| handler and ring buffer | `systick`, `board_read` in `chip.c` |
| settings after a restart | `board_keep`, `board_kept` |
| room for the stack | `ASSERT` in `chip.ld` |
| test with an overflow | `test_time` in `test-app.c` |
:::

Your program now lives on a chip, but it notices little of the world around it. It knows one timer, one serial port and one lamp. In Part 17, it learns to deal with the world: buttons that bounce, motors with adjustable speed, voltages that it measures itself. It begins with the simplest thing that a chip can do: switching a pin on and off.
