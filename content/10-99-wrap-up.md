# Part 10 wrap-up

On the morning of 1 January 2011, many people overslept. The evening before, they had set the alarm on their iPhone. In the morning, it did not ring.

Not all alarms were affected. On the iPhone, you can set an alarm that rings only *once*, or one that repeats, for example every weekday. The repeating ones worked. The ones for a single day stayed silent. Apple confirmed the fault, and said that everything would work again on 3 January. Until then, people should set a repeating alarm. The company did not say what the cause was. On 3 January, some people still reported silent phones.

The interesting thing is what had *not* happened. Nobody had installed a new version that night. It was the same program as the day before. Only the date was different. A program that deals with time can work for months, and then fail on one certain day.

How do you find such a mistake before your customers do? You cannot wait for New Year's Day. You need a way to tell the program: "pretend that it is 31 December, 23:50."

Your thermostat gets a clock now. It writes a journal with the time of each reading, and calculates from it how the day went. And from the beginning, it is built in such a way that you can set its clock to any moment, also to New Year's Eve.

::: goals
- Use the standard library in a larger program: time, numbers from text, sorting, mathematics
- Separate the calculation of a report from reading and printing
- Make a program testable that depends on the time
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| say in which header something is, and read its description? | [Map of the library](10-01-map-of-the-library.md) |
| say why `isalpha` needs an `unsigned char`? | [Testing characters and text](10-02-testing-characters-and-text.md) |
| turn a text into a number, and recognise every error? | [Numbers from text](10-03-numbers-from-text.md) |
| choose between `floor`, `ceil`, `trunc` and `round`? | [Math](10-04-math.md) |
| draw a fair random number, and say when `rand` is forbidden? | [Random numbers](10-05-random-numbers.md) |
| write a comparison function that cannot overflow? | [Sorting and searching with the library](10-06-sorting-and-searching-with-the-library.md) |
| calculate a date that is 45 days later? | [Time](10-07-time.md) |
| say what `exit` still does, and `abort` does not? | [Ending a program](10-08-ending-a-program.md) |
| write numbers into a file so that they can be read in every country? | [Locale and wide text](10-09-locale-and-wide-text.md) |
| write your own function for messages, with a check of its format? | [Variadic functions](10-10-variadic-functions.md) |
| find out whether a calculation divided by zero? | [Rare numeric headers](10-11-rare-numeric-headers.md) |

## Project: thermostat, version 6 [Core]

### What is new for the user

The thermostat shows the time in place of "minute 27". There are two new commands, `time` and `report`. And there is a second file, the **journal**, in which every reading is kept:

So that you can see everything at once, the commands come from a file here: `wait` with 120 minutes, then `report`, then `quit`. They do not appear in the output, because nobody types them.

```console setup="gcc -std=c17 ex1.c commands.c report.c journal.c moment.c storage.c device.c history.c -o thermostat -lm"
$ printf 'wait\n120\nreport\nquit\n' > input.txt
$ ./thermostat -t "2027-01-15 06:00" < input.txt
THERMOSTAT 6
It is Friday, 15 January 2027, 06:00.
No settings yet.
Type help for a list of commands.
> Minutes (1-600): 06:01 heating on at 18.0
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
Room 20.4, target 20.0, heating on, 48 min in total, mode auto
> 12 readings from 2027-01-15 06:10 to 2027-01-15 08:00
room     average 20.0, median 20.0, spread 0.31
lowest   19.5 on Fri 2027-01-15 07:00
highest  20.5 on Fri 2027-01-15 06:50
heating  40% of the time, most from 06:00 to 07:00 (25 min)
> Goodbye.
$ head -n 3 thermostat.log
1799993400 200 10
1799994000 199 3
1799994600 204 5
```

`head -n 3` shows the first three lines of the journal. Each one has three numbers: the time, the temperature of the room in tenths of a degree, and for how many of the last ten minutes the heating was on.

The first number, 1799993400, is 06:10 on this day in the time zone UTC. If your computer is in another time zone, you see a different one, because 06:10 is then a different moment. The two others are the same everywhere.

For people, the thermostat always uses *local* time, as a clock on the wall does: when it reads the option `-t`, on the screen, and in the report. So use `localtime` and `mktime`, not `gmtime`. Only the number in the journal does not depend on the time zone.

One more detail: the heating was switched off at 20.6 degrees, but the report says that the highest temperature was 20.5. This is right. The report knows only the readings in the journal, one every ten minutes, and not what happened in between.

The option `-t` sets the clock. Without it, the thermostat begins at the real time. When you type `wait`, it is still only the simulated clock that moves on, so that you do not have to sit there for two hours.

### Number or text?

Why does the journal not say `2027-01-15 06:10`? Because of the rule from [Time](10-07-time.md): numbers for programs, texts for people. The number is the same in every time zone. It can be compared and subtracted. And there is no hour that exists twice when the clocks are put back in autumn.

For the same reason, there is no `setlocale` in this program. The settings file and the journal must look the same in every country.

| Field | Meaning | Permitted |
|---|---|---|
| time | seconds since 1970 | 0 up to the end of the year 9999 |
| room | tenths of a degree | -500 to 1000 |
| minutes on | since the last reading | 0 to 10 |

A good line has exactly three numbers, each in its permitted range, and nothing else except for spaces. Every other line is passed over and counted. A journal may contain half a line, for example after a power cut. That is no reason to throw away the rest.

### Where the new parts belong

| Module | Task | Uses these other modules |
|---|---|---|
| `moment` | text to time and back | none |
| `journal` | lines of the file to readings, and back | only one constant from `device` |
| `report` | readings to statistics, and printing them | `journal` for the type of a reading, `moment` for dates and hours |
| `commands` | two new commands, times in place of minutes | all of these |

```layers alt="The modules from top to bottom: main, commands, then report, then journal and moment, then storage, device, and history."
`ex1.c` | options, start, exit status
`commands` | menu, output, the simulated clock
`report` | average, median, spread, busiest hour
`journal`, `moment` | lines of the file; dates and times
`storage`, `device` | settings; one minute of heating
`history` | ring of readings
```

`history`, `device` and `storage` remain *exactly* as they were in version 5. Not a single line changes. That is the reward for the work in Part 9: a new feature mostly means new files, and not changes everywhere.

Notice that `device` still does not know what time it is. It only knows how many minutes have passed. `commands` turns this into a time: start + minutes × 60.

### What a report calculates

From a list of readings, five things are to be worked out:

- **Average**: the sum divided by the number.
- **Median**: sort the values, and take the one in the middle. If the number is even, take the average of the two in the middle. The median is not disturbed by single wild values. If somebody holds a candle to the sensor, the average jumps, and the median hardly notices.
- **Spread** (*standard deviation*): how far are the values typically from the average? For each value, take the difference from the average and square it. The root of the average of these squares is the spread. 0 means that all are the same.
- **Heating**: which share of the time was it on? Each reading stands for the ten minutes before it. So add up the minutes on, and divide by the number of readings times 10. If the program did not run for a night, there are no readings for this time. So the night is simply not included, and you do not have to do anything about it.
- **Busiest hour**: for each hour of the day, 0 to 23, add up the minutes of heating. If the journal contains several days, all of them are added, so the sum for the hour from 6 to 7 can be more than 60 minutes. Which hour has the largest sum?

A small example, with the temperatures 20, 20, 21 and 23: the average is 21. The median is 20.5, between the 20 and the 21 in the middle. The differences from the average are -1, -1, 0 and 2, their squares 1, 1, 0 and 4, on average 1.5, and the root of this is about 1.22.

### Separate calculating from everything else

The function that calculates gets an array, and hands back a structure:

```c part
bool report_make(const struct reading *list, size_t count, struct report *r);
```

Two structures carry the data from one module to the next. `struct reading` is one line of the journal, and `struct report` is the finished report:

```c part
struct reading {
    time_t when;
    int room;                   /* tenths of a degree */
    int minutes_on;             /* heating, since the reading before */
};

struct report {
    size_t count;
    time_t first;
    time_t last;
    double average;
    double median;
    double spread;
    struct reading lowest;
    struct reading highest;
    double heating;             /* share of the time, 0 to 1 */
    int busiest_hour;
    int busiest_minutes;
};
```

`report_make` opens no file, it prints nothing, and it does not ask what time it is. So a test can put four readings into an array, with the temperatures 20, 20, 21 and 23 from above and any times, and check whether the average is 21 and the median 20.5. If the report ever shows something strange, you know within a minute whether the calculation is wrong, or the reading, or the printing.

```flow alt="The file thermostat.log is read by journal_load into an array of readings. report_make calculates a struct report from it. report_print prints it."
The file `thermostat.log` -> `journal_load` reads it -> An array of readings -> `report_make` calculates -> A `struct report` -> `report_print` writes it out -> A text for people
```

The other new functions, with their module:

```c part
bool moment_parse(const char *text, time_t *result);
void moment_format(char *out, size_t size, const char *format, time_t when);
int moment_hour(time_t when);

bool journal_append(const char *name, const struct reading *r);
bool journal_read(FILE *in, struct journal *j);
bool journal_load(const char *name, struct journal *j);
void journal_free(struct journal *j);
```

As with `storage`, `journal_read` works with an open stream, so that a test can use `tmpfile()`. `journal_load` opens the file with this name, and calls `journal_read`. `struct journal` contains the readings in an array that grows:

```c part
/* Start with {0}. */
struct journal {
    struct reading *list;
    size_t count;               /* readings in the list */
    size_t capacity;            /* so many have room */
    int skipped;                /* lines that were not usable */
};
```

What do the functions with `bool` hand back?

| Function | `false` means |
|---|---|
| `moment_parse` | this is not a time, or there is no such day |
| `journal_append` | the file could not be written, the reason is in `errno` |
| `journal_read`, `journal_load` | the file could not be read, or there was no memory. A file that does not exist yet is *not* an error: the journal is then empty |
| `report_make` | there are no readings, or there was no memory (for the median, the temperatures are copied and sorted) |

### Step by step

1. **Copy version 5** (yours, or the solution from [Part 9](09-99-wrap-up.md)) to `my-work/10-99/ex1/`. The three modules that do not change are also in `code/10-99-wrap-up/`.
2. **`moment`**, with a test: `2027-02-29 10:00` is refused, and what was read comes out again in the same form.
3. **The clock in `commands`**: the start time into `struct session`, the command `time`, and times in the output of `wait` and `history`.
4. **`journal_append`**, and call it whenever `thermostat_tick` reports `EVENT_STORED`. Look at the file with `cat`.
5. **`journal_read`** and **`report_make`**, each one with tests first.
6. **The command `report`**.
7. **The options `-j` and `-t`** in `main`, with the usage message and the exit status 2, and the new title.

Translate everything with one command. The order of the `.c` files does not matter, but `-lm` must stand at the end:

```
gcc -std=c17 -Wall -Wextra -Wpedantic *.c -o thermostat -lm
```

::: tip Try special days
Try the night of 31 December, or in a country with summer time, the last Sunday in March: `TZ=Europe/Berlin ./thermostat -t "2027-03-28 01:30"`, and then `wait` for 120 minutes. What does the clock show after 01:59? With an option such as `-t`, you see today what will otherwise be seen by your customers.
:::

::: project 1 The thermostat with a memory
Write version 6 in the folder `my-work/10-99/ex1/`, and check it with `python3 ../../tools/try.py 10-99 1` from `my-work/10-99/`. The check only looks at the output:

- Title `THERMOSTAT 6`, then a line such as `It is Friday, 15 January 2027, 06:00.`, and then as in version 5.
- Options, in any order: `-f FILE` for the settings, `-j FILE` for the journal (otherwise `thermostat.log`), `-t "YYYY-MM-DD HH:MM"` for the start time. For an unknown option, a missing value or a time that does not exist, print `Usage: thermostat [-f FILE] [-j FILE] [-t "YYYY-MM-DD HH:MM"]` on `stderr`, and nothing else, and hand back 2.
- `time` prints the line `It is ...` with the time of the simulated clock.
- `wait` and `history` show times such as `06:27`.
- `report` prints five lines, in exactly the form of the example above. The labels are 9 characters wide (`%-9s`), temperatures have one digit after the point, the spread has two, and the share is a whole number of percent. The formats of the times are `%F %H:%M` and `%a %F %H:%M`. If there are several equal extreme values, the first one in the journal counts, and with equally busy hours, the earlier one. The last hour of the day is `from 23:00 to 00:00`. If the heating was never on, the last line ends after `0% of the time`.
- Without any readings, `report` prints only `No readings yet.`
- In both cases: if lines had to be passed over, a line `(N lines skipped)` comes before everything else. Always write `lines` and `readings`, also for 1.
- If the journal cannot be written, print `Journal not written: ` on `stdout`, and behind it the reason, `strerror(errno)`. Do this only the first time, not again for every reading. The heating goes on.

::: hint
The third number in the journal: `struct thermostat` has a counter `minutes_on`. It counts all minutes of heating since the start, for example 10 at the first reading and 13 at the second. In the journal, you need the minutes since the *last* reading, so 10 and then 3. So remember in `struct session` how high the counter was at the last reading, beginning with 0, and subtract.
:::

::: hint
Reading the journal: an array that grows, as in [Growing memory safely](07-03-growing-memory-safely.md). For each line, call `strtoll` three times, and each time go on where the last one stopped.
:::

::: hint
For the busiest hour: `int minutes[24] = {0};`. A reading at 07:00 describes the time from 06:50 to 07:00. So take the hour of the moment *one minute before* the reading.
:::

::: hint
For the median, sort a *copy* of the temperatures. The list itself is `const`, and its order must not change.
:::

::: solution
The files `history.h`, `history.c`, `device.h`, `device.c`, `storage.h` and `storage.c` are the same as in the solution of [Part 9](09-99-wrap-up.md). They are also in the folder `code/10-99-wrap-up/`.

```c file=history.h hidden
#ifndef HISTORY_H
#define HISTORY_H

enum { HISTORY = 12 };          /* so many readings are kept: 2 hours */

/* A ring: the last HISTORY readings. Start with {0}. */
struct history {
    int readings[HISTORY];
    int stored;                 /* all since the start, also the overwritten ones */
};

struct summary {
    int lowest;
    int highest;
    int average;
};

void history_add(struct history *h, int value);
int history_count(const struct history *h);

/* i = 0 is the oldest reading that is still there. */
int history_get(const struct history *h, int i);

/* There must be at least one reading. */
struct summary history_summary(const struct history *h);

#endif
```

```c file=history.c part hidden
#include <assert.h>
#include "history.h"

void history_add(struct history *h, int value)
{
    h->readings[h->stored % HISTORY] = value;
    h->stored++;
}

int history_count(const struct history *h)
{
    return h->stored < HISTORY ? h->stored : HISTORY;
}

int history_get(const struct history *h, int i)
{
    assert(i >= 0 && i < history_count(h));
    return h->readings[(h->stored - history_count(h) + i) % HISTORY];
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
    INTERVAL = 10               /* one reading every 10 minutes */
};

enum mode { MODE_AUTO, MODE_FROST, MODE_OFF, MODE_COUNT };

/* What the user has chosen. This part survives a restart. */
struct settings {
    int target;
    enum mode mode;
};

struct thermostat {
    struct settings settings;
    int room;
    int minutes_on;
    int elapsed;                /* minutes since the start */
    bool heating;
    struct history history;
};

/* What can happen in one minute. Several are possible at the same time. */
enum event {
    EVENT_SWITCHED = 1u << 0,
    EVENT_STORED = 1u << 1
};

/* Lets one minute pass. Hands back what has happened, as EVENT_ flags. */
unsigned int thermostat_tick(struct thermostat *t);

/* false if the wish is not from 5 to 30 degrees. Then, *s stays as it is. */
bool settings_set_target(struct settings *s, double degrees);

/* "auto", "frost" or "off". */
const char *mode_name(enum mode mode);

#endif
```

```c file=device.c part hidden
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

unsigned int thermostat_tick(struct thermostat *t)
{
    unsigned int events = 0;
    bool wanted = wants_heat(t);

    if (wanted != t->heating) {
        t->heating = wanted;
        events |= EVENT_SWITCHED;
    }
    if (t->heating) {
        t->minutes_on++;
    }
    t->room = next_room(t->room, t->heating);
    t->elapsed++;
    if (t->elapsed % INTERVAL == 0) {
        history_add(&t->history, t->room);
        events |= EVENT_STORED;
    }
    return events;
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

The time:

```c file=moment.h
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

```c file=moment.c part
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

The journal:

```c file=journal.h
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

```c file=journal.c part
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

The report:

```c file=report.h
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

```c file=report.c part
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
        /* a reading at 07:00 is about the ten minutes before it */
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

The program with `main`. For its messages, it has a small variadic function:

```c file=ex1.c with="commands.c report.c journal.c moment.c storage.c device.c history.c" flags="-lm" args="-t '2027-01-15 06:00'" input="target\n21.5\nwait\n90\ntime\nhistory\nreport\nquit\n"
#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commands.h"
#include "device.h"
#include "moment.h"
#include "storage.h"

enum { FAILED = 1, WRONG_USE = 2 };

struct options {
    const char *settings;
    const char *journal;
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
        } else if (strcmp(argv[i], "-t") != 0 || !moment_parse(argv[i + 1], &o->start)) {
            return false;
        }
    }
    return true;
}

/* false if the program should not go on with this file. */
static bool load(const char *name, struct settings *s)
{
    switch (storage_load(name, s)) {
    case STORAGE_OK:
        printf("Settings from %s.\n", name);
        return true;
    case STORAGE_MISSING:
        printf("No settings yet.\n");
        return true;
    case STORAGE_DAMAGED:
        complain("%s is damaged, some start values are used", name);
        return true;
    case STORAGE_NEWER:
        complain("%s belongs to a newer version", name);
        return false;
    case STORAGE_FAILED:
        complain("%s: %s", name, strerror(errno));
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
    if (!read_options(argc, argv, &o)) {
        fprintf(stderr, "Usage: thermostat [-f FILE] [-j FILE] [-t \"YYYY-MM-DD HH:MM\"]\n");
        return WRONG_USE;
    }

    struct session session = {
        .thermostat = &t, .settings_file = o.settings, .journal_file = o.journal,
        .start = o.start
    };

    printf("THERMOSTAT 6\n");
    commands_print_time(&session);
    if (!load(o.settings, &t.settings)) {
        return FAILED;
    }
    commands_run(&session);
    printf("Goodbye.\n");
    return 0;
}
```

```output for=ex1.c
THERMOSTAT 6
It is Friday, 15 January 2027, 06:00.
No settings yet.
Type help for a list of commands.
> target
Target (5-30): 21.5
Saved.
> wait
Minutes (1-600): 90
06:01 heating on at 18.0
06:22 heating off at 22.2
06:35 heating on at 20.9
06:41 heating off at 22.1
06:53 heating on at 20.9
06:59 heating off at 22.1
07:11 heating on at 20.9
07:17 heating off at 22.1
07:29 heating on at 20.9
Room 21.3, target 21.5, heating on, 41 min in total, mode auto
> time
It is Friday, 15 January 2027, 07:30.
> history
06:10 20.0 ####################
06:20 22.0 ######################
06:30 21.3 #####################
06:40 22.1 ######################
06:50 21.1 #####################
07:00 21.9 #####################
07:10 20.9 ####################
07:20 21.7 #####################
07:30 21.3 #####################
lowest 20.0, highest 22.1, average 21.4
> report
9 readings from 2027-01-15 06:10 to 2027-01-15 07:30
room     average 21.4, median 21.3, spread 0.62
lowest   20.0 on Fri 2027-01-15 06:10
highest  22.1 on Fri 2027-01-15 06:40
heating  46% of the time, most from 06:00 to 07:00 (33 min)
> quit
Goodbye.
```

```output for=ex1.c args="-j night.log -t '2027-01-15 03:00'" input="report\nq\n"
THERMOSTAT 6
It is Friday, 15 January 2027, 03:00.
No settings yet.
Type help for a list of commands.
> report
(2 lines skipped)
8 readings from 2027-01-15 00:10 to 2027-01-15 01:40
room     average 20.2, median 20.1, spread 0.60
lowest   19.5 on Fri 2027-01-15 00:40
highest  21.2 on Fri 2027-01-15 01:10
heating  30% of the time, most from 00:00 to 01:00 (14 min)
> q
Goodbye.
```

```output for=ex1.c args="-t '2026-12-31 23:50' -j new-year.log" input="wait\n20\nhistory\nti\nq\n"
THERMOSTAT 6
It is Thursday, 31 December 2026, 23:50.
No settings yet.
Type help for a list of commands.
> wait
Minutes (1-600): 20
23:51 heating on at 18.0
00:04 heating off at 20.6
Room 19.9, target 20.0, heating off, 13 min in total, mode auto
> history
00:00 20.0 ####################
00:10 19.9 ###################
lowest 19.9, highest 20.0, average 20.0
> ti
It is Friday, 01 January 2027, 00:10.
> q
Goodbye.
```

```output for=ex1.c args="-j no-such-folder/a.log -t '2027-01-15 06:00'" input="wait\n30\nreport\nq\n"
THERMOSTAT 6
It is Friday, 15 January 2027, 06:00.
No settings yet.
Type help for a list of commands.
> wait
Minutes (1-600): 30
06:01 heating on at 18.0
Journal not written: No such file or directory
06:14 heating off at 20.6
06:26 heating on at 19.4
Room 20.4, target 20.0, heating on, 18 min in total, mode auto
> report
No readings yet.
> q
Goodbye.
```

```output for=ex1.c args="-t '2027-02-29 06:00'" input="" exit=2
Usage: thermostat [-f FILE] [-j FILE] [-t "YYYY-MM-DD HH:MM"]
```

```output for=ex1.c args="-j" input="" exit=2
Usage: thermostat [-f FILE] [-j FILE] [-t "YYYY-MM-DD HH:MM"]
```

The user interface. `struct session` is now in the header, because `main` fills it in:

```c file=commands.h
#ifndef COMMANDS_H
#define COMMANDS_H

#include <stdbool.h>
#include <time.h>
#include "device.h"

/* What every command gets. The last two members begin with 0. */
struct session {
    struct thermostat *thermostat;
    const char *settings_file;
    const char *journal_file;
    time_t start;                       /* when the simulated clock began */
    int minutes_written;                /* minutes of heating in the journal */
    bool journal_failed;                /* the user already knows */
};

void commands_print_time(const struct session *s);

/* Reads commands from stdin until "quit" or the end of the input. */
void commands_run(struct session *s);

#endif
```

```c file=commands.c part
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "commands.h"
#include "journal.h"
#include "moment.h"
#include "report.h"
#include "storage.h"

enum { WORD = 10, MAX_MINUTES = 600, TEXT = 60 };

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

static void print_history(const struct session *s)
{
    const struct history *h = &s->thermostat->history;
    int count = history_count(h);

    for (int i = 0; i < count; i++) {
        int number = h->stored - count + i;         /* counted from the start */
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

    print_tenths("lowest ", sum.lowest);
    print_tenths(", highest ", sum.highest);
    print_tenths(", average ", sum.average);
    printf("\n");
}

static void save(const struct session *s)
{
    if (storage_save(s->settings_file, &s->thermostat->settings)) {
        printf("Saved.\n");
    } else {
        printf("Not saved: %s\n", strerror(errno));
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
        printf("Journal not written: %s\n", strerror(errno));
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
                save(s);
                return true;
            }
        }
    }
    printf("Not possible.\n");
    return true;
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
        int before = t->room;

        unsigned int events = thermostat_tick(t);

        if (events & EVENT_SWITCHED) {
            print_clock(after(s, t->elapsed));
            printf("heating %s", t->heating ? "on" : "off");
            print_tenths(" at ", before);
            printf("\n");
        }
        if (events & EVENT_STORED) {
            write_reading(s);
        }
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
    {"history", "show the last two hours", run_history},
    {"report", "statistics from the journal", run_report},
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
            printf("Unknown command.\n");
        }
        skip_line();
    }
}
```

And the tests, in the folder `ex1/tests/`. The ones for `history`, `device` and `storage` from version 5 still hold. These are the new ones:

```c file=tests.c with="report.c journal.c moment.c" flags="-lm"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "journal.h"
#include "moment.h"
#include "report.h"

static bool near(double a, double b)
{
    return fabs(a - b) < 1e-9;
}

static time_t at(const char *text)
{
    time_t when = 0;

    assert(moment_parse(text, &when));
    return when;
}

static void test_moment(void)
{
    char text[40] = "";
    time_t when = 7;

    moment_format(text, sizeof text, "%Y-%m-%d %H:%M", at("2028-02-29 23:59"));
    assert(strcmp(text, "2028-02-29 23:59") == 0);
    assert(at("2027-01-01 00:00") - at("2026-12-31 23:50") == 600);
    assert(moment_hour(at("2027-01-15 07:00") - 60) == 6);

    assert(!moment_parse("2027-02-29 10:00", &when));
    assert(!moment_parse("2027-01-15 24:00", &when));
    assert(!moment_parse("2027-01-15", &when));
    assert(!moment_parse("2027-01-15 10:00 or so", &when));
    assert(when == 7);
}

static void test_journal(void)
{
    struct journal j = {0};
    FILE *file = tmpfile();

    assert(file != NULL);
    fputs("1800000000 200 0\n1800000600 -15 10\n", file);
    fputs("1800001200 20\nnonsense\n1800001200 200 11\n-5 200 0\n", file);
    fputs("1800001200 200 5 more\n1800001200 201 5", file);
    rewind(file);
    assert(journal_read(file, &j));
    fclose(file);
    assert(j.count == 3 && j.skipped == 5);
    assert(j.list[1].room == -15 && j.list[1].minutes_on == 10);
    assert(j.list[2].when == 1800001200 && j.list[2].room == 201);
    journal_free(&j);
    assert(j.list == NULL && j.count == 0);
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

    assert(report_make(list, 4, &r));
    assert(near(r.average, 21.0) && near(r.median, 20.5));
    assert(near(r.spread, sqrt(1.5)));
    assert(r.first == list[1].when && r.last == list[3].when);
    assert(r.lowest.when == list[1].when && r.highest.room == 230);
    assert(near(r.heating, 25.0 / 40.0));
    assert(r.busiest_hour == 6 && r.busiest_minutes == 20);

    assert(report_make(list, 1, &r));
    assert(near(r.median, 23.0) && near(r.spread, 0.0));
    assert(!report_make(list, 0, &r));
}

int main(void)
{
    test_moment();
    test_journal();
    test_report();
    printf("All tests passed.\n");
    return 0;
}
```

```output for=tests.c
All tests passed.
```

`night.log`, with which the check tests the report. Two lines are damaged:

```text file=night.log
1799971800 198 0
1799972400 197 0
1799973000 196 0
1799973600 195 4
1799974200 205 10
17999
1799975400 212 10
1799976000 208 0
1799976600 warm 0
1799977200 206 0
```
:::
:::

### Was the library worth it?

Go through the solution, and count what you did *not* have to write: a sorting method, the calendar with its leap years, the names of the weekdays, the square root, the reading of numbers with all their special cases. That would be several hundred lines, and mistakes would be hiding in each of them.

Some places deserve a critical look:

- **`report` reads the whole journal into memory.** At one reading every ten minutes, a year has about 52,000 lines. That is about one megabyte, and no problem for a PC. On a chip, you would have to calculate while reading. For the average, this is easy: you need only the sum so far and the number. For the median, you need all values, because they have to be sorted.
- **The journal grows forever.** Real devices begin a new file every day or every month, and delete the oldest.
- **English names of days.** The report says `Fri`, in every country, because nobody calls `setlocale`. If you want German names on the screen, `LC_TIME` alone is enough. The files would not be affected.

### Make it yours

- **A weekly programme.** From 22 o'clock on, 17 degrees. In the morning, 21 again: at 6 o'clock on weekdays, and at 8 at the weekend. You need `tm_wday` and `tm_hour`. Where does this function belong, and how do you test it?
- **Only one day.** `report 2027-01-15` takes into account only the readings of this day. Watch out: on the day when summer time begins, a day has only 23 hours. So do not calculate the end of the day as start plus 24 hours. Let `mktime` tell you when the next day begins.
- **A sensor that trembles.** Add a small random deviation to each reading, with a fixed seed. How does the spread change?

::: in-firmware Where does a device get the time from?
Your simulated clock is closer to reality than it seems. A small device starts with a counter at zero, which goes up evenly, for example every millisecond. (Each step is called a *tick*.) It learns only later what time it is: from a small clock chip with a battery, from the network, or from a person who presses buttons. The time then *is* a start value plus elapsed ticks, just as here.

Until then, the readings must not be lost. Good firmware stores them together with the counter. As soon as the time is known, it can calculate when the counter was at zero, and so the time of each reading. And it must be able to live with the clock being *set*: then the time jumps, perhaps even backwards. For intervals such as "a reading every ten minutes", it uses the ticks, never the time of day.
:::

## One more repair [Core]

::: exercise 2 The running club
This program contains a few lines of text. Each one describes a run: the name of the runner, the day (in seconds since 1970), the distance in kilometres, and how many seconds the run took. It prints the runs, the fastest first, with the time that the runner needed for one kilometre, in minutes and seconds. It should print:

```
1 line skipped
Mia      5:00 on 2027-01-17
100%Max  5:01 on 2027-01-18
Ada      5:02 on 2027-01-15
Bob      5:12 on 2027-01-16
from 2027-01-15 to 2027-01-18
```

There are six mistakes from all over Part 10. Save the repaired program as `my-work/10-99/ex2.c`, and check it with `python3 ../../tools/try.py 10-99 2`. It needs `-lm`.

```c file=ex2-starter.c starter flags="-lm"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct run {
    char name[10];
    time_t day;
    double pace;                        /* seconds per kilometre */
};

/* The fastest first. */
static int compare(const void *a, const void *b)
{
    const struct run *x = a;
    const struct run *y = b;

    return (int)(x->pace - y->pace);
}

/* Reads "Ada;1800000000;10.0;3015". */
static int parse(const char *line, struct run *r)
{
    char km_text[12] = "";
    char seconds_text[12] = "";
    long long day = 0;

    if (sscanf(line, "%9[^;];%lld;%11[^;];%11s", r->name, &day,
               km_text, seconds_text) != 4) {
        return 0;
    }

    double km = atof(km_text);
    double seconds = atof(seconds_text);

    r->day = (time_t)day;
    r->pace = seconds / km;
    return 1;
}

static void print_date(const char *label, const struct tm *date)
{
    printf("%s %d-%02d-%02d", label, date->tm_year + 1900,
           date->tm_mon, date->tm_mday);
}

int main(void)
{
    const char *const lines[] = {
        "Ada;1800000000;10.0;3018", "Bob;1800086400;5.0;1560",
        "Mia;1800172800;8.0;2399.6", "100%Max;1800259200;10.0;3014",
        "Tom;1800259200;five;1500"
    };
    struct run runs[5] = {0};
    size_t count = 0;

    for (size_t i = 0; i < 5; i++) {
        count += (size_t)parse(lines[i], &runs[count]);
    }
    if (count < 5) {
        printf("%zu line skipped\n", 5 - count);
    }

    time_t first = runs[0].day;
    time_t last = runs[count - 1].day;
    const struct tm *from = gmtime(&first);
    const struct tm *to = gmtime(&last);

    qsort(runs, count, sizeof runs[0], compare);
    for (size_t i = 0; i < count; i++) {
        int seconds = (int)runs[i].pace;

        printf(runs[i].name);
        printf("%*s %d:%02d", 8 - (int)strlen(runs[i].name), "",
               seconds / 60, seconds % 60);
        print_date(" on", gmtime(&runs[i].day));
        printf("\n");
    }
    print_date("from", from);
    print_date(" to", to);
    printf("\n");
    return 0;
}
```

::: hint
Three of them are in small functions at the top. What does `(int)` do with a difference of 0.4 seconds? What does `atof` hand back for `five`? And with which number do months begin?
:::

::: hint
The other three are in `main`. How many structures do `from` and `to` point to? Which way of rounding makes 5:00 out of 299.95 seconds? And who wrote the format in the first `printf` of the loop?
:::

::: solution
```c file=ex2.c flags="-lm"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

struct run {
    char name[10];
    time_t day;
    double pace;                        /* seconds per kilometre */
};

/* The fastest first. */
static int compare(const void *a, const void *b)
{
    const struct run *x = a;
    const struct run *y = b;

    return (x->pace > y->pace) - (x->pace < y->pace);
}

/* A number that is more than 0, and nothing else. */
static bool parse_positive(const char *text, double *result)
{
    char *end = NULL;
    double x = strtod(text, &end);

    if (end == text || *end != '\0' || !(x > 0.0 && x < 1e6)) {
        return false;
    }
    *result = x;
    return true;
}

/* Reads "Ada;1800000000;10.0;3015". */
static bool parse(const char *line, struct run *r)
{
    char km_text[12] = "";
    char seconds_text[12] = "";
    long long day = 0;
    double km = 0.0;
    double seconds = 0.0;

    if (sscanf(line, "%9[^;];%lld;%11[^;];%11s", r->name, &day,
               km_text, seconds_text) != 4
        || !parse_positive(km_text, &km)
        || !parse_positive(seconds_text, &seconds)) {
        return false;
    }
    r->day = (time_t)day;
    r->pace = seconds / km;
    return true;
}

static void print_date(const char *label, time_t day)
{
    const struct tm *date = gmtime(&day);
    char text[20] = "";

    if (date != NULL && strftime(text, sizeof text, "%F", date) > 0) {
        printf("%s %s", label, text);
    }
}

int main(void)
{
    const char *const lines[] = {
        "Ada;1800000000;10.0;3018", "Bob;1800086400;5.0;1560",
        "Mia;1800172800;8.0;2399.6", "100%Max;1800259200;10.0;3014",
        "Tom;1800259200;five;1500"
    };
    struct run runs[5] = {0};
    size_t count = 0;

    for (size_t i = 0; i < 5; i++) {
        count += parse(lines[i], &runs[count]);
    }
    if (count < 5) {
        printf("%zu line skipped\n", 5 - count);
    }

    time_t first = runs[0].day;
    time_t last = runs[count - 1].day;

    qsort(runs, count, sizeof runs[0], compare);
    for (size_t i = 0; i < count; i++) {
        long seconds = lround(runs[i].pace);

        printf("%-8s %ld:%02ld", runs[i].name, seconds / 60, seconds % 60);
        print_date(" on", runs[i].day);
        printf("\n");
    }
    print_date("from", first);
    print_date(" to", last);
    printf("\n");
    return 0;
}
```

```output for=ex2.c
1 line skipped
Mia      5:00 on 2027-01-17
100%Max  5:01 on 2027-01-18
Ada      5:02 on 2027-01-15
Bob      5:12 on 2027-01-16
from 2027-01-15 to 2027-01-18
```

The six: the comparison cut differences of less than one second down to "equal"; `atof` made 0 out of `five`, and so an infinite pace; the month was printed without `+ 1`; `from` and `to` pointed to the same structure; the cast turned 299.95 seconds into 4:59; and a name from outside was used as a format.
:::
:::

::: mistake Testing with the time of today
Somebody tests a function that calculates tomorrow's date. The test gets the present time with `time(NULL)`, calls the function, and checks whether the result is one day later. It passes today, and it passes for months. Then comes the night in which summer time begins. This day has only 23 hours, and the function has added 24. For one hour of this night, the result is wrong, and the test fails. In the morning, somebody looks at it, starts it again, and it passes. So they think: it was only chance.

**How to avoid it:** a function that calculates with time gets the time as a *parameter*. Only `main` asks for the real one. Then a test can hand over any moment: 29 February, New Year's Eve, or the night with 23 hours, on every day of the year.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 10.

```quiz
Q: A temperature must be from 5 to 30 degrees. `strtod("inf", &end)` hands back infinity in `x`. Which check refuses it?
- [ ] `end == text` :: The three letters were used, so this is false.
- [x] `!(x >= 5.0 && x <= 30.0)` :: Yes. And it refuses NaN as well.
- [ ] `errno == ERANGE` :: `inf` is not an error for `strtod`.
why: Ask for what is permitted.

Q: An array of 200 structures is on the heap, and `p` points to it. What does `sizeof p` give on a 64-bit PC?
- [ ] the size of all 200 structures :: That would be so for an array, not for a pointer.
- [ ] the size of one structure :: That is `sizeof *p`.
- [x] 8 :: Yes, the size of the pointer itself.
why: `malloc` hands back an address, and nobody writes down the length for you.

Q: A pump should run for 30 seconds, and then stop. What should the program look at to find out when the 30 seconds are over?
- [x] a clock that only goes forward, such as `CLOCK_MONOTONIC` :: Yes, `now - start >= limit`.
- [ ] the time of day with a target time :: Somebody can set the clock in the meantime.
- [ ] `clock()` with a target value :: It hardly moves while the program waits.
why: Intervals and times of day are two different things.

Q: `qsort` is to sort `const char *names[10]`. What must the comparison function do first?
- [ ] call `strcmp(a, b)` :: `a` and `b` are the addresses of pointers.
- [ ] convert `a` to `const char *` :: Then the bytes of the pointer are read as letters.
- [x] fetch the element: `*(const char *const *)a` :: Yes. Only this is the address of the text.
why: `qsort` always hands over addresses of elements.

Q: What is `-7 / 2`, and what is `floor(-7.0 / 2.0)`?
- [ ] both -3 :: `floor` goes down, and -4 is lower than -3.5.
- [x] -3 and -4.0 :: Yes. Whole numbers are cut off towards 0, and `floor` goes down.
- [ ] both -4 :: This is so in some other languages, but not in C.
why: Cutting off and rounding down differ for negative numbers.

Q: `struct reading` is defined in `journal.h`. What must `report.h` include if it contains `struct reading lowest;` as a member?
- [ ] none, `struct reading;` in front is enough :: For a pointer, that would do. For a member, the size must be known.
- [ ] `moment.h` :: It works with times, and knows nothing about readings.
- [x] `journal.h` :: Yes, because the definition is there.
why: An announced type has no size.

Q: In an `atexit` function, `printf` prints a message. The program ends with `abort()`. What do you see?
- [ ] the message :: `abort` does not call these functions.
- [x] nothing of it :: Yes. `abort` is for a program that is broken.
- [ ] the message twice :: It is not even called once.
why: Only `exit` and `return` from `main` work through the list.

Q: `uint8_t level = 250; level += 10;` What does `level` contain?
- [ ] 260 :: This does not fit into 8 bits.
- [x] 4 :: Yes: 260 - 256.
- [ ] Undefined behaviour :: The sum is calculated as an `int`, and the conversion to an unsigned type wraps round.
why: Unsigned types count in a circle.

Q: In a call of `printf`, where may the *format* come from?
- [x] Only from the source code. Text from outside is an argument :: Yes, without exceptions.
- [ ] From anywhere, as long as it is short :: `%n` has only two characters.
- [ ] From outside is fine if the user is logged in :: A name with a `%` in it can come from anybody.
why: A format is a small program for `printf`.

Q: A journal has 52,000 lines, and one of them is damaged. What is best for the user?
- [ ] Stop with an error message :: Then 51,999 good readings are lost because of one.
- [ ] Take 0 for the damaged value :: Then the lowest temperature is suddenly 0 degrees.
- [x] Pass over the line, count it, and say so :: Yes. The report is right, and nobody is deceived.
why: Tolerant when reading, honest when reporting.
```

## Summary [Core]

::: summary
- A good structure pays off with the *next* feature: three modules did not change at all.
- Store times as numbers, and turn them into text only for people.
- Hand the time over as a parameter. Then you can test every day of the calendar.
- Calculating, reading and printing are three functions.
- The median ignores wild values, the average does not. The spread says how much the values differ.
- Look into the library first. Then write only what is missing.

| Building block | Where it is in the solution |
|---|---|
| text to a time, with a check | `moment_parse` |
| three numbers from one line | `journal_read` in `journal.c` |
| array that grows | `struct journal` |
| sorting, median, spread | `report_make` in `report.c` |
| simulated clock | `-t`, `start` in `struct session` |
:::

To build this program, you have to type a command with eight files, and all eight are translated each time, even if only one has changed. With eight files, this is annoying. With eighty, it is impossible. In Part 11, tools take over this work: first you get to know GCC and its switches properly, and then `make` and CMake, which know what has to be built anew.
