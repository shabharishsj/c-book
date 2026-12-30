# Part 14 wrap-up

Monday morning. A machine stands still, and its red light is on. You connect your laptop and ask it what happened. It has written everything down, as it should. This is what you see:

```
07:58 door closed
07:59 door open
07:59 door closed
```

The motor stopped on Saturday night, but the electronics went on writing. Since then, the cleaners have been here, and the first workers. The memory for messages was full long ago, and each new message has overwritten an old one. What you are looking for was there. Now there is a message about a door in its place.

You know this kind of memory: it is a ring buffer, and it did exactly what it was built for. But somebody should have asked two questions beforehand: *how far back* must it reach? And what happens when it matters? In this wrap-up, your thermostat gets such a memory of its own, and you decide.

::: goals
- Put a ring buffer into the thermostat as a module, and use it three times
- Separate the part that notices something from the part that deals with it
- Choose the right way of storing for a task
- Combine two of them: count with a hash table, and choose with a heap
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| say how the work of two nested loops grows, and one after the other? | [Counting the work](14-01-counting-the-work.md) |
| explain why an array grows by a factor? | [Dynamic array](14-02-dynamic-array.md) |
| remove a node with a pointer to the arrow? | [Linked list](14-03-linked-list.md) |
| hang one thing into two lists, without `malloc`? | [Doubly linked and intrusive lists](14-04-doubly-linked-and-intrusive-lists.md) |
| check brackets with a stack? | [Stacks and queues](14-05-stacks-and-queues.md) |
| tell a full ring from an empty one, in three ways? | [Ring buffer](14-06-ring-buffer.md) |
| say why a hash table still has to compare the keys? | [Hash table](14-07-hash-table.md) |
| walk through a tree in three orders? | [Trees](14-08-trees.md) |
| calculate the parent of place 10 in a heap? | [Balanced trees and heaps](14-09-balanced-trees-and-heaps.md) |
| write a binary search that is right at both ends? | [Searching](14-10-searching.md) |
| say when insertion sort is the best choice? | [Sorting](14-11-sorting.md) |
| find a circle in a graph? | [Graphs](14-12-graphs.md) |

## Which one do I take? [Core]

Here is the whole part in one table. Ask first what you do *most often*. The last column says what this costs, each time you do it:

| Most often, you ... | Take | Cost |
|---|---|---|
| go through everything, or need number i | array | O(1) for one element |
| add at the end | dynamic array | O(1) on average (amortised) |
| look for an exact key | hash table | O(1) on average |
| look for keys *and* need the order, with many changes | balanced tree | O(log n) |
| search in data that hardly changes | sorted array | O(log n) |
| need the smallest or most urgent one | heap | O(log n) |
| need the newest one first | stack | O(1) |
| need the oldest one first, with an upper limit | ring buffer | O(1) |
| let things change between groups | intrusive list | O(1) |
| ask who is connected with whom | graph | O(n + m) for a search |

And if you are not sure: begin with an array. In a module with a clean interface, you can exchange the inside later without anybody noticing it.

## Project: thermostat, version 9 [Core]

The thermostat has had a small ring since Part 5: the last twelve readings. It works, but it has two weaknesses. It counts all readings in an `int`, and after about 2 billion of them, this counter overflows, which is undefined behaviour. (With a reading every ten minutes, this takes 40,000 years. But a device with 1000 readings per second gets there in 25 days.) An `unsigned int` may wrap around to 0. But then `counter % size` only goes on without a jump if the size is a power of two, and 12 is none. In addition, the arithmetic is written into `history.c`, although other parts could use it as well.

In this version, the ring becomes a module of its own, and is used in three places:

```layers alt="Three rings with the same module. history: 128 readings, the oldest is given up. events: 8 events, new ones are refused if it is full. recorder: 16 notes, the oldest is given up."
`history` | 128 readings | if full: give up the oldest one
`events` | 8 events | if full: refuse the new one, and count it
`recorder` | 16 notes | if full: give up the oldest one
```

### A module without data

The three rings store quite different things: numbers, events and texts. How can one module serve all of them, without `void *` and without a macro for each type? By taking care only of the *arithmetic*. The module knows nothing about the array. It only says at which **place** something belongs:

```c file=ring.h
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

The array remains with the user. Storing a reading is then one line:

```c
h->readings[ring_put_over(&h->ring, HISTORY)] = value;
```

The compiler still checks the types, and the module can be used on a chip.

### Who notices it, and who deals with it

Until now, `thermostat_tick` returned a number with flags: "the heating was switched", "a reading was stored". The caller had to look at it at once, and find out the details by itself. In Part 16, an *interrupt* will call this function, every minute. An interrupt cannot return anything to anybody.

So now it puts messages into a queue. Somebody else takes them out when they have time:

```flow alt="thermostat_tick notices something, puts an event into the ring events. The commands take events out, print them, write the journal and the log, and note them in the recorder."
`thermostat_tick` notices something -> ring `events` -> `handle_events` takes it out -> screen, journal, log, recorder
```

Each event contains everything that is needed later: what happened, in which minute, and which temperature the room had *at that moment*. This is important. When somebody deals with the event, the temperature may already be another one.

::: project 1 A ring for three
Write version 9 in the folder `my-work/14-99/thermostat/`. Begin with your version 8, or with the solution from [Part 12](12-99-wrap-up.md) (its files are in `code/12-99-wrap-up/`). The steps, each with a commit:

1. **The module `ring`** in the library `control`, with `ring.h` from above. First write its test, with a small size such as 4. Let the counters begin shortly before `UINT_MAX`, for example with `struct ring r = {.in = 0u - 2u, .out = 0u - 2u};`. Then the test also covers the wrap-around.
2. **`history`** uses it. `HISTORY` becomes 128, and a `_Static_assert` checks that it is a power of two. A new function `unsigned int history_total(const struct history *h)` returns how many readings there have ever been, also those that are gone. The command `history` needs it to calculate the time of each reading.
3. **The command `history`** still shows only the last 12 readings. But the last line is about all that are kept, and says how many: `60 readings: lowest 19.5, highest 20.5, average 20.0`.
4. **The events.** This goes into `device.h`:

   ```c
   enum event_kind { EVENT_HEATING_ON, EVENT_HEATING_OFF, EVENT_READING };

   struct event {
       enum event_kind kind;
       int minute;                 /* since the start */
       int room;                   /* on or off: before switching. Reading: its value */
   };

   enum { EVENTS = 8 };            /* so many can wait */

   void thermostat_tick(struct thermostat *t);

   /* Takes out the oldest event. false if there is none. */
   bool thermostat_next_event(struct thermostat *t, struct event *e);
   ```

   The array `events` and its ring `events_ring` become members of `struct thermostat`. In `commands.c`, a new function `handle_events` is called after each minute, and takes out events until there are none. For a reading, it writes the journal and the log. For switching, it writes the log, prints the line on the screen as before, and adds a note to the recorder.
5. **The flight recorder**, a module `recorder` in `app`:

   ```c
   enum { NOTES = 16, NOTE = 40 };     /* so many notes, so long at most */

   void recorder_add(struct recorder *r, int minute, const char *format, ...);
   ```

   `format` and the rest are as with `printf`, and `minute` is the simulated minute since the start. It is the kind of function that you wrote in [Variadic functions](10-10-variadic-functions.md). Noted are: `heating on at 18.0`, `heating off at 20.6`, `target 21.5`, `mode frost`. The new command `recent` prints one line for each note, with the time in front: `06:01 heating on at 18.0`. (Help text: `what has happened lately?`, in the table directly behind `report`.) If there are none, it prints `Nothing has happened yet.` If older ones were given up, `lost` says how many, and the first line is, for example, `(50 older notes are gone)`.
6. **The version** is 9.0.0, and the title `THERMOSTAT 9`.

Everything else stays as it was. For the check script, copy everything into one folder again. In the Linux terminal, in `my-work/14-99/`:

```
mkdir -p ex1 && cp thermostat/{support,control,data}/{src,include}/* thermostat/app/*.[ch] ex1/
```

Then `python3 ../../tools/try.py 14-99 1`. It gives the program some commands, and compares the output with that of the solution. It does not look inside, so your own tests are important.

::: hint
`ring_place(&h->ring, HISTORY, i)` gives the place of the entry number `i`, counted from the oldest one. So `history_get` becomes a single line.
:::

::: hint
In `thermostat_tick`, first increase `elapsed`, and then report. Otherwise, the minute in the event is too small by one.
:::

::: hint
For `recorder_add`, use `vsnprintf`. It cuts off a text that is too long, and never writes behind the end.
:::

::: solution
`ring.c`:

```c file=ring.c part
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

`history.h` and `history.c`:

```c file=history.h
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

```c file=history.c part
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

In `device.h`, there are the lines from step 4, and at the end of `struct thermostat`, the array and its ring:

```c
    struct event events[EVENTS];
    struct ring events_ring;
```

`device.c`:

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

The recorder:

```c file=recorder.h
#ifndef RECORDER_H
#define RECORDER_H

#include "ring.h"

enum { NOTES = 16, NOTE = 40 };

_Static_assert(RING_SIZE_OK(NOTES), "NOTES must be a power of two");

struct note {
    int minute;
    char text[NOTE];
};

/* A flight recorder: the last NOTES things that have happened. Start with {0}. */
struct recorder {
    struct note notes[NOTES];
    struct ring ring;
};

/* Like printf. A text that is too long is cut off. */
__attribute__((format(printf, 3, 4)))
void recorder_add(struct recorder *r, int minute, const char *format, ...);

int recorder_count(const struct recorder *r);

/* i = 0 is the oldest note that is still there. */
const struct note *recorder_get(const struct recorder *r, int i);

#endif
```

```c file=recorder.c part
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include "recorder.h"

void recorder_add(struct recorder *r, int minute, const char *format, ...)
{
    struct note *n = &r->notes[ring_put_over(&r->ring, NOTES)];
    va_list args;

    n->minute = minute;
    va_start(args, format);
    vsnprintf(n->text, sizeof n->text, format, args);
    va_end(args);
}

int recorder_count(const struct recorder *r)
{
    return (int)ring_count(&r->ring);
}

const struct note *recorder_get(const struct recorder *r, int i)
{
    assert(i >= 0);
    return &r->notes[ring_place(&r->ring, NOTES, (unsigned int)i)];
}
```

In `commands.c`, the loop of `wait` has become short, and the work is done in a function of its own:

```c
/* Deals with everything that the control has reported. */
static void handle_events(struct session *s)
{
    struct thermostat *t = s->thermostat;
    struct event e;

    while (thermostat_next_event(t, &e)) {
        const char *state = e.kind == EVENT_HEATING_ON ? "on" : "off";

        if (e.kind == EVENT_READING) {
            log_debug("minute %d: reading %d, %d min of heating in total",
                      e.minute, e.room, t->minutes_on);
            write_reading(s);
            continue;
        }
        /* ... log, recorder and screen */
    }
}
```

```c
for (int minute = 1; minute <= minutes; minute++) {
    thermostat_tick(t);
    handle_events(s);
}
```

All files of version 9, also those that have not changed, are in `code/14-99-wrap-up/`. As before, `ex1.c` is `main.c`.

```c file=ex1.c hidden with="commands.c recorder.c log.c report.c journal.c moment.c storage.c device.c history.c ring.c" flags="-lm" args="-t '2027-01-15 06:00'" input="recent\nwait\n40\nhistory\nmode\nfrost\ntarget\n21.5\nrecent\nquit\n"
#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commands.h"
#include "device.h"
#include "log.h"
#include "moment.h"
#include "storage.h"

/* The build system knows the version. Without one, nobody does. */
#ifndef THERMOSTAT_VERSION
#define THERMOSTAT_VERSION "unknown"
#endif

enum { FAILED = 1, WRONG_USE = 2 };

struct options {
    const char *settings;
    const char *journal;
    const char *log;                            /* NULL: no log */
    time_t start;
};

/* A message on stderr, with the name of the program in front. */
__attribute__((format(printf, 1, 2)))
static void complain(const char *format, ...)
{
    va_list args;

    fprintf(stderr, "thermostat: ");
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fprintf(stderr, "\n");
}

/* Changes only what the user has named. false for wrong options. */
static bool read_options(int argc, char *argv[], struct options *o)
{
    for (int i = 1; i < argc; i += 2) {
        if (i + 1 == argc) {
            return false;                       /* the value is missing */
        }
        if (strcmp(argv[i], "-f") == 0) {
            o->settings = argv[i + 1];
        } else if (strcmp(argv[i], "-j") == 0) {
            o->journal = argv[i + 1];
        } else if (strcmp(argv[i], "-l") == 0) {
            o->log = argv[i + 1];
        } else if (strcmp(argv[i], "-t") != 0 || !moment_parse(argv[i + 1], &o->start)) {
            return false;
        }
    }
    return true;
}

/* false if the program should not go on with this file. */
static bool load(const char *name, struct settings *s)
{
    const char *reason = "";

    switch (storage_load(name, s)) {
    case STORAGE_OK:
        log_info("%s: target %d, mode %s", name, s->target, mode_name(s->mode));
        printf("Settings from %s.\n", name);
        return true;
    case STORAGE_MISSING:
        log_info("%s does not exist yet", name);
        printf("No settings yet.\n");
        return true;
    case STORAGE_DAMAGED:
        log_warn("%s is damaged: now target %d, mode %s", name, s->target,
                 mode_name(s->mode));
        complain("%s is damaged, some start values are used", name);
        return true;
    case STORAGE_NEWER:
        log_error("%s belongs to a newer version", name);
        complain("%s belongs to a newer version", name);
        return false;
    case STORAGE_FAILED:
        reason = strerror(errno);
        log_error("%s: %s", name, reason);
        complain("%s: %s", name, reason);
        return false;
    }
    return false;
}

int main(int argc, char *argv[])
{
    struct thermostat t = {
        .settings = {.target = START_TARGET, .mode = MODE_AUTO},
        .room = START_ROOM
    };
    const char *from_environment = getenv("THERMOSTAT_FILE");
    struct options o = {
        .settings = "thermostat.conf", .journal = "thermostat.log", .start = time(NULL)
    };

    if (from_environment != NULL && from_environment[0] != '\0') {
        o.settings = from_environment;
    }
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        printf("thermostat %s, a reading every %d min\n", THERMOSTAT_VERSION, INTERVAL);
        return 0;
    }
    if (!read_options(argc, argv, &o)) {
        fprintf(stderr, "Usage: thermostat [-f FILE] [-j FILE] [-l FILE] [-t \"YYYY-MM-DD HH:MM\"]\n"
                        "       thermostat --version\n");
        return WRONG_USE;
    }

    FILE *log = NULL;

    if (o.log != NULL) {
        log = fopen(o.log, "a");
        if (log == NULL) {
            complain("%s: %s", o.log, strerror(errno));
            return FAILED;
        }
        log_set_output(log);
        log_set_level(LOG_DEBUG);
    }
    log_info("version %s, a reading every %d min", THERMOSTAT_VERSION, INTERVAL);

    struct session session = {
        .thermostat = &t, .settings_file = o.settings, .journal_file = o.journal,
        .start = o.start
    };

    printf("THERMOSTAT 9\n");
    commands_print_time(&session);

    int result = FAILED;

    if (load(o.settings, &t.settings)) {
        commands_run(&session);
        printf("Goodbye.\n");
        result = 0;
    }
    log_info("end after %d simulated minutes", t.elapsed);
    log_set_output(NULL);
    if (log != NULL) {
        fclose(log);
    }
    return result;
}
```

```c file=commands.h hidden
#ifndef COMMANDS_H
#define COMMANDS_H

#include <stdbool.h>
#include <time.h>
#include "device.h"
#include "recorder.h"

/* What every command gets. The last three members begin with 0. */
struct session {
    struct thermostat *thermostat;
    const char *settings_file;
    const char *journal_file;
    time_t start;                       /* when the simulated clock began */
    int minutes_written;                /* minutes of heating in the journal */
    bool journal_failed;                /* the user already knows */
    struct recorder recorder;
};

void commands_print_time(const struct session *s);

/* Reads commands from stdin until "quit" or the end of the input. */
void commands_run(struct session *s);

#endif
```

```c file=commands.c part hidden
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "commands.h"
#include "journal.h"
#include "log.h"
#include "moment.h"
#include "report.h"
#include "storage.h"

enum { WORD = 10, MAX_MINUTES = 600, TEXT = 60, SHOWN = 12 };

struct command {
    const char *name;
    const char *help;
    bool (*run)(struct session *s);             /* false: end the program */
};

/* Is start the beginning of text? An empty start does not count. */
static bool shortens(const char *start, const char *text)
{
    if (*start == '\0') {
        return false;
    }
    while (*start != '\0') {
        if (*start != *text) {
            return false;
        }
        start++;
        text++;
    }
    return true;
}

static void print_tenths(const char *label, int tenths)
{
    printf("%s%d.%d", label, tenths / 10, tenths % 10);
}

static void print_status(const struct thermostat *t)
{
    print_tenths("Room ", t->room);
    print_tenths(", target ", t->settings.target);
    printf(", heating %s, %d min in total, mode %s\n",
           t->heating ? "on" : "off", t->minutes_on, mode_name(t->settings.mode));
}

/* What the simulated clock shows after so many minutes. */
static time_t after(const struct session *s, int minutes)
{
    return s->start + (time_t)minutes * 60;
}

static void print_clock(time_t when)
{
    char text[TEXT] = "";

    moment_format(text, sizeof text, "%H:%M", when);
    printf("%s ", text);
}

void commands_print_time(const struct session *s)
{
    char text[TEXT] = "";

    moment_format(text, sizeof text, "%A, %d %B %Y, %H:%M",
                  after(s, s->thermostat->elapsed));
    printf("It is %s.\n", text);
}

/* Shows the last SHOWN readings. The summary is about all that are kept. */
static void print_history(const struct session *s)
{
    const struct history *h = &s->thermostat->history;
    int count = history_count(h);

    for (int i = count > SHOWN ? count - SHOWN : 0; i < count; i++) {
        int number = (int)history_total(h) - count + i;     /* counted from the start */
        int value = history_get(h, i);

        print_clock(after(s, (number + 1) * INTERVAL));
        print_tenths("", value);
        printf(" ");
        for (int k = 0; k < value / 10; k++) {
            printf("#");
        }
        printf("\n");
    }

    struct summary sum = history_summary(h);

    printf("%d readings: ", count);
    print_tenths("lowest ", sum.lowest);
    print_tenths(", highest ", sum.highest);
    print_tenths(", average ", sum.average);
    printf("\n");
}

static void save(const struct session *s)
{
    const struct settings *now = &s->thermostat->settings;

    if (storage_save(s->settings_file, now)) {
        log_info("settings saved: target %d, mode %s", now->target, mode_name(now->mode));
        printf("Saved.\n");
    } else {
        const char *reason = strerror(errno);

        log_error("%s not saved: %s", s->settings_file, reason);
        printf("Not saved: %s\n", reason);
    }
}

/* Writes the newest reading into the journal. Complains only once. */
static void write_reading(struct session *s)
{
    const struct thermostat *t = s->thermostat;
    struct reading r = {
        .when = after(s, t->elapsed), .room = t->room,
        .minutes_on = t->minutes_on - s->minutes_written
    };

    s->minutes_written = t->minutes_on;
    if (!journal_append(s->journal_file, &r) && !s->journal_failed) {
        const char *reason = strerror(errno);

        log_error("%s not written: %s", s->journal_file, reason);
        printf("Journal not written: %s\n", reason);
        s->journal_failed = true;
    }
}

/* ---- the commands ---- */

static bool run_help(struct session *s);

static bool run_status(struct session *s)
{
    print_status(s->thermostat);
    return true;
}

static bool run_target(struct session *s)
{
    double wish = 0.0;

    printf("Target (5-30): ");
    if (scanf("%lf", &wish) == 1 && settings_set_target(&s->thermostat->settings, wish)) {
        int target = s->thermostat->settings.target;

        recorder_add(&s->recorder, s->thermostat->elapsed, "target %d.%d",
                     target / 10, target % 10);
        save(s);
    } else {
        printf("Not possible.\n");
    }
    return true;
}

static bool run_mode(struct session *s)
{
    char word[WORD] = "";

    printf("Mode (auto, frost, off): ");
    if (scanf("%9s", word) == 1) {
        for (int i = 0; i < MODE_COUNT; i++) {
            if (shortens(word, mode_name((enum mode)i))) {
                s->thermostat->settings.mode = (enum mode)i;
                recorder_add(&s->recorder, s->thermostat->elapsed, "mode %s",
                             mode_name((enum mode)i));
                save(s);
                return true;
            }
        }
    }
    printf("Not possible.\n");
    return true;
}

/* Deals with everything that the control has reported. */
static void handle_events(struct session *s)
{
    struct thermostat *t = s->thermostat;
    struct event e;

    while (thermostat_next_event(t, &e)) {
        const char *state = e.kind == EVENT_HEATING_ON ? "on" : "off";

        if (e.kind == EVENT_READING) {
            log_debug("minute %d: reading %d, %d min of heating in total",
                      e.minute, e.room, t->minutes_on);
            write_reading(s);
            continue;
        }
        log_info("minute %d: heating %s, room %d, target %d, mode %s", e.minute, state,
                 e.room, t->settings.target, mode_name(t->settings.mode));
        recorder_add(&s->recorder, e.minute, "heating %s at %d.%d", state,
                     e.room / 10, e.room % 10);
        print_clock(after(s, e.minute));
        printf("heating %s", state);
        print_tenths(" at ", e.room);
        printf("\n");
    }
}

static bool run_wait(struct session *s)
{
    struct thermostat *t = s->thermostat;
    int minutes = 0;

    printf("Minutes (1-%d): ", MAX_MINUTES);
    if (scanf("%d", &minutes) != 1 || minutes < 1 || minutes > MAX_MINUTES) {
        printf("Not possible.\n");
        return true;
    }
    for (int minute = 1; minute <= minutes; minute++) {
        thermostat_tick(t);
        handle_events(s);
    }
    print_status(t);
    return true;
}

static bool run_history(struct session *s)
{
    if (history_count(&s->thermostat->history) == 0) {
        printf("No readings yet.\n");
    } else {
        print_history(s);
    }
    return true;
}

static bool run_recent(struct session *s)
{
    const struct recorder *r = &s->recorder;

    if (recorder_count(r) == 0) {
        printf("Nothing has happened yet.\n");
    }
    if (r->ring.lost > 0) {
        printf("(%u older notes are gone)\n", r->ring.lost);
    }
    for (int i = 0; i < recorder_count(r); i++) {
        const struct note *n = recorder_get(r, i);

        print_clock(after(s, n->minute));
        printf("%s\n", n->text);
    }
    return true;
}

static bool run_time(struct session *s)
{
    commands_print_time(s);
    return true;
}

static bool run_report(struct session *s)
{
    struct journal j = {0};
    struct report r = {0};

    if (!journal_load(s->journal_file, &j)) {
        printf("No report: %s\n", strerror(errno));
    } else {
        if (j.skipped > 0) {
            printf("(%d lines skipped)\n", j.skipped);
        }
        if (j.count == 0) {
            printf("No readings yet.\n");
        } else if (report_make(j.list, j.count, &r)) {
            report_print(&r);
        } else {
            printf("Not enough memory.\n");
        }
    }
    journal_free(&j);
    return true;
}

static bool run_quit(struct session *s)
{
    (void)s;
    return false;
}

static const struct command commands[] = {
    {"status", "show the room and the heating", run_status},
    {"target", "choose the temperature", run_target},
    {"mode", "auto, frost or off", run_mode},
    {"wait", "let some minutes pass", run_wait},
    {"history", "show the last readings", run_history},
    {"report", "statistics from the journal", run_report},
    {"recent", "what has happened lately?", run_recent},
    {"time", "what time is it?", run_time},
    {"help", "show this list", run_help},
    {"quit", "end the program", run_quit}
};

enum { COMMANDS = sizeof commands / sizeof commands[0] };

static bool run_help(struct session *s)
{
    (void)s;
    for (int i = 0; i < COMMANDS; i++) {
        printf("%-8s %s\n", commands[i].name, commands[i].help);
    }
    return true;
}

/* NULL if there is no such command. */
static const struct command *find_command(const char *word)
{
    for (int i = 0; i < COMMANDS; i++) {
        if (shortens(word, commands[i].name)) {
            return &commands[i];
        }
    }
    return NULL;
}

/* ---- the menu ---- */

static void skip_line(void)
{
    int c = getchar();

    while (c != '\n' && c != EOF) {
        c = getchar();
    }
}

void commands_run(struct session *s)
{
    char word[WORD] = "";
    bool running = true;

    printf("Type help for a list of commands.\n");
    while (running) {
        printf("> ");
        if (scanf("%9s", word) != 1) {
            break;
        }

        const struct command *command = find_command(word);

        if (command != NULL) {
            running = command->run(s);
        } else {
            log_warn("unknown command '%s'", word);
            printf("Unknown command.\n");
        }
        skip_line();
    }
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

/* Takes out the oldest event. false if there is none. */
bool thermostat_next_event(struct thermostat *t, struct event *e);

/* false if the wish is not from 5 to 30 degrees. Then, *s stays as it is. */
bool settings_set_target(struct settings *s, double degrees);

/* "auto", "frost" or "off". */
const char *mode_name(enum mode mode);

#endif
```

```c file=log.h hidden
#ifndef LOG_H
#define LOG_H

#include <stdio.h>

enum log_level { LOG_ERROR, LOG_WARN, LOG_INFO, LOG_DEBUG, LOG_LEVELS };

/* Messages with a larger number than this are not even built into the
   program. This is independent of the level while running. */
#ifndef LOG_BUILD_LEVEL
#define LOG_BUILD_LEVEL LOG_DEBUG
#endif

/* At the start, nobody listens: without an output, nothing is written.
   The level at the start is LOG_INFO. */
void log_set_level(enum log_level level);
void log_set_output(FILE *out);

/* Do not call this one yourself, but the macros below. */
__attribute__((format(printf, 4, 5)))
void log_write(enum log_level level, const char *file, int line,
               const char *format, ...);

#define LOG_AT(level, ...) \
    do { \
        if ((level) <= LOG_BUILD_LEVEL) { \
            log_write((level), __FILE__, __LINE__, __VA_ARGS__); \
        } \
    } while (0)

#define log_error(...) LOG_AT(LOG_ERROR, __VA_ARGS__)
#define log_warn(...)  LOG_AT(LOG_WARN, __VA_ARGS__)
#define log_info(...)  LOG_AT(LOG_INFO, __VA_ARGS__)
#define log_debug(...) LOG_AT(LOG_DEBUG, __VA_ARGS__)

#endif
```

```c file=log.c part hidden
#include "log.h"

#include <assert.h>
#include <stdarg.h>
#include <string.h>

static enum log_level current = LOG_INFO;
static FILE *output = NULL;             /* NULL: nobody listens */

void log_set_level(enum log_level level)
{
    assert(level < LOG_LEVELS);
    current = level;
}

void log_set_output(FILE *out)
{
    output = out;
}

void log_write(enum log_level level, const char *file, int line,
               const char *format, ...)
{
    static const char *const names[] = {"ERROR", "WARN ", "INFO ", "DEBUG"};
    _Static_assert(sizeof names / sizeof names[0] == LOG_LEVELS,
                   "each level needs a name");

    if (output == NULL || level > current) {
        return;
    }

    const char *slash = strrchr(file, '/');
    va_list args;

    fprintf(output, "%s %s:%d: ", names[level], slash == NULL ? file : slash + 1, line);
    va_start(args, format);
    vfprintf(output, format, args);
    va_end(args);
    fputc('\n', output);
    fflush(output);
}
```

```c file=report.h hidden
#ifndef REPORT_H
#define REPORT_H

#include <stdbool.h>
#include <stddef.h>
#include "journal.h"

/* All temperatures are in degrees here. */
struct report {
    size_t count;
    time_t first;
    time_t last;
    double average;
    double median;
    double spread;              /* standard deviation */
    struct reading lowest;
    struct reading highest;
    double heating;             /* share of the time, 0 to 1 */
    int busiest_hour;           /* 0 to 23. Only if heating is more than 0 */
    int busiest_minutes;
};

/* false if there are no readings, or not enough memory. */
bool report_make(const struct reading *list, size_t count, struct report *r);

void report_print(const struct report *r);

#endif
```

```c file=report.c part hidden
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "device.h"
#include "moment.h"
#include "report.h"

enum { HOURS = 24, TEXT = 40 };

static int compare_doubles(const void *a, const void *b)
{
    const double *x = a;
    const double *y = b;

    return (*x > *y) - (*x < *y);
}

/* Sorts the values. */
static double median_of(double *values, size_t count)
{
    size_t middle = count / 2;

    qsort(values, count, sizeof values[0], compare_doubles);
    if (count % 2 == 1) {
        return values[middle];
    }
    return (values[middle - 1] + values[middle]) / 2.0;
}

static double average_of(const double *values, size_t count)
{
    double total = 0.0;

    for (size_t i = 0; i < count; i++) {
        total += values[i];
    }
    return total / (double)count;
}

static double spread_of(const double *values, size_t count, double average)
{
    double total = 0.0;

    for (size_t i = 0; i < count; i++) {
        double difference = values[i] - average;

        total += difference * difference;
    }
    return sqrt(total / (double)count);
}

static void find_extremes(const struct reading *list, size_t count, struct report *r)
{
    r->first = r->last = list[0].when;
    r->lowest = r->highest = list[0];
    for (size_t i = 1; i < count; i++) {
        const struct reading *x = &list[i];

        r->first = x->when < r->first ? x->when : r->first;
        r->last = x->when > r->last ? x->when : r->last;
        r->lowest = x->room < r->lowest.room ? *x : r->lowest;
        r->highest = x->room > r->highest.room ? *x : r->highest;
    }
}

static void find_heating(const struct reading *list, size_t count, struct report *r)
{
    int minutes[HOURS] = {0};
    double total = 0.0;

    for (size_t i = 0; i < count; i++) {
        /* a reading at 07:00 is about the minutes before it */
        minutes[moment_hour(list[i].when - 60)] += list[i].minutes_on;
        total += list[i].minutes_on;
    }
    r->heating = total / ((double)count * INTERVAL);
    r->busiest_hour = 0;
    for (int hour = 1; hour < HOURS; hour++) {
        if (minutes[hour] > minutes[r->busiest_hour]) {
            r->busiest_hour = hour;
        }
    }
    r->busiest_minutes = minutes[r->busiest_hour];
}

bool report_make(const struct reading *list, size_t count, struct report *r)
{
    double *degrees = count == 0 ? NULL : malloc(count * sizeof *degrees);

    if (degrees == NULL) {
        return false;
    }
    for (size_t i = 0; i < count; i++) {
        degrees[i] = list[i].room / 10.0;
    }
    r->count = count;
    r->average = average_of(degrees, count);
    r->spread = spread_of(degrees, count, r->average);
    r->median = median_of(degrees, count);
    free(degrees);
    find_extremes(list, count, r);
    find_heating(list, count, r);
    return true;
}

static void print_extreme(const char *label, const struct reading *x)
{
    char when[TEXT] = "";

    moment_format(when, sizeof when, "%a %F %H:%M", x->when);
    printf("%-9s%.1f on %s\n", label, x->room / 10.0, when);
}

void report_print(const struct report *r)
{
    char first[TEXT] = "";
    char last[TEXT] = "";

    moment_format(first, sizeof first, "%F %H:%M", r->first);
    moment_format(last, sizeof last, "%F %H:%M", r->last);
    printf("%zu readings from %s to %s\n", r->count, first, last);
    printf("%-9saverage %.1f, median %.1f, spread %.2f\n", "room",
           r->average, r->median, r->spread);
    print_extreme("lowest", &r->lowest);
    print_extreme("highest", &r->highest);
    printf("%-9s%.0f%% of the time", "heating", r->heating * 100.0);
    if (r->busiest_minutes > 0) {
        printf(", most from %02d:00 to %02d:00 (%d min)", r->busiest_hour,
               (r->busiest_hour + 1) % HOURS, r->busiest_minutes);
    }
    printf("\n");
}
```

```c file=journal.h hidden
#ifndef JOURNAL_H
#define JOURNAL_H

#include <stdbool.h>
#include <stdio.h>
#include <time.h>

/* One line of the journal. */
struct reading {
    time_t when;
    int room;                   /* tenths of a degree */
    int minutes_on;             /* heating, since the reading before */
};

/* Start with {0}. */
struct journal {
    struct reading *list;
    size_t count;
    size_t capacity;
    int skipped;                /* lines that were not usable */
};

/* false if it did not work. See errno. */
bool journal_append(const char *name, const struct reading *r);
bool journal_read(FILE *in, struct journal *j);

/* A file that does not exist yet is an empty journal. */
bool journal_load(const char *name, struct journal *j);

void journal_free(struct journal *j);

#endif
```

```c file=journal.c part hidden
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "journal.h"

enum { LINE_SIZE = 80, FIRST_CAPACITY = 64, ROOM_MIN = -500, ROOM_MAX = 1000 };

static const long long last_moment = 253402300799;      /* end of the year 9999 */

/* Reads one number, and moves *text behind it. */
static bool next_number(const char **text, long long low, long long high,
                        long long *result)
{
    char *end = NULL;

    errno = 0;
    long long n = strtoll(*text, &end, 10);

    if (end == *text || errno == ERANGE || n < low || n > high) {
        return false;
    }
    *text = end;
    *result = n;
    return true;
}

static bool parse_reading(const char *line, struct reading *r)
{
    long long when = 0;
    long long room = 0;
    long long on = 0;

    if (!next_number(&line, 0, last_moment, &when)
        || !next_number(&line, ROOM_MIN, ROOM_MAX, &room)
        || !next_number(&line, 0, INTERVAL, &on)
        || line[strspn(line, " \r\n")] != '\0') {
        return false;
    }
    *r = (struct reading){.when = (time_t)when, .room = (int)room, .minutes_on = (int)on};
    return true;
}

static bool add(struct journal *j, const struct reading *r)
{
    if (j->count == j->capacity) {
        size_t capacity = j->capacity == 0 ? FIRST_CAPACITY : j->capacity * 2;
        struct reading *larger = realloc(j->list, capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        j->list = larger;
        j->capacity = capacity;
    }
    j->list[j->count] = *r;
    j->count++;
    return true;
}

bool journal_append(const char *name, const struct reading *r)
{
    FILE *file = fopen(name, "a");

    if (file == NULL) {
        return false;
    }

    bool ok = fprintf(file, "%lld %d %d\n", (long long)r->when, r->room,
                      r->minutes_on) > 0;

    return fclose(file) == 0 && ok;
}

bool journal_read(FILE *in, struct journal *j)
{
    char line[LINE_SIZE] = "";

    while (fgets(line, sizeof line, in) != NULL) {
        struct reading r = {0};

        if (!parse_reading(line, &r)) {
            j->skipped++;
        } else if (!add(j, &r)) {
            return false;
        }
    }
    return !ferror(in);
}

bool journal_load(const char *name, struct journal *j)
{
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return errno == ENOENT;
    }

    bool ok = journal_read(file, j);
    int error = errno;

    fclose(file);
    errno = error;
    return ok;
}

void journal_free(struct journal *j)
{
    free(j->list);
    *j = (struct journal){0};
}
```

```c file=moment.h hidden
#ifndef MOMENT_H
#define MOMENT_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

/* Reads "2027-01-15 06:00" as local time. false if there is no such moment. */
bool moment_parse(const char *text, time_t *result);

/* Writes a moment as local time, with a format as for strftime. */
void moment_format(char *out, size_t size, const char *format, time_t when);

/* 0 to 23, local time. */
int moment_hour(time_t when);

#endif
```

```c file=moment.c part hidden
#include <stdio.h>
#include "moment.h"

bool moment_parse(const char *text, time_t *result)
{
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    char rest = '\0';

    if (sscanf(text, "%4d-%2d-%2d %2d:%2d%c",
               &year, &month, &day, &hour, &minute, &rest) != 5) {
        return false;
    }

    struct tm date = {
        .tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day,
        .tm_hour = hour, .tm_min = minute, .tm_isdst = -1
    };
    time_t when = mktime(&date);

    if (when == (time_t)-1 || date.tm_mday != day || date.tm_mon != month - 1
        || date.tm_hour != hour || date.tm_min != minute) {
        return false;                   /* mktime had to tidy up */
    }
    *result = when;
    return true;
}

void moment_format(char *out, size_t size, const char *format, time_t when)
{
    const struct tm *local = localtime(&when);

    if (local == NULL || strftime(out, size, format, local) == 0) {
        snprintf(out, size, "?");
    }
}

int moment_hour(time_t when)
{
    const struct tm *local = localtime(&when);

    return local == NULL ? 0 : local->tm_hour;
}
```

```c file=storage.h hidden
#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stdio.h>
#include "device.h"

enum storage_result {
    STORAGE_OK,
    STORAGE_MISSING,            /* there is no such file yet */
    STORAGE_DAMAGED,            /* some lines were not usable, the rest was read */
    STORAGE_NEWER,              /* from a newer program: nothing was read */
    STORAGE_FAILED              /* the file could not be read. See errno. */
};

/* Changes *s only where the file has a usable value. */
enum storage_result storage_read(FILE *in, struct settings *s);
enum storage_result storage_load(const char *name, struct settings *s);

/* false if something went wrong. Then, the old file is still there. */
bool storage_write(FILE *out, const struct settings *s);
bool storage_save(const char *name, const struct settings *s);

#endif
```

```c file=storage.c part hidden
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "storage.h"

enum { VERSION = 1, LINE_SIZE = 80, WORD_SIZE = 20, NAME_SIZE = 256 };

static bool set_target(const char *text, struct settings *s)
{
    char *end = NULL;
    double degrees = strtod(text, &end);

    return end != text && *end == '\0' && settings_set_target(s, degrees);
}

static bool set_mode(const char *text, struct settings *s)
{
    for (int i = 0; i < MODE_COUNT; i++) {
        if (strcmp(text, mode_name((enum mode)i)) == 0) {
            s->mode = (enum mode)i;
            return true;
        }
    }
    return false;
}

static bool is_empty(const char *line)
{
    char first = '\0';

    return sscanf(line, " %c", &first) != 1;    /* nothing but spaces */
}

/* Reads "key = value". Both must have room for WORD_SIZE characters. */
static bool split(const char *line, char *key, char *value)
{
    char rest = '\0';

    return sscanf(line, "%19[a-z] = %19s %c", key, value, &rest) == 2;
}

enum storage_result storage_read(FILE *in, struct settings *s)
{
    struct settings result = *s;
    enum storage_result state = STORAGE_OK;
    bool version_seen = false;
    char line[LINE_SIZE] = "";

    while (fgets(line, sizeof line, in) != NULL) {
        char key[WORD_SIZE] = "";
        char value[WORD_SIZE] = "";
        bool good = true;

        if (is_empty(line) || line[0] == '#') {
            continue;
        }
        if (!split(line, key, value)) {
            good = false;
        } else if (strcmp(key, "version") == 0) {
            long version = strtol(value, NULL, 10);

            if (version > VERSION) {
                return STORAGE_NEWER;
            }
            good = version == VERSION;
            version_seen = true;
        } else if (strcmp(key, "target") == 0) {
            good = set_target(value, &result);
        } else if (strcmp(key, "mode") == 0) {
            good = set_mode(value, &result);
        }                                       /* unknown keys are passed over */
        if (!good) {
            state = STORAGE_DAMAGED;
        }
    }
    if (ferror(in)) {
        return STORAGE_FAILED;
    }
    *s = result;
    return version_seen ? state : STORAGE_DAMAGED;
}

enum storage_result storage_load(const char *name, struct settings *s)
{
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return errno == ENOENT ? STORAGE_MISSING : STORAGE_FAILED;
    }

    enum storage_result result = storage_read(file, s);
    int error = errno;

    fclose(file);
    errno = error;                              /* fclose may have changed it */
    return result;
}

bool storage_write(FILE *out, const struct settings *s)
{
    return fprintf(out, "# settings of the thermostat\nversion = %d\n", VERSION) > 0
           && fprintf(out, "target = %d.%d\n", s->target / 10, s->target % 10) > 0
           && fprintf(out, "mode = %s\n", mode_name(s->mode)) > 0;
}

/* Either the new content is there completely, or the old one still is. */
bool storage_save(const char *name, const struct settings *s)
{
    char temporary[NAME_SIZE] = "";
    int length = snprintf(temporary, sizeof temporary, "%s.new", name);

    if (length < 0 || length >= NAME_SIZE) {
        errno = ENAMETOOLONG;
        return false;
    }

    FILE *file = fopen(temporary, "w");

    if (file == NULL) {
        return false;
    }

    bool ok = storage_write(file, s);

    if (fclose(file) != 0) {
        ok = false;
    }
    if (ok && rename(temporary, name) == 0) {
        return true;
    }

    int error = errno;

    remove(temporary);
    errno = error;                              /* the reason, for the caller */
    return false;
}
```

```c file=check.h hidden
#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>
#include <string.h>

static int check_count = 0;
static int check_failures = 0;

static inline void check_report(int ok, const char *file, int line)
{
    check_count++;
    if (!ok) {
        check_failures++;
        printf("%s:%d: FAILED: ", file, line);
    }
}

/* Is the condition true? */
#define CHECK(condition) \
    do { \
        int ok_ = (condition) ? 1 : 0; \
        check_report(ok_, __FILE__, __LINE__); \
        if (!ok_) { \
            printf("%s\n", #condition); \
        } \
    } while (0)

/* Are the two whole numbers equal? Prints both if not. */
#define CHECK_INT(expected, actual) \
    do { \
        long long want_ = (expected); \
        long long got_ = (actual); \
        check_report(want_ == got_, __FILE__, __LINE__); \
        if (want_ != got_) { \
            printf("%s is %lld, expected %lld\n", #actual, got_, want_); \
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

```c file=test-control.c part hidden
#include "check.h"
#include "device.h"
#include "history.h"
#include "ring.h"

static void test_history(void)
{
    struct history h = {0};

    for (int i = 0; i < HISTORY; i++) {
        history_add(&h, 100 + i);
    }
    CHECK_INT(HISTORY, history_count(&h));
    CHECK_INT(100, history_get(&h, 0));
    history_add(&h, 500);                       /* the oldest is overwritten */
    CHECK_INT(HISTORY, history_count(&h));
    CHECK_INT(101, history_get(&h, 0));
    CHECK_INT(500, history_summary(&h).highest);
}

/* Takes out all events, and counts those of one kind. */
static int count_events(struct thermostat *t, enum event_kind kind)
{
    struct event e;
    int count = 0;

    while (thermostat_next_event(t, &e)) {
        if (e.kind == kind) {
            count++;
        }
    }
    return count;
}

static void test_device(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    int outside = 0;

    thermostat_tick(&t);
    CHECK_INT(1, count_events(&t, EVENT_HEATING_ON));
    CHECK(t.heating);
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
        if (t.room < START_ROOM || t.room > START_TARGET + HYSTERESIS + WARMING) {
            outside++;
        }
    }
    CHECK_INT(0, outside);
    t.settings.mode = MODE_OFF;
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    CHECK_INT(COLDEST, t.room);
    CHECK(!t.heating);
}

/* Must hold for every THERMOSTAT_INTERVAL, not only for 10. */
static void test_interval(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    int stored = 0;

    for (int i = 0; i < 5 * INTERVAL; i++) {
        thermostat_tick(&t);
        if (count_events(&t, EVENT_READING) == 1) {
            stored++;
            CHECK_INT(0, t.elapsed % INTERVAL);
        }
    }
    CHECK_INT(5, stored);
    CHECK_INT(5, history_count(&t.history));
}

/* ---- new after the hunt ---- */

/* A history that is not full yet. */
static void test_summary_of_two(void)
{
    struct history h = {0};

    history_add(&h, 180);
    history_add(&h, 201);

    struct summary s = history_summary(&h);

    CHECK_INT(180, s.lowest);
    CHECK_INT(201, s.highest);
    CHECK_INT(191, s.average);                  /* 190.5, rounded up */
}

/* Heating may start only below the lower limit, in every mode. */
static void test_frost_keeps_distance(void)
{
    struct thermostat t = {.settings = {.mode = MODE_FROST}, .room = START_ROOM};
    int starts = 0;
    int too_early = 0;

    for (int i = 0; i < 1000; i++) {
        int before = t.room;

        thermostat_tick(&t);
        if (count_events(&t, EVENT_HEATING_ON) == 1) {
            starts++;
            if (before >= FROST_TARGET - HYSTERESIS) {
                too_early++;
            }
        }
    }
    CHECK(starts > 0);
    CHECK_INT(0, too_early);
}

/* ---- new in version 9 ---- */

enum { SMALL = 4 };

/* The counters begin shortly before they wrap around. */
static void test_ring(void)
{
    struct ring r = {.in = 0u - 2u, .out = 0u - 2u};
    int items[SMALL] = {0};
    unsigned int place = 0;

    for (int i = 1; i <= SMALL; i++) {
        CHECK(ring_put(&r, SMALL, &place));
        items[place] = i;
    }
    CHECK_INT(SMALL, (int)ring_count(&r));
    CHECK(!ring_put(&r, SMALL, &place));                /* full */
    CHECK_INT(1, (int)r.lost);
    items[ring_put_over(&r, SMALL)] = 5;                /* the 1 is given up */
    CHECK_INT(2, items[ring_place(&r, SMALL, 0)]);
    CHECK_INT(5, items[ring_place(&r, SMALL, SMALL - 1)]);
    for (int i = 2; i <= 5; i++) {
        CHECK(ring_take(&r, SMALL, &place));
        CHECK_INT(i, items[place]);
    }
    CHECK(!ring_take(&r, SMALL, &place));               /* empty */
}

/* If nobody takes the events out, the oldest ones are kept, the others counted. */
static void test_events_are_counted(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    struct event e = {0};

    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    CHECK(t.events_ring.lost > 0);
    CHECK_INT(EVENTS, (int)ring_count(&t.events_ring));
    CHECK(thermostat_next_event(&t, &e));
    CHECK_INT(EVENT_HEATING_ON, (int)e.kind);
    CHECK_INT(1, e.minute);
    CHECK_INT(START_ROOM, e.room);
}

int main(void)
{
    test_ring();
    test_events_are_counted();
    test_history();
    test_device();
    test_interval();
    test_summary_of_two();
    test_frost_keeps_distance();
    return check_result("control");
}
```

```c file=test-data.c part hidden
#include <math.h>
#include <stdlib.h>
#include "check.h"
#include "device.h"
#include "journal.h"
#include "moment.h"
#include "report.h"
#include "storage.h"

static bool near(double a, double b)
{
    return fabs(a - b) < 1e-9;
}

static time_t at(const char *text)
{
    time_t when = 0;

    CHECK(moment_parse(text, &when));
    return when;
}

/* A temporary file with this content, ready for reading. */
static FILE *file_with(const char *text)
{
    FILE *file = tmpfile();

    if (file == NULL) {
        perror("tmpfile");
        exit(EXIT_FAILURE);                     /* without it, no test makes sense */
    }
    fputs(text, file);
    rewind(file);
    return file;
}

static void test_moment(void)
{
    char text[40] = "";
    time_t when = 7;

    moment_format(text, sizeof text, "%Y-%m-%d %H:%M", at("2028-02-29 23:59"));
    CHECK(strcmp(text, "2028-02-29 23:59") == 0);
    CHECK_INT(600, at("2027-01-01 00:00") - at("2026-12-31 23:50"));
    CHECK_INT(6, moment_hour(at("2027-01-15 07:00") - 60));

    CHECK(!moment_parse("2027-02-29 10:00", &when));
    CHECK(!moment_parse("2027-01-15 24:00", &when));
    CHECK(!moment_parse("2027-01-15", &when));
    CHECK(!moment_parse("2027-01-15 10:00 or so", &when));
    CHECK_INT(7, when);
}

static void test_journal(void)
{
    struct journal j = {0};
    char text[300] = "";

    snprintf(text, sizeof text,
             "1800000000 200 0\n1800000600 -15 %d\n1800001200 20\nnonsense\n"
             "1800001200 200 %d\n-5 200 0\n1800001200 200 1 more\n1800001200 201 1",
             INTERVAL, INTERVAL + 1);

    FILE *file = file_with(text);

    CHECK(journal_read(file, &j));
    fclose(file);
    CHECK_INT(3, j.count);
    CHECK_INT(5, j.skipped);
    if (j.count == 3) {
        CHECK_INT(-15, j.list[1].room);
        CHECK_INT(INTERVAL, j.list[1].minutes_on);
        CHECK_INT(1800001200, j.list[2].when);
        CHECK_INT(201, j.list[2].room);
    }
    journal_free(&j);
    CHECK(j.list == NULL && j.count == 0);
}

static void test_report(void)
{
    /* not in order, neither the times nor the temperatures */
    const struct reading list[] = {
        {at("2027-01-15 07:10"), 230, 5},
        {at("2027-01-15 06:50"), 200, 10},
        {at("2027-01-15 07:00"), 210, 10},
        {at("2027-01-16 07:20"), 200, 0}
    };
    struct report r = {0};

    CHECK(report_make(list, 4, &r));
    CHECK(near(r.average, 21.0) && near(r.median, 20.5));
    CHECK(near(r.spread, sqrt(1.5)));
    CHECK(r.first == list[1].when && r.last == list[3].when);
    CHECK(r.lowest.when == list[1].when && r.highest.room == 230);
    CHECK(near(r.heating, 25.0 / (4.0 * INTERVAL)));
    CHECK_INT(6, r.busiest_hour);
    CHECK_INT(20, r.busiest_minutes);

    CHECK(report_make(list, 1, &r));
    CHECK(near(r.median, 23.0) && near(r.spread, 0.0));
    CHECK(!report_make(list, 0, &r));
}

/* Lets storage_read read this text. */
static enum storage_result read_text(const char *text, struct settings *s)
{
    FILE *file = file_with(text);
    enum storage_result result = storage_read(file, s);

    fclose(file);
    return result;
}

static void test_reading(void)
{
    struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};

    CHECK_INT(STORAGE_OK, read_text("version = 1\ntarget = 21.5\nmode = frost\n", &s));
    CHECK_INT(215, s.target);
    CHECK_INT(MODE_FROST, s.mode);

    /* comments, empty lines, other spaces, a key that nobody knows */
    CHECK_INT(STORAGE_OK, read_text("# hello\n\nversion=1\nfan = 3\ntarget=18\n", &s));
    CHECK_INT(180, s.target);
    CHECK_INT(MODE_FROST, s.mode);

    /* wrong values change nothing, the good line still counts */
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\ntarget = 500\nmode = off\n", &s));
    CHECK_INT(180, s.target);
    CHECK_INT(MODE_OFF, s.mode);
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\ntarget = nan\n", &s));
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\ntarget = 21,5\n", &s));
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\nnonsense\n", &s));
    CHECK_INT(STORAGE_DAMAGED, read_text("", &s));
    CHECK_INT(180, s.target);

    /* from the future: hands off */
    CHECK_INT(STORAGE_NEWER, read_text("version = 2\ntarget = 25\n", &s));
    CHECK_INT(180, s.target);
}

static void test_there_and_back(void)
{
    for (int target = TARGET_MIN; target <= TARGET_MAX; target++) {
        struct settings original = {.target = target, .mode = (enum mode)(target % MODE_COUNT)};
        struct settings back = {.target = START_TARGET};
        FILE *file = file_with("");

        CHECK(storage_write(file, &original));
        rewind(file);
        CHECK_INT(STORAGE_OK, storage_read(file, &back));
        CHECK_INT(original.target, back.target);
        CHECK_INT(original.mode, back.mode);
        fclose(file);
    }
}

/* ---- new after the hunt ---- */

/* More readings than fit into the first piece of memory, and the second. */
static void test_long_journal(void)
{
    enum { MANY = 1000 };
    struct journal j = {0};
    FILE *file = file_with("");

    for (int i = 0; i < MANY; i++) {
        fprintf(file, "%lld %d 0\n", 1800000000LL + i * 600LL, i % 300);
    }
    rewind(file);
    CHECK(journal_read(file, &j));
    fclose(file);
    CHECK_INT(MANY, j.count);
    if (j.count == MANY) {
        CHECK_INT((MANY - 1) % 300, j.list[MANY - 1].room);
    }
    journal_free(&j);
}

/* A folder can be opened on Linux, but not read. The file must be closed
   all the same. Otherwise, no file is left at some time: there is a limit
   for open files (ulimit -n), and TRIES should be larger than it. */
static void test_unreadable_journal(void)
{
    enum { TRIES = 20000 };
    int loaded = 0;

    for (int i = 0; i < TRIES; i++) {
        struct journal j = {0};

        if (journal_load(".", &j)) {
            loaded++;
        }
        journal_free(&j);
    }
    CHECK_INT(0, loaded);

    FILE *file = tmpfile();

    CHECK(file != NULL);
    if (file != NULL) {
        fclose(file);
    }
}

/* The last hour of the day counts like all others. */
static void test_late_evening(void)
{
    const struct reading list[] = {
        {at("2027-01-15 12:10"), 200, 2},
        {at("2027-01-15 23:30"), 200, 9}
    };
    struct report r = {0};

    CHECK(report_make(list, 2, &r));
    CHECK_INT(23, r.busiest_hour);
    CHECK_INT(9, r.busiest_minutes);
}

/* Words that are longer than the room for them. */
static void test_long_words(void)
{
    struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};

    CHECK_INT(STORAGE_DAMAGED,
              read_text("version = 1\n"
                        "targettargettargettargettargettarget = 22\n", &s));
    CHECK_INT(STORAGE_DAMAGED,
              read_text("version = 1\n"
                        "target = 22.0000000000000000000000000000000000\n", &s));
    CHECK_INT(START_TARGET, s.target);
}

int main(void)
{
    test_moment();
    test_journal();
    test_report();
    test_reading();
    test_there_and_back();
    test_long_journal();
    test_late_evening();
    test_long_words();
    test_unreadable_journal();
    return check_result("data");
}
```

```c file=root.cmake part hidden
cmake_minimum_required(VERSION 3.25)
project(thermostat VERSION 9.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)

set(THERMOSTAT_INTERVAL 10 CACHE STRING "Minutes between two readings (1-60)")

option(THERMOSTAT_ANALYZE "Examine each file with cppcheck while building" OFF)
if(THERMOSTAT_ANALYZE)
    set(CMAKE_C_CPPCHECK cppcheck --quiet --enable=warning)
endif()

add_subdirectory(control)

if(CMAKE_CROSSCOMPILING)
    message(STATUS "Building only the library control for ${CMAKE_SYSTEM_PROCESSOR}")
    return()
endif()

add_subdirectory(support)
add_subdirectory(data)
add_subdirectory(app)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
```

```c file=app.cmake part hidden
add_executable(thermostat main.c commands.c recorder.c)
target_link_libraries(thermostat PRIVATE data control support)
target_compile_definitions(thermostat
    PRIVATE THERMOSTAT_VERSION="${PROJECT_VERSION}")
```

```c file=control.cmake part hidden
add_library(control src/device.c src/history.c src/ring.c)
target_include_directories(control PUBLIC include)
target_compile_definitions(control
    PUBLIC THERMOSTAT_INTERVAL=${THERMOSTAT_INTERVAL})
```

```c file=data.cmake part hidden
add_library(data src/journal.c src/moment.c src/report.c src/storage.c)
target_include_directories(data PUBLIC include)
target_link_libraries(data
    PUBLIC control
    PRIVATE m)
```

```c file=support.cmake part hidden
add_library(support src/log.c)
target_include_directories(support PUBLIC include)
```

```c file=tests.cmake part hidden
add_executable(test_control test-control.c)
target_link_libraries(test_control PRIVATE control)
add_test(NAME control COMMAND test_control)

add_executable(test_data test-data.c)
target_link_libraries(test_data PRIVATE data m)
add_test(NAME data COMMAND test_data)

add_test(NAME version COMMAND thermostat --version)
set_tests_properties(version PROPERTIES
    PASS_REGULAR_EXPRESSION "^thermostat ${PROJECT_VERSION}, a reading every ${THERMOSTAT_INTERVAL} min")

add_test(NAME refuses_wrong_date COMMAND thermostat -t "2027-02-29 06:00")
set_tests_properties(refuses_wrong_date PROPERTIES WILL_FAIL ON)
```

```c file=cortex-m3.cmake part hidden
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m3 -mthumb -ffunction-sections -fdata-sections")
```

```c file=presets.json part hidden
{
  "version": 6,
  "configurePresets": [
    {
      "name": "debug",
      "binaryDir": "${sourceDir}/build/debug",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug",
        "CMAKE_C_FLAGS": "-fsanitize=address,undefined -fno-sanitize-recover=all",
        "CMAKE_EXPORT_COMPILE_COMMANDS": "ON"
      }
    },
    {
      "name": "release",
      "binaryDir": "${sourceDir}/build/release",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "RelWithDebInfo"
      }
    },
    {
      "name": "chip",
      "binaryDir": "${sourceDir}/build/chip",
      "toolchainFile": "${sourceDir}/cortex-m3.cmake",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "MinSizeRel"
      }
    }
  ],
  "buildPresets": [
    { "name": "debug", "configurePreset": "debug" },
    { "name": "release", "configurePreset": "release" },
    { "name": "chip", "configurePreset": "chip" }
  ],
  "testPresets": [
    {
      "name": "debug",
      "configurePreset": "debug",
      "output": { "outputOnFailure": true }
    },
    {
      "name": "release",
      "configurePreset": "release",
      "output": { "outputOnFailure": true }
    }
  ],
  "workflowPresets": [
    {
      "name": "debug",
      "steps": [
        { "type": "configure", "name": "debug" },
        { "type": "build", "name": "debug" },
        { "type": "test", "name": "debug" }
      ]
    }
  ]
}
```

```output for=ex1.c
THERMOSTAT 9
It is Friday, 15 January 2027, 06:00.
No settings yet.
Type help for a list of commands.
> recent
Nothing has happened yet.
> wait
Minutes (1-600): 40
06:01 heating on at 18.0
06:14 heating off at 20.6
06:26 heating on at 19.4
06:32 heating off at 20.6
Room 19.7, target 20.0, heating off, 19 min in total, mode auto
> history
06:10 20.0 ####################
06:20 19.9 ###################
06:30 20.4 ####################
06:40 19.7 ###################
4 readings: lowest 19.7, highest 20.4, average 20.0
> mode
Mode (auto, frost, off): frost
Saved.
> target
Target (5-30): 21.5
Saved.
> recent
06:01 heating on at 18.0
06:14 heating off at 20.6
06:26 heating on at 19.4
06:32 heating off at 20.6
06:40 mode frost
06:40 target 21.5
> quit
Goodbye.
```

After ten hours, both rings have done their work: the history knows all 60 readings and shows 12, and the recorder has given up its oldest notes:

```output for=ex1.c args="-j ten-hours.log -f ten-hours.conf -t '2027-01-15 06:00'" input="wait\n600\nhistory\nrecent\nquit\n"
THERMOSTAT 9
It is Friday, 15 January 2027, 06:00.
No settings yet.
Type help for a list of commands.
> wait
Minutes (1-600): 600
06:01 heating on at 18.0
06:14 heating off at 20.6
06:26 heating on at 19.4
06:32 heating off at 20.6
06:44 heating on at 19.4
06:50 heating off at 20.6
07:02 heating on at 19.4
07:08 heating off at 20.6
07:20 heating on at 19.4
07:26 heating off at 20.6
07:38 heating on at 19.4
07:44 heating off at 20.6
07:56 heating on at 19.4
08:02 heating off at 20.6
08:14 heating on at 19.4
08:20 heating off at 20.6
08:32 heating on at 19.4
08:38 heating off at 20.6
08:50 heating on at 19.4
08:56 heating off at 20.6
09:08 heating on at 19.4
09:14 heating off at 20.6
09:26 heating on at 19.4
09:32 heating off at 20.6
09:44 heating on at 19.4
09:50 heating off at 20.6
10:02 heating on at 19.4
10:08 heating off at 20.6
10:20 heating on at 19.4
10:26 heating off at 20.6
10:38 heating on at 19.4
10:44 heating off at 20.6
10:56 heating on at 19.4
11:02 heating off at 20.6
11:14 heating on at 19.4
11:20 heating off at 20.6
11:32 heating on at 19.4
11:38 heating off at 20.6
11:50 heating on at 19.4
11:56 heating off at 20.6
12:08 heating on at 19.4
12:14 heating off at 20.6
12:26 heating on at 19.4
12:32 heating off at 20.6
12:44 heating on at 19.4
12:50 heating off at 20.6
13:02 heating on at 19.4
13:08 heating off at 20.6
13:20 heating on at 19.4
13:26 heating off at 20.6
13:38 heating on at 19.4
13:44 heating off at 20.6
13:56 heating on at 19.4
14:02 heating off at 20.6
14:14 heating on at 19.4
14:20 heating off at 20.6
14:32 heating on at 19.4
14:38 heating off at 20.6
14:50 heating on at 19.4
14:56 heating off at 20.6
15:08 heating on at 19.4
15:14 heating off at 20.6
15:26 heating on at 19.4
15:32 heating off at 20.6
15:44 heating on at 19.4
15:50 heating off at 20.6
Room 19.5, target 20.0, heating off, 205 min in total, mode auto
> history
14:10 19.7 ###################
14:20 20.5 ####################
14:30 19.5 ###################
14:40 20.3 ####################
14:50 19.6 ###################
15:00 20.1 ####################
15:10 20.0 ####################
15:20 19.9 ###################
15:30 20.4 ####################
15:40 19.7 ###################
15:50 20.5 ####################
16:00 19.5 ###################
60 readings: lowest 19.5, highest 20.5, average 20.0
> recent
(50 older notes are gone)
13:38 heating on at 19.4
13:44 heating off at 20.6
13:56 heating on at 19.4
14:02 heating off at 20.6
14:14 heating on at 19.4
14:20 heating off at 20.6
14:32 heating on at 19.4
14:38 heating off at 20.6
14:50 heating on at 19.4
14:56 heating off at 20.6
15:08 heating on at 19.4
15:14 heating off at 20.6
15:26 heating on at 19.4
15:32 heating off at 20.6
15:44 heating on at 19.4
15:50 heating off at 20.6
> quit
Goodbye.
```

```output for=ex1.c args="--version" input=""
thermostat unknown, a reading every 10 min
```

The tests of `control` have three new parts. The ring is tested at its borders. And one test does *not* take the events out for 1000 minutes: then the first eight must still be there, and the others must have been counted. With CMake:

```console setup="export CLICOLOR=0; mkdir -p support/include support/src control/include control/src data/include data/src app tests; cp root.cmake CMakeLists.txt; cp presets.json CMakePresets.json; for d in support control data app tests; do cp $d.cmake $d/CMakeLists.txt; done; cp log.h support/include; cp log.c support/src; cp device.h history.h ring.h control/include; cp device.c history.c ring.c control/src; cp storage.h moment.h journal.h report.h data/include; cp storage.c moment.c journal.c report.c data/src; cp ex1.c app/main.c; cp commands.h commands.c recorder.h recorder.c app; cp check.h test-control.c test-data.c tests; cmake --preset debug > /dev/null; cmake --build --preset debug > /dev/null" match="Test #1: control \.+ +Passed[\s\S]*100% tests passed"
$ ctest --preset debug | grep -E 'Test #|tests passed'
1/4 Test #1: control ..........................   Passed    0.01 sec
2/4 Test #2: data .............................   Passed    0.23 sec
3/4 Test #3: version ..........................   Passed    0.01 sec
4/4 Test #4: refuses_wrong_date ...............   Passed    0.01 sec
100% tests passed, 0 tests failed out of 4
```

And `control` still fits onto the chip:

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -Os -mcpu=cortex-m3 -mthumb -c ring.c history.c device.c
$ arm-none-eabi-size ring.o history.o device.o
   text	   data	    bss	    dec	    hex	filename
    213	      0	      0	    213	     d5	ring.o
    251	      0	      0	    251	     fb	history.o
    434	      0	      0	    434	    1b2	device.o
```

Less than one kilobyte for the whole control. But the history now needs 128 · 4 bytes of RAM, so half a kilobyte. On a very small chip, one would store the readings as `int16_t`, and halve that.
:::
:::

### Two ways of being full

Why does the history give up the *oldest* one, but the event queue refuse the *newest* one?

- For the history and the recorder, the present is interesting. Whoever asks "what has happened lately?" wants the end of the story.
- An event is an order: "write this reading into the journal". In this program, the events are always taken out between two calls of `thermostat_tick`, so nothing can happen. But with an interrupt, `thermostat_tick` could run *while* somebody is reading the oldest event. If it were overwritten in this moment, half of it would be old and half new. In [Ring buffer](14-06-ring-buffer.md), you learned the rule: only the consumer may change `out`. So the producer has only one choice: refusing. (`ring_put_over` changes `out`, too. So it is only allowed where both sides never run at the same time, as with the history and the recorder.)

In both cases, `lost` counts what is missing. The command `recent` shows it for the notes. For the events, your test checks it. A queue that loses something in silence is dangerous: everybody believes that the data is complete.

::: in-firmware How large must it be?
In the simulation, the events are taken out after every minute, so two places would be enough. On the device, the main program may be busy for some seconds, for example with writing into the flash. In this time, no event may be lost. So multiply: the largest number of events per second, times the longest pause in seconds, times two for safety. And let the device report `lost` in its status. If it is ever larger than 0, one of your assumptions was wrong.
:::

::: mistake The recorder that records its own end
**What you see:** a device reports an error, somebody comes after two days and reads out the last 16 notes. All of them say "heating on", "heating off".

**Why:** the ring reaches back only a few hours. The error lies long before that.

**How to avoid it:** stop the recording some time after an error, or copy the ring to another place at once, for example into the flash. Many devices have two rings: one for everything, and a small one only for errors, which fills up slowly.

**It happens to professionals, too.** In January 2024, a piece of the wall of an airliner flew away shortly after take-off from Portland. The pilots landed safely. The voice recorder in the cockpit was a ring for two hours. After the landing, nobody switched it off, so it overwrote the accident with the sounds of the time afterwards. The head of the investigation then called for recorders that store 25 hours.
:::

## A second task: the most frequent words [Core]

A single way of storing is often not enough. The interesting solutions *combine* two.

::: exercise 2 Count, and choose
Write `ex2.c`. The program gets a number k from 1 to 50 as its argument. It reads words from the input until its end, perhaps millions of them. A word is what `scanf` with `%30s` reads: everything up to the next space, and at most 30 characters. Then it prints the k most frequent ones, each as `NUMBER WORD`, the most frequent one first, and with equal numbers in alphabetical order. If there are fewer different words, it prints all of them. Without a correct argument, it prints `how many?` and ends with 2.

The program must not sort all words. Count with a hash table that grows, and choose with a heap that never has more than k entries. For `./ex2 3` and the input `b a c a b d a b e`, it prints

```
3 a
3 b
1 c
```

::: hint
First write one function `before(a, b)`: does a belong in front of b in the output? Table, heap and output all rely on it.
:::

::: hint
The heap contains the best k so far. On top is the *worst* of them, which would come last in the output. A new entry only has to be compared with this one: if it is better, it takes its place.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion" args="3" input="b a c a b d a b e\n"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { WORD = 31, MOST = 50, FIRST_PLACES = 64 };

struct entry {
    char word[WORD];
    long times;
    struct entry *next;
};

struct table {
    struct entry **places;
    size_t place_count;
    size_t count;
};

static uint32_t hash_text(const char *text)
{
    uint32_t hash = 2166136261U;

    for (; *text != '\0'; text++) {
        hash ^= (unsigned char)*text;
        hash *= 16777619U;
    }
    return hash;
}

static bool grow(struct table *t)
{
    size_t bigger = t->place_count == 0 ? FIRST_PLACES : t->place_count * 2;
    struct entry **places = calloc(bigger, sizeof *places);

    if (places == NULL) {
        return false;
    }
    for (size_t i = 0; i < t->place_count; i++) {
        for (struct entry *e = t->places[i], *next; e != NULL; e = next) {
            struct entry **head = &places[hash_text(e->word) % bigger];

            next = e->next;
            e->next = *head;
            *head = e;
        }
    }
    free(t->places);
    t->places = places;
    t->place_count = bigger;
    return true;
}

static bool count_word(struct table *t, const char *word)
{
    if (t->count >= t->place_count && !grow(t)) {
        return false;
    }

    struct entry **arrow = &t->places[hash_text(word) % t->place_count];

    while (*arrow != NULL && strcmp((*arrow)->word, word) != 0) {
        arrow = &(*arrow)->next;
    }
    if (*arrow == NULL) {
        *arrow = calloc(1, sizeof **arrow);
        if (*arrow == NULL) {
            return false;
        }
        strcpy((*arrow)->word, word);
        t->count++;
    }
    (*arrow)->times++;
    return true;
}

/* Does a belong in front of b in the output? */
static bool before(const struct entry *a, const struct entry *b)
{
    return a->times != b->times ? a->times > b->times : strcmp(a->word, b->word) < 0;
}

/* A heap with the entry on top that would come LAST in the output. */
static void sink(const struct entry **heap, int count, int i)
{
    while (2 * i + 1 < count) {
        int child = 2 * i + 1;

        if (child + 1 < count && before(heap[child], heap[child + 1])) {
            child++;
        }
        if (!before(heap[i], heap[child])) {
            return;
        }

        const struct entry *help = heap[i];

        heap[i] = heap[child];
        heap[child] = help;
        i = child;
    }
}

static void put(const struct entry **heap, int *count, const struct entry *e)
{
    int i = (*count)++;

    while (i > 0 && before(heap[(i - 1) / 2], e)) {
        heap[i] = heap[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    heap[i] = e;
}

static void print_most(const struct table *t, int k)
{
    const struct entry *heap[MOST];
    const struct entry *result[MOST];
    int count = 0;

    for (size_t i = 0; i < t->place_count; i++) {
        for (const struct entry *e = t->places[i]; e != NULL; e = e->next) {
            if (count < k) {
                put(heap, &count, e);
            } else if (before(e, heap[0])) {
                heap[0] = e;
                sink(heap, count, 0);
            }
        }
    }

    int found = count;

    while (count > 0) {
        result[count - 1] = heap[0];
        heap[0] = heap[--count];
        sink(heap, count, 0);
    }
    for (int i = 0; i < found; i++) {
        printf("%ld %s\n", result[i]->times, result[i]->word);
    }
}

static void free_all(struct table *t)
{
    for (size_t i = 0; i < t->place_count; i++) {
        for (struct entry *e = t->places[i], *next; e != NULL; e = next) {
            next = e->next;
            free(e);
        }
    }
    free(t->places);
}

int main(int argc, char **argv)
{
    struct table t = {0};
    char word[WORD] = "";
    char *end = NULL;
    long k = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    bool ok = true;

    if (k < 1 || k > MOST || *end != '\0') {
        printf("how many?\n");
        return 2;
    }
    while (ok && scanf("%30s", word) == 1) {
        ok = count_word(&t, word);
    }
    if (ok) {
        print_most(&t, (int)k);
    } else {
        printf("no memory\n");
    }
    free_all(&t);
    return ok ? 0 : 1;
}
```

```output for=ex2.c
b a c a b d a b e
3 a
3 b
1 c
```

```output for=ex2.c args="10" input="one two two\n"
one two two
2 two
1 one
```

```output for=ex2.c args="0" input="x\n" exit=2
how many?
```

For n words, u of them different, the counting is O(n), and the choosing O(u · log k). Sorting would be O(u · log u). With 100,000 different words and k = 10, the heap needs at most three or four exchanges for each word, and most words do not even get in.
:::
:::

::: tip Make it yours
- **Search in the history.** A command `since 14:00` shows all readings from this time on. The readings are sorted by time. Which search fits?
- **More than one room.** Give each room a `struct thermostat`, and keep the times of the next readings in a heap. Then every room can have another interval.
- **Undo.** `undo` takes back the last change of target or mode. What do you store, and in what?
- **Measure.** Let the thermostat run for a year (525,600 minutes) in a test. How long does it take, and where is the time spent?
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 14.

```quiz
Q: An address book has 200,000 entries. You look up names all day long, and once a week, somebody adds one. What is a good and simple choice?
- [x] a sorted array with a binary search :: Yes. 18 steps for each search, and moving once a week does not matter.
- [ ] a linked list :: Each search would walk through half of it.
- [ ] a heap :: It only knows the first one.
why: If the data hardly changes, the sorted array is hard to beat.

Q: `for (i = 0; i < n; i++) if (list_contains(list, x[i])) ...` Both the list and the array `x` have n elements. Which class?
- [ ] O(n) :: The function in the loop has a loop of its own.
- [x] O(n²) :: Yes. A hidden loop inside a loop.
- [ ] O(log n) :: In a list, nothing can be halved.
why: Look into the functions that are called in a loop.

Q: `unsigned int in = 3, out = 4294967295;` What is `in - out`?
- [ ] a negative number :: There are none with unsigned types.
- [x] 4 :: Yes. The subtraction wraps around, as in a ring whose counter has passed its end.
- [ ] undefined behaviour :: Only the overflow of *signed* types is.
why: That is why the counters of a ring are unsigned.

Q: A function returns `&items[i]` from a dynamic array. When does this address become invalid?
- [ ] when the function returns :: The array lies on the heap.
- [ ] when `i` changes :: The address was calculated before.
- [x] when the array grows :: Yes. Then the elements may move to another place.
why: For addresses that must stay valid, there are lists, or an index in place of an address.

Q: Which line removes the node at `*arrow` from a singly linked list?
- [ ] `arrow = (*arrow)->next;` :: The types do not even fit.
- [ ] `(*arrow)->next = NULL;` :: This cuts off the rest of the list.
- [x] `*arrow = (*arrow)->next;` :: Yes. The arrow is bent to the next node. Remember the old one before that, for `free`.
why: One changes the pointer that leads to the node, and not the node.

Q: A signal handler or an interrupt puts values into a ring, and the main program takes them out. What must *not* happen?
- [ ] that the ring is full :: This can happen, and is dealt with.
- [x] that both sides change the same counter :: Yes. That is why the producer only changes `in`, and the consumer only `out`.
- [ ] that the main program is slower for a moment :: The ring is there for exactly this.
why: One writer for each variable.

Q: You store your settings with a checksum. When loading, the checksum is right. What do you still have to check?
- [ ] nothing :: The checksum only says that nothing was changed by chance.
- [x] whether each value is in its permitted range :: Yes. The file could come from another version, or from somebody who can calculate checksums.
- [ ] the checksum a second time :: The result would be the same.
why: Whole and correct are two different things.

Q: Which sorting method keeps the order of equal elements?
- [ ] quicksort :: It exchanges over long distances.
- [ ] heapsort :: This one, too.
- [x] merge sort :: Yes, if the left one goes first with equal elements.
why: Such a method is called stable.

Q: The compiler says `'static' is not at beginning of declaration`. What is it about?
- [x] a line such as `const static int x = 1;` :: Yes. It is allowed, but the usual order is storage class, qualifiers, type.
- [ ] a missing definition :: This would be a message of the linker.
- [ ] a wrong type :: The type is not concerned.
why: The first word in a declaration is the storage class.

Q: In which order do you visit the nodes of a tree in order to free it?
- [ ] pre-order :: Then the arrows to the children are gone.
- [ ] in-order :: Then the node is freed before its right subtree.
- [x] post-order :: Yes. The node comes last.
why: Whoever is still needed must not be freed.

Q: `assert(ring_count(&r) < SIZE);` stands in front of putting in a value from a sensor. What is wrong with it?
- [ ] The condition is the wrong way round :: It says correctly that there is still room.
- [x] A full ring is something that can happen, and not a mistake of the programmer :: Yes. So the program must react, and not stop. And with `NDEBUG`, the check is gone.
- [ ] Nothing, this is how it should be :: On a device, `assert` would end everything.
why: `assert` is for things that can never happen if the program is right.

Q: A breadth-first search finds the harbour in three steps. What do you know?
- [x] There is no way with fewer edges :: Yes. All places at distance 2 were looked at before.
- [ ] It is the only way with three edges :: There may be several.
- [ ] It is the shortest way in kilometres :: It only counts edges.
why: The queue lets the rings grow one by one.
```

## Summary [Core]

::: summary
- Choose the way of storing by what you do most often. In case of doubt, take an array behind a clean interface.
- A module can do only the arithmetic, and leave the data to the caller. Then it fits every type.
- Whoever notices something puts a message into a queue, with everything that is needed later. Somebody else deals with it.
- When a ring is full: give up the oldest one if only the latest things are interesting, and refuse the newest one if both sides may run at the same time. In both cases, count what is missing.
- Good solutions often combine two ways of storing: table and list, table and heap.

| Building block | Where it is in the solution |
|---|---|
| arithmetic of a ring | `ring.c` in `control` |
| events in place of return values | `report_event`, `thermostat_next_event` in `device.c` |
| dealing with the events | `handle_events` in `commands.c` |
| the last 16 notes | `recorder.c` in `app` |
| the k most frequent | table and heap in `ex2.c` |
:::

Your programs can now store and find nearly everything. But they still live in their own small world: a terminal and a few files. In Part 15, you learn to speak directly with the operating system: start other programs, connect with computers on the other side of the world, and wait for ten things at the same time.
