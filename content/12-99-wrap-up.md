# Part 12 wrap-up

In August 2020, the developers of the Linux kernel received some strange changes to their code. They came by e-mail, as always, from people whom nobody knew. Each one repaired a small mistake. But three of them also brought in a new one, and on purpose.

The senders were researchers from an American university, writing under invented names. They wanted to find out whether somebody could smuggle mistakes into such a large open project. They had not asked the developers whether they wanted to take part.

Not one of these three changes was accepted. When the experiment became known in the spring of 2021, the developers were angry, and looked at *everything* that had ever come from this university. They made a list of 190 older changes that other people from this university had sent over the years, and planned to take them all back. But first, they read them again, one by one.

And the result is the interesting part. Most of the 190 were in order. Nobody found bad intentions in any of them. But about one in five was to be taken back after all. Some of these were only badly done, and some contained serious mistakes. So the three *planted* mistakes had been kept out, but honest mistakes had come in without any trouble.

You are now in the same situation as these developers. Somebody has changed five files of your thermostat. All of them build without a warning, and **all your tests pass**. There are six mistakes in them. This time, you know about it, and you have a whole part of the book full of tools.

::: goals
- Give a grown program a log, and tests that show more than "wrong"
- Choose the right tool for each kind of mistake
- Find six planted mistakes that your tests do not notice
- Turn each mistake that you have found into a test
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| say what to do *before* you change the first line? | [A debugging method](12-01-a-debugging-method.md) |
| stop a program only when a certain condition is true? | [GDB in depth](12-02-gdb-in-depth.md) |
| find out from a core file which function has crashed? | [After the crash](12-03-after-the-crash.md) |
| decide between `assert`, an error message and a log line? | [Assertions and logging](12-04-assertions-and-logging.md) |
| write a test that fails first? | [Unit testing](12-05-unit-testing.md) |
| find the lines that no test ever reaches? | [Coverage and fuzzing](12-06-coverage-and-fuzzing.md) |
| tell a real message of `cppcheck` from a false alarm? | [Static analysis](12-07-static-analysis.md) |
| say which tool sees unset values, and which one does not? | [Dynamic analysis](12-08-dynamic-analysis.md) |

## Project: thermostat, version 8 [Core]

First, the thermostat gets better eyes. You need them for the hunt.

### The program keeps a log

The thermostat already writes a file, the *journal*, `thermostat.log`. It belongs to the user: temperatures and minutes of heating. What is missing is something for *you*: what has the program done, and why? For this, you take the module `log` from [Assertions and logging](12-04-assertions-and-logging.md). A new option `-l FILE` switches it on:

```console setup="gcc -std=c17 ex1.c commands.c log.c report.c journal.c moment.c storage.c device.c history.c -o thermostat -lm"
$ printf 'wait\n20\ntarget\n19\nwarm\nquit\n' | ./thermostat -l run.txt -t "2027-01-15 06:00" > /dev/null
$ cat run.txt
INFO  ex1.c:127: version unknown, a reading every 10 min
INFO  ex1.c:71: thermostat.conf does not exist yet
INFO  commands.c:189: minute 1: heating on, room 180, target 200, mode auto
DEBUG commands.c:198: minute 10: reading 200, 10 min of heating in total
INFO  commands.c:189: minute 14: heating off, room 206, target 200, mode auto
DEBUG commands.c:198: minute 20: reading 199, 13 min of heating in total
INFO  commands.c:103: settings saved: target 190, mode auto
WARN  commands.c:314: unknown command 'warm'
INFO  ex1.c:144: end after 20 simulated minutes
```

(The program reads its commands from the pipe here, and what it prints on the screen is thrown away. `ex1.c` is your `main.c`: in the solutions of this book, it has this name. The version is "unknown" because this program was built without CMake.) Temperatures are given in tenths of a degree, as in the program itself.

Two decisions are worth a thought:

- **Without `-l`, the module is silent.** In 12-04, it wrote to `stderr` at the start. But the thermostat already tells its user everything that they need to know. So the module gets a new rule: as long as it has no output, it writes nothing. That is one more condition in `log_write`.
- **Only `app` writes into the log.** `control` must be able to run on a chip, and `data` hands its errors back to the caller. The place where an error is *handled* is in `app`. So one error gives exactly one line.

The module is needed by nobody but `app`. It gets a small library of its own, `support`, beside `data`:

```layers alt="Four parts. app contains main and commands, and uses all others. support contains log. data contains report, journal, moment and storage, and uses control. control contains device and history, and uses nothing."
`app` | `main`, `commands` | the program. Uses all the others.
`support` | `log` | new: a library that knows nothing about heating
`data` | `report`, `journal`, `moment`, `storage` | uses only `control`
`control` | `device`, `history` | uses nothing
```

### Tests that say more

Up to now, your tests consist of `assert`. The first mistake ends everything, and you do not see the values. Now `check.h` from [Unit testing](12-05-unit-testing.md) takes over. Most lines can be rewritten easily:

| Before | After |
|---|---|
| `assert(h == 5);` | `CHECK_INT(5, h);` |
| `assert(near(a, b));` | `CHECK(near(a, b));` |
| `assert(x == 1 && y == 2);` | two lines with `CHECK_INT` |
| `printf("...passed\n"); return 0;` | `return check_result("control");` |

There are two traps. `assert` stops, and `CHECK` goes on. If a test has checked with `CHECK` that a list has three elements, and it has only two, the next line must not read the third. So it needs an `if`. And in a loop with 1000 rounds, 1000 failures would be printed. There, count first, and check the number once behind the loop.

### The build examines, too

`cppcheck` joins the build, as an option that you switch on when you want it: `-DTHERMOSTAT_ANALYZE=ON`, as in [Static analysis](12-07-static-analysis.md).

::: project 1 The thermostat gets eyes
Write version 8 in the folder `my-work/12-99/thermostat/`. Begin with your version 7, or with the [solution of Part 11](11-99-wrap-up.md). Copy the folder *with* its `.git`, so the history remains. If you take the solution, there is no `.git` yet: begin with `git init` and a first commit. The steps, each with a commit:

1. **The library `support`** with `log.h` and `log.c`, its `CMakeLists.txt`, and `add_subdirectory(support)`, after the `return()` for the chip. `app` is linked with it. `log_write` does nothing as long as there is no output.
2. **The option `-l FILE`** in `main.c`. The file is opened with `"a"`, and the level is `LOG_DEBUG`. If it cannot be opened, the program complains on `stderr`, and ends with 1. At the end, the file is closed.
3. **The messages** in `main.c` and `commands.c`:

| Level | When | Text |
|---|---|---|
| info | at the start | `version V, a reading every N min` |
| info | settings read | `FILE: target T, mode M` |
| info | no settings yet | `FILE does not exist yet` |
| warn | settings damaged | `FILE is damaged: now target T, mode M` |
| error | settings unusable | `FILE belongs to a newer version`, or `FILE: REASON` |
| info | the heating is switched | `minute N: heating on, room R, target T, mode M` |
| debug | a reading is stored | `minute N: reading R, H min of heating in total` |
| info | settings saved | `settings saved: target T, mode M` |
| error | settings or journal not written | `FILE not saved: REASON`, `FILE not written: REASON` |
| warn | unknown command | `unknown command 'WORD'` |
| info | at the end | `end after N simulated minutes` |

4. **The tests** with `check.h`. Copy it from 12-05 into the folder `tests`.
5. **The option `THERMOSTAT_ANALYZE`** in the main `CMakeLists.txt`.
6. **The version** 8.0.0, the title `THERMOSTAT 8`, and the new option in the usage message: `Usage: thermostat [-f FILE] [-j FILE] [-l FILE] [-t "YYYY-MM-DD HH:MM"]`.

Everything else on the screen stays as it was. For the check script, copy everything into one folder again. In `my-work/12-99/`:

```
mkdir -p ex1 && cp thermostat/{support,control,data}/{src,include}/* thermostat/app/*.[ch] ex1/
```

Then `python3 ../../tools/try.py 12-99 1`. It compares only what appears on the screen, so read your log yourself.

::: hint
`strerror(errno)` is used twice now, for the log and for the user. Store the text in a variable first. Writing the log could change `errno`.
:::

::: hint
Where is the temperature *at the moment of switching*? `commands.c` already remembers it, in `before`.
:::

::: hint
If `main` has several `return`, the log file must be closed at each of them. One single way out is easier.
:::

::: solution
`support/CMakeLists.txt`:

```cmake file=support.cmake
add_library(support src/log.c)
target_include_directories(support PUBLIC include)
```

The main `CMakeLists.txt` has the new version, the new option and the new folder:

```cmake file=root.cmake
cmake_minimum_required(VERSION 3.25)
project(thermostat VERSION 8.0.0 LANGUAGES C)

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

In `app/CMakeLists.txt`, there is one more word, `support`:

```cmake file=app.cmake
add_executable(thermostat main.c commands.c)
target_link_libraries(thermostat PRIVATE data control support)
target_compile_definitions(thermostat
    PRIVATE THERMOSTAT_VERSION="${PROJECT_VERSION}")
```

`main.c`:

```c file=ex1.c with="commands.c log.c report.c journal.c moment.c storage.c device.c history.c" flags="-lm" args="-t '2027-01-15 06:00'" input="wait\n40\nreport\nhistory\nquit\n"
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

    printf("THERMOSTAT 8\n");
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

```output for=ex1.c
THERMOSTAT 8
It is Friday, 15 January 2027, 06:00.
No settings yet.
Type help for a list of commands.
> wait
Minutes (1-600): 40
06:01 heating on at 18.0
06:14 heating off at 20.6
06:26 heating on at 19.4
06:32 heating off at 20.6
Room 19.7, target 20.0, heating off, 19 min in total, mode auto
> report
4 readings from 2027-01-15 06:10 to 2027-01-15 06:40
room     average 20.0, median 19.9, spread 0.25
lowest   19.7 on Fri 2027-01-15 06:40
highest  20.4 on Fri 2027-01-15 06:30
heating  48% of the time, most from 06:00 to 07:00 (19 min)
> history
06:10 20.0 ####################
06:20 19.9 ###################
06:30 20.4 ####################
06:40 19.7 ###################
lowest 19.7, highest 20.4, average 20.0
> quit
Goodbye.
```

```output for=ex1.c args="--version" input=""
thermostat unknown, a reading every 10 min
```

```output for=ex1.c args="-l" input="" exit=2
Usage: thermostat [-f FILE] [-j FILE] [-l FILE] [-t "YYYY-MM-DD HH:MM"]
       thermostat --version
```

```output for=ex1.c args="-l no-folder/run.txt" input="" exit=1
thermostat: no-folder/run.txt: No such file or directory
```

```output for=ex1.c args="-j night.log -l run.txt -t '2027-01-15 03:00'" input="report\nwarm\nq\n"
THERMOSTAT 8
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
> warm
Unknown command.
> q
Goodbye.
```

`log.c`. Only the first condition in `log_write` is new, and `out` is no longer needed:

```c file=log.c part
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

In `commands.c`, the messages were added to `save`, `write_reading`, `run_wait` and `commands_run`:

```c file=commands.c part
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
            log_info("minute %d: heating %s, room %d, target %d, mode %s", t->elapsed,
                     t->heating ? "on" : "off", before, t->settings.target,
                     mode_name(t->settings.mode));
            print_clock(after(s, t->elapsed));
            printf("heating %s", t->heating ? "on" : "off");
            print_tenths(" at ", before);
            printf("\n");
        }
        if (events & EVENT_STORED) {
            log_debug("minute %d: reading %d, %d min of heating in total",
                      t->elapsed, t->room, t->minutes_on);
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
    {"history", "show the last readings", run_history},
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
            log_warn("unknown command '%s'", word);
            printf("Unknown command.\n");
        }
        skip_line();
    }
}
```

The tests stand at the end of this chapter, because they also contain what the hunt has shown. All other files are the same as in version 7. Everything is in `code/12-99-wrap-up/`.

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
```c file=device.h hidden
#ifndef DEVICE_H
#define DEVICE_H

#include <stdbool.h>
#include "history.h"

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
```c file=history.h hidden
#ifndef HISTORY_H
#define HISTORY_H

enum { HISTORY = 12 };          /* so many readings are kept */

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
```c file=commands.h hidden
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
```c file=control.cmake part hidden
add_library(control src/device.c src/history.c)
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
```c file=cortex-m3.cmake part hidden
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m3 -mthumb -ffunction-sections -fdata-sections")
```
```c file=night.log part hidden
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
```c file=old-test-control.c part hidden
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "device.h"
#include "history.h"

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

/* Must hold for every THERMOSTAT_INTERVAL, not only for 10. */
static void test_interval(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    int stored = 0;

    for (int i = 0; i < 5 * INTERVAL; i++) {
        if (thermostat_tick(&t) & EVENT_STORED) {
            stored++;
            assert(t.elapsed % INTERVAL == 0);
        }
    }
    assert(stored == 5 && history_count(&t.history) == 5);
}

int main(void)
{
    test_history();
    test_device();
    test_interval();
    printf("control: all tests passed\n");
    return 0;
}
```
```c file=old-test-data.c part hidden
#undef NDEBUG
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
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
    fprintf(file, "1800000000 200 0\n1800000600 -15 %d\n", INTERVAL);
    fprintf(file, "1800001200 20\nnonsense\n1800001200 200 %d\n", INTERVAL + 1);
    fputs("-5 200 0\n1800001200 200 1 more\n1800001200 201 1", file);
    rewind(file);
    assert(journal_read(file, &j));
    fclose(file);
    assert(j.count == 3 && j.skipped == 5);
    assert(j.list[1].room == -15 && j.list[1].minutes_on == INTERVAL);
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
    assert(near(r.heating, 25.0 / (4.0 * INTERVAL)));
    assert(r.busiest_hour == 6 && r.busiest_minutes == 20);

    assert(report_make(list, 1, &r));
    assert(near(r.median, 23.0) && near(r.spread, 0.0));
    assert(!report_make(list, 0, &r));
}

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
    test_moment();
    test_journal();
    test_report();
    test_reading();
    test_there_and_back();
    printf("data: all tests passed\n");
    return 0;
}
```
```c file=planted-history.c part hidden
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
    s.average = (total + HISTORY / 2) / HISTORY;
    return s;
}
```
```c file=planted-device.c part hidden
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
        return decide(t->room, FROST_TARGET, true);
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
```c file=planted-journal.c part hidden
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
        struct reading *larger = realloc(j->list, capacity * sizeof larger);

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

    if (!journal_read(file, j)) {
        return false;
    }
    fclose(file);
    return true;
}

void journal_free(struct journal *j)
{
    free(j->list);
    *j = (struct journal){0};
}
```
```c file=planted-storage.c part hidden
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

    return sscanf(line, "%[a-z] = %s %c", key, value, &rest) == 2;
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
```c file=planted-report.c part hidden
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

static bool find_heating(const struct reading *list, size_t count, struct report *r)
{
    int *minutes = malloc(HOURS * sizeof *minutes);
    double total = 0.0;

    if (minutes == NULL) {
        return false;
    }
    for (int hour = 0; hour < HOURS - 1; hour++) {
        minutes[hour] = 0;
    }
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
    free(minutes);
    return true;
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
    return find_heating(list, count, r);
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
:::
:::

## The hunt [Core]

Now it gets serious. In `code/12-99-wrap-up/` lie five files whose names begin with `planted-`. They are changed versions of `history.c`, `device.c`, `journal.c`, `storage.c` and `report.c`. Together, they contain **six mistakes**.

Do not open them yet, and do not compare them with yours. With `diff`, the hunt would be over in a second, and you would have learned nothing. In real life, there is no correct version beside the wrong one.

They fit the header files of the solution. If your own modules have other functions, do the hunt in a copy of the solution. Make a branch, and put them in place of yours. In the folder `my-work/12-99/thermostat/` (`P` is a variable of the shell, so that you need not type the long path five times):

```
git switch -c hunt
P=../../../code/12-99-wrap-up
cp $P/planted-history.c control/src/history.c
cp $P/planted-device.c control/src/device.c
cp $P/planted-journal.c data/src/journal.c
cp $P/planted-storage.c data/src/storage.c
cp $P/planted-report.c data/src/report.c
cmake --workflow --preset debug
```

Everything is green, in the old tests as well as in your new ones with `CHECK`. Here is the proof with the old ones, from version 7. (In `code/12-99-wrap-up/`, they are called `old-test-control.c` and `old-test-data.c`.) All warnings and sanitizers are switched on:

```console setup="for f in history.c journal.c report.c storage.c device.c; do cp planted-$f $f; done"
$ gcc -std=c17 -Wall -Wextra -Wshadow -g -fsanitize=address,undefined old-test-control.c device.c history.c -o c && ./c
control: all tests passed
$ gcc -std=c17 -Wall -Wextra -Wshadow -g -fsanitize=address,undefined old-test-data.c report.c journal.c moment.c storage.c device.c history.c -o d -lm && ./d
data: all tests passed
```

### What the users say

Some messages have arrived. As usual, they describe what somebody has *seen*, and not what is wrong:

1. "Since the update, the average in the history is far too low, but only shortly after the start. After two hours, it is right."
2. "In the holiday house, I use the mode `frost`. The heating there clicks all the time."
3. "After a few days, the program crashes when I type `report`."
4. "At my neighbour's, everything works. For me, the report says something with 23:00 to 00:00, and a crazy number of minutes. When I try it again, it is sometimes gone."

Two of the six mistakes have not been noticed by anybody yet. For these, you need tools that do not wait for a complaint.

### How to proceed

```flow alt="Bring the mistake about again, as small as possible. Choose the tool. Find the cause, and say it in one sentence. Write a test that fails. Repair. Does the new test pass, and all the others? Yes: commit, and go on to the next one. No: the sentence was wrong, go back to choosing the tool."
Bring it about again, as small as possible -> Choose the tool -> Say the cause in *one sentence* -> Write a test that *fails* -> Repair one thing -> Do the new test and all the others pass?
Do the new test and all the others pass? -yes-> Commit, and on to the next one [good]
Do the new test and all the others pass? -no-> The sentence was wrong: choose the tool again [bad]
```

Keep a record while you are hunting, for example in `hunt.md`. A table is enough:

| No. | What is seen | Tool | File and line | Cause in one sentence | Test |
|---|---|---|---|---|---|

::: exercise 2 Find all six
Find and repair the six mistakes, in the branch `hunt`. For each one, write a new test that fails before the repair, and passes afterwards. Make a commit for each. Two of the tests are difficult, for messages that come only sometimes and for the open file. If you have no idea for them, repair the mistake first, and look at the solution later.

When all six are found, copy the files into the folder `ex2`, as you did for project 1, and try `python3 ../../tools/try.py 12-99 2`. It runs the thermostat through all places where a mistake was hidden.

The hints say how to search, but not which line it is. Open only as many as you need.

::: hint
**Begin with the tools that only read.** They need no input. For cppcheck: `cmake --preset debug -DTHERMOSTAT_ANALYZE=ON`, and then `cmake --build --preset debug --clean-first`. For clang-tidy: `clang-tidy -p build/debug -checks='-*,clang-analyzer-*,bugprone-*' control/src/*.c data/src/*.c`. Three of the six appear there, among some messages that are not important.
:::

::: hint
**Message 1:** try it with 20 minutes, and calculate the average by hand. How many readings are there, and by how many did the program divide?
:::

::: hint
**Message 2:** let it run with `-l run.txt` in the mode `frost`, and look at the lines with `heating on`. At which temperature *should* it switch on, and at which one does it?
:::

::: hint
**Message 3:** your tests know only journals with a few lines. How many are there after a few days? Make a long one with the thermostat itself (`wait` with 600 minutes gives 60 readings), and use the build with sanitizers.
:::

::: hint
**Message 4:** "sometimes gone" and "not at my neighbour's": which of the three tools from [Dynamic analysis](12-08-dynamic-analysis.md) is responsible for this? It needs a build *without* sanitizers: `cmake --preset release`, and `cmake --build --preset release`.
:::

::: hint
**The two silent ones:** what happens in `storage.c` with a word that is longer than the array for it? And what happens in `journal_load` with the open file if reading fails? You can bring that about with `-j .`, because a folder can be opened, but not read. Valgrind also watches over open files, if you ask it to: `--track-fds=yes`.
:::

::: solution
**The tools that read come first.** `cppcheck` finds one, and `clang-tidy` finds two more:

```console setup="for f in history.c journal.c report.c storage.c device.c; do cp planted-$f $f; done"
$ cppcheck --quiet --enable=warning history.c device.c journal.c storage.c report.c 2>&1 | grep -E 'error:|warning:'
storage.c:39:12: warning: sscanf() without field width limits can crash with huge input data. [invalidscanf]
$ clang-tidy journal.c -checks='-*,clang-analyzer-unix.*,bugprone-sizeof-*' -- -std=c17 2> /dev/null | grep -o 'journal.c:.*warning:.*' | cut -c 1-110
journal.c:48:34: warning: Result of 'realloc' is converted to a pointer of type 'struct reading', which is inc
journal.c:48:62: warning: suspicious usage of 'sizeof()' on an expression of pointer type [bugprone-sizeof-exp
journal.c:100:16: warning: Opened stream never closed. Potential resource leak [clang-analyzer-unix.Stream]
```

Three messages for `journal.c`, but two of them are about the same line. So after two commands, half of the work is done.

**Mistake 1, `history.c`.** Forty minutes are enough to see it:

```console setup="for f in history.c journal.c report.c storage.c device.c; do cp planted-$f $f; done; gcc -std=c17 ex1.c commands.c log.c report.c journal.c moment.c storage.c device.c history.c -o thermostat -lm"
$ printf 'wait\n40\nhistory\nquit\n' | ./thermostat -t "2027-01-15 06:00" | grep lowest
lowest 19.7, highest 20.4, average 6.7
```

An average that is lower than the lowest value cannot be right. The program divides by `HISTORY`, always 12, even if there are only 4 readings. When the ring is full, both are equal, and that is why it is right after two hours. No tool can see that: it is a wrong *formula*.

```
s.average = (total + HISTORY / 2) / HISTORY;    /* wrong */
s.average = (total + count / 2) / count;        /* right */
```

**Mistake 2, `device.c`.** Here, the log is the best tool:

```console setup="for f in history.c journal.c report.c storage.c device.c; do cp planted-$f $f; done; gcc -std=c17 ex1.c commands.c log.c report.c journal.c moment.c storage.c device.c history.c -o thermostat -lm"
$ printf 'mode\nfrost\nwait\n140\nquit\n' | ./thermostat -l run.txt > /dev/null
$ grep 'heating' run.txt | grep -v reading | head -n 5
INFO  commands.c:189: minute 96: heating on, room 85, target 200, mode frost
INFO  commands.c:189: minute 97: heating off, room 87, target 200, mode frost
INFO  commands.c:189: minute 99: heating on, room 85, target 200, mode frost
INFO  commands.c:189: minute 100: heating off, room 87, target 200, mode frost
INFO  commands.c:189: minute 102: heating on, room 85, target 200, mode frost
```

(The log shows the target of the user, 200. The mode `frost` has a fixed one of its own: 80.) With this target, the heating should switch on below 75, and off above 85. But it switches on at 85 already. Between the limits, nothing should change, and here, the function gets `true` in place of the present state:

```
return decide(t->room, FROST_TARGET, true);         /* wrong */
return decide(t->room, FROST_TARGET, t->heating);   /* right */
```

**Mistake 3, `journal.c`.** A long journal, and ASan:

```console setup="for f in history.c journal.c report.c storage.c device.c; do cp planted-$f $f; done" match="heap-buffer-overflow[\s\S]*bytes after 512-byte region"
$ gcc -std=c17 -g -fsanitize=address ex1.c commands.c log.c report.c journal.c moment.c storage.c device.c history.c -o watched -lm
$ printf 'mode\noff\nwait\n600\nreport\nquit\n' | ./watched 2>&1 | grep -E 'ERROR|located|#0.*add'
==870==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x7640a6bea280 at pc 0x59b478829321 bp 0x7ffd7c15b700 sp 0x7ffd7c15b6f0
    #0 0x59b478829320 in add ~/12-99-wrap-up/journal.c:56
0x7640a6bea280 is located 0 bytes after 512-byte region [0x7640a6bea080,0x7640a6bea280)
allocated by thread T0 here:
```

512 bytes for 64 readings: that is 8 bytes for each one. But a reading needs 16. `sizeof larger` is the size of the *pointer*, and `sizeof *larger` that of a reading. From the 33rd reading on, the program writes behind the end.

**Mistake 4, `report.c`.** The normal program, and Valgrind:

```console setup="for f in history.c journal.c report.c storage.c device.c; do cp planted-$f $f; done" match="uninitialised value[\s\S]*find_heating"
$ gcc -std=c17 -g ex1.c commands.c log.c report.c journal.c moment.c storage.c device.c history.c -o thermostat -lm
$ printf 'report\nquit\n' | valgrind -q --track-origins=yes ./thermostat -j night.log 2>&1 | grep -E 'uninit|Uninit|report.c'
==937== Conditional jump or move depends on uninitialised value(s)
==937==    at 0x40043C0: find_heating (report.c:85)
==937==    by 0x4004562: report_make (report.c:110)
==937==  Uninitialised value was created by a heap allocation
==937==    by 0x4004239: find_heating (report.c:68)
==937==    by 0x4004562: report_make (report.c:110)
```

The array has 24 elements, and the loop that sets them to 0 stops at `hour < HOURS - 1`. So `minutes[23]` keeps whatever was in the memory before. Why did the tests pass? ASan fills new memory with `0xBE`, and this gives a negative number, which is never the largest. A tool has *hidden* the mistake here.

**Mistake 5, `storage.c`.** `cppcheck` has already named it: `sscanf` with `%[a-z]` and `%s`, without a greatest width. A line may have 79 characters, and the arrays have room for 20. This is the most dangerous one of the six, because the file comes from outside. A small [fuzzer](12-06-coverage-and-fuzzing.md) finds it as well. You did not have to write one, but it is worth reading:

```c file=fuzz-storage.c with="storage.c device.c history.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage.h"

enum { ROUNDS = 5000, SIZE = 300 };

static const char start[] = "version = 1\ntarget = 21.5\nmode = frost\n";

/* Repeats one character of the text up to 40 times, at a random place. */
static void stretch(char *text)
{
    size_t length = strlen(text);
    size_t place = (size_t)rand() % length;
    size_t times = (size_t)rand() % 40;

    if (length + times < SIZE) {
        memmove(text + place + times, text + place, length - place + 1);
        memset(text + place, text[place + times], times);
    }
}

int main(void)
{
    srand(1);                                   /* the same rounds each time */
    for (int i = 0; i < ROUNDS; i++) {
        char text[SIZE] = "";
        struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};
        FILE *file = tmpfile();

        if (file == NULL) {
            perror("tmpfile");
            return EXIT_FAILURE;
        }
        strcpy(text, start);
        for (int n = rand() % 4; n > 0; n--) {
            stretch(text);
        }
        fputs(text, file);
        rewind(file);
        storage_read(file, &s);
        fclose(file);
        if (s.target < TARGET_MIN || s.target > TARGET_MAX || s.mode >= MODE_COUNT) {
            printf("round %d: impossible settings from\n%s", i, text);
            return EXIT_FAILURE;
        }
    }
    printf("%d rounds, nothing found\n", ROUNDS);
    return EXIT_SUCCESS;
}
```

```output for=fuzz-storage.c
5000 rounds, nothing found
```

This is the output with the *repaired* file. With the planted one:

```console setup="for f in history.c journal.c report.c storage.c device.c; do cp planted-$f $f; done" match="stack-buffer-overflow"
$ gcc -std=c17 -g -fsanitize=address fuzz-storage.c storage.c device.c history.c -o fuzz
$ ./fuzz 2>&1 | grep SUMMARY
SUMMARY: AddressSanitizer: stack-buffer-overflow ~/12-99-wrap-up/storage.c:39 in split
```

**Mistake 6, `journal.c`.** If reading fails, `journal_load` returns without `fclose`. `clang-tidy` calls it "Opened stream never closed". With `-j .`, one can bring it about. ASan says nothing here, because the C library itself keeps a list of all open files, so no memory is *lost*. But Valgrind can also watch over open files, with `--track-fds=yes`:

```console setup="for f in history.c journal.c report.c storage.c device.c; do cp planted-$f $f; done" match="Open file descriptor[\s\S]*journal_load"
$ gcc -std=c17 -g ex1.c commands.c log.c report.c journal.c moment.c storage.c device.c history.c -o thermostat -lm
$ printf 'report\nquit\n' > input.txt
$ valgrind -q --track-fds=yes ./thermostat -j . < input.txt 2>&1 | grep -E 'Open file|journal.c'
==1007== Open file descriptor 3: .
==1007==    by 0x4004CD9: journal_load (journal.c:93)
```

One lost file does no harm. But the number of open files is limited for each program, often to 1024. A device that tries it every ten minutes has none left after a week. With a small limit, you do not have to wait so long. `ulimit -n 50` allows 50 files in this shell:

```console setup="for f in history.c journal.c report.c storage.c device.c; do cp planted-$f $f; done; gcc -std=c17 ex1.c commands.c log.c report.c journal.c moment.c storage.c device.c history.c -o thermostat -lm"
$ (ulimit -n 50; yes report | head -n 60 | ./thermostat -j . | grep -o 'No report.*' | sort | uniq -c)
     47 No report: Is a directory
     13 No report: Too many open files
```

(`yes report` prints the word `report` again and again, and `uniq -c` counts equal lines.) The new test does the same: it tries 20000 times, and then a file must still be available.

**The record:**

| No. | Cause in one sentence | Tool | New test |
|---|---|---|---|
| 1 | divides by the size of the ring, and not by the number of readings | calculating by hand | `test_summary_of_two` |
| 2 | between the limits, the heating is always switched on in mode `frost` | log | `test_frost_keeps_distance` |
| 3 | requests memory for pointers in place of readings | clang-tidy, ASan with a long journal | `test_long_journal` |
| 4 | the last hour is never set to 0 | Valgrind | `test_late_evening` |
| 5 | words of any length are read into arrays of 20 | cppcheck, fuzzer | `test_long_words` |
| 6 | the file stays open if reading fails | clang-tidy, Valgrind with `--track-fds=yes` | `test_unreadable_journal` |

Now the tests. First `test-control.c`. The last two functions are new:

```c file=test-control.c with="device.c history.c"
#include "check.h"
#include "device.h"
#include "history.h"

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

static void test_device(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    int outside = 0;

    CHECK_INT(EVENT_SWITCHED, thermostat_tick(&t));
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
        if (thermostat_tick(&t) & EVENT_STORED) {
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

        if ((thermostat_tick(&t) & EVENT_SWITCHED) && t.heating) {
            starts++;
            if (before >= FROST_TARGET - HYSTERESIS) {
                too_early++;
            }
        }
    }
    CHECK(starts > 0);
    CHECK_INT(0, too_early);
}

int main(void)
{
    test_history();
    test_device();
    test_interval();
    test_summary_of_two();
    test_frost_keeps_distance();
    return check_result("control");
}
```

```output for=test-control.c
control: 22 checks, 0 failed
```

And this is what it says about the planted files:

```console setup="for f in history.c journal.c report.c storage.c device.c; do cp planted-$f $f; done"
$ gcc -std=c17 test-control.c device.c history.c -o c; ./c; echo "exit status $?"
test-control.c:72: FAILED: s.average is 32, expected 191
test-control.c:93: FAILED: too_early is 302, expected 0
control: 22 checks, 2 failed
exit status 1
```

`test-data.c`, with four new functions. With the planted files, `test_long_journal` and `test_long_words` end in a report of ASan, and the other two in a line with `FAILED`. (After `test_unreadable_journal`, ASan itself complains, too: not a single file is left for its own search for leaks.)

```c file=test-data.c with="report.c journal.c moment.c storage.c device.c history.c" flags="-lm"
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

```output for=test-data.c
data: 1068 checks, 0 failed
```

All together, with CMake:

```console setup="export CLICOLOR=0; mkdir -p support/include support/src control/include control/src data/include data/src app tests; cp root.cmake CMakeLists.txt; cp presets.json CMakePresets.json; for d in support control data app tests; do cp $d.cmake $d/CMakeLists.txt; done; cp log.h support/include; cp log.c support/src; cp device.h history.h control/include; cp device.c history.c control/src; cp storage.h moment.h journal.h report.h data/include; cp storage.c moment.c journal.c report.c data/src; cp ex1.c app/main.c; cp commands.h commands.c app; cp check.h test-control.c test-data.c tests; cmake --preset debug > /dev/null; cmake --build --preset debug > /dev/null" match="Test #1: control \.+ +Passed[\s\S]*100% tests passed"
$ ctest --preset debug | grep -E 'Test #|tests passed'
1/4 Test #1: control ..........................   Passed    0.01 sec
2/4 Test #2: data .............................   Passed    0.21 sec
3/4 Test #3: version ..........................   Passed    0.01 sec
4/4 Test #4: refuses_wrong_date ...............   Passed    0.01 sec
100% tests passed, 0 tests failed out of 4
```

The program for the check script is the same `main.c` as in project 1, now with the repaired files. It leads through the places of the first four mistakes in one run:

```c file=ex2.c with="commands.c log.c report.c journal.c moment.c storage.c device.c history.c" flags="-lm" args="-t '2027-01-15 18:00'" input="wait\n20\nhistory\nmode\nfrost\nwait\n200\nmode\noff\nwait\n600\nreport\nquit\n" hidden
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

    printf("THERMOSTAT 8\n");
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

```output for=ex2.c
THERMOSTAT 8
It is Friday, 15 January 2027, 18:00.
No settings yet.
Type help for a list of commands.
> wait
Minutes (1-600): 20
18:01 heating on at 18.0
18:14 heating off at 20.6
Room 19.9, target 20.0, heating off, 13 min in total, mode auto
> history
18:10 20.0 ####################
18:20 19.9 ###################
lowest 19.9, highest 20.0, average 20.0
> mode
Mode (auto, frost, off): frost
Saved.
> wait
Minutes (1-600): 200
20:26 heating on at 7.4
20:32 heating off at 8.6
20:44 heating on at 7.4
20:50 heating off at 8.6
21:02 heating on at 7.4
21:08 heating off at 8.6
21:20 heating on at 7.4
21:26 heating off at 8.6
21:38 heating on at 7.4
Room 8.0, target 20.0, heating on, 40 min in total, mode frost
> mode
Mode (auto, frost, off): off
Saved.
> wait
Minutes (1-600): 600
21:41 heating off at 8.0
Room 5.0, target 20.0, heating off, 40 min in total, mode off
> report
82 readings from 2027-01-15 18:10 to 2027-01-16 07:40
room     average 6.9, median 5.0, spread 3.84
lowest   5.0 on Fri 2027-01-15 22:10
highest  20.0 on Fri 2027-01-15 18:10
heating  5% of the time, most from 21:00 to 22:00 (15 min)
> quit
Goodbye.
```

```output for=ex2.c args="-j ." input="report\nquit\n" match="No report"
THERMOSTAT 8
It is Wednesday, 30 December 2026, 20:27.
No settings yet.
Type help for a list of commands.
> report
No report: Is a directory
> quit
Goodbye.
```
:::
:::

### What the hunt shows

Look at your record once more, at the column "Tool". No single tool finds all six. And the wrong average is found by *none* of them: only somebody who calculates by hand, or a test with a known result, can see it. The six were chosen so that each tool has its turn. But in real projects, too, no single tool is enough.

And why did all the tests pass before? Not because they were bad. Each one checked something that is important. But they had three gaps that are found in nearly every project:

- **Only small amounts.** Three readings, but never forty.
- **Only one of several ways.** The mode `auto` was tested carefully, and `frost` not at all. A look at the [coverage](12-06-coverage-and-fuzzing.md) would have shown that.
- **Only tidy input.** Wrong words were tested, but none that were too *long*.

::: tip How many are still in there?
With planted mistakes, one can estimate how many real ones are left. Suppose somebody plants 10 mistakes in a program. You search, and find 8 of them, and in addition 12 that nobody had planted. So your way of searching finds about 8 of 10. Then your 12 real ones are probably also about 8 tenths of all the real ones. 12 / 0.8 = 15. So there were about 15, and about 3 are still in there.

This is only an estimate. Planted mistakes are often easier to find than real ones, or harder. But it answers a question that is otherwise only answered by feeling: may we stop searching?
:::

### Make it yours

- **Plant mistakes yourself.** Change one line in a copy of your thermostat, wait for a week, and hunt. Or swap with somebody. It is the best exercise for writing tests that there is.
- **Measure the coverage** of the tests before and after the hunt, with `--coverage`. Which lines of `commands.c` are never carried out by any test? How could one test them?
- **A test for the log.** A log is output, too. Let CTest run the thermostat with `-l`, and check the file with `grep`.

::: in-firmware Hunting without a screen
On a device without a screen, users can only say: "it clicks" or "it has stopped". That is why good firmware keeps a small log in its memory, a ring as in your `history.c`, with the last hundred events. If something goes wrong, the ring is read out: over a cable, by radio, or after the return to the workshop.

And the most important test is done before the mistake: many teams leave some devices running for weeks, with a clock that runs a hundred times faster. A crash "after a few days", as in message 3, then comes after an hour.
:::

::: mistake "I have found it", and three repairs at once
During a hunt, one sees many things that are not nice. It is tempting to tidy them up at the same time.

**What you see:** the mistake is gone, but a new one has appeared. Nobody can say which of the changes was to blame.

**Why:** a repair is an experiment. If you change three things, you do not know which one had the effect.

**How to avoid it:** one mistake, one test, one repair, one commit. Write everything else into a list, and do it afterwards.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 12.

```quiz
Q: A test fails only sometimes. Which question helps most?
- [ ] Can one repeat the test until it passes? :: Then the mistake stays, and the test loses its value.
- [x] What is different between the runs: time, random numbers, unset memory, order? :: Yes. One of them is the cause. Then make it fixed, and the mistake comes every time.
- [ ] Is the computer too old? :: The hardware is the last suspect.
why: First make the mistake repeatable. Then it is half solved.

Q: `int values[10]; int *p = values;` What is `sizeof p` on a 64-bit PC?
- [ ] 40 :: That is `sizeof values`.
- [ ] 4 :: That is `sizeof *p`, one `int`.
- [x] 8 :: Yes. `p` is a pointer, whatever it points to.
why: This is the confusion of mistake 3 in the hunt.

Q: Which condition for `break storage.c:63 if ...` stops only when the variable `good`, a `bool`, is false?
- [x] `if !good` :: Yes. GDB understands expressions of C.
- [ ] `if good = 0` :: In GDB as in C, this is an assignment. It would *change* the variable.
- [ ] `when good is false` :: GDB does not know this form.
why: A condition is an ordinary expression of C.

Q: A function returns a pointer to its local array. Which tool warns *without* running the program?
- [ ] Valgrind :: It needs a run.
- [x] The compiler, with `-Wall` :: Yes, for the simple cases: "function returns address of local variable".
- [ ] GDB :: It only shows what you ask for.
why: Always read the warnings first.

Q: Where does `assert(count > 0)` *not* belong?
- [ ] At the beginning of a function that needs at least one element :: It fits well there: it is a promise of the caller.
- [x] Behind the reading of `count` from a file :: Yes. A file can contain anything. This is an error to be handled, and not a mistake in the program.
- [ ] Behind a loop that has counted :: It fits there: whoever counts wrongly has a mistake in the program.
why: Assertions are for mistakes of the programmer. With `NDEBUG`, they are gone.

Q: The coverage of a function is 100 percent of the lines. What do you know?
- [ ] The function is correct :: It could still calculate the wrong thing.
- [x] Each line was carried out at least once :: Yes, and no more than that.
- [ ] All inputs were tried :: For one `int`, there are already more than four thousand million.
why: Coverage shows what was *not* tested. It says little about the rest.

Q: What does this print? `unsigned char x = 200; x += 100; printf("%d\n", x);`
- [ ] 300 :: This does not fit into 8 bits.
- [x] 44 :: Yes. 300 - 256. With unsigned types, this wrapping is defined.
- [ ] It is undefined :: That is so for the overflow of an `int`. Here, the `int` 300 is only converted.
why: The calculation is done in `int`, and then the value is cut to 8 bits.

Q: A program crashes in `free`, and the line looks correct. What is most probable?
- [ ] `free` has a mistake :: Hardly. It is used by every program.
- [x] Somebody has written beyond a piece earlier, and damaged the notes of the heap :: Yes. ASan stops at the write, and not only at the `free`.
- [ ] There is too little memory :: `free` needs none.
why: The place of the crash is not the place of the mistake.

Q: `make` says "up to date", although you have just changed `THERMOSTAT_INTERVAL` in the Makefile. Why?
- [x] The object files do not depend on the Makefile :: Yes. Only the times of the named prerequisites count.
- [ ] `make` reads variables only once a day :: It reads them at each start.
- [ ] The value is the same as before :: You have changed it.
why: `make` compares times of files, and not commands. CMake takes care of this.

Q: A log line says `ERROR: failed`. What is missing most?
- [ ] An exclamation mark :: This would not help anybody.
- [x] What failed, with which values, and what happens now :: Yes. For example `night.log not written: No space left on device`.
- [ ] The name of the author :: Git knows that.
why: Whoever reads the line does not know the source text.
```

## Summary [Core]

::: summary
- Tests that pass show that the tested things work. They say nothing about the rest.
- Let the reading tools go first: they are fast, and need no input.
- "Sometimes" points to unset memory, "after some days" to large amounts, "only in this mode" to a way without a test.
- A log shows *decisions*. This is where mistakes in the logic become visible.
- Each mistake that you have found gets a test, before it is repaired.
- One mistake, one repair, one commit.

| Building block | Where it is in the solution |
|---|---|
| log only on request | `log_write` in `log.c`, option `-l` in `main.c` |
| one error, one line in the log | only in `app` |
| tests that go on after a failure | `CHECK`, `CHECK_INT` in both test files |
| reading tool in the build | `THERMOSTAT_ANALYZE` in the main `CMakeLists.txt` |
| fuzzer for the settings (an extra) | `fuzz-storage.c` |
:::

Up to now, you have learned a C that works well and can be tested. In Part 13, you go down to the places where the language itself becomes subtle: to the exact rules behind undefined behaviour, to threads that run at the same time, down to single instructions of the processor, and to what is new in C23.
