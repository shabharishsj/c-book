# Assertions and logging

A weather station on a mountain sends its measurements to the valley every hour. One day, they are wrong: 200 degrees. The station is an hour's walk away, and up there, everything looks normal. When did it begin? What happened before? The program knows it. It was there the whole time. But it has not told anybody.

A program can speak in two ways. It can say: "This must never happen, and it has happened. I stop here." That is an **assertion**. And it can keep a diary: "09:00 sensor read, 12.5 degrees. 10:00 sensor did not answer, trying again." That is a **log**.

This is how a good log looks. Read it like a story:

```console setup="gcc -std=c17 station.c log.c -o station"
$ ./station
WARN  station.c:23: sensor did not answer, attempt 1 of 3
WARN  station.c:23: sensor did not answer, attempt 2 of 3
WARN  station.c:23: sensor did not answer, attempt 3 of 3
ERROR station.c:25: no answer, using raw value 2000
sent: 200.0 degrees
```

(On the mountain, these lines are sent to the valley together with the measurements. The last one is the measurement itself.) Four lines, and one knows nearly everything: the sensor was disturbed, the program tried three times, then took the raw value 2000 for a temperature. The place is there as well, `station.c`, with a line number. Nobody has to walk up the mountain.

In this chapter, you build a small log module that you can use in all your programs. And before that, you learn to use assertions where they help, and not where they do harm.

::: goals
- Decide whether something is a case for `assert`, for `_Static_assert` or for normal error handling
- Write assertions that say what was expected
- Build a log with levels, that shows the place in the source text
- Choose what belongs into a log, and what must never get into it
:::

## Three kinds of checks [Core]

You know all three of them already. What matters is to choose the right one. Two questions lead there: how early can one know it? And whose fault is it, the program's or the world's?

```flow alt="Can the compiler know it already? Yes: _Static_assert. No: can it happen although the program is correct? Yes: normal error handling. No: assert."
Can the compiler already know it? -yes-> `_Static_assert`: the program is not even built
Can the compiler already know it? -no-> Can it happen although the program is *correct*? -yes-> Handle it: `if`, a message, an error value
Can it happen although the program is *correct*? -no-> `assert`: stop at once
```

| | Example | If it fails |
|---|---|---|
| `_Static_assert` | "the table has as many names as the `enum` has values" | the compiler refuses |
| `assert` | "nobody calls this function with an empty list" | the program is wrong, and stops with a message |
| `if` | "the file exists", "the user has typed a number" | the *world* is not as one hoped. The program must go on, or end politely. |

The borderline case is the most important one. A file that is missing is *not* a case for `assert`, even if you are sure that it is there. Somebody can delete it. And with `NDEBUG`, in the release build, the check would be gone.

### What the compiler can check

`_Static_assert(condition, "text")` costs nothing while the program is running. So use it wherever you rely on something that is decided when translating:

```c file=modes.c
#include <stdint.h>
#include <stdio.h>

enum mode { MODE_AUTO, MODE_FROST, MODE_OFF, MODE_COUNT };

static const char *const names[] = {"auto", "frost", "off"};

_Static_assert(sizeof names / sizeof names[0] == MODE_COUNT,
               "each mode needs a name");

/* A line of the file format. Its size must never change. */
struct record {
    uint32_t time;
    int16_t room;
    uint8_t minutes_on;
    uint8_t mode;
};

_Static_assert(sizeof(struct record) == 8, "the file format has 8 bytes");

int main(void)
{
    for (int i = 0; i < MODE_COUNT; i++) {
        printf("%d %s\n", i, names[i]);
    }
    return 0;
}
```

```output for=modes.c
0 auto
1 frost
2 off
```

Somebody adds `MODE_HOLIDAY` to the `enum` next year, and forgets the name. Without this line, `names[3]` would be read behind the end of the array, perhaps only weeks later. With it, they find out in the same second:

```console match="static assertion failed: \"each mode needs a name\""
$ sed 's/MODE_OFF, /MODE_OFF, MODE_HOLIDAY, /' modes.c > modes2.c
$ gcc -std=c17 modes2.c -o modes 2>&1 | grep error
modes2.c:8:1: error: static assertion failed: "each mode needs a name"
```

### What only the running program can check

`assert` is for things that are always true if your program has no mistake. Good candidates are:

- **What a function demands** from its caller (*precondition*): the pointer is not `NULL`, the list is not empty, the index is in the array.
- **What a function promises** (*postcondition*): the result is between 0 and 100.
- **What always holds in between** (*invariant*): `count <= capacity`. The list is sorted.
- **Places that nobody can reach**, such as the `default` of a `switch` that knows all values: `assert(!"unknown mode");`. A text is always true, so `!` makes it false, and the assertion fails in any case.

```c file=percent.c exit=SIGABRT broken
#include <assert.h>
#include <stdio.h>

/* How many percent of the size is this? size must be more than 0. */
static int percent(int part, int size)
{
    assert(size > 0 && "size comes from the settings, and is checked there");
    assert(part >= 0 && part <= size);

    int result = (int)((long long)part * 100 / size);

    assert(result >= 0 && result <= 100);
    return result;
}

int main(void)
{
    printf("%d\n", percent(5, 20));
    printf("%d\n", percent(30, 20));
    return 0;
}
```

```output for=percent.c match="percent.c:8: percent: Assertion .part >= 0 && part <= size. failed"
25
prog: percent.c:8: percent: Assertion `part >= 0 && part <= size' failed.
```

Some things to notice:

- The message begins with the name of the running program, here `prog`, and then come the file, the line and the function.
- `assert(x && "text")` is a trick for a message. A string literal is an address, and never 0. So it does not change the condition, but it stands in the output.
- Two conditions that belong to different mistakes get two lines. Otherwise, you do not know which one it was.
- The assertions are also **documentation**, and a kind that cannot become outdated. Whoever reads the function knows at once what it demands.

::: mental-model The fuse in the cellar
If there is a short circuit in the kitchen, a fuse in the cellar blows, and it becomes dark. That is annoying. But without the fuse, the cable in the wall would become hot, and hours later, the house would burn.

An `assert` is such a fuse. It does not repair anything. It makes the damage *small and early*, close to its cause, in place of large and late, somewhere else.

**Where this breaks down:** nobody wants a fuse that switches off a pacemaker. In some devices, stopping is the worst of all answers. There, the program must go into a safe state. More about it in the firmware box.
:::

```quiz
Q: A user types the name of a file, and it does not exist. Which check is right?
- [ ] `assert(file != NULL)` :: The program is correct, and the file is missing all the same. And in the release build, the check would disappear.
- [x] `if (file == NULL) { ... }` with a message :: Yes. This is a perfectly normal event.
- [ ] `_Static_assert` :: The compiler cannot know which files there will be.
why: Can it happen although the program is correct? Then handle it.
```

## A log module [Core]

Many programs begin like this: a `printf` here, a `printf` there. Before the delivery, one deletes them, and at the next mistake, one puts them in again. A log module does this better. The messages stay in the program, and one *switches* them.

For this, each message gets a **level**, which says how important it is:

| Level | Meaning | Example |
|---|---|---|
| `error` (0) | something did not work, and somebody must take care of it | "journal not written: no space left" |
| `warn` (1) | strange, but the program can go on | "sensor did not answer, trying again" |
| `info` (2) | the important steps in normal operation | "started, version 7.0.0" |
| `debug` (3) | details for searching mistakes | "raw value 2000, calculated 12.5" |

The smaller the number, the more important the message. The program has a present level, and shows all messages up to this number. In normal operation, it is `info`: then `error`, `warn` and `info` appear. If something is wrong, one chooses `debug`. A real program reads the level from its command line or from its settings, so that nobody has to build it anew. (You write the function for that in exercise 2.)

Our module has a small header. You know everything in it from [Clever macros](09-11-clever-macros.md) and [Variadic functions](10-10-variadic-functions.md):

```c file=log.h
#ifndef LOG_H
#define LOG_H

#include <stdio.h>

enum log_level { LOG_ERROR, LOG_WARN, LOG_INFO, LOG_DEBUG, LOG_LEVELS };

/* Messages with a larger number than this are not even built into the
   program. This is independent of the level while running. */
#ifndef LOG_BUILD_LEVEL
#define LOG_BUILD_LEVEL LOG_DEBUG
#endif

/* At the start: LOG_INFO, to stderr. */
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

- **Why macros?** Because of `__FILE__` and `__LINE__`. In a function, they would always name the line in `log.c`. In a macro, they name the place at which *you* have written `log_warn`.
- **`__attribute__((format(printf, 4, 5)))`** lets GCC check the format, as with `printf`: the format is parameter 4, and the values begin at 5.
- **`LOG_BUILD_LEVEL`** is a second switch, at translation time. With `-DLOG_BUILD_LEVEL=LOG_INFO`, the condition in `log_debug` is always false. The compiler then removes the whole message, with its text. But before that, it still checks the line like all others. If you rename a variable and forget it in a `log_debug`, you get an error at once.

And the other file:

```c file=log.c part
#include "log.h"

#include <assert.h>
#include <stdarg.h>
#include <string.h>

static enum log_level current = LOG_INFO;
static FILE *output = NULL;             /* NULL: stderr */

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

    if (level > current) {
        return;
    }

    FILE *out = output == NULL ? stderr : output;
    const char *slash = strrchr(file, '/');
    va_list args;

    fprintf(out, "%s %s:%d: ", names[level], slash == NULL ? file : slash + 1, line);
    va_start(args, format);
    vfprintf(out, format, args);
    va_end(args);
    fputc('\n', out);
    fflush(out);
}
```

The `fflush` at the end is important: if the program crashes directly afterwards, the last line must already be out. It is usually the most interesting one.

Now the station from the beginning. In this program, the sensor is only played, and fails three times:

```c file=station.c with="log.c"
#include <stdbool.h>
#include <stdio.h>

#include "log.h"

enum { TRIES = 3 };

/* Plays a sensor that is disturbed. */
static bool read_sensor(int *raw)
{
    *raw = 2000;
    return false;
}

static double measure(void)
{
    int raw = 0;

    for (int i = 1; i <= TRIES; i++) {
        if (read_sensor(&raw)) {
            return raw / 10.0;
        }
        log_warn("sensor did not answer, attempt %d of %d", i, TRIES);
    }
    log_error("no answer, using raw value %d", raw);
    return raw / 10.0;
}

int main(void)
{
    log_set_output(stdout);
    log_debug("not shown, because the level is LOG_INFO at the start");
    printf("sent: %.1f degrees\n", measure());
    return 0;
}
```

```output for=station.c
WARN  station.c:23: sensor did not answer, attempt 1 of 3
WARN  station.c:23: sensor did not answer, attempt 2 of 3
WARN  station.c:23: sensor did not answer, attempt 3 of 3
ERROR station.c:25: no answer, using raw value 2000
sent: 200.0 degrees
```

(The sensor delivers tenths of a degree, so `raw / 10.0` are degrees.) The log has led you directly to line 25, and there you see the real mistake: after three failures, the program must not send any number at all, but "no measurement". To write a line into the log is not enough.

### What belongs into a line

A log line is read by somebody who does not know your program, at three o'clock in the morning. Compare:

| Bad | Good |
|---|---|
| `error!` | `ERROR storage.c:88: thermostat.conf not saved: No space left on device` |
| `value wrong` | `WARN journal.c:52: line 17: minutes 11, allowed are 0 to 10` |
| `here 3` | `DEBUG device.c:40: room 19.4, target 20.0: heating on` |

So write down **what** happened, **with which values**, and what the program does **now**. Three more rules:

- **One event, one line.** Then one can search with `grep`, count with `wc -l`, and compare with `diff`.
- **Log an error only once**, where it is *handled*, and not at each level that passes it on. Otherwise, one missing file gives five lines of errors.
- **Not too much.** If something happens a thousand times per second, log the first case, and then a count. A log with a million lines is like none.

::: bug-story The passwords in the diary
A careful website never stores your password. It calculates a long number from it, a *hash*, and stores only this. When you log in, it calculates again, and compares. From the number, nobody can calculate the password back.

Twitter did that, too. But on 3 May 2018, the company had to ask all its users, more than 300 million, to change their password. What had happened? Before the hash was calculated, a piece of the program wrote the password into an internal log. Nobody had planned that. So the safe hashes lay in the database, and the readable passwords in an ordinary diary for developers.

Twitter found the mistake by itself, deleted the lines, and saw no sign that anybody had misused them. But it could not be certain, and hence the request.

Logs are copied, sent by e-mail, and kept for years. Many people may read them. So **no passwords, no keys, no names of customers, no complete input** belongs into them. If you need to tell two users apart, write a number.
:::

::: tip Try your log before you need it
Once, bring about an error on purpose: rename a file, pull out a cable. Then read only the log, and not the source text. Would you know what happened, where, and with which values? If not, improve the message now. At three o'clock in the morning, it will be too late.
:::

## With the time [Core]

In a real log, the time is in front of each line. You know from [Time](10-07-time.md) how to write it: in UTC, in the order year, month, day. Then the lines can be sorted and compared, also between two computers.

For testing, a time that changes with each run is a nuisance. So one gives the log a *clock*, a function that says what time it is, and that can be exchanged. This small program shows the idea by itself. In `log.c`, you would do the same: a variable with the present clock, a function `log_set_clock`, and the stamp in front of each line in `log_write`:

```c file=clock-demo.c
#include <stdio.h>
#include <time.h>

typedef time_t clock_function(void);

static time_t real_clock(void)
{
    return time(NULL);
}

static clock_function *current_clock = real_clock;

static void print_line(const char *text)
{
    char stamp[32] = "";
    time_t now = current_clock();
    const struct tm *utc = gmtime(&now);

    if (utc != NULL) {
        strftime(stamp, sizeof stamp, "%Y-%m-%dT%H:%M:%SZ", utc);
    }
    printf("%s %s\n", stamp, text);
}

/* For the test: 21 June 2027, noon. */
static time_t test_clock(void)
{
    return 1813579200;
}

int main(void)
{
    current_clock = test_clock;
    print_line("started");
    return 0;
}
```

```output for=clock-demo.c
2027-06-21T12:00:00Z started
```

The real program leaves `real_clock` in place. The test puts in another one. This trick, a pointer to a function as an exchangeable part, will meet you again in the next chapter.

::: in-firmware Asserting without a screen
On a chip, there is no `stderr`, and nobody reads a message. So firmware has an `assert` of its own. It often needs only a line like this:

`#define FW_ASSERT(x) ((x) ? (void)0 : assert_failed(__LINE__))`

`assert_failed` does three things, always in this order. First, it brings the device into a **safe state**: motor off, heating off. Then it saves the line in a memory that survives a restart. (There are ways to find out the calling function as well.) And then it restarts the chip. After the start, the program finds the note, and reports it.

For logs, there is a problem with room and time. Texts such as "sensor did not answer" fill the flash, and sending them takes milliseconds. Modern firmware sends only a *number* for each message, together with the raw values. The texts stay in a table on your PC, which puts both together again.

And should the assertions stay in the delivered device? In firmware, most people say yes. A device that restarts in a controlled way is better than one that goes on with wrong data.
:::

## Mistakes everyone makes [Core]

::: mistake Work inside of an assertion
```c file=work-inside.c broken flags="-DNDEBUG"
#include <assert.h>
#include <stdio.h>

static int used = 0;

int reserve(void)
{
    used++;
    return used;
}

int main(void)
{
    assert(reserve() == 1);
    printf("%d in use\n", used);
    return 0;
}
```

```output for=work-inside.c
0 in use
```

**What you see:** in the debug build, `1 in use`. In the release build, 0. (Here, the program was translated with `-DNDEBUG`, as in a release.)

**Why:** `NDEBUG` removes the *whole* `assert`, with the call in it.

**Fixed:** `int number = reserve(); assert(number == 1);`, and `(void)number;` against the warning in the release build.

**How to avoid it:** an assertion may only *look*. If you deleted it, the program must do exactly the same.
:::

::: mistake A log that changes the program
```c
log_debug("next: %d", next_number());
```

**What you see:** during development, everything works. In the version for the users, which is built with `-DLOG_BUILD_LEVEL=LOG_INFO`, one number too few is used up, and all following ones are different.

**Why:** `next_number()` stands in the message. If the compiler removes the message, it also removes this call.

**Fixed:** `int n = next_number(); log_debug("next: %d", n);`

**How to avoid it:** the same rule as for `assert`: only look.
:::

Some shorter ones:

- **`log_info(text)`** with a text from outside. It is a format! Always `log_info("%s", text)`. GCC warns with `-Wformat=2`.
- **An assertion for something that is only unlikely.** `malloc` can hand back `NULL`. This is a case for `if`.
- **Logging to `stdout`.** There, it gets mixed up with the results. `stderr` is right, or a file.
- **Levels that nobody can tell apart.** If everything is an `error`, nobody looks any more.
- **A log file that grows for ever.** At some point, the disk is full, and then the program fails because of its own diary. Begin a new file each day, and delete old ones. On Linux, `logrotate` does this.

::: wondering
**Should I leave assertions switched on for the users?** Many good programs do. They cost hardly any time, and a program that stops with a clear message is better than one that saves wrong data. The mistake box above only says that your program must work *without* them, too. A usual compromise: the cheap ones stay, and the expensive ones ("the whole list is sorted") exist only in the debug build.

**Debugger, log or assertion?** An assertion finds a mistake that you have thought of. A log explains what happened when you were not there. The debugger answers questions that only come up while you are searching.

**Are there ready-made log libraries for C?** Yes, many. On Linux, there is also `syslog`, which hands the messages to the system. But a module of 40 lines like ours is enough for a long time, and you understand every line of it.
:::

## Assertions that say more [Deeper]

`assert(count <= capacity)` tells you *that* it failed, but not with which values. You can write a macro of your own that prints both:

```c file=check-values.c exit=SIGABRT broken std=c17
#include <stdio.h>
#include <stdlib.h>

#define ASSERT_LE(a, b) \
    do { \
        long long left_ = (a); \
        long long right_ = (b); \
        if (left_ > right_) { \
            fprintf(stderr, "%s:%d: %s <= %s failed: %lld > %lld\n", \
                    __FILE__, __LINE__, #a, #b, left_, right_); \
            abort(); \
        } \
    } while (0)

int main(void)
{
    int count = 9;
    int capacity = 8;

    ASSERT_LE(count, capacity);
    printf("fine\n");
    return 0;
}
```

```output for=check-values.c
check-values.c:20: count <= capacity failed: 9 > 8
```

`#a` turns the argument into text, as you know from [Clever macros](09-11-clever-macros.md). `a` and `b` are used exactly once, so also `ASSERT_LE(next(), 5)` would be all right. You will meet such macros again in the test frameworks.

**Assumptions for the compiler.** In C23, there is `unreachable()` from `stddef.h`. It says: "I promise that this place is never reached." The compiler may then leave out everything that would be needed for this case, and the program becomes a little faster. If the place *is* reached after all, the behaviour is undefined. So it is the opposite of an `assert`: that one checks, and this one promises.

**Switching levels while running.** A program that runs for months cannot simply be restarted with another level. Many read it from a file again every minute. An environment variable, such as `STATION_LOG=debug`, is good enough for most.

## The exact rules [Expert]

- `assert` is a macro in `assert.h`. If `NDEBUG` is defined at the moment when this header is included, `assert(x)` becomes `((void)0)`. The header may be included several times, and each time, the present state counts.
- The message of a failed `assert` contains, since C99, the condition, the file, the line and the function. Its exact form is implementation-defined. Then `abort` is called.
- `_Static_assert` is a declaration. It may stand wherever a declaration may stand, also in a structure. In C23, it is called `static_assert`, and the text may be left out. In C11 and C17, `assert.h` defines the macro `static_assert`.
- The condition of `_Static_assert` must be an integer constant expression. `const` variables are not allowed there in C17.
- Names that begin with `LOG_` are used by `syslog.h` with other meanings (`LOG_INFO`, `LOG_DEBUG`). Do not include both.

## Exercises [Core]

Save your answers in `my-work/12-04/`, and check them from there with
`python3 ../../tools/try.py 12-04 1`.

::: exercise 1 Predict, then change
Which of these messages appear?

```c file=ex1-start.c
#include <stdio.h>

enum level { ERROR, WARN, INFO, DEBUG };

static enum level current = WARN;

static void message(enum level level, const char *text)
{
    if (level <= current) {
        printf("%d %s\n", level, text);
    }
}

int main(void)
{
    message(INFO, "started");
    message(WARN, "disk is nearly full");
    current = INFO;
    message(DEBUG, "17 files left");
    message(INFO, "cleaning up");
    message(ERROR, "cannot delete old.log");
    return 0;
}
```

```output for=ex1-start.c predict
1 disk is nearly full
2 cleaning up
0 cannot delete old.log
```

Save it as `ex1.c`. Print the name of the level in place of the number, and check with `_Static_assert` that each level has a name. Also count what was *not* shown. The output should be:

```
WARN disk is nearly full
INFO cleaning up
ERROR cannot delete old.log
2 messages not shown
```

::: hint
Add a last value to the `enum`, whose number is the number of levels.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

enum level { ERROR, WARN, INFO, DEBUG, LEVELS };

static enum level current = WARN;
static int hidden = 0;

static void message(enum level level, const char *text)
{
    static const char *const names[] = {"ERROR", "WARN", "INFO", "DEBUG"};
    _Static_assert(sizeof names / sizeof names[0] == LEVELS,
                   "each level needs a name");

    if (level <= current) {
        printf("%s %s\n", names[level], text);
    } else {
        hidden++;
    }
}

int main(void)
{
    message(INFO, "started");
    message(WARN, "disk is nearly full");
    current = INFO;
    message(DEBUG, "17 files left");
    message(INFO, "cleaning up");
    message(ERROR, "cannot delete old.log");
    printf("%d messages not shown\n", hidden);
    return 0;
}
```

```output for=ex1.c
WARN disk is nearly full
INFO cleaning up
ERROR cannot delete old.log
2 messages not shown
```

A level is a border: everything up to it appears.
:::
:::

::: exercise 2 Complete the choice of the level
The level should be chosen from outside, with a text. Complete `level_from_text`. It accepts the names `error`, `warn`, `info` and `debug`, and also the numbers `0` to `3`. For everything else, it hands back `false`, and leaves `*level` as it was. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum level { LEVEL_ERROR, LEVEL_WARN, LEVEL_INFO, LEVEL_DEBUG, LEVELS };

static const char *const names[] = {"error", "warn", "info", "debug"};

_Static_assert(sizeof names / sizeof names[0] == LEVELS, "a name is missing");

static bool level_from_text(const char *text, enum level *level)
{
    /* your code here */
    return false;
}

int main(void)
{
    const char *texts[] = {"debug", "1", "loud", "", "10", "error"};
    enum level level = LEVEL_INFO;

    for (int i = 0; i < 6; i++) {
        bool ok = level_from_text(texts[i], &level);

        printf("[%s] %s, level %s\n", texts[i], ok ? "ok" : "unknown", names[level]);
    }
    return 0;
}
```

It should print:

```
[debug] ok, level debug
[1] ok, level warn
[loud] unknown, level warn
[] unknown, level warn
[10] unknown, level warn
[error] ok, level error
```

::: hint
A loop over all levels, with two questions for each one.
:::

::: hint
The digit for level `i` is `'0' + i`. The text must have exactly this one character.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum level { LEVEL_ERROR, LEVEL_WARN, LEVEL_INFO, LEVEL_DEBUG, LEVELS };

static const char *const names[] = {"error", "warn", "info", "debug"};

_Static_assert(sizeof names / sizeof names[0] == LEVELS, "a name is missing");

static bool level_from_text(const char *text, enum level *level)
{
    for (int i = 0; i < LEVELS; i++) {
        bool is_digit = text[0] == '0' + i && text[1] == '\0';

        if (is_digit || strcmp(text, names[i]) == 0) {
            *level = (enum level)i;
            return true;
        }
    }
    return false;
}

int main(void)
{
    const char *texts[] = {"debug", "1", "loud", "", "10", "error"};
    enum level level = LEVEL_INFO;

    for (int i = 0; i < 6; i++) {
        bool ok = level_from_text(texts[i], &level);

        printf("[%s] %s, level %s\n", texts[i], ok ? "ok" : "unknown", names[level]);
    }
    return 0;
}
```

```output for=ex2.c
[debug] ok, level debug
[1] ok, level warn
[loud] unknown, level warn
[] unknown, level warn
[10] unknown, level warn
[error] ok, level error
```

`text[1]` is only looked at if `text[0]` was a digit, and so not the end mark.
:::
:::

::: exercise 3 The wrong kind of check
This program adds up the numbers that it gets as arguments. Its author has used `assert` for everything. The script translates it with `-DNDEBUG`. Decide for each check what kind it is, and repair the program:

- A wrong argument is a mistake of the *user*: print `not a number: X` on `stderr`, and hand back 2.
- Only numbers from -1000000 to 1000000 are allowed. All others count as `not a number`, too, with 2.
- An overflow of the *sum* is also possible in a correct program. If it would no longer fit into an `int`, in either direction, print `too large` on `stderr`, and hand back 1.
- Something in the program can already be checked by the compiler.

Save it as `ex3.c`. For `5 7 -2`, it prints `sum 10 of 3 numbers`.

```c file=ex3-starter.c starter flags="-DNDEBUG" args="5 x 7" exit=any
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_NUMBERS 8

static int numbers[MAX_NUMBERS];

int main(int argc, char *argv[])
{
    int count = argc - 1;
    int sum = 0;

    assert(count <= MAX_NUMBERS);
    assert(sizeof(int) >= 4);
    for (int i = 0; i < count; i++) {
        char *end = NULL;

        assert((numbers[i] = (int)strtol(argv[i + 1], &end, 10)) != INT_MAX);
        assert(*end == '\0');
    }
    for (int i = 0; i < count; i++) {
        assert(sum + numbers[i] < INT_MAX);
        sum += numbers[i];
    }
    printf("sum %d of %d numbers\n", sum, count);
    return 0;
}
```

::: hint
Do you need the array at all? Without it, there is no limit for the number of arguments either.
:::

::: hint
Each number is at most a million. With an `int` of 32 bits, more than 2000 of them fit. How do you check *before* adding whether it fits?
:::

::: solution
```c file=ex3.c flags="-DNDEBUG -Wshadow -Wconversion" args="5 7 -2"
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define LARGEST 1000000

_Static_assert(INT_MAX / 2 > LARGEST, "int is too small for this program");

static bool parse(const char *text, int *result)
{
    char *end = NULL;
    long number = strtol(text, &end, 10);

    if (end == text || *end != '\0' || number < -LARGEST || number > LARGEST) {
        return false;
    }
    *result = (int)number;
    return true;
}

static bool add(int *sum, int number)
{
    if ((number > 0 && *sum > INT_MAX - number)
        || (number < 0 && *sum < INT_MIN - number)) {
        return false;
    }
    *sum += number;
    return true;
}

int main(int argc, char *argv[])
{
    int sum = 0;

    for (int i = 1; i < argc; i++) {
        int number = 0;

        if (!parse(argv[i], &number)) {
            fprintf(stderr, "not a number: %s\n", argv[i]);
            return 2;
        }
        if (!add(&sum, number)) {
            fprintf(stderr, "too large\n");
            return 1;
        }
    }
    printf("sum %d of %d numbers\n", sum, argc - 1);
    return 0;
}
```

```output for=ex3.c
sum 10 of 3 numbers
```

```output for=ex3.c args="5 x 7" exit=2
not a number: x
```

```output for=ex3.c args="2000000" exit=2
not a number: 2000000
```

```output for=ex3.c args="" exit=0
sum 0 of 0 numbers
```

In the old program, the numbers were *read* inside of an `assert`. In the release build, they were all 0. The last of the three kinds, "the `int` is large enough", is now checked by the compiler. There is no real `assert` left in this program: everything that can go wrong comes from outside.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that looks through a log. It reads the log from the standard input, so one calls it with `./ex4 WARN < station.log`. A line has the form `LEVEL PLACE: text`, for example `WARN station.c:22: sensor did not answer`. The program gets a level as its argument, `ERROR`, `WARN`, `INFO` or `DEBUG`. It prints all lines that are at least as important, and then a summary. For `./ex4 WARN` and the input

```
INFO main.c:10: started
WARN station.c:22: sensor did not answer
DEBUG station.c:25: raw 2000
ERROR station.c:28: no answer
hello
```

it prints

```
WARN station.c:22: sensor did not answer
ERROR station.c:28: no answer
1 ERROR, 1 WARN, 1 INFO, 1 DEBUG, 1 other
```

- The summary counts *all* lines, also those that were not printed. Lines without a known level count as `other`, and are never printed.
- With a missing or unknown level, print `Usage: ex4 LEVEL` on `stderr`, and hand back 2.
- If there was at least one `ERROR`, hand back 1, and otherwise 0.

::: hint
A function `find_level(word)` hands back the index in a table of names, or -1. You can use it for the argument and for the lines.
:::

::: hint
`sscanf(line, "%9s", word)` reads the first word of a line.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" args="WARN" exit=1 input="INFO main.c:10: started\nWARN station.c:22: sensor did not answer\nDEBUG station.c:25: raw 2000\nERROR station.c:28: no answer\nhello\n"
#include <stdio.h>
#include <string.h>

enum level { LEVEL_ERROR, LEVEL_WARN, LEVEL_INFO, LEVEL_DEBUG, LEVELS };

static const char *const names[] = {"ERROR", "WARN", "INFO", "DEBUG"};

_Static_assert(sizeof names / sizeof names[0] == LEVELS, "a name is missing");

/* -1 if there is no such level. */
static int find_level(const char *word)
{
    for (int i = 0; i < LEVELS; i++) {
        if (strcmp(word, names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

int main(int argc, char *argv[])
{
    int limit = argc == 2 ? find_level(argv[1]) : -1;
    int counts[LEVELS] = {0};
    int other = 0;
    char line[500] = "";

    if (limit < 0) {
        fprintf(stderr, "Usage: ex4 LEVEL\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char word[10] = "";
        int level = sscanf(line, "%9s", word) == 1 ? find_level(word) : -1;

        if (level < 0) {
            other++;
            continue;
        }
        counts[level]++;
        if (level <= limit) {
            fputs(line, stdout);
        }
    }
    for (int i = 0; i < LEVELS; i++) {
        printf("%d %s, ", counts[i], names[i]);
    }
    printf("%d other\n", other);
    return counts[LEVEL_ERROR] > 0 ? 1 : 0;
}
```

```output for=ex4.c
INFO main.c:10: started
WARN station.c:22: sensor did not answer
WARN station.c:22: sensor did not answer
DEBUG station.c:25: raw 2000
ERROR station.c:28: no answer
ERROR station.c:28: no answer
hello
1 ERROR, 1 WARN, 1 INFO, 1 DEBUG, 1 other
```

```output for=ex4.c args="DEBUG" exit=0 input="INFO a.c:1: x\n"
INFO a.c:1: x
INFO a.c:1: x
0 ERROR, 0 WARN, 1 INFO, 0 DEBUG, 0 other
```

```output for=ex4.c args="LOUD" exit=2 input=""
Usage: ex4 LEVEL
```

This works because our log keeps to a simple rule: one event, one line, and the level at the beginning.
:::
:::

::: challenge 5 The flight recorder
Writing all `debug` messages into a file is too much. Without them, one does not know what happened before an error. The solution is a ring: the program keeps the last messages only in *memory*. When an error occurs, it prints them.

Write `ex5.c`. It reads messages from the standard input, one in each line. A line that begins with `ERROR` is an error. All others are only remembered. The ring has room for 4 messages, each with at most 59 characters. The rest of a longer line is cut off. At each error, the program prints the remembered messages, the oldest first, each with two spaces in front, and then the error itself. After that, the ring is empty. At the end of the input, it prints how many errors there were, and how many messages are still in the ring. For

```
read 1
read 2
read 3
read 4
read 5
ERROR sensor lost
read 6
ERROR again
read 7
```

it prints

```
  (1 older ones are lost)
  read 2
  read 3
  read 4
  read 5
ERROR sensor lost
  read 6
ERROR again
2 errors, 1 messages waiting
```

The line `  (N older ones are lost)` appears only if messages were overwritten since the last error.

::: hint
You have built such a ring several times, for example `history` in the thermostat: a counter of all stored ones, and `%`.
:::

::: hint
Lost are: all stored since the last error, minus the room of the ring, if that is more than 0.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="read 1\nread 2\nread 3\nread 4\nread 5\nERROR sensor lost\nread 6\nERROR again\nread 7\n"
#include <stdio.h>
#include <string.h>

enum { ROOM = 4, LENGTH = 60 };

struct recorder {
    char messages[ROOM][LENGTH];
    int stored;                 /* all since the last error */
};

static void remember(struct recorder *r, const char *text)
{
    snprintf(r->messages[r->stored % ROOM], LENGTH, "%.59s", text);
    r->stored++;
}

static void play_back(struct recorder *r)
{
    int kept = r->stored < ROOM ? r->stored : ROOM;
    int lost = r->stored - kept;

    if (lost > 0) {
        printf("  (%d older ones are lost)\n", lost);
    }
    for (int i = lost; i < r->stored; i++) {
        printf("  %s\n", r->messages[i % ROOM]);
    }
    r->stored = 0;
}

int main(void)
{
    static struct recorder recorder;
    char line[1000] = "";
    int errors = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "ERROR", 5) == 0) {
            play_back(&recorder);
            printf("%s\n", line);
            errors++;
        } else {
            remember(&recorder, line);
        }
    }
    printf("%d errors, %d messages waiting\n", errors,
           recorder.stored < ROOM ? recorder.stored : ROOM);
    return 0;
}
```

```output for=ex5.c
read 1
read 2
read 3
read 4
read 5
ERROR sensor lost
  (1 older ones are lost)
  read 2
  read 3
  read 4
  read 5
ERROR sensor lost
read 6
ERROR again
  read 6
ERROR again
read 7
2 errors, 1 messages waiting
```

```output for=ex5.c input="ERROR at once\n"
ERROR at once
ERROR at once
1 errors, 0 messages waiting
```

This is a very useful pattern for devices with little memory. In normal operation, it costs nothing but a few hundred bytes. And when it matters, the details are there.
:::
:::

## Quiz [Core]

```quiz
Q: `malloc` hands back `NULL`. Which check is right?
- [ ] `assert(p != NULL)` :: Memory can also run out in a correct program. And in the release build, the check would be missing.
- [x] `if (p == NULL)`, with a way out :: Yes. This is an event in the world, and not a mistake of the programmer.
- [ ] `_Static_assert(p != NULL, "...")` :: The compiler does not know what `malloc` will hand back.
why: Can it happen although the program is correct?

Q: What is `_Static_assert` good for?
- [x] For things that are already fixed when translating, such as sizes and tables :: Yes. A mistake there never gets into the program.
- [ ] For an `assert` that stays in the release build :: It is not in the running program at all.
- [ ] For checking arguments of functions :: They are only known when the program is running.
why: The earlier a mistake is found, the cheaper it is.

Q: Why are `log_warn` and its relatives macros, and not functions?
- [ ] Macros are faster :: This is not the reason.
- [ ] Functions cannot have a variable number of arguments :: They can: `log_write` is one.
- [x] So that `__FILE__` and `__LINE__` name the place of the call :: Yes. In a function, it would always be the same line of `log.c`.
why: The preprocessor puts both in where the macro is used.

Q: Your log contains each error five times, with five different places. What is wrong?
- [ ] The level is too high :: Each of the five is an error.
- [x] Each function logs it, and then passes it on :: Yes. Log it once, where it is handled.
- [ ] The program runs five times :: Then the places would be the same.
why: Whoever hands back an error need not log it.

Q: Which of these lines may stand in a log?
- [ ] `login of ada with password sun7flower` :: Never. Logs are read by many people, and kept for a long time.
- [x] `login of user 1042 refused: wrong password` :: Yes. It says what happened, and gives away no secret.
- [ ] `card 4970 1234 5678 9012 charged` :: This would be a treasure for every thief.
why: Write into a log only what you would also write on a postcard.
```

## Summary [Core]

::: summary
- `_Static_assert` if the compiler can know it. `assert` if only a mistake in the program can cause it. `if` for everything that the world can do.
- Assertions only look. The program must do the same without them.
- Each log message has a level, a place, and the values. One event, one line.
- Macros put in the place, and the build level removes what nobody needs.
- Log an error once, where it is handled.
- No secrets in the log, and no text from outside as a format.

| To do this | Write this |
|---|---|
| table and `enum` fit together | `_Static_assert(sizeof t / sizeof t[0] == COUNT, "...")` |
| condition with a text | `assert(n > 0 && "n comes from the menu")` |
| unreachable place | `assert(!"unknown mode")` |
| message with values | `log_warn("attempt %d of %d", i, TRIES)` |
| text from outside | `log_info("%s", text)` |
| remove details from the program | `-DLOG_BUILD_LEVEL=LOG_INFO` |
:::

Assertions wait until somebody calls the function with the wrong value. That can take months. It is better not to wait, but to let a program call each function, with all the values that one can think of, after every change. This is what tests are for.
