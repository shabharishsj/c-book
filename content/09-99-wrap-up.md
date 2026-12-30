# Part 9 wrap-up

In January 2016, some owners of a well-known thermostat woke up in a cold house. The device on the wall was a Nest. It is connected to the internet, and its software updates itself. This is what had happened:

1. In December, the devices received a new version of their program. There was a mistake in it.
2. For about two weeks, nobody noticed anything.
3. Then the mistake showed itself: in some devices, the battery inside ran empty.
4. Without power, the device could no longer switch the heating. The display was dark, and it was winter.

The company said that only a small part of its customers was affected, and sent out a correction. In some of the reported cases, it saw the reason in the wiring of the house, and not in the update.

A thermostat is a small program. But in a real house, people rely on it, and its program is changed again and again. So new questions come up. How do you change one part without breaking the others? How do you test each part by itself? And what does the new program do with the settings that the old one has stored, or if they are damaged?

Your thermostat gets its answers in this wrap-up. It is divided into modules, and it remembers what you have chosen. If its file is damaged, it still heats.

::: goals
- Divide a program of four hundred lines into files with clear borders
- Store settings so that neither a crash nor a wrong line does harm
- Test the modules with a program of their own
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| say what the preprocessor, the compiler, the assembler and the linker do? | [How the build works](09-03-how-the-build-works.md) |
| explain why correct code gives the same result with `-O2`, and wrong code perhaps not? | [What the optimiser may do](09-02-what-the-optimiser-may-do.md) |
| read `undefined reference` and `multiple definition`? | [Symbols and linking](09-04-symbols-and-linking.md) |
| write a header that may be included twice, and works by itself? | [Header files](09-07-header-files.md), [Headers in bigger programs](09-08-headers-in-bigger-programs.md) |
| say what `static` in front of a function does? | [Sharing names between files](09-09-sharing-names-between-files.md) |
| write a macro with enough brackets, or better, avoid it? | [Macros](09-10-macros.md) |
| judge whether two modules are cut at the right place? | [Designing modules](09-13-designing-modules.md) |
| make a library, and link it? | [Making libraries](09-14-making-libraries.md) |
| report an error with its reason? | [Errno and reporting errors](09-15-errno-and-reporting-errors.md) |
| read a file up to the end without `feof` in the condition? | [Reading and writing files](09-16-reading-and-writing-files.md) |
| replace a file so that one good version always exists? | [Binary files and positions](09-18-binary-files-and-positions.md) |
| describe a file format in a table? | [Saving data that travels](09-19-saving-data-that-travels.md) |
| read options, and treat a missing variable properly? | [Arguments and environment](09-20-arguments-and-environment.md) |

## Project: thermostat, version 5 [Core]

### What is new for the user

The commands are the same as in version 4. But whoever changes the target or the mode sees `Saved.`, and at the next start, the choice is still there:

```console setup="gcc -std=c17 ex1.c commands.c storage.c device.c history.c -o thermostat"
$ printf 'target\n21.5\nmode\nfrost\nquit\n' > input.txt
$ ./thermostat < input.txt
THERMOSTAT 5
No settings yet.
Type help for a list of commands.
> Target (5-30): Saved.
> Mode (auto, frost, off): Saved.
> Goodbye.
$ cat thermostat.conf
# settings of the thermostat
version = 1
target = 21.5
mode = frost
$ echo status | ./thermostat
THERMOSTAT 5
Settings from thermostat.conf.
Type help for a list of commands.
> Room 18.0, target 21.5, heating off, 0 min in total, mode frost
> Goodbye.
```

The answers and the prompts run into each other here, because nobody presses Enter: the input comes from a file and from `echo`. Look at the last lines. The second start knows the target and the mode of the first one.

The settings are in a small text file. Anybody can read it, and repair it with an editor. Its format, in the way of the last chapters:

| Line | Meaning |
|---|---|
| starts with `#`, or is empty | is passed over |
| `version = 1` | must be there. If it is missing or not a usable number, the file counts as damaged, but the other lines are still used. If the number is higher than 1: do not read the file, and do not overwrite it |
| `target = 21.5` | 5.0 to 30.0 degrees |
| `mode = frost` | `auto`, `frost` or `off` |
| any other key | is passed over, it may come from a later version |

Which file it is, is decided by the rule from [Arguments and environment](09-20-arguments-and-environment.md): the option `-f FILE`, or else the variable `THERMOSTAT_FILE`, or else `thermostat.conf` in the current folder.

### Where to cut

Ask for each part of version 4: *why would I have to change this?* Whatever has the same reason belongs together.

| Module | Changes if ... | Uses (with `#include`) |
|---|---|---|
| `history` | the ring is to work differently | nothing else |
| `device` | the heating is to behave differently | `history` |
| `storage` | the file is to look different | `device`, but only `struct settings` |
| `commands` | the user interface is to change | `device`, `storage` |
| `ex1.c` with `main` | the start is to change: options, messages | all except `history` |

```layers alt="Five modules. main at the top uses commands, storage and device. commands uses storage and device. storage uses device. device uses history. Nobody uses anything above itself."
`ex1.c` | options, start, exit status | uses `commands`, `storage`, `device`
`commands` | menu, output, asking | uses `storage`, `device`
`storage` | file to settings, settings to file | uses `device`
`device` | one minute of heating | uses `history`
`history` | ring of readings | uses nobody
```

Each module includes only what is below it. `device.c` contains no `printf` and no `fopen`. It would run on a chip without a screen and without a disk, as it is. That is the test for whether the cut is right.

### One new structure

In version 4, target and mode stood among the other members of `struct thermostat`. Now they get a structure of their own. It stands in `device.h`, because the device works with it:

```c part
/* What the user has chosen. This part survives a restart. */
struct settings {
    int target;                 /* tenths of a degree: 215 is 21.5 */
    enum mode mode;
};
```

This is the most important decision of the version. What must be stored, and what must not? The *chosen* target, yes. The temperature of the room, no: after a night without power, it is out of date, and the sensor knows it better. The structure draws this line once, and `storage` never sees anything else.

### Reading without trust

The file comes from outside, even if your own program has written it. Somebody may have edited it, and a disk can be full. So each line is checked.

What happens to a value that is missing or wrong? For this, there is a simple agreement. The caller first puts the start values into `struct settings`. `storage_read` changes only those for which it finds a good line. So whatever is missing keeps its start value. (`START_TARGET`, 200 tenths of a degree, and `MODE_AUTO` are the ones from version 4.)

And the result says what was found:

```c part
enum storage_result {
    STORAGE_OK,
    STORAGE_MISSING,            /* there is no such file yet */
    STORAGE_DAMAGED,            /* some lines were not usable, the rest was read */
    STORAGE_NEWER,              /* from a newer program: nothing was read */
    STORAGE_FAILED              /* the file could not be read. See errno. */
};
```

Four functions belong to the module. The first two read, the last two write:

```c part
enum storage_result storage_read(FILE *in, struct settings *s);
enum storage_result storage_load(const char *name, struct settings *s);
bool storage_write(FILE *out, const struct settings *s);
bool storage_save(const char *name, const struct settings *s);
```

`storage_read` and `storage_write` work with a stream that is already open. `storage_load` and `storage_save` get the name of a file, open it, call one of the others, and close it.

The results stand for five different situations, and `main` reacts differently to them. "Missing" is the normal case at the very first start, and not an error. (`fopen` gives `NULL`, and `errno` is `ENOENT`. With any other reason, it is "failed".) With "damaged", a heating should *go on* with sensible values: a cold house is worse than a forgotten target. With "newer", the program stops. It does not understand all the settings in the file, and would destroy them when it stores its own.

```flow alt="Is there a file? No: use the start values. Is its version newer? Yes: stop, do not touch it. Are all lines usable? Yes: use the settings. No: warn, and use the start value for each bad line."
Is there a file? -yes-> Was it written by a newer version of the program? -no-> Can all lines be used? -yes-> Use the settings [good]
Is there a file? -no-> Use the start values
Was it written by a newer version of the program? -yes-> Stop, and do not touch the file [bad]
Can all lines be used? -no-> Print a warning, and use the start value for each bad line
```

### Step by step

1. **Copy version 4** (yours, or the solution from [Part 8](08-99-wrap-up.md)) to `my-work/09-99/ex1/ex1.c`. This time, the program gets a folder of its own, because it has several files. Record its output for an input file, as in Part 8: `./thermostat < input.txt > old.txt`.
2. **Move `history` out.** Type and prototypes to `history.h`, functions to `history.c`. Remove `static` from the functions that others call. Translate: `gcc -std=c17 -Wall -Wextra -Wpedantic *.c -o thermostat`. (`*.c` means all files that end in `.c`.) Run it with the same input, `./thermostat < input.txt > new.txt`, and compare: `diff old.txt new.txt` prints the lines that are different, and nothing if the files are equal.
3. **Move `device` out**, then **`commands`**. After each step: translate, compare, continue. In between, the program always works.
4. **`struct settings`.** The compiler shows you every place where `t->target` must become `t->settings.target`.
5. **`storage`**, first reading, then writing. Test it before the menu uses it.
6. **Only now** call `storage` from the commands, and choose the file in `main`.
7. **Move the tests out.** Up to version 4, they stand in the program itself. The next section shows where they go.

### A program only for the tests

The tests move out of the thermostat. They get a `main` of their own, in a file `tests.c` in the folder `ex1/tests/`. It can begin with a first test for `storage`, like this. (`tmpfile()` gives a nameless file for a short time, and `rewind` goes back to its beginning.)

```c file=first-test.c with="storage.c device.c history.c"
#include <assert.h>
#include <stdio.h>
#include "storage.h"

int main(void)
{
    struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};
    FILE *file = tmpfile();

    assert(file != NULL);
    fputs("version = 1\ntarget = 21.5\nmode = frost\n", file);
    rewind(file);
    assert(storage_read(file, &s) == STORAGE_OK);
    assert(s.target == 215 && s.mode == MODE_FROST);
    fclose(file);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=first-test.c
All tests passed.
```

A program can only have one `main`. So name the files that belong to the test program, and leave out `ex1.c`. You are in the folder `ex1`:

```console setup="mkdir tests; mv tests.c tests/"
$ gcc -std=c17 -Wall -Wextra -I. tests/tests.c storage.c device.c history.c -o run-tests
$ ./run-tests
All tests passed.
```

`-I.` says: also look for header files in the current folder. Without it, `tests/tests.c` would not find `storage.h`, because it lies one folder higher.

::: tip Let functions take a FILE *
This is why `storage_read` does not open the file itself. A test can write any text into a `tmpfile()` and have it read, without leaving files lying around. If you notice that a function is hard to test, it often does two things at once.
:::

::: project 1 The thermostat that remembers
Write version 5, with all files in the folder `my-work/09-99/ex1/`. Check it with `python3 ../../tools/try.py 09-99 1` from `my-work/09-99/`. How you divide it is up to you. The check only looks at the output:

- Title `THERMOSTAT 5`. Then `Settings from FILE.` or `No settings yet.` on `stdout`, or, in place of these two, a message on `stderr`: `thermostat: FILE is damaged, some start values are used` (go on), `thermostat: FILE belongs to a newer version` (end with 1), or `thermostat: FILE: ` and the reason (end with 1).
- After a change of target or mode: `Saved.`, or `Not saved: ` and the reason, both on `stdout`. The new value holds in both cases.
- Wrong options: `Usage: thermostat [-f FILE]` on `stderr`, and nothing else. The program returns 2.

Your tests must be in their own folder, `ex1/tests/`. Otherwise the check finds two `main` functions.

::: hint
Which functions in `commands.c` need to be visible from outside? Only one. All others stay `static`.
:::

::: hint
The commands now need two things: the thermostat and the name of the file. Put both into a small structure, and hand its address to each command. No global variable is necessary.
:::

::: hint
For a line: `sscanf(line, "%19[a-z] = %19s %c", key, value, &rest) == 2`. If the result is 3, there was something after the value. `%19[a-z]` reads up to 19 small letters, and spaces in the format fit any number of spaces, also none. Then compare `key` with `strcmp`, and turn `value` into a number with `strtod`, or look for the name of the mode.
:::

::: hint
For storing, take `save` from [Binary files and positions](09-18-binary-files-and-positions.md): write to `FILE.new`, check everything, rename.
:::

::: solution
The program with `main`:

```c file=ex1.c with="commands.c storage.c device.c history.c" input="target\n21.5\nmode\nfrost\nstatus\nquit\n"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commands.h"
#include "device.h"
#include "storage.h"

enum { FAILED = 1, WRONG_USE = 2 };

/* The strongest wins: the option, then the environment, then the start value. */
static const char *choose_file(int argc, char *argv[])
{
    const char *name = getenv("THERMOSTAT_FILE");

    if (argc == 3 && strcmp(argv[1], "-f") == 0) {
        return argv[2];
    }
    if (argc != 1) {
        return NULL;
    }
    return name != NULL && name[0] != '\0' ? name : "thermostat.conf";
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
        fprintf(stderr, "thermostat: %s is damaged, some start values are used\n", name);
        return true;
    case STORAGE_NEWER:
        fprintf(stderr, "thermostat: %s belongs to a newer version\n", name);
        return false;
    case STORAGE_FAILED:
        fprintf(stderr, "thermostat: %s: %s\n", name, strerror(errno));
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
    const char *file_name = choose_file(argc, argv);

    if (file_name == NULL) {
        fprintf(stderr, "Usage: thermostat [-f FILE]\n");
        return WRONG_USE;
    }
    printf("THERMOSTAT 5\n");
    if (!load(file_name, &t.settings)) {
        return FAILED;
    }
    commands_run(&t, file_name);
    printf("Goodbye.\n");
    return 0;
}
```

```output for=ex1.c
THERMOSTAT 5
No settings yet.
Type help for a list of commands.
> target
Target (5-30): 21.5
Saved.
> mode
Mode (auto, frost, off): frost
Saved.
> status
Room 18.0, target 21.5, heating off, 0 min in total, mode frost
> quit
Goodbye.
```

```output for=ex1.c args="-f evening.conf" input="status\nw\n40\nhistory\nq\n"
THERMOSTAT 5
Settings from evening.conf.
Type help for a list of commands.
> status
Room 18.0, target 22.5, heating off, 0 min in total, mode auto
> w
Minutes (1-600): 40
minute 1: heating on at 18.0
minute 27: heating off at 23.2
minute 40: heating on at 21.9
Room 22.1, target 22.5, heating on, 27 min in total, mode auto
> history
  30 min ago 20.0 ####################
  20 min ago 22.0 ######################
  10 min ago 22.8 ######################
   0 min ago 22.1 ######################
lowest 20.0, highest 22.8, average 21.7
> q
Goodbye.
```

```output for=ex1.c env="THERMOSTAT_FILE=damaged.conf" args="" input="status\nmode\nhot\nq\n"
THERMOSTAT 5
thermostat: damaged.conf is damaged, some start values are used
Type help for a list of commands.
> status
Room 18.0, target 20.0, heating off, 0 min in total, mode off
> mode
Mode (auto, frost, off): hot
Not possible.
> q
Goodbye.
```

```output for=ex1.c args="-f newer.conf" input="" exit=1
THERMOSTAT 5
thermostat: newer.conf belongs to a newer version
```

```output for=ex1.c args="-f no-such-folder/a.conf" input="target\n40\ntarget\n19\nstatus\nq\n"
THERMOSTAT 5
No settings yet.
Type help for a list of commands.
> target
Target (5-30): 40
Not possible.
> target
Target (5-30): 19
Not saved: No such file or directory
> status
Room 18.0, target 19.0, heating off, 0 min in total, mode auto
> q
Goodbye.
```

```output for=ex1.c args="-f" input="" exit=2
Usage: thermostat [-f FILE]
```

The history, unchanged since version 4:

```c file=history.h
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

```c file=history.c part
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

The device:

```c file=device.h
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

The storage:

```c file=storage.h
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

```c file=storage.c part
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

The user interface:

```c file=commands.h
#ifndef COMMANDS_H
#define COMMANDS_H

#include "device.h"

/* Reads commands from stdin until "quit" or the end of the input.
   Changed settings are stored in the file with this name at once. */
void commands_run(struct thermostat *t, const char *file_name);

#endif
```

```c file=commands.c part
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "commands.h"
#include "storage.h"

enum { WORD = 10, MAX_MINUTES = 600 };

/* What every command gets. */
struct session {
    struct thermostat *thermostat;
    const char *file_name;
};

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

static void print_history(const struct history *h, int elapsed)
{
    int count = history_count(h);

    for (int i = 0; i < count; i++) {
        int number = h->stored - count + i;         /* counted from the start */
        int value = history_get(h, i);

        printf("%4d min ago ", elapsed - (number + 1) * INTERVAL);
        print_tenths("", value);
        printf(" ");
        for (int k = 0; k < value / 10; k++) {
            printf("#");
        }
        printf("\n");
    }

    struct summary s = history_summary(h);

    print_tenths("lowest ", s.lowest);
    print_tenths(", highest ", s.highest);
    print_tenths(", average ", s.average);
    printf("\n");
}

static void save(const struct session *s)
{
    if (storage_save(s->file_name, &s->thermostat->settings)) {
        printf("Saved.\n");
    } else {
        printf("Not saved: %s\n", strerror(errno));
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

        if (thermostat_tick(t) & EVENT_SWITCHED) {
            printf("minute %d: heating %s", minute, t->heating ? "on" : "off");
            print_tenths(" at ", before);
            printf("\n");
        }
    }
    print_status(t);
    return true;
}

static bool run_history(struct session *s)
{
    const struct thermostat *t = s->thermostat;

    if (history_count(&t->history) == 0) {
        printf("No readings yet.\n");
    } else {
        print_history(&t->history, t->elapsed);
    }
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

void commands_run(struct thermostat *t, const char *file_name)
{
    struct session session = {.thermostat = t, .file_name = file_name};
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
            running = command->run(&session);
        } else {
            printf("Unknown command.\n");
        }
        skip_line();
    }
}
```

And the tests, as a separate program. They need `device.c`, `storage.c` and `history.c`, but neither `commands.c` nor the `main` of the thermostat:

```c file=tests.c with="storage.c device.c history.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "device.h"
#include "history.h"
#include "storage.h"

/* Lets storage_read read this text. */
static enum storage_result read_text(const char *text, struct settings *s)
{
    FILE *file = tmpfile();

    assert(file != NULL);
    fputs(text, file);
    rewind(file);

    enum storage_result result = storage_read(file, s);

    fclose(file);
    return result;
}

static void test_history(void)
{
    struct history h = {0};

    for (int i = 0; i < HISTORY; i++) {
        history_add(&h, 100 + i);
    }
    assert(history_count(&h) == HISTORY && history_get(&h, 0) == 100);
    history_add(&h, 500);                       /* the oldest is overwritten */
    assert(history_count(&h) == HISTORY && history_get(&h, 0) == 101);
    assert(history_summary(&h).highest == 500);
}

static void test_device(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};

    assert(thermostat_tick(&t) == EVENT_SWITCHED && t.heating);
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
        assert(t.room >= START_ROOM && t.room <= START_TARGET + HYSTERESIS + WARMING);
    }
    t.settings.mode = MODE_OFF;
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    assert(t.room == COLDEST && !t.heating);
}

static void test_reading(void)
{
    struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};

    assert(read_text("version = 1\ntarget = 21.5\nmode = frost\n", &s) == STORAGE_OK);
    assert(s.target == 215 && s.mode == MODE_FROST);

    /* comments, empty lines, other spaces, a key that nobody knows */
    assert(read_text("# hello\n\nversion=1\nfan = 3\ntarget=18\n", &s) == STORAGE_OK);
    assert(s.target == 180 && s.mode == MODE_FROST);

    /* wrong values change nothing, the good line still counts */
    assert(read_text("version = 1\ntarget = 500\nmode = off\n", &s) == STORAGE_DAMAGED);
    assert(s.target == 180 && s.mode == MODE_OFF);
    assert(read_text("version = 1\ntarget = nan\n", &s) == STORAGE_DAMAGED);
    assert(read_text("version = 1\ntarget = 21,5\n", &s) == STORAGE_DAMAGED);
    assert(read_text("version = 1\nnonsense\n", &s) == STORAGE_DAMAGED);
    assert(read_text("", &s) == STORAGE_DAMAGED);
    assert(s.target == 180);

    /* from the future: hands off */
    assert(read_text("version = 2\ntarget = 25\n", &s) == STORAGE_NEWER);
    assert(s.target == 180);
}

/* What was written must come back in the same way, for every possible target. */
static void test_there_and_back(void)
{
    for (int target = TARGET_MIN; target <= TARGET_MAX; target++) {
        struct settings original = {.target = target, .mode = (enum mode)(target % MODE_COUNT)};
        struct settings back = {.target = START_TARGET};
        FILE *file = tmpfile();

        assert(file != NULL);
        assert(storage_write(file, &original));
        rewind(file);
        assert(storage_read(file, &back) == STORAGE_OK);
        assert(back.target == original.target && back.mode == original.mode);
        fclose(file);
    }
}

int main(void)
{
    test_history();
    test_device();
    test_reading();
    test_there_and_back();
    printf("All tests passed.\n");
    return 0;
}
```

```output for=tests.c
All tests passed.
```

These are the files with which the check starts the program. `evening.conf`:

```text file=evening.conf
# settings of the thermostat
version = 1
target = 22.5
mode = auto
```

`damaged.conf`. The target is not usable, but the mode is:

```text file=damaged.conf
version = 1
target = warm
mode = off
```

`newer.conf`:

```text file=newer.conf
version = 2
target = 21.0
mode = holiday
```
:::
:::

### Was it worth it?

The program has become longer: headers, includes and tests are new. What did you get for it?

- **You can change one part and read only that part.** If the settings are to go into a different format tomorrow, `storage.c` is the only file you open.
- **The tests no longer run at each start.** In version 4, they stood in the middle of the program. Now they are a program of their own, and may take as long as they like. The tests of the solution store and read every possible target once, from 5.0 to 30.0 in steps of a tenth: 251 of them.
- **After a change in one `.c` file, only this one has to be compiled again.** For this, one keeps the `.o` files, as in [How the build works](09-03-how-the-build-works.md). With `*.c` in the command, you still compile everything, and with five small files, this does not matter. In Part 11, a tool takes over this work: `make`.

One thing deserves a critical look. `storage.h` includes `device.h`, although it needs only `struct settings` from it. For a program of this size, that is fine. If other modules wanted to store something as well, `settings` would become a module of its own.

### Make it yours

- **A log.** With `-l FILE`, each switching of the heating is appended to a file, with the minute. Which `fopen` mode do you need? (`device.c` stays without files. `commands.c` already learns from `EVENT_SWITCHED` that something was switched.)
- **Version 2.** Add `night = 17.0` to the settings, the target for the night, with the same limits as `target`. Raise the version, and still read files of version 1. In them, the night value is missing, and so it keeps its start value. Test both.
- **A binary format.** Write a second `storage-binary.c` with the same header and a checksum. In the command, name the files one by one, and take this one in place of `storage.c`. Nothing else in the program may change. This shows that the modules are really separate. (The tests that write lines of text do not fit any more, but `test_there_and_back` in the solution does.)

::: in-firmware The same header, a different storage
A real device often has no files. There, one writes another `storage.c` with the same header. It writes to two places in the memory that keeps its content without power, first to one and next time to the other, as you know from [Binary files and positions](09-18-binary-files-and-positions.md). `device.c` does not notice anything. One detail then becomes important: such a memory wears out. Each place in it can be written only a limited number of times, often around ten thousand times or somewhat more. `Saved.` after each change by a human is harmless. If somebody turns a knob and every step is stored, it is not. So one waits until nothing has changed for a few seconds.
:::

## One more repair [Core]

::: exercise 2 The broken log
This program reads a file with one temperature per line, and counts how many are above 21 degrees. It consists of three files. For `readings.txt`, it should print:

```
4 readings, 1 skipped
highest 21.5
above 21 degrees: 1
```

If the file cannot be opened, it prints the reason with `perror` and returns 1. There are seven mistakes from all over Part 9. Make a folder `my-work/09-99/ex2/`. Save the files there without the word `starter`, as `ex2-log.h`, `ex2-log.c` and `ex2.c`, and change the two `#include` lines to `"ex2-log.h"`. Compile with `gcc -std=c17 -Wall -Wextra ex2.c ex2-log.c -o ex2`, and run `./ex2 readings.txt`.

```text file=readings.txt
19.5
20.5
broken
21.5
18.0
```

```c file=ex2-log-starter.h
#ifndef LOG_H
#define LOGH

#define LIMIT 20 + 1            /* degrees */

struct log {
    int count;
    int above;                  /* more than LIMIT degrees */
    int highest;                /* tenths of a degree */
};

int lines_skipped = 0;          /* lines without a number */

int log_read(const char *name, struct log *log);

#endif
```

```c file=ex2-log-starter.c part
#include <stdio.h>
#include "ex2-log-starter.h"

/* false if the file cannot be opened. */
bool log_read(const char *name, struct log *log)
{
    FILE *file = fopen(name, "r");
    char line[80] = "";

    while (!feof(file)) {
        double degrees = 0.0;

        fgets(line, sizeof line, file);
        if (sscanf(line, "%lf", &degrees) != 1) {
            lines_skipped++;
            continue;
        }

        int tenths = (int)(degrees * 10.0 + 0.5);

        log->count++;
        if (tenths > LIMIT * 10) {
            log->above++;
        }
        if (log->count == 1 || tenths > log->highest) {
            log->highest = tenths;
        }
    }
    return true;
}
```

```c file=ex2-starter.c starter with="ex2-log-starter.c" args="readings.txt"
#include <stdio.h>
#include "ex2-log-starter.h"

int main(int argc, char *argv[])
{
    struct log log = {0};

    if (argc != 2) {
        fprintf(stderr, "Usage: log FILE\n");
        return 2;
    }
    if (!log_read(argv[1], &log)) {
        perror(argv[1]);
        return 1;
    }
    printf("%d readings, %d skipped\n", log.count, lines_skipped);
    printf("highest %d.%d\n", log.highest / 10, log.highest % 10);
    printf("above 21 degrees: %d\n", log.above);
    return 0;
}
```

::: hint
Four of the mistakes are in the header. Compare the first two lines with each other, and the prototype with the function. A header should also bring along everything that it needs itself.
:::

::: hint
What does the preprocessor make of `LIMIT * 10`? And in which file does the *definition* of a shared variable belong?
:::

::: hint
Try it with a file that does not exist. Then look at the end of the loop, and at what every opened file needs.
:::

::: solution
```c file=ex2-log.h
#ifndef LOG_H
#define LOG_H

#include <stdbool.h>

#define LIMIT (20 + 1)          /* degrees */

struct log {
    int count;
    int above;                  /* more than LIMIT degrees */
    int highest;                /* tenths of a degree */
};

extern int lines_skipped;       /* lines without a number */

/* false if the file cannot be opened. See errno. */
bool log_read(const char *name, struct log *log);

#endif
```

```c file=ex2-log.c part
#include <stdio.h>
#include "ex2-log.h"

int lines_skipped = 0;

bool log_read(const char *name, struct log *log)
{
    FILE *file = fopen(name, "r");
    char line[80] = "";

    if (file == NULL) {
        return false;
    }
    while (fgets(line, sizeof line, file) != NULL) {
        double degrees = 0.0;

        if (sscanf(line, "%lf", &degrees) != 1) {
            lines_skipped++;
            continue;
        }

        int tenths = (int)(degrees * 10.0 + 0.5);

        log->count++;
        if (tenths > LIMIT * 10) {
            log->above++;
        }
        if (log->count == 1 || tenths > log->highest) {
            log->highest = tenths;
        }
    }
    fclose(file);
    return true;
}
```

```c file=ex2.c with="ex2-log.c" args="readings.txt"
#include <stdio.h>
#include "ex2-log.h"

int main(int argc, char *argv[])
{
    struct log log = {0};

    if (argc != 2) {
        fprintf(stderr, "Usage: log FILE\n");
        return 2;
    }
    if (!log_read(argv[1], &log)) {
        perror(argv[1]);
        return 1;
    }
    printf("%d readings, %d skipped\n", log.count, lines_skipped);
    printf("highest %d.%d\n", log.highest / 10, log.highest % 10);
    printf("above 21 degrees: %d\n", log.above);
    return 0;
}
```

```output for=ex2.c
4 readings, 1 skipped
highest 21.5
above 21 degrees: 1
```

```output for=ex2.c args="nothing.txt" exit=1
nothing.txt: No such file or directory
```

The seven: the include guard with two different names; a prototype with `int` where the function has `bool` (and no `stdbool.h`); the macro without brackets, so that `20 + 1 * 10` was calculated; the variable *defined* in the header, so once in each file; `feof` as the condition, which counts the last line twice; no check of `fopen`; and no `fclose`.
:::
:::

::: mistake Dividing everything at once
You create five files, move four hundred lines, and get sixty error messages. Which of them matter? You cannot tell any more.

**How to avoid it:** one module, then translate, then compare the output. If something is wrong, it can only be in the few lines that you have just moved. And if you get lost, you only have to go back one small step. (In Part 11, you learn about Git, with which you can keep each of these steps.)
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 9.

```quiz
Q: The linker reports `multiple definition of 'count'`. What is the most likely reason?
- [ ] `count` was declared with `extern` in a header :: That is only a declaration. It may appear as often as you like.
- [x] `int count = 0;` is in a header that two `.c` files include :: Yes. Each file then contains its own definition.
- [ ] The include guard is missing :: It protects one file against a second copy, but not two files against each other.
why: A definition belongs in exactly one `.c` file.

Q: `#define TWICE(x) x + x` What is `3 * TWICE(4)`?
- [x] 16 :: Yes: `3 * 4 + 4`.
- [ ] 24 :: This would be so with brackets around the whole.
- [ ] 28 :: The text is not doubled in this way.
why: The preprocessor replaces text, and knows nothing of what belongs together.

Q: `fopen("list.txt", "w")` succeeds. What has happened to an old `list.txt`?
- [ ] New text is added at its end :: That would be `"a"`.
- [ ] Nothing until the first `fprintf` :: The deletion happens when opening.
- [x] Its content has been deleted :: Yes, at once.
why: So write to a new file, and rename it at the end.

Q: What does `static` do in front of a function in a `.c` file?
- [ ] The function keeps its variables between two calls :: That is `static` in front of a *local variable*.
- [x] The name is visible only in this file :: Yes.
- [ ] The function is faster :: It can help the optimiser, but this is not its meaning.
why: Internal linkage. Another file may use the same name for something else.

Q: `int a[3] = {1, 2, 3}; int *p = a + 1;` What is `p[1]`?
- [ ] 2 :: That is `p[0]`.
- [ ] `a[1]` plus 1, so 3, by accident :: The result is right, but not by accident: it is an element.
- [x] 3, the element `a[2]` :: Yes.
why: `p[1]` is `*(p + 1)`, and `p` already stands on `a[1]`.

Q: A program reads a length of 5000 from a file into a `uint16_t`, and its buffer has 256 bytes. What now?
- [x] Refuse the file :: Yes. The length is a claim that does not fit.
- [ ] Read 256 bytes and go on as if nothing had happened :: Then the rest of the data is interpreted wrongly.
- [ ] Read 5000 bytes, because the file must know it :: This is a buffer overflow.
why: Lengths from outside are checked before they are used.

Q: Why does `printf("working")` sometimes show nothing before a crash?
- [ ] `printf` is only carried out after `main` :: It is carried out in its turn.
- [x] The text is still in the buffer, and gets lost :: Yes. A `\n` on a terminal, `fflush` or `stderr` helps.
- [ ] The compiler has removed the line :: Output is visible behaviour, and must stay.
why: Output is collected before it goes out.

Q: Two structures with `char c; int n;` are compared with `memcmp`. Why is this wrong?
- [ ] `memcmp` works only for text :: It works for any bytes.
- [x] There are gaps between the members, with any content :: Yes.
- [ ] Structures can be compared with `==` :: C does not allow this.
why: Equal members do not mean equal bytes.

Q: A setting is in the file (18), in the environment (20), and an option says 22. Which one counts?
- [x] 22 :: Yes. The closest to this call wins.
- [ ] 18, because the user saved it :: Saved values are the weakest of the three.
- [ ] The highest one :: The value plays no role, only where it comes from.
why: Argument, environment, file, start value.

Q: `errno` is 2 after a successful `fopen`. What does this mean?
- [ ] The file was opened with a problem :: The result says it: not `NULL`, so everything is fine.
- [x] Nothing. It may be left over from an earlier call :: Yes.
- [ ] `fopen` always sets it to 2 :: No function has to reset it.
why: First ask the result of the function, and only after a failure look at `errno`.
```

## Summary [Core]

::: summary
- Cut a program where the reasons for changing it are different. A module includes only what is below it.
- A module has a small header. Everything that nobody else needs is `static`.
- Decide what has to survive a restart, and give exactly that a structure of its own.
- Reading has more than two results: fine, missing, damaged, newer, failed. Decide for each one what is best for the *user*.
- Write to a new file, check everything, rename.
- Tests are a program of their own, which links the same modules.

| Building block | Where it is in the thermostat |
|---|---|
| header with a guard | `history.h` |
| shared type, one definition | `struct settings` in `device.h` |
| functions only for this file | `static` in `commands.c` |
| option before environment before start value | `choose_file` in the solution |
| line by line, never trusting | `storage_read` |
| safe replacing | `storage_save` |
| test without a real file | `tmpfile()` in `tests.c` |
:::

You have now seen the whole language in its first round, and the way from a source file to a running program. Up to here, you have often written functions of your own that the standard library already contains: searching, sorting, turning text into numbers. In Part 10, you get to know this library properly, header by header. The thermostat will learn to tell the time there.
