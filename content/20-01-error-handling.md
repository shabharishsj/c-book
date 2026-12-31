# Error handling

Some years ago, a company had 4,000 computers that worked on large calculations together. A program for this, *MapReduce*, handed out the work. One computer was the boss: it kept the list of who does what. The other computers ran helper programs, which asked the boss again and again whether there was something new.

One day, the program on the boss was restarted. This happens rarely, but it does happen. After the restart, its list was empty, so it did not know the old helpers any more. When they asked, it answered with an error. This was planned: a helper that receives this error should clean up and end, because its boss no longer knows it. The developers had thought of the error, and had written a few lines for it. These lines looked roughly like this (the original is in the language Java):

```c
/* TODO */
log("Error event: shutting down..");
```

`TODO` is a note of programmers for "this still has to be done". The program *said* that it was shutting down. But nobody had ever written the lines that do it. So the helpers wrote this sentence into their log, and went on running. They belonged to work that nobody managed any more, and which never came to an end. For the users, the calculations simply hung. The person in charge wrote in their report that they had to log in to every one of the 4,000 computers and try to stop the helpers there.

The error had been noticed. It had been reported, received and written down. Only one thing was missing: somebody who *did* something about it.

::: goals
- Decide for each error what should happen with it: four possible answers
- Give a whole program one common list of errors, and let the compiler warn if a result is ignored
- Build messages that tell the whole story: what was wanted, and why it failed
- Clean up in the right order, with several labels and `goto`
- Test the paths that normally never run
:::

You know the tools already, from [errno and reporting errors](09-15-errno-and-reporting-errors.md): return values, `errno`, `strerror`, and `assert` for mistakes of the programmer. That chapter was about *one* function. Now it is about a whole program with many of them.

## An error that nobody answers [Core]

Here is the same mistake in a small device. It waters a garden. At 20:00, it closes the valve. But today, there is sand in it:

```c file=todo.c broken
/* BROKEN - do not copy */
#include <stdbool.h>
#include <stdio.h>

static bool valve_is_open = true;

/* Returns false if the valve does not move. */
static bool valve_close(void)
{
    return false;                       /* today, there is sand in it */
}

int main(void)
{
    int litres = 0;

    if (!valve_close()) {
        printf("log: the valve does not close\n");      /* TODO */
    }
    printf("20:00 watering finished\n");

    for (int hour = 20; hour < 30; hour++) {            /* until 6:00 */
        if (valve_is_open) {
            litres += 600;
        }
    }
    printf("06:00 used during the night: %d litres\n", litres);
    return 0;
}
```

```output for=todo.c predict
log: the valve does not close
20:00 watering finished
06:00 used during the night: 6000 litres
```

Go through it line by line:

- `valve_close` does everything right. It notices the problem, and it returns `false`.
- `main` also looks at the result. The compiler has nothing to complain about, and neither has a colleague who only glances at it: "Good, the error is handled."
- But inside the `if`, there is only a message. After it, the program goes on as if the valve were closed. It even claims that the watering is finished.
- Ten hours with 600 litres each: 6,000 litres of water run into the garden.

A line in a log is not an answer to an error. It is only a note *about* it.

::: fun-fact Somebody has counted this, too
In 2014, Ding Yuan and colleagues from the University of Toronto examined 198 real failures of five well-known systems that run on many computers at once. They looked closely at the worst ones, in which all users or most of them were affected. The story from the beginning is one of these.

Such systems are built to survive errors. If a computer dies, another one takes over. So why did they fail? (All three numbers are shares of these worst cases.)

- In **92 percent**, there was an error at the beginning that was not dangerous by itself. The program had even noticed it. Only the *answer* to it was wrong.
- In **35 percent**, the mistake in this answer was trivial: it did nothing except write a line into the log, it shut down the whole system because of something small, or there was still a `TODO` in it.
- In **58 percent**, the mistake would have been found by a simple test that causes the error on purpose and looks at what the program does.

So the most dangerous lines in a program are often those that nearly never run.
:::

## Four answers [Core]

What can you do when a function reports an error? There are only four sensible answers:

| Answer | Meaning | Example |
|---|---|---|
| **repair** | deal with it here: try again, or take something else in its place | the valve is stuck: try it three times. No settings file: take fixed values |
| **pass on** | clean up, and report it to the caller, who knows more | `settings_read` cannot open the file, and does not know how bad this is |
| **stop** | bring everything into a safe state, then end or wait | the valve stays open: switch the pump off, and call for help |
| **ignore, on purpose** | it really does not matter, and a comment says why | the clean-up cannot delete a temporary file |

And "write it into the log and go on"? This is not a fifth answer. It is the last one, *ignore*, but without the reason. So whenever you see only a log line, ask: did somebody decide that this does not matter? Or did they just not think about it?

For the garden, the answer is a combination. First try to repair. If this does not help, stop:

```c file=valve.c flags="-Wconversion -Wshadow"
#include <stdbool.h>
#include <stdio.h>

#define TRIES 3

struct garden {
    int sand;               /* so many tries fail (only for this example) */
    bool valve_open;
    bool pump_on;
};

static bool valve_close(struct garden *g)
{
    if (g->sand > 0) {
        g->sand--;          /* each try moves a little sand away */
        return false;
    }
    g->valve_open = false;
    return true;
}

/* Afterwards, no water flows, whatever happens. */
static void stop_water(struct garden *g)
{
    for (int i = 1; i <= TRIES; i++) {
        if (valve_close(g)) {
            printf("  closed at try %d\n", i);
            return;
        }
    }
    g->pump_on = false;
    printf("  valve stuck: pump off, red light on\n");
}

int main(void)
{
    const int sand[] = {0, 2, 9};

    for (int i = 0; i < 3; i++) {
        struct garden g = {.sand = sand[i], .valve_open = true, .pump_on = true};

        printf("sand %d\n", sand[i]);
        stop_water(&g);
        printf("  water flows: %s\n", g.valve_open && g.pump_on ? "yes" : "no");
    }
    return 0;
}
```

```output for=valve.c
sand 0
  closed at try 1
  water flows: no
sand 2
  closed at try 3
  water flows: no
sand 9
  valve stuck: pump off, red light on
  water flows: no
```

Look at the comment above `stop_water`: "Afterwards, no water flows, whatever happens." The function does not promise to close the valve. It promises what the garden *needs*, and it has two ways to get there. That is why it returns nothing: the promise has been kept in all three cases. (In a real device, the red light would also have to prevent that the pump is switched on again the next day, until somebody has cleaned the valve.)

Before you try again, think of three things:

1. **The cause can go away by itself.** Sand can move, and a network can come back. But a file that does not exist will not exist at the third try either.
2. **There is a limit.** Otherwise the program hangs in this loop for ever.
3. **There is a pause between the tries**, if time is what helps. A network needs a moment to come back. The valve above needs none, because each try itself moves the sand. (Exercise 5 is about pauses.)

And how do you find the right answer? Ask these questions, one after the other:

```flow alt="An error is reported. Does it really not matter? Then ignore it and write down why. Can this function repair it? Then do so. Does a caller know more? Then clean up and pass it on. Otherwise go to a safe state and stop."
Does it really not matter? -yes-> Ignore it, and write down why [good]
Does it really not matter? -no-> Can this function repair it?
Can this function repair it? -yes-> Repair it: again, or something else [good]
Can this function repair it? -no-> Does a caller know more?
Does a caller know more? -yes-> Clean up and pass it on [good]
Does a caller know more? -no-> Safe state, then stop [good]
```

::: mental-model A registered letter
An error is like a registered letter. The postman may not just put it down somewhere. Somebody has to sign for it.

If you are not the right person, you hand it on, to somebody who knows more. This may happen several times. But in the end, there is *one* signature. If the letter lies in the hallway and everybody says "I saw it", something has gone wrong.

**Where this breaks down:** a letter stays the same on its way. A good error message gets longer: each station adds what it was trying to do. You will see this below.
:::

```quiz
Q: A function reads the temperature every second. Once, the sensor does not answer. What is a good answer?
- [ ] Write "sensor error" into the log, and use the value 0 :: A log line is no answer, and 0 degrees would switch the heating on.
- [ ] End the program at once :: One missing value out of thousands is not a reason for this.
- [x] Use the last good value, count the failures, and go to a safe state after a few in a row :: Yes: first repair, with a limit. Then stop.
why: "Repair" needs a limit. Without one, the device would work with an old value for ever.
```

## One list for the whole program [Core]

In a program with twenty files, `-1` can mean twenty different things. So many projects have *one* enum with all errors, in a header of its own:

```c file=status.h
#ifndef STATUS_H
#define STATUS_H

/* The compiler warns if the result of such a function is ignored. */
#define MUST_USE __attribute__((warn_unused_result))

enum status {
    STATUS_OK = 0,
    STATUS_NO_MEMORY,
    STATUS_NO_FILE,
    STATUS_BAD_FORMAT,      /* the text cannot be understood */
    STATUS_BAD_VALUE,       /* understood, but not allowed */
    STATUS_HARDWARE
};

/* A short text for people. Never NULL. */
const char *status_text(enum status status);

#endif
```

```c file=status.c part
#include "status.h"

const char *status_text(enum status status)
{
    switch (status) {
    case STATUS_OK:         return "ok";
    case STATUS_NO_MEMORY:  return "not enough memory";
    case STATUS_NO_FILE:    return "cannot open the file";
    case STATUS_BAD_FORMAT: return "wrong format";
    case STATUS_BAD_VALUE:  return "value not allowed";
    case STATUS_HARDWARE:   return "the hardware does not answer";
    }
    return "unknown error";
}
```

There are four decisions in it:

- **`STATUS_OK` is 0.** There is one kind of success, but many kinds of failure. So `if (status != STATUS_OK)` means "something went wrong".
- **The names say what the caller has to know**, and not in which line it happened. Two errors that every caller treats in the same way can share a name.
- **The `switch` has no `default`.** If somebody adds one more error and forgets its text, `-Wall` warns: "enumeration value ... not handled in switch". With a `default`, the compiler would be silent.
- **`MUST_USE`** is a name for an attribute of GCC. It is the older form of `[[nodiscard]]` from [C23 attributes](13-20-c23-attributes-and-preprocessor.md), and works in C17, too.

This is what `MUST_USE` does:

```c file=ignored.c with="status.c" broken
/* BROKEN - do not copy */
#include <stdio.h>

#include "status.h"

MUST_USE static enum status valve_close(void)
{
    return STATUS_HARDWARE;
}

int main(void)
{
    valve_close();
    printf("watering finished\n");
    return 0;
}
```

```output for=ignored.c
watering finished
```

```output for=ignored.c tool=compiler
ignored.c: In function ‘main’:
ignored.c:13:5: warning: ignoring return value of ‘valve_close’ declared with attribute ‘warn_unused_result’ [-Wunused-result]
   13 |     valve_close();
      |     ^~~~~~~~~~~~~
```

Without `MUST_USE`, there would be no warning at all: ignoring a result is allowed in C. Put it in front of every function whose status somebody *must* look at. (For the functions of the standard library, you cannot rely on such a warning. Only a few of them are marked like this. `printf`, for example, is not: otherwise there would be a warning at nearly every `printf` in the world.)

If you really want to ignore such a result, GCC does not even accept `(void)valve_close();`. You have to store it: `enum status ignored = valve_close();`, then `(void)ignored;`, and a comment with the reason. This is a nuisance, and it is meant to be one.

::: bug-story The phone that kept all rights
In 2010, many people wanted full control over their own Android phones. Normally, a phone does not give this to its owner. Sebastian Krahmer found a way, and it led through one missing `if`.

On the phone runs a helper program, *adb*. It talks to a PC over the cable. It worked like this:

1. When adb starts, it has all rights, like the administrator of a computer. It needs them for a moment.
2. Then it gives them up with the call `setuid`, and from then on it is a normal user. `setuid` returns 0 if this worked, and -1 if not. Adb did not look at this value. What could go wrong when you *give up* something?
3. There is one more fact: Linux allows each user only a certain number of running programs. Krahmer's program was started on the phone through adb, so it ran as the same normal user as adb. It started copies of itself until this number was reached.
4. Then it ended adb. It was allowed to, because both belonged to the same user. The phone noticed that adb was missing, and started it again, first with all rights, as always. Adb wanted to become the normal user. But this user already had as many programs as allowed. So `setuid` failed, and returned -1.
5. Nobody looked. Adb kept all its rights. And whoever was at the PC could now do everything on the phone through adb.

The correction was to check the result, and to stop if it is not 0. Today, `setuid` is one of the functions for which GCC warns on Linux if you ignore the result.
:::

### At the border, translate

Not everything comes from your own functions. The library reports `NULL` and `errno`, and a driver of the manufacturer has numbers of its own. **Translate them at the place where they enter your program**, and only there. A function `settings_read` that opens a file returns `STATUS_NO_FILE`. Its callers should not need to know that `fopen` is behind it. If you read the settings from a flash chip one day, you change only `settings_read`, and not its callers.

::: in-firmware Numbers that leave the device
In many devices, the error number is sent to a server, or it is on the display: "E05". Then somebody has a manual in which 5 is explained. So the numbers must never change: write them down (`STATUS_BAD_FORMAT = 3`), add new ones only at the end, and never use an old number again, even if its error does not exist any more. Otherwise, a technician looks up "E05" and repairs the wrong thing.
:::

## A message that tells the whole story [Core]

A number is good for a program. For a person, it is too little. The garden does not start, and on the screen, there is "value not allowed". Which value? In which file? And what did the program want to do with it?

No single function knows all of this:

- The function that checks a line knows the value, but not the name of the file.
- The function that reads the file knows its name, but not what it is needed for.
- `main` knows that the garden should start, but nothing about line 2.

So each one adds what it knows, while the error travels upwards. For this, we take a small structure, with the status for the program and a text for people:

```c file=error.h
#ifndef ERROR_H
#define ERROR_H

#include "status.h"

struct error {
    enum status status;
    char text[160];
};

/* The error happens here: store the status and a new text. */
__attribute__((format(printf, 3, 4)))
enum status error_set(struct error *e, enum status status, const char *format, ...);

/* On the way up: put a text and ": " in front of the old one. */
__attribute__((format(printf, 2, 3)))
enum status error_add(struct error *e, const char *format, ...);

#endif
```

```c file=error.c part flags="-Wconversion -Wshadow"
#include "error.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

enum status error_set(struct error *e, enum status status, const char *format, ...)
{
    va_list args;

    e->status = status;
    va_start(args, format);
    vsnprintf(e->text, sizeof e->text, format, args);
    va_end(args);
    return status;
}

enum status error_add(struct error *e, const char *format, ...)
{
    char old[sizeof e->text];
    va_list args;

    memcpy(old, e->text, sizeof old);
    va_start(args, format);
    vsnprintf(e->text, sizeof e->text, format, args);
    va_end(args);

    size_t used = strlen(e->text);
    size_t space = sizeof e->text - used;       /* at least 1, for the '\0' */

    if ((size_t)snprintf(e->text + used, space, ": %s", old) >= space) {
        /* too long: the end is cut off. The beginning is still useful. */
    }
    return e->status;
}
```

The functions with `...` and `va_list` are built as in [Variadic functions](10-10-variadic-functions.md). The attribute `format` lets GCC check the arguments as it does for `printf`. Two things are worth noticing:

- **No `malloc`.** The text has a fixed place inside of the structure. A function that reports "not enough memory" should not need memory for it.
- **Both functions return the status.** So reporting and returning fit into one line, as you will see now. This is only a convenience, so they have no `MUST_USE`: whoever does not need the result may leave it.

At the end of `error_add`, there is an `if` with nothing but a comment inside. `snprintf` returns how many characters the whole text *would* need. If this is not less than the space, the text did not fit, and its end was cut off. This is the fourth answer from above, ignore on purpose: we know about the case, it does no harm, and the comment says why.

Two small settings files belong to the example. In the second one, there is a mistake:

```text file=good.txt
minutes 15
start 6
```

```text file=bad.txt
minutes 15
start 26
```

```c file=settings.c with="error.c status.c" args="bad.txt" exit=1 flags="-Wconversion -Wshadow"
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "error.h"

struct settings {
    int minutes;            /* 1 to 120 */
    int start;              /* hour, 0 to 23 */
};

/* Understands one line such as "start 6". */
MUST_USE static enum status read_line(const char *line, struct settings *s,
                                      struct error *e)
{
    char name[16];
    int value = 0;

    if (sscanf(line, "%15s %9d", name, &value) != 2) {
        return error_set(e, STATUS_BAD_FORMAT, "expected a name and a number");
    }
    if (strcmp(name, "minutes") == 0) {
        if (value < 1 || value > 120) {
            return error_set(e, STATUS_BAD_VALUE, "minutes must not be %d", value);
        }
        s->minutes = value;
    } else if (strcmp(name, "start") == 0) {
        if (value < 0 || value > 23) {
            return error_set(e, STATUS_BAD_VALUE, "start must not be %d", value);
        }
        s->start = value;
    } else {
        return error_set(e, STATUS_BAD_FORMAT, "unknown name \"%s\"", name);
    }
    return STATUS_OK;
}

/* After an error, *s is unchanged. */
MUST_USE static enum status settings_read(const char *file_name, struct settings *s,
                                          struct error *e)
{
    struct settings new = *s;           /* first work on a copy */
    enum status status = STATUS_OK;
    char line[80];
    FILE *file = fopen(file_name, "r");

    if (file == NULL) {
        return error_set(e, STATUS_NO_FILE, "settings \"%s\": %s", file_name,
                         strerror(errno));
    }
    for (int n = 1; status == STATUS_OK && fgets(line, sizeof line, file) != NULL; n++) {
        status = read_line(line, &new, e);
        if (status != STATUS_OK) {
            error_add(e, "settings \"%s\", line %d", file_name, n);
        }
    }
    if (status == STATUS_OK && ferror(file)) {      /* the end, or an error? */
        status = error_set(e, STATUS_NO_FILE, "settings \"%s\": cannot read", file_name);
    }
    fclose(file);                       /* only read, so its result does not matter */
    if (status == STATUS_OK) {
        *s = new;
    }
    return status;
}

int main(int argc, char *argv[])
{
    struct settings s = {.minutes = 10, .start = 20};
    struct error e = {0};

    if (settings_read(argc > 1 ? argv[1] : "good.txt", &s, &e) != STATUS_OK) {
        error_add(&e, "cannot start the garden");
        fprintf(stderr, "%s\n", e.text);
        return 1;
    }
    printf("watering at %d:00 for %d minutes\n", s.start, s.minutes);
    return 0;
}
```

```output for=settings.c args="good.txt" exit=0
watering at 6:00 for 15 minutes
```

```output for=settings.c args="bad.txt"
cannot start the garden: settings "bad.txt", line 2: start must not be 26
```

```output for=settings.c args="no.txt"
cannot start the garden: settings "no.txt": No such file or directory
```

(`%9d` reads at most nine digits, so the number always fits into an `int`.) Read the second message from right to left. This is the way that the error took:

| Part of the text | Added by | It knows |
|---|---|---|
| `start must not be 26` | `read_line` | the value |
| `settings "bad.txt", line 2` | `settings_read` | the file and the line |
| `cannot start the garden` | `main` | what it was all for |

From left to right, a person reads first what does not work, and then more and more exactly why. The last part tells them what to correct.

And look at who does what. `read_line` prints nothing. `settings_read` prints nothing either, but it closes the file, whatever happened. Only `main` prints, once, and signs for the letter.

Two details in `settings_read` belong to careful error handling. `fgets` returns `NULL` at the end of the file, but also if reading fails. Only `ferror` can tell the two apart. And the function works on a copy, `new`. In `bad.txt`, line 1 is fine and line 2 is not. Without the copy, the caller would get settings that are half new and half old.

For a small program, this structure is too much. There, the enum is enough. And in firmware without a screen, you often leave out the text and store only numbers: the status, a number for the module, and `__LINE__`. The idea stays the same: whoever knows something adds it.

## Cleaning up in the right order [Core]

When the garden starts, it needs three things: memory for its history, a log file, and the pump. If the pump fails, the file must be closed and the memory freed. If the file fails, only the memory. You know one form for this from [Ownership and memory bugs](07-04-ownership-and-memory-bugs.md): one label `cleanup`, and everything starts as `NULL`. It works because `free(NULL)` does nothing.

But not everything has such an empty value. `fclose(NULL)` is undefined. And the driver of a pump may not accept "off" before it has been started. For such cases, there is a second form: **several labels, in the opposite order of the steps.** In this first program, `take` and `give_back` do not really take anything. They only print, so that you can see the order (`+` for taken, `-` for given back):

```c file=start.c flags="-Wconversion -Wshadow"
#include <stdbool.h>
#include <stdio.h>

static int calls;
static int fail_at;         /* this call fails. 0: none */

static bool take(const char *name)
{
    calls++;
    if (calls == fail_at) {
        printf("  %s: FAILED\n", name);
        return false;
    }
    printf("  + %s\n", name);
    return true;
}

static void give_back(const char *name)
{
    printf("  - %s\n", name);
}

static bool garden_start(void)
{
    if (!take("memory")) {
        return false;                   /* nothing to clean up yet */
    }
    if (!take("log file")) {
        goto free_memory;
    }
    if (!take("pump")) {
        goto close_log;
    }
    return true;                        /* everything is kept */

close_log:
    give_back("log file");
free_memory:
    give_back("memory");
    return false;
}

int main(void)
{
    for (fail_at = 1; fail_at <= 4; fail_at++) {
        calls = 0;
        printf("call %d fails:\n", fail_at);
        printf("  result: %s\n", garden_start() ? "started" : "not started");
    }
    return 0;
}
```

```output for=start.c predict
call 1 fails:
  memory: FAILED
  result: not started
call 2 fails:
  + memory
  log file: FAILED
  - memory
  result: not started
call 3 fails:
  + memory
  + log file
  pump: FAILED
  - log file
  - memory
  result: not started
call 4 fails:
  + memory
  + log file
  + pump
  result: started
```

(There are only three calls. So "call 4 fails" means that none does.)

A label does not stop anything. The program walks past it, as past the `case` of a `switch` without `break`. This is what makes the form work: whoever jumps in at `close_log` closes the log *and then* walks on to `free_memory`. Whoever jumps in at `free_memory` has skipped the log.

```flow alt="Three steps downwards: memory, log file, pump. If the memory fails, return false. If the log fails, free the memory, then return false. If the pump fails, close the log, free the memory, return false."
Memory? -no-> return false [bad]
Memory? -yes-> Log file?
Log file? -no-> Free memory
Log file? -yes-> Pump?
Pump? -no-> Close log -> Free memory -> return false [bad]
Pump? -yes-> return true [good]
```

Think of a staircase. On the way down, you take one thing on each step. If something goes wrong, you turn round and walk up again, past exactly the steps that you have already taken.

Three rules keep it readable:

1. **Name a label after what it does**: `close_log`, not `error2`. Then you see at each `goto` whether it is the right one: the log was the last thing that worked, so go to `close_log`. The Linux kernel asks for this in its style guide.
2. **Only jump forwards**, and only to clean up.
3. **Put the `return` for the success in front of the first label.** If you forget it, the program walks into the clean-up after a success, and gives everything back.

When should you choose which form?

| | One label | Several labels |
|---|---|---|
| Needs | an "empty" value for each thing (`NULL`, -1, `false`) | nothing |
| Clean-up | asks each time: `if (log != NULL)` | walks through, without questions |
| New step in the middle | change one place | think about the order |
| Good for | memory, and things needed only inside of the function | starting something that stays, such as drivers |

If a function needs more than four or five labels, it is probably doing too much. Divide it.

## Make every step fail [Core]

In a finished device, when does a line such as `goto close_log;` run? In a normal test, never: the pump works. So a mistake there is found by the customer. The numbers from Toronto say the same.

You have already seen a cure in `start.c`: a counter lets call number 1 fail, then number 2, and so on. In [Growing memory safely](07-03-growing-memory-safely.md), you did this for `realloc`. It works for everything that can fail. All it needs is that the garden calls the outside world through a few functions of its own:

```c file=parts.h
#ifndef PARTS_H
#define PARTS_H

#include <stdbool.h>
#include <stdio.h>

/* What the garden needs from outside. */
int *part_memory(size_t count);             /* NULL if it fails */
void part_free(int *memory);
FILE *part_log_open(void);                  /* NULL if it fails */
void part_log_close(FILE *log);
bool part_pump_on(void);
void part_pump_off(void);

/* Only for tests: */
extern int part_fail_at;                    /* this call fails. 0: none */
extern int part_calls;                      /* so many calls until now */
extern int part_open;                       /* taken, and not given back */

#endif
```

```c file=parts.c part flags="-Wconversion -Wshadow"
#include "parts.h"

#include <stdlib.h>

int part_fail_at;
int part_calls;
int part_open;

/* Counts the call. Returns true if it should fail. */
static bool fails_now(void)
{
    part_calls++;
    return part_calls == part_fail_at;
}

int *part_memory(size_t count)
{
    int *memory = fails_now() ? NULL : calloc(count, sizeof *memory);

    part_open += memory != NULL;
    return memory;
}

void part_free(int *memory)
{
    part_open -= memory != NULL;
    free(memory);
}

FILE *part_log_open(void)
{
    FILE *log = fails_now() ? NULL : tmpfile();

    part_open += log != NULL;
    return log;
}

void part_log_close(FILE *log)
{
    part_open--;
    fclose(log);
}

bool part_pump_on(void)
{
    if (fails_now()) {
        return false;
    }
    part_open++;
    return true;
}

void part_pump_off(void)
{
    part_open--;
}
```

(`tmpfile` opens a file without a name that disappears by itself. `part_open += log != NULL;` adds 1 if there is a file, and otherwise 0.)

`part_open` counts everything that is taken and not yet given back. Now the real garden. Its history has room for 24 numbers: how many litres were used in each hour of the day.

```c file=garden.h
#ifndef GARDEN_H
#define GARDEN_H

#include <stdio.h>

#include "status.h"

struct garden {
    int *history;
    FILE *log;
};

/* All or nothing: after an error, *g is empty and nothing is left open. */
MUST_USE enum status garden_start(struct garden *g);
void garden_stop(struct garden *g);

#endif
```

```c file=garden.c part flags="-Wconversion -Wshadow"
#include "garden.h"

#include "parts.h"

enum status garden_start(struct garden *g)
{
    enum status status = STATUS_OK;
    int *history = NULL;
    FILE *log = NULL;

    *g = (struct garden){0};

    history = part_memory(24);
    if (history == NULL) {
        return STATUS_NO_MEMORY;
    }
    log = part_log_open();
    if (log == NULL) {
        status = STATUS_NO_FILE;
        goto free_memory;
    }
    if (!part_pump_on()) {
        status = STATUS_HARDWARE;
        goto close_log;
    }

    g->history = history;               /* only now, everything is certain */
    g->log = log;
    return STATUS_OK;

close_log:
    part_log_close(log);
free_memory:
    part_free(history);
    return status;
}

void garden_stop(struct garden *g)
{
    part_pump_off();                    /* the last one first */
    part_log_close(g->log);
    part_free(g->history);
    *g = (struct garden){0};
}
```

Notice the two lines before `return STATUS_OK;`. The function collects everything in its own variables. Only when nothing can fail any more does it write into `*g`. So the caller never sees a half-finished garden.

And here is the test that lets every step fail:

```c file=test_garden.c with="garden.c parts.c status.c" flags="-Wconversion -Wshadow"
#include <stdio.h>

#include "garden.h"
#include "parts.h"

int main(void)
{
    enum status status = STATUS_HARDWARE;
    int mistakes = 0;

    for (int n = 1; status != STATUS_OK; n++) {
        struct garden g;

        part_calls = 0;
        part_open = 0;
        part_fail_at = n;
        status = garden_start(&g);
        printf("call %d fails: %s", n, status_text(status));

        if (status == STATUS_OK) {
            garden_stop(&g);
        } else if (g.history != NULL || g.log != NULL) {
            printf(", but the garden is not empty");
            mistakes++;
        }
        if (part_open != 0) {
            printf(", STILL OPEN: %d", part_open);
            mistakes++;
        }
        printf("\n");
    }
    printf("%d mistakes\n", mistakes);
    return mistakes == 0 ? 0 : 1;
}
```

```output for=test_garden.c
call 1 fails: not enough memory
call 2 fails: cannot open the file
call 3 fails: the hardware does not answer
call 4 fails: ok
0 mistakes
```

The loop does not need to know how many steps there are. It goes on until a run succeeds, because then `n` is larger than the number of calls. If somebody adds a fourth step next year, it is tested without a change.

Does the test really find something? Let us build in the most frequent mistake. In the copy `garden-bad.c`, a failure of the pump leads to the wrong label, `free_memory` in place of `close_log`:

```console match="STILL OPEN: 1[\s\S]*1 mistakes"
$ sed 's/goto close_log;/goto free_memory;/; /^close_log:/d' garden.c > garden-bad.c
$ gcc -std=c17 -Wall -Wextra -Wpedantic test_garden.c garden-bad.c parts.c status.c -o test_bad
$ ./test_bad
call 1 fails: not enough memory
call 2 fails: cannot open the file
call 3 fails: the hardware does not answer, STILL OPEN: 1
call 4 fails: ok
1 mistakes
```

(The first command of `sed` changes the `goto`, and the second one removes the label that nobody uses any more. The line with `part_log_close` is still there. But now it stands directly behind a `return`, and is never reached.) GCC gives no warning. A normal test would only see "call 4", in which nothing fails, and be content. But for call 3, one thing is still open. The memory was given back, so it must be the log file.

::: tip Which errors should be tested?
All that the function can report. A good measure is the coverage from [Coverage and fuzzing](12-06-coverage-and-fuzzing.md): look for lines with `goto` and `return` that were never run. These are the paths that nobody has ever tried.
:::

## Mistakes everyone makes [Core]

::: mistake The error that says "ok"
```c file=forgotten.c with="status.c" broken
/* BROKEN - do not copy */
#include <stdio.h>
#include <stdlib.h>

#include "status.h"

static enum status count_words(const char *name, int *words)
{
    enum status status = STATUS_OK;
    char word[40];
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        goto done;
    }
    while (fscanf(file, "%39s", word) == 1) {
        (*words)++;
    }
    fclose(file);
done:
    return status;
}

int main(void)
{
    int words = 0;
    enum status status = count_words("no-such-file.txt", &words);

    printf("%s: %d words\n", status_text(status), words);
    return 0;
}
```

```output for=forgotten.c
ok: 0 words
```

**What you see:** "ok", and 0 words. The file does not exist at all.

**Why:** `status` starts with `STATUS_OK`. In front of the `goto`, somebody forgot to change it. The function notices the error, cleans up correctly, and then reports a success. No tool warns, because every line is correct by itself.

**Fixed:** begin with the bad news.

```c
    enum status status = STATUS_NO_FILE;
    ...
    status = STATUS_OK;         /* the last line in front of done: */
```

**How to avoid it:** a success must be *earned*. Set the status to OK only at the end of the good path. Then a forgotten line leads to a false alarm, and you notice it at once. The other way round, nobody notices anything.
:::

::: mistake The success comes too early
```c file=early.c broken
/* BROKEN - do not copy */
#include <stdio.h>

int main(void)
{
    FILE *file = fopen("/dev/full", "w");       /* a disk that is always full */

    if (file == NULL) {
        return 1;
    }
    if (fprintf(file, "minutes 15\n") < 0) {
        printf("cannot write\n");
        return 1;
    }
    printf("settings saved\n");
    fclose(file);
    return 0;
}
```

```output for=early.c
settings saved
```

**What you see:** "settings saved". Nothing was saved. `/dev/full` is a special file of Linux that behaves like a full disk.

**Why:** `fprintf` only puts the text into the [buffer](09-17-buffering.md). There, everything is still fine. The text goes to the disk in `fclose`, and it is `fclose` that reports the error. But nobody looks at its result, and the message has already been printed.

**Fixed:**

```c
    if (fclose(file) != 0) {
        printf("cannot write\n");
        return 1;
    }
    printf("settings saved\n");
```

**How to avoid it:** when you *write* a file, `fclose` is part of the work, and not of the clean-up. Report a success only after the last step that can fail. When you only *read*, its result does not matter.
:::

Some shorter ones:

- **`goto` over a declaration.** If you jump over `int count = 3;` and use `count` behind the label, it has no defined value. Declare what the clean-up needs above the first `goto`, as in `garden_start`.
- **Handling everything in the same way.** `if (status != STATUS_OK) exit(1);` in the middle of a library takes the decision away from the caller. Perhaps they could have repaired it.
- **One error hides the other.** If something fails during the clean-up, report the *first* error. It is the cause. The second one is mostly only a result of it.
- **`assert` for errors of the world.** If the program is built with `NDEBUG`, the check is gone. If it is built without `NDEBUG`, a missing file ends the whole program.

::: wondering
**Is `goto` not forbidden?** For loops and decisions, yes, there are better forms. For cleaning up, it is the usual way in C: one jump forwards, to a label with a clear name. Some coding rules forbid it all the same. Then divide the work into two functions. The outer one opens the file, calls the inner one, and closes the file. The inner one may return anywhere, because it does not have to close anything.

**Does all this checking not make the program slow?** One comparison costs about as much as an addition, so nearly nothing. What it costs is lines. In careful C programs, a large part of the code deals with errors. This is not a waste, it is the part that makes the program reliable.

**What if the error happens while I report an error?** Keep this path as simple as possible: no `malloc`, no new files, a fixed buffer. That is why `struct error` has its text inside.
:::

## Collecting errors until the end [Deeper]

Some functions make twenty calls of the same kind one after the other, for example to write a report. With an `if` after each call, the code becomes four times as long, and one can hardly see what the report contains. Here a **sticky error** helps: the object remembers its first error. After that, all further calls do nothing. You ask only once, at the end.

```c file=sticky.c args="/dev/full" exit=1 flags="-Wconversion -Wshadow"
#include <stdbool.h>
#include <stdio.h>

struct writer {
    FILE *file;
    bool failed;            /* once true, it stays true */
    int lines;
};

static void writer_open(struct writer *w, const char *name)
{
    *w = (struct writer){.file = fopen(name, "w")};
    w->failed = w->file == NULL;
}

static void writer_line(struct writer *w, const char *name, int value)
{
    if (w->failed) {
        return;
    }
    if (fprintf(w->file, "%s %d\n", name, value) < 0) {
        w->failed = true;
        return;
    }
    w->lines++;
}

/* The only place where one has to ask. */
static bool writer_close(struct writer *w)
{
    if (w->file != NULL && fclose(w->file) != 0) {
        w->failed = true;
    }
    w->file = NULL;
    return !w->failed;
}

int main(int argc, char *argv[])
{
    struct writer w;

    writer_open(&w, argc > 1 ? argv[1] : "report.txt");
    writer_line(&w, "minutes", 15);
    writer_line(&w, "start", 6);
    writer_line(&w, "litres", 150);
    if (!writer_close(&w)) {
        fprintf(stderr, "not saved\n");
        return 1;
    }
    printf("saved, %d lines\n", w.lines);
    return 0;
}
```

```output for=sticky.c args="report.txt" exit=0
saved, 3 lines
```

```output for=sticky.c args="/dev/full"
not saved
```

```output for=sticky.c args="/no/such/folder/report.txt"
not saved
```

In `main`, the report can be read like a list. The library does the same: each `FILE` remembers an error, and `ferror(file)` asks for it. This works only if it does no harm to leave out the rest. For "open the valve, wait, close the valve", it would be wrong: if the waiting failed, the valve would never be closed.

## Clean-up without goto [Expert]

GCC and Clang have an attribute that calls a function when a variable goes out of scope, whichever way that happens:

```c file=auto.c args="1"
#include <stdio.h>

static void close_file(FILE **file)
{
    if (*file != NULL) {
        fclose(*file);
        printf("closed\n");
    }
}

#define AUTO_CLOSE __attribute__((cleanup(close_file)))

static int work(int stop_early)
{
    AUTO_CLOSE FILE *file = tmpfile();

    if (file == NULL) {
        return -1;
    }
    if (stop_early) {
        return 1;               /* closed here, too */
    }
    printf("working\n");
    return 0;
}

int main(int argc, char *argv[])
{
    (void)argv;
    printf("result %d\n", work(0));
    printf("result %d\n", work(argc > 1));
    return 0;
}
```

```output for=auto.c
working
closed
result 0
closed
result 1
```

The function gets the *address* of the variable, so a `FILE **`. If there are several such variables, the last one is cleaned up first, as with the labels. The Linux kernel has used this since 2023 in new code. Three things to know:

- It is an extension. The compiler of Microsoft does not have it. For the standard language, a keyword `defer` with the same purpose is being prepared, but it is not part of C23.
- Sometimes a function should keep the file open if it succeeds, and hand it to its caller. Then it copies the pointer (`FILE *result = file;`), sets `file = NULL;` and returns `result`. `close_file` finds `NULL`, and closes nothing.
- After `exit` or `longjmp`, nothing is called.

In C++, this is part of the language: each type can say what should happen at the end of its scope.

## Exercises [Core]

Save your answers in `my-work/20-01/`, and check them from there with
`python3 ../../tools/try.py 20-01 1`.

::: exercise 1 Predict, then add a step
A greenhouse switches on three things. The heating does not work. What does this program print?

```c file=ex1-start.c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static const char *broken = "heating";

static bool on(const char *name)
{
    if (strcmp(name, broken) == 0) {
        printf("%s: broken\n", name);
        return false;
    }
    printf("%s on\n", name);
    return true;
}

static void off(const char *name)
{
    printf("%s off\n", name);
}

static bool greenhouse_start(void)
{
    if (!on("water")) {
        return false;
    }
    if (!on("lamp")) {
        goto water_off;
    }
    if (!on("heating")) {
        goto lamp_off;
    }
    return true;

lamp_off:
    off("lamp");
water_off:
    off("water");
    return false;
}

int main(void)
{
    printf("%s\n", greenhouse_start() ? "started" : "not started");
    return 0;
}
```

```output for=ex1-start.c predict
water on
lamp on
heating: broken
lamp off
water off
not started
```

Save it as `ex1.c`. Between the lamp and the heating, a `fan` should now be switched on, in the same way. The heating is still broken. Everything that was on must be switched off again, the last one first:

```
water on
lamp on
fan on
heating: broken
fan off
lamp off
water off
not started
```

::: hint
A new step needs a new label. Where must it stand, so that the program walks through all three?
:::

::: hint
Two `goto`s are affected: the new one of the fan, and the one of the heating. Ask for each of them: what was the last thing that worked?
:::

::: solution
```c file=ex1.c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static const char *broken = "heating";

static bool on(const char *name)
{
    if (strcmp(name, broken) == 0) {
        printf("%s: broken\n", name);
        return false;
    }
    printf("%s on\n", name);
    return true;
}

static void off(const char *name)
{
    printf("%s off\n", name);
}

static bool greenhouse_start(void)
{
    if (!on("water")) {
        return false;
    }
    if (!on("lamp")) {
        goto water_off;
    }
    if (!on("fan")) {
        goto lamp_off;
    }
    if (!on("heating")) {
        goto fan_off;
    }
    return true;

fan_off:
    off("fan");
lamp_off:
    off("lamp");
water_off:
    off("water");
    return false;
}

int main(void)
{
    printf("%s\n", greenhouse_start() ? "started" : "not started");
    return 0;
}
```

```output for=ex1.c
water on
lamp on
fan on
heating: broken
fan off
lamp off
water off
not started
```

If the fan fails, the lamp was the last thing that worked. So its `goto` leads to `lamp_off`, and the heating now needs `fan_off`. Try it: set `broken` to `"fan"`.
:::
:::

::: exercise 2 Complete the clean-up
`name_split` divides "Ada Lovelace" into two new strings. It needs memory twice, and each time it can fail. Complete it, so that nothing is left over after an error. In the test, `get` takes the place of `malloc`: it can fail on purpose, and it counts. `give` takes the place of `free`. Save the program as `ex2.c`. It should print `All tests passed.`

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum status { STATUS_OK, STATUS_NO_MEMORY, STATUS_BAD_FORMAT };

static int calls;
static int fail_at;         /* this call of get fails. 0: none */
static int open_blocks;     /* taken with get, not yet given back */

static char *get(size_t size)
{
    calls++;

    char *memory = calls == fail_at ? NULL : malloc(size);

    open_blocks += memory != NULL;
    return memory;
}

static void give(char *memory)
{
    open_blocks -= memory != NULL;
    free(memory);
}

/* "Ada Lovelace" becomes "Ada" and "Lovelace". The caller gives both back.
   STATUS_BAD_FORMAT if there is no space in the text.
   *first and *last are changed only for STATUS_OK. */
static enum status name_split(const char *text, char **first, char **last)
{
    const char *space = strchr(text, ' ');
    size_t length = (size_t)(space - text);
    char *a = get(length + 1);
    char *b = get(strlen(space + 1) + 1);

    memcpy(a, text, length);
    a[length] = '\0';
    strcpy(b, space + 1);
    *first = a;
    *last = b;
    return STATUS_OK;
}

int main(void)
{
    char *first = NULL;
    char *last = NULL;

    assert(name_split("Ada", &first, &last) == STATUS_BAD_FORMAT);
    assert(calls == 0);

    for (fail_at = 1; fail_at <= 2; fail_at++) {
        calls = 0;
        assert(name_split("Ada Lovelace", &first, &last) == STATUS_NO_MEMORY);
        assert(open_blocks == 0);
        assert(first == NULL && last == NULL);
    }

    fail_at = 0;
    assert(name_split("Ada Lovelace", &first, &last) == STATUS_OK);
    assert(strcmp(first, "Ada") == 0 && strcmp(last, "Lovelace") == 0);
    give(last);
    give(first);
    assert(open_blocks == 0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Three things can go wrong: there is no space, the first `get` fails, the second `get` fails. What must be given back in each of these cases?
:::

::: hint
Only the third case has something to clean up. For a single place, you need no `goto`: a `give` in front of the `return` is enough.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum status { STATUS_OK, STATUS_NO_MEMORY, STATUS_BAD_FORMAT };

static int calls;
static int fail_at;         /* this call of get fails. 0: none */
static int open_blocks;     /* taken with get, not yet given back */

static char *get(size_t size)
{
    calls++;

    char *memory = calls == fail_at ? NULL : malloc(size);

    open_blocks += memory != NULL;
    return memory;
}

static void give(char *memory)
{
    open_blocks -= memory != NULL;
    free(memory);
}

/* "Ada Lovelace" becomes "Ada" and "Lovelace". The caller gives both back.
   STATUS_BAD_FORMAT if there is no space in the text.
   *first and *last are changed only for STATUS_OK. */
static enum status name_split(const char *text, char **first, char **last)
{
    const char *space = strchr(text, ' ');

    if (space == NULL) {
        return STATUS_BAD_FORMAT;
    }

    size_t length = (size_t)(space - text);
    char *a = get(length + 1);

    if (a == NULL) {
        return STATUS_NO_MEMORY;
    }

    char *b = get(strlen(space + 1) + 1);

    if (b == NULL) {
        give(a);
        return STATUS_NO_MEMORY;
    }

    memcpy(a, text, length);
    a[length] = '\0';
    strcpy(b, space + 1);
    *first = a;
    *last = b;
    return STATUS_OK;
}

int main(void)
{
    char *first = NULL;
    char *last = NULL;

    assert(name_split("Ada", &first, &last) == STATUS_BAD_FORMAT);
    assert(calls == 0);

    for (fail_at = 1; fail_at <= 2; fail_at++) {
        calls = 0;
        assert(name_split("Ada Lovelace", &first, &last) == STATUS_NO_MEMORY);
        assert(open_blocks == 0);
        assert(first == NULL && last == NULL);
    }

    fail_at = 0;
    assert(name_split("Ada Lovelace", &first, &last) == STATUS_OK);
    assert(strcmp(first, "Ada") == 0 && strcmp(last, "Lovelace") == 0);
    give(last);
    give(first);
    assert(open_blocks == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

You could also use one label with `give(b); give(a);`, because `give` accepts `NULL`. Both are fine. With a third string, the label would be better.
:::
:::

::: exercise 3 Repair the radio
A radio needs power, then an antenna, then a channel. In `main`, each of the three steps fails once, and the last run succeeds. The program should print this:

```
fail 1: the hardware does not answer, on: 0
fail 2: the hardware does not answer, on: 0
fail 3: the hardware does not answer, on: 0
fail 4: ok, on: 3
```

(`on` counts how many things are switched on.) The program below has three mistakes. All of them are in `radio_start`. Save the repaired program as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>

enum status { STATUS_OK, STATUS_HARDWARE };

static int calls;
static int fail_at;
static int on;

static bool switch_on(void)
{
    calls++;
    if (calls == fail_at) {
        return false;
    }
    on++;
    return true;
}

static void switch_off(void)
{
    on--;
}

static enum status radio_start(void)
{
    enum status status = STATUS_OK;

    if (!switch_on()) {                 /* power */
        return status;
    }
    if (!switch_on()) {                 /* antenna */
        goto antenna_off;
    }
    if (!switch_on()) {                 /* channel */
        goto antenna_off;
    }

antenna_off:
    switch_off();
    switch_off();                       /* power */
    return status;
}

int main(void)
{
    for (fail_at = 1; fail_at <= 4; fail_at++) {
        calls = 0;
        on = 0;

        enum status status = radio_start();

        printf("fail %d: %s, on: %d\n", fail_at,
               status == STATUS_OK ? "ok" : "the hardware does not answer", on);
    }
    return 0;
}
```

::: hint
Run it first. Look at the word "ok" in the first three lines, and at the number in the last one.
:::

::: hint
What happens after a success, when all three steps have worked? And if the antenna fails, is there an antenna to switch off?
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stdio.h>

enum status { STATUS_OK, STATUS_HARDWARE };

static int calls;
static int fail_at;
static int on;

static bool switch_on(void)
{
    calls++;
    if (calls == fail_at) {
        return false;
    }
    on++;
    return true;
}

static void switch_off(void)
{
    on--;
}

static enum status radio_start(void)
{
    if (!switch_on()) {                 /* power */
        return STATUS_HARDWARE;
    }
    if (!switch_on()) {                 /* antenna */
        goto power_off;
    }
    if (!switch_on()) {                 /* channel */
        goto antenna_off;
    }
    return STATUS_OK;

antenna_off:
    switch_off();
power_off:
    switch_off();
    return STATUS_HARDWARE;
}

int main(void)
{
    for (fail_at = 1; fail_at <= 4; fail_at++) {
        calls = 0;
        on = 0;

        enum status status = radio_start();

        printf("fail %d: %s, on: %d\n", fail_at,
               status == STATUS_OK ? "ok" : "the hardware does not answer", on);
    }
    return 0;
}
```

```output for=ex3.c
fail 1: the hardware does not answer, on: 0
fail 2: the hardware does not answer, on: 0
fail 3: the hardware does not answer, on: 0
fail 4: ok, on: 3
```

The three: errors were reported as `STATUS_OK`. The antenna jumped to a label that switches off too much. And in front of the first label, the `return` for the success was missing, so the radio switched itself off at once.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` for an alarm clock. Each argument is a time. For a correct one, print which minute of the day it is (7:30 is 7 × 60 + 30 = 450). For a wrong one, print a message on `stderr` that tells the whole story, and go on with the next. If at least one was wrong, `main` returns 1.

```
$ ./ex4 7:30 25:00 7-30 12:75
7:30 is minute 450
cannot set the alarm: "25:00": hour must not be 25
cannot set the alarm: "7-30": expected HH:MM
cannot set the alarm: "12:75": minute must not be 75
```

Divide the work: a function `parse_time` knows the rules for a time, but it prints nothing. Only `main` prints. Nothing may follow after the time, so "7:30x" is wrong.

::: hint
`parse_time` needs a way to report its text. Use a small structure as in the chapter, or give it a buffer: `static bool parse_time(const char *text, int *minutes, char *why, size_t size)`.
:::

::: hint
`char rest;` and `sscanf(text, "%2d:%2d%c", &hour, &minute, &rest)` returns exactly 2 if there is nothing behind the time.
:::

::: solution
```c file=ex4.c args="7:30 25:00 7-30 12:75" exit=1
#include <stdbool.h>
#include <stdio.h>

/* If it returns false, there is a reason in why, and *minutes is unchanged. */
static bool parse_time(const char *text, int *minutes, char *why, size_t size)
{
    int hour = 0;
    int minute = 0;
    char rest = '\0';

    if (sscanf(text, "%2d:%2d%c", &hour, &minute, &rest) != 2) {
        snprintf(why, size, "expected HH:MM");
        return false;
    }
    if (hour < 0 || hour > 23) {
        snprintf(why, size, "hour must not be %d", hour);
        return false;
    }
    if (minute < 0 || minute > 59) {
        snprintf(why, size, "minute must not be %d", minute);
        return false;
    }
    *minutes = hour * 60 + minute;
    return true;
}

int main(int argc, char *argv[])
{
    int result = 0;

    for (int i = 1; i < argc; i++) {
        char why[60];
        int minutes = 0;

        if (parse_time(argv[i], &minutes, why, sizeof why)) {
            printf("%s is minute %d\n", argv[i], minutes);
        } else {
            fprintf(stderr, "cannot set the alarm: \"%s\": %s\n", argv[i], why);
            result = 1;
        }
    }
    return result;
}
```

```output for=ex4.c
7:30 is minute 450
cannot set the alarm: "25:00": hour must not be 25
cannot set the alarm: "7-30": expected HH:MM
cannot set the alarm: "12:75": minute must not be 75
```

```output for=ex4.c args="0:00 23:59 7:30x" exit=1
0:00 is minute 0
23:59 is minute 1439
cannot set the alarm: "7:30x": expected HH:MM
```
:::
:::

::: challenge 5 Try again, but politely
If a server is overloaded, and a thousand devices ask again at once, they make it worse. So one doubles the pause after each failure, up to a limit. This is called **exponential backoff**.

Write this function. It works for any action, with a [function pointer](06-08-function-pointers.md):

```c
/* Calls action(data) until it returns true, at most `tries` times.
   Between two tries, it waits: first pause_ms, then twice as long each time,
   but never more than 1000 ms. No pause after the last try.
   Returns true if the action succeeded. */
bool retry(bool (*action)(void *data), void *data, int tries, int pause_ms);
```

For the test, the time is only played: `static int now;` holds the milliseconds, and `static void wait_ms(int ms) { now += ms; }` lets them pass. The action is a sensor that answers from a certain moment on, and prints each try. Test it with two sensors. The first one answers from 500 ms on, with 5 tries and a first pause of 100 ms. The second one never answers, with 6 tries and a first pause of 300 ms. Save the program as `ex5.c`:

```
sensor A
  0 ms: no answer
  100 ms: no answer
  300 ms: no answer
  700 ms: answer
success
sensor B
  0 ms: no answer
  300 ms: no answer
  900 ms: no answer
  1900 ms: no answer
  2900 ms: no answer
  3900 ms: no answer
gave up
```

::: hint
Calculate the pauses for sensor B by hand first: 300, 600, then 1200 would be too much, so 1000, and again 1000.
:::

::: hint
`data` can point to a structure `struct sensor { int ready_at; };`. In the action, turn the `void *` back into a `struct sensor *`. Set `now` to 0 before each sensor.
:::

::: solution
```c file=ex5.c
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

#define LONGEST_PAUSE_MS 1000

struct sensor {
    int ready_at;           /* ms */
};

static int now;             /* ms, only played */

static void wait_ms(int ms)
{
    now += ms;
}

static bool retry(bool (*action)(void *data), void *data, int tries, int pause_ms)
{
    for (int i = 1; i <= tries; i++) {
        if (action(data)) {
            return true;
        }
        if (i < tries) {
            if (pause_ms > LONGEST_PAUSE_MS) {
                pause_ms = LONGEST_PAUSE_MS;
            }
            wait_ms(pause_ms);
            pause_ms *= 2;
        }
    }
    return false;
}

static bool sensor_ask(void *data)
{
    const struct sensor *s = data;
    bool ok = now >= s->ready_at;

    printf("  %d ms: %s\n", now, ok ? "answer" : "no answer");
    return ok;
}

int main(void)
{
    struct sensor a = {500};
    struct sensor b = {INT_MAX};

    now = 0;
    printf("sensor A\n");
    printf("%s\n", retry(sensor_ask, &a, 5, 100) ? "success" : "gave up");
    now = 0;
    printf("sensor B\n");
    printf("%s\n", retry(sensor_ask, &b, 6, 300) ? "success" : "gave up");
    return 0;
}
```

```output for=ex5.c
sensor A
  0 ms: no answer
  100 ms: no answer
  300 ms: no answer
  700 ms: answer
success
sensor B
  0 ms: no answer
  300 ms: no answer
  900 ms: no answer
  1900 ms: no answer
  2900 ms: no answer
  3900 ms: no answer
gave up
```

Because the pause is limited *before* it is doubled, it can never grow above 2000, and so never overflow. In real devices, one adds a small random number to each pause. Otherwise, a thousand devices that were switched on at the same moment also ask again at the same moment.
:::
:::

## Quiz [Core]

```quiz
Q: A function gets an error, and writes it into the log. What else must happen?
- [ ] Nothing, the error is handled :: This was the mistake with the 4,000 computers.
- [x] Repair it, pass it on or stop. Or a comment says why it does not matter :: Yes. The log is only a note about it.
- [ ] The program must end at once :: This is one answer of four, and often not the best one.
why: Somebody has to sign for the letter.

Q: A function takes three things, one after the other. The third one fails. Where does the `goto` lead?
- [ ] To the label that cleans up step 3 :: Step 3 has not worked. There is nothing to clean up.
- [ ] To the label that cleans up step 1 :: Then step 2 stays open.
- [x] To the label that cleans up step 2, and from there the program walks on to step 1 :: Yes: the last thing that worked, then all earlier ones.
why: Labels stand in the opposite order of the steps.

Q: Why is it better to begin with `status = STATUS_NO_FILE` than with `STATUS_OK`?
- [x] If a line is forgotten, there is a false alarm, and no false success :: Yes. A false alarm is noticed.
- [ ] It is faster :: There is no difference.
- [ ] The compiler demands it :: It accepts both without a warning.
why: A success must be earned, on the last line of the good path.

Q: The settings file is missing. Which function should print the message?
- [ ] The one that calls `fopen`, because it knows the reason :: It should report the reason. But it does not know how bad this is.
- [ ] Each one on the way up :: Then the user reads the same error five times.
- [x] The one that decides what happens now, often `main` :: Yes. The others add what they know and pass it on.
why: One signature, and so one message.

Q: How do you test the line `goto close_log;`?
- [ ] By running the program very often :: The pump works each time.
- [x] By replacing the pump with a function that fails on purpose :: Yes, and one lets call 1 fail, then call 2, and so on.
- [ ] Not at all, it is too rare :: In 58 percent of the worst failures, such a test would have found the mistake.
why: Rare paths are wrong more often, because nobody has ever run them.

Q: When may a program try the same action again?
- [ ] Always, it does no harm :: A missing file stays missing, and an endless loop hangs the device.
- [ ] Never :: Many errors go away by themselves.
- [x] If the cause can go away, and with a limit :: Yes. And with pauses if time is what helps.
why: Without a limit, "repair" turns into "hang".
```

## Summary [Core]

::: summary
- A log line is no answer. Repair, pass on, stop, or ignore with a written reason.
- One enum for the whole program, success is 0. `MUST_USE` makes the compiler warn about ignored results.
- Translate foreign errors (`errno`, `NULL`, driver) where they enter your program.
- On the way up, each function adds what it knows. Only one prints.
- Clean up in the opposite order: labels that say what they do, and `return` in front of the first one.
- All or nothing: first collect in your own variables, and write into the caller's structure at the very end.
- Let call 1 fail, then call 2, and so on, and count what stays open.

| To do this | Write this |
|---|---|
| a result nobody may ignore | `__attribute__((warn_unused_result))` |
| report and return in one line | `return error_set(e, STATUS_BAD_VALUE, "...", x);` |
| add on the way up | `error_add(e, "settings \"%s\"", name);` |
| step 3 fails | `goto` to the label for step 2 |
| writing a file | success only if `fclose(file) == 0` |
| a disk that is full | `/dev/full` |
| try again | a limit, and longer pauses each time if the other side needs time |
:::

Now your programs behave well when things go wrong. The next question is how they look to other people: names, layout, comments and documentation that help the next reader. Often, this reader is you, one year later.
