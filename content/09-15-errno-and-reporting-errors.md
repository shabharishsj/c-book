# errno and reporting errors

This program deletes a file with the function `remove` from `stdio.h`. It says exactly why it did not work:

```c file=why.c
#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    if (remove("no-such-file.txt") != 0) {
        printf("error number %d: %s\n", errno, strerror(errno));
    }
    if (remove("/dev/null/x") != 0) {
        printf("error number %d: %s\n", errno, strerror(errno));
    }
    return 0;
}
```

```output for=why.c
error number 2: No such file or directory
error number 20: Not a directory
```

(`/dev/null` is a special file of the system. It is not a folder, so there can be no file `x` in it.)

`remove` hands back 0 if everything went well, and another number if not. From this alone, nobody could tell *why* it failed. The reason is somewhere else: in a variable with the name `errno`. You have never declared it. It belongs to the C library, and `remove` has stored a number there.

You met `errno` for a moment in [Safe input](06-13-safe-input.md), with `strtol`. In the coming chapters, in which you open and read files, something can go wrong in every single line. So now is the right time to look at the whole matter: how do functions of the library report errors, how do you read this properly, and how do you do it in your own functions?

::: goals
- Read `errno` at the right moment, and only then
- Turn error numbers into understandable messages, with `perror` and `strerror`
- Choose a way of reporting errors for your own functions
- Clean up properly when something fails in the middle
:::

## Two pieces of information [Core]

Most functions of the library give you two pieces of information about an error:

1. **That** something went wrong, is said by the **return value**.
2. **What** went wrong, is said by **`errno`**.

How the return value says it is different for each function, and one has to look it up:

| Function | Failure |
|---|---|
| `malloc`, `fopen` | `NULL` |
| `remove`, `fclose` | not 0 |
| `printf` | a negative number |
| `scanf` | fewer values than expected, or `EOF` |
| `strtol` | a special case: see rule 3 |

The second one is always the same: a whole number in `errno`. The header file `errno.h` contains names for the numbers:

| Name | Meaning |
|---|---|
| `ENOENT` | no such file or folder ("no entry") |
| `EACCES` | no permission |
| `EEXIST` | exists already |
| `EISDIR` | is a folder |
| `ENOMEM` | not enough memory |
| `ENOSPC` | no space left on the disk |
| `EINVAL` | an argument makes no sense ("invalid") |
| `ERANGE` | the result does not fit |
| `EIO` | an error of the device ("input/output") |
| `EINTR` | interrupted (by a signal, see [Part 13](13-09-signals.md)) |

The C standard itself knows only three names: `ERANGE`, `EDOM` (an argument for which a mathematical function has no result) and `EILSEQ` (a wrong character code). The others come from POSIX, and exist on every Unix system. The *numbers* can be different everywhere. So always compare with the name: `if (errno == ENOENT)`.

## The three rules [Core]

`errno` is simple, but treacherous. With three rules, you are on the safe side:

**Rule 1: Only look at `errno` when the return value has said that something went wrong.** After a success, anything can be in it. The library *never* sets it back to 0, and it may even change it although everything was fine.

**Rule 2: Look at once.** The next call of any function can overwrite it, even a `printf`. If you need it later, store it: `int error = errno;`.

**Rule 3: If the return value alone does not say whether there was an error, set `errno = 0` before the call.** This is the exception to rule 1. The best example is `strtol`. If the number in the text is too large, it hands back `LONG_MAX`, and if it is too small, `LONG_MIN`. But these could also be real results. So one sets `errno` to 0, calls `strtol`, and then asks: `if (errno == ERANGE)`. (If there is no number in the text at all, `errno` does not help reliably. The end pointer says this, as you know.)

```c file=rules.c broken
#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    remove("no-such-file.txt");

    /* breaks rule 1: remove("...") above has nothing to do with this */
    int written = printf("Hello\n");

    if (errno != 0) {
        printf("printf has failed? %s, but %d characters were written\n",
               strerror(errno), written);
    }
    return 0;
}
```

```output for=rules.c
Hello
printf has failed? No such file or directory, but 6 characters were written
```

`printf` was successful. But in `errno` is still the old reason from `remove`. Whoever asks only `errno` finds errors that do not exist.

::: mental-model The note on the fridge
In a shared flat, there is a note on the fridge. Whoever breaks something writes on it what it was. Nobody ever wipes the note clean.

If you hear a crash in the kitchen (the return value), you go to the fridge and read what has happened. This works, if you go *at once*. If you come an hour later, somebody else may have written something new on it. And if you read the note without having heard a crash, then you are upset about a cup that was broken last week.

**Where this breaks down:** in a flat, several people see the same note. If a program does several things at the same time (with [threads](13-11-threads.md)), each of them has a note of its own. That is a good thing.
:::

```quiz
Q: A function has succeeded. What is in `errno`?
- [x] Anything, perhaps the reason of an earlier error :: Yes. So do not look.
- [ ] 0 :: The library never sets it to 0.
- [ ] The number of the last function :: `errno` knows no functions, only reasons.
why: First the return value, and only for a failure `errno`.
```

## For people: perror and strerror [Core]

**`strerror(number)`** gives the text for an error number. **`perror("text")`** prints your text, a colon, the reason and a new line, on `stderr`. The next program prints the same error in both ways, so that you can compare them. (It stores `errno` first, because `perror` could change it. This is rule 2.)

```c file=perror.c exit=1
#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    const char *name = argc > 1 ? argv[1] : "old-letters.txt";

    if (remove(name) != 0) {
        int error = errno;

        perror(name);
        fprintf(stderr, "cannot delete \"%s\": %s\n", name, strerror(error));
        return 1;
    }
    return 0;
}
```

```output for=perror.c
old-letters.txt: No such file or directory
cannot delete "old-letters.txt": No such file or directory
```

`perror` is quickly written, but it can only print a fixed text in front of the reason. With `fprintf` and `strerror`, you can build the whole sentence yourself, with the name of the file in it. A good error message answers three questions:

1. **What** were you trying to do? ("cannot delete")
2. **With what?** (the name of the file)
3. **Why** did it not work? (`strerror`)

Compare "Error 2", "file error" and "cannot delete "old-letters.txt": No such file or directory". Only with the last one can the user do something.

And they belong on **`stderr`**, not on `stdout`. If somebody writes `./program > result.txt`, the message still appears on the screen, and does not end up in the middle of the data. After that, the program ends with a value that is not 0, so that a script notices it as well.

## Your own functions [Core]

How do you report errors from your own functions? There are four usual ways. Here are the first three:

```c file=styles.c
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>

/* 1. bool: it worked or it did not. The result comes by a pointer. */
static bool divide(int a, int b, int *result)
{
    if (b == 0) {
        return false;
    }
    *result = a / b;
    return true;
}

/* 2. An enum: if there are several reasons that the caller has to tell apart. */
enum tank_error { TANK_OK, TANK_FULL, TANK_BAD_AMOUNT };

static enum tank_error tank_fill(int *litres, int amount)
{
    if (amount <= 0) {
        return TANK_BAD_AMOUNT;
    }
    if (*litres + amount > 100) {
        return TANK_FULL;
    }
    *litres += amount;
    return TANK_OK;
}

/* 3. As the library does it: -1, and the reason in errno. */
static int set_speed(int *speed, int value)
{
    if (value < 0 || value > 50) {
        errno = EINVAL;
        return -1;
    }
    *speed = value;
    return 0;
}

int main(void)
{
    int result = 0;
    int litres = 80;
    int speed = 0;

    if (!divide(7, 0, &result)) {
        printf("cannot divide\n");
    }
    if (tank_fill(&litres, 30) == TANK_FULL) {
        printf("tank is full\n");
    }
    if (set_speed(&speed, 99) != 0) {
        perror("set_speed");
    }
    return 0;
}
```

```output for=styles.c
cannot divide
tank is full
set_speed: Invalid argument
```

The fourth way is for functions that hand back a pointer: they return `NULL` if there is no result, as `malloc` does.

| Situation | Choose |
|---|---|
| only one possible reason, or the caller does not care about it | `bool` |
| several reasons, and the caller reacts differently to them | an enum with `..._OK` as 0 |
| your function mainly calls functions of the library that set `errno` | `-1`, and leave their reason in `errno` |
| the result is a pointer | `NULL` |

More important than the choice is that you do it **in the same way everywhere** in a project. And that it is written in the header file.

What about functions in which *nothing* can go wrong unless the caller makes a mistake? For this, there is `assert`. The difference is important:

- **A mistake in the program** (index outside of the array, `NULL` where none is allowed): `assert`. It should never happen, and if it does, the programmer must repair it.
- **An error of the world** (file is missing, disk is full, wrong input): report it. It *will* happen, even with a perfect program.

```flow alt="Something is wrong. Could it happen even if the program is perfect? If no, assert. If yes: can this function deal with it itself? Then do so. If not, report it to the caller, who knows more."
Something is wrong. Could it also happen if your program had no mistakes? -no-> It is a mistake in the program: `assert`
Something is wrong. Could it also happen if your program had no mistakes? -yes-> Does this function know what to do about it? -yes-> Do it here
Does this function know what to do about it? -no-> Report it to the caller, who knows more
```

And who prints the message? Normally **the uppermost function**, often `main`. The one at the bottom does not know whether a missing file is a catastrophe or quite normal. It only reports.

## When it fails in the middle [Core]

A function gets memory, then once more, then a third thing. What if the second step fails? Then the first must be given back. If the third fails, the first *and* the second. You know the usual form from [Ownership and memory bugs](07-04-ownership-and-memory-bugs.md): one single way out.

```c file=cleanup.c
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct report {
    char *title;
    int *values;
};

/* Returns false and sets errno if there is not enough memory.
   Then *r is empty. */
static bool report_init(struct report *r, const char *title, size_t count)
{
    int error = 0;

    *r = (struct report){0};
    r->title = malloc(strlen(title) + 1);
    if (r->title == NULL) {
        goto fail;
    }
    strcpy(r->title, title);
    r->values = calloc(count, sizeof *r->values);
    if (r->values == NULL) {
        goto fail;
    }
    return true;

fail:
    error = errno;              /* free could change it */
    free(r->values);
    free(r->title);
    *r = (struct report){0};
    errno = error;
    return false;
}

int main(void)
{
    struct report r = {0};

    if (!report_init(&r, "Rain", (size_t)-1)) {
        printf("no report: %s\n", strerror(errno));
    }
    if (report_init(&r, "Rain", 12)) {
        printf("%s: ok\n", r.title);
        free(r.values);
        free(r.title);
    }
    return 0;
}
```

```output for=cleanup.c
no report: Cannot allocate memory
Rain: ok
```

(`(size_t)-1` is the largest possible number. The first call asks for such an absurd amount of memory on purpose, so that you can see the failure.)

Pay attention to one detail: before clearing up, `errno` is *stored*, and afterwards restored. Otherwise, a function in the clean-up could overwrite the real reason, and the user would read something completely wrong. (`free` keeps `errno` in newer versions of the library. But you cannot rely on this everywhere.)

The rule for this kind of functions: **all or nothing.** Either everything has worked, or nothing is left over: no memory that somebody would have to free, and no half-finished structure.

::: in-firmware Nobody reads stderr
A device in a cellar has no screen. "Print an error" does not work there. So one asks: what should the device *do*? There are three levels. *Try again*, for example if a sensor does not answer: three times, with a pause. *Continue with less*: use the last good value, and switch on a warning light. *A safe state*: heating off, valve closed, and wait. In addition, every error is counted in a table in the memory. When a technician comes one day, they read it out. On such a device, one thing must not happen: that the program simply stops, and nobody notices it.
:::

## Mistakes everyone makes [Core]

::: mistake errno too late
```c file=late.c broken
#include <errno.h>
#include <stdio.h>
#include <string.h>

static void log_attempt(const char *name)
{
    /* an innocent helper function */
    remove("/dev/null/x");
    printf("tried: %s\n", name);
}

int main(void)
{
    if (remove("no-such-file.txt") != 0) {
        log_attempt("no-such-file.txt");
        printf("reason: %s\n", strerror(errno));
    }
    return 0;
}
```

```output for=late.c
tried: no-such-file.txt
reason: Not a directory
```

**What you see:** the wrong reason. The file does not exist. But the message speaks of something else.

**Why:** between the failure and the look at `errno`, another function was called, which itself failed at something.

**Fixed:** `int error = errno;` as the very first line after the failure, and then `strerror(error)`.

**How to avoid it:** between the call and reading `errno`, there may be only the `if`.
:::

::: mistake Swallowing an error
```c file=swallow.c broken
#include <stdio.h>
#include <stdlib.h>

/* 0 if it is not a number */
static int read_price(const char *text)
{
    return (int)strtol(text, NULL, 10);
}

int main(void)
{
    int total = read_price("250") + read_price("1OO") + read_price("30");

    printf("total %d\n", total);
    return 0;
}
```

```output for=swallow.c
total 281
```

**What you see:** 281. In the middle one, somebody typed the letter O in place of zeros, twice. `strtol` stopped at the 1.

It should have been 380. **Why:** the comment promises 0 for something that is not a number, but the function handed back 1. And even with 0, the total would be wrong, and nobody *could* notice it. The function has no way of saying that something was wrong.

**Fixed:** `bool parse_price(const char *text, int *price)` with a check of the end pointer.

**How to avoid it:** if a function can fail, it must be able to *say* so. An error that is turned into a harmless value does not disappear. It only shows itself later, in a place where nobody understands it any more.
:::

Some shorter ones:

- **`if (errno)` in place of a check of the return value.** Rule 1.
- **`printf("Error!")`** without the reason and without the name of the file. This only helps the person who never sees it.
- **Forgetting `return 1` after the message.** The program goes on as if nothing had happened.
- **Printing the message in every function on the way up.** Then the user reads five messages for one error. One function prints, and the others only report to their caller.
- **Inventing your own numbers for `errno`**, for example `errno = 1000`. `strerror` then says "Unknown error 1000". Use the names from `errno.h`, such as `EINVAL`, or an enum of your own.

::: wondering
**Is `errno` a variable?** You can use it like one. In truth, it is mostly a macro. A program can do several things at the same time, in so-called *threads*, and each thread needs an `errno` of its own. The macro finds the right one. That is why you must never declare it yourself. Always `#include <errno.h>`.

**In which language does `strerror` answer?** In English, unless the program calls `setlocale`. See Part 10.

**Why did one not invent something better?** `errno` is from the time around 1970. Newer languages have exceptions, or results with a label, similar to a tagged union. C has kept it, because every program of the last fifty years relies on it.
:::

::: tip The command line knows the numbers as well
If you only find a number in a log, for example `error 28`, then the tool `errno` helps (package `moreutils`), or a small C program with `strerror(28)`. Better still, write both into your own logs: number *and* text.
:::

::: bug-story Not a typewriter
For many years, users of Unix systems sometimes received a very strange error message. They wanted to do something quite normal with a file, and the computer answered: "Not a typewriter".

The message really exists. The name of its number is `ENOTTY`, "not a TTY". TTY stands for *teletype*, and it comes from the time when a terminal was a kind of electric typewriter. If a program wants to know something from a file that only a terminal can answer, for example "how fast are you?", it gets this error.

But why did it appear when nobody had asked for a terminal? It happened in four steps:

1. A program writes its first output into a file. The library quietly checks: is this a terminal? (It writes to a terminal in a different way than to a file. You will see this in [Buffering](09-17-buffering.md).)
2. The answer is no. This is quite normal. But `errno` is now `ENOTTY`, as a side effect of the question.
3. Later, the program finds a problem of its own, for example a wrong line in the input. No function of the library has failed, and so nobody writes a new number into `errno`.
4. The program prints its message with `perror` all the same. This breaks rule 1. `perror` reads the old note on the fridge: "Not a typewriter".

Today, the text on Linux is "Inappropriate ioctl for device". (`ioctl` is the system call with which one asks a device such questions.) And the usual C library on Linux now restores `errno` after its check. But the number still exists, and the mistake with `perror` is still made.
:::

## Error texts of your own [Deeper]

If you use an enum for your errors, the table with the texts belongs into the same module. With an X-macro from [Clever macros](09-11-clever-macros.md), both stay together by themselves:

```c file=own-errors.c
#include <stdio.h>

#define VALVE_ERRORS(X)                          \
    X(VALVE_OK, "no error")                      \
    X(VALVE_STUCK, "the valve does not move")    \
    X(VALVE_NO_POWER, "no voltage at the motor")

#define AS_ENUM(name, text) name,
#define AS_TEXT(name, text) [name] = text,

enum valve_error { VALVE_ERRORS(AS_ENUM) VALVE_ERROR_COUNT };

const char *valve_error_text(enum valve_error error)
{
    static const char *const texts[] = { VALVE_ERRORS(AS_TEXT) };

    if ((unsigned int)error >= VALVE_ERROR_COUNT) {
        return "unknown error";
    }
    return texts[error];
}

int main(void)
{
    printf("%s\n", valve_error_text(VALVE_STUCK));
    printf("%s\n", valve_error_text((enum valve_error)99));
    return 0;
}
```

```output for=own-errors.c
the valve does not move
unknown error
```

Large libraries nearly all do it like this: `sqlite3_errstr`, `curl_easy_strerror`, `zError`. Whoever knows the pattern finds the function at once.

## The exact rules [Expert]

- `errno` has the type `int`, you may assign to it, and each thread has its own. Its value at the start of the program is 0 (in the first thread).
- No function of the standard library ever sets `errno` to 0. A function whose description does not mention `errno` may change it at will, even if there is no error.
- `strerror` may hand back a pointer to a `static` buffer that the next call overwrites. For several threads, there is `strerror_r` (POSIX) and `strerror_s` (C11, optional).
- Not every system sets `errno` for mathematical functions. The macro `math_errhandling` from `math.h` says whether it does. With the C library of Linux, `errno` is `EDOM` after `sqrt(-1.0)`.
- `perror` with `NULL` or an empty text prints only the reason.
- That `malloc` sets `errno` to `ENOMEM` is guaranteed by POSIX, and not by the C standard. The same holds for `fopen`.

## Exercises [Core]

Save your answers in `my-work/09-15/`, and check them from there with
`python3 ../../tools/try.py 09-15 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    long a = strtol("99999999999999999999", NULL, 10);
    long b = strtol("42", NULL, 10);

    (void)a;
    if (errno == ERANGE) {
        printf("b is out of range: %ld\n", b);
    } else {
        printf("b is fine: %ld\n", b);
    }
    return 0;
}
```

```output for=ex1-start.c predict
b is out of range: 42
```

Save it as `ex1.c`. Add one line so that it says `b is fine: 42`.

::: hint
Which of the two calls has set `errno`? And who sets it back?
:::

::: hint
Rule 3.
:::

::: solution
```c file=ex1.c
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    long a = strtol("99999999999999999999", NULL, 10);

    errno = 0;

    long b = strtol("42", NULL, 10);

    (void)a;
    if (errno == ERANGE) {
        printf("b is out of range: %ld\n", b);
    } else {
        printf("b is fine: %ld\n", b);
    }
    return 0;
}
```

```output for=ex1.c
b is fine: 42
```
:::
:::

::: exercise 2 Complete the reader
Complete `parse_price`. It should tell five cases apart. A price is a whole number from 0 to 100000, and nothing may stand behind it. (Spaces and a `+` in front are accepted by `strtol`, and that is all right here.) Check the cases in the order of the enum, so "-5x" gives `PRICE_GARBAGE`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

enum price_error {
    PRICE_OK,
    PRICE_EMPTY,        /* no digits at all */
    PRICE_GARBAGE,      /* something else behind the number */
    PRICE_NEGATIVE,
    PRICE_TOO_LARGE     /* also if it does not even fit into a long */
};

/* *price is changed only for PRICE_OK. */
static enum price_error parse_price(const char *text, int *price)
{
    /* your code here */
}

int main(void)
{
    int price = -1;

    assert(parse_price("250", &price) == PRICE_OK && price == 250);
    assert(parse_price("", &price) == PRICE_EMPTY);
    assert(parse_price("abc", &price) == PRICE_EMPTY);
    assert(parse_price("1OO", &price) == PRICE_GARBAGE);
    assert(parse_price("-5", &price) == PRICE_NEGATIVE);
    assert(parse_price("100001", &price) == PRICE_TOO_LARGE);
    assert(parse_price("99999999999999999999", &price) == PRICE_TOO_LARGE);
    assert(parse_price("-99999999999999999999", &price) == PRICE_NEGATIVE);
    assert(price == 250);
    assert(parse_price("0", &price) == PRICE_OK && price == 0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Use `strtol` with an end pointer. Where does the end pointer point if there were no digits?
:::

::: hint
With an overflow, `strtol` gives `LONG_MAX` or `LONG_MIN`. Both are outside of the limits anyway. So you may not even need `errno` here. Think about why.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

enum price_error {
    PRICE_OK,
    PRICE_EMPTY,        /* no digits at all */
    PRICE_GARBAGE,      /* something else behind the number */
    PRICE_NEGATIVE,
    PRICE_TOO_LARGE     /* also if it does not even fit into a long */
};

/* *price is changed only for PRICE_OK. */
static enum price_error parse_price(const char *text, int *price)
{
    char *end = NULL;
    long value = strtol(text, &end, 10);

    if (end == text) {
        return PRICE_EMPTY;
    }
    if (*end != '\0') {
        return PRICE_GARBAGE;
    }
    /* an overflow gives LONG_MIN or LONG_MAX, and both are caught here */
    if (value < 0) {
        return PRICE_NEGATIVE;
    }
    if (value > 100000) {
        return PRICE_TOO_LARGE;
    }
    *price = (int)value;
    return PRICE_OK;
}

int main(void)
{
    int price = -1;

    assert(parse_price("250", &price) == PRICE_OK && price == 250);
    assert(parse_price("", &price) == PRICE_EMPTY);
    assert(parse_price("abc", &price) == PRICE_EMPTY);
    assert(parse_price("1OO", &price) == PRICE_GARBAGE);
    assert(parse_price("-5", &price) == PRICE_NEGATIVE);
    assert(parse_price("100001", &price) == PRICE_TOO_LARGE);
    assert(parse_price("99999999999999999999", &price) == PRICE_TOO_LARGE);
    assert(parse_price("-99999999999999999999", &price) == PRICE_NEGATIVE);
    assert(price == 250);
    assert(parse_price("0", &price) == PRICE_OK && price == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

If the limits are narrower than those of `long`, the check of the limits also catches the overflow. If *every* `long` were allowed, there would be no way around `errno`.
:::
:::

::: exercise 3 Repair the clean-up
This program wants to delete three files. `a.tmp` and `b.tmp` do not exist, and this should be reported. `/tmp/.` is the folder `/tmp` itself. It exists, but it cannot be deleted, and this should not be reported. So the program should print the three lines below on the screen, and return 1. There are four mistakes: in how a failure is recognised (two), in where the messages go, and in what the program returns. The last line is not an error message, but the normal result. Save it as `ex3.c`.

```
cannot delete "a.tmp": No such file or directory
cannot delete "b.tmp": No such file or directory
3 files: 2 not found
```

(Only files with the reason `ENOENT` are reported and counted.)

```c file=ex3-starter.c starter
#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *names[] = {"a.tmp", "/tmp/.", "b.tmp"};
    int failed = 0;

    for (int i = 0; i < 3; i++) {
        remove(names[i]);
        if (errno = ENOENT) {
            printf("cannot delete ");
            printf("\"%s\": ", names[i]);
            printf("%s\n", strerror(errno));
            failed++;
        }
    }
    printf("3 files: %d not found\n", failed);
    return 0;
}
```

::: hint
Which value says *that* something went wrong? And look closely at the condition.
:::

::: hint
Error messages belong on `stderr`. And how does the caller of the program find out that something has failed?
:::

::: solution
```c file=ex3.c exit=1
#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *names[] = {"a.tmp", "/tmp/.", "b.tmp"};
    int failed = 0;

    for (int i = 0; i < 3; i++) {
        if (remove(names[i]) != 0 && errno == ENOENT) {
            fprintf(stderr, "cannot delete \"%s\": %s\n", names[i], strerror(errno));
            failed++;
        }
    }
    printf("3 files: %d not found\n", failed);
    return failed == 0 ? 0 : 1;
}
```

```output for=ex3.c
cannot delete "a.tmp": No such file or directory
cannot delete "b.tmp": No such file or directory
3 files: 2 not found
```

The four: the return value of `remove` was not looked at, `=` in place of `==`, messages on `stdout`, and always 0 as the result.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that explains error numbers, like the tool `errno`. It gets any number of arguments. For each one:

- a number: print the number and the text
- something else: print a message on `stderr`, go on, and return 1 in the end

```
$ ./ex4 2 13 x 28
2 No such file or directory
13 Permission denied
x: not a number
28 No space left on device
```

Without an argument, print a usage line on `stderr` and return 1. Numbers below 0 or above 200 count as "not a number".

::: hint
`strerror(number)` does all the work. The texts are those of Linux.
:::

::: hint
Write a function `bool parse_number(const char *text, int *number)`.
:::

::: solution
```c file=ex4.c args="2 13 x 28" exit=1
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool parse_number(const char *text, int *number)
{
    char *end = NULL;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || value < 0 || value > 200) {
        return false;
    }
    *number = (int)value;
    return true;
}

int main(int argc, char *argv[])
{
    int status = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: ex4 number ...\n");
        return 1;
    }
    for (int i = 1; i < argc; i++) {
        int number = 0;

        if (parse_number(argv[i], &number)) {
            printf("%d %s\n", number, strerror(number));
        } else {
            fflush(stdout);
            fprintf(stderr, "%s: not a number\n", argv[i]);
            status = 1;
        }
    }
    return status;
}
```

```output for=ex4.c
2 No such file or directory
13 Permission denied
x: not a number
28 No space left on device
```

```output for=ex4.c args="0" exit=0
0 Success
```

```output for=ex4.c args="" exit=1
Usage: ex4 number ...
```

(`fflush` makes sure that the lines appear in the right order. Why this is necessary is explained in [Buffering](09-17-buffering.md).)
:::
:::

::: challenge 5 Try again, continue, or give up
A program asks a sensor that does not always answer. We simulate it with a text: `./ex5 "OK 21,TIMEOUT,TIMEOUT,OK 22,BROKEN,OK 23"`. Each part, separated by commas, is the answer to *one* question.

The program makes three readings. For each reading, it asks the sensor up to three times. Its rules:

- `OK n`: a reading. Print it.
- `TIMEOUT`: ask again. But after the third timeout for the same reading, give up this reading, and use the last good value: `reading 2: 21 (old)`. If there is no old one: `reading 2: none`. Then go on with the next reading.
- `BROKEN`: there is no point in trying again. Print `sensor is broken` on `stderr`, and end with 1.
- If there are no more answers, this counts like `BROKEN`.

For the example above:

```
reading 1: 21
reading 2: 22
sensor is broken
```

Divide it into three functions. `enum sensor_result sensor_ask(struct sensor *s, int *value)` asks once, and says with an enum whether the answer was good, a timeout or "broken". A second function calls it again after a timeout. And `main` decides what is to be done.

::: hint
The structure of the sensor contains a pointer to the place in the text at which the next answer begins.
:::

::: hint
`strcspn(s->next, ",")` gives the length of the current answer. Compare with `strncmp`, and read the number with `sscanf` or `strtol`.
:::

::: solution
```c file=ex5.c args="'OK 21,TIMEOUT,TIMEOUT,OK 22,BROKEN,OK 23'" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { READINGS = 3, ATTEMPTS = 3 };

enum sensor_result { SENSOR_OK, SENSOR_TIMEOUT, SENSOR_BROKEN };

struct sensor {
    const char *next;           /* the answers that are still to come */
};

/* Asks once. *value is changed only for SENSOR_OK. */
static enum sensor_result sensor_ask(struct sensor *s, int *value)
{
    const char *answer = s->next;
    size_t length = strcspn(answer, ",");

    s->next += length;
    if (*s->next == ',') {
        s->next++;
    }
    if (sscanf(answer, "OK %d", value) == 1) {
        return SENSOR_OK;
    }
    if (length == 7 && strncmp(answer, "TIMEOUT", 7) == 0) {
        return SENSOR_TIMEOUT;
    }
    return SENSOR_BROKEN;
}

/* Tries again after a timeout, up to ATTEMPTS times. */
static enum sensor_result sensor_read(struct sensor *s, int *value)
{
    enum sensor_result result = SENSOR_TIMEOUT;

    for (int i = 0; i < ATTEMPTS && result == SENSOR_TIMEOUT; i++) {
        result = sensor_ask(s, value);
    }
    return result;
}

int main(int argc, char *argv[])
{
    struct sensor sensor = {.next = argc > 1 ? argv[1] : ""};
    int value = 0;
    bool have_value = false;

    for (int i = 1; i <= READINGS; i++) {
        switch (sensor_read(&sensor, &value)) {
        case SENSOR_OK:
            have_value = true;
            printf("reading %d: %d\n", i, value);
            break;
        case SENSOR_TIMEOUT:
            if (have_value) {
                printf("reading %d: %d (old)\n", i, value);
            } else {
                printf("reading %d: none\n", i);
            }
            break;
        case SENSOR_BROKEN:
            fflush(stdout);
            fprintf(stderr, "sensor is broken\n");
            return 1;
        }
    }
    return 0;
}
```

```output for=ex5.c
reading 1: 21
reading 2: 22
sensor is broken
```

```output for=ex5.c args="'TIMEOUT,TIMEOUT,TIMEOUT,OK 20,TIMEOUT,TIMEOUT,TIMEOUT'" exit=0
reading 1: none
reading 2: 20
reading 3: 20 (old)
```

```output for=ex5.c args="" exit=1
sensor is broken
```

Three functions, three responsibilities: one reports, one tries again, and one decides. Each can be exchanged without the others having to know about it.
:::
:::

## Quiz [Core]

```quiz
Q: When may you look at `errno`?
- [ ] After every call, to be on the safe side :: After a success, there may be something old in it.
- [x] Directly after a call whose return value has reported an error :: Yes.
- [ ] Once at the end of the program :: By then, it has long been overwritten.
why: First the crash, then the note, and at once.

Q: Which error message is the best one?
- [ ] `Error 13` :: Nobody knows what was being attempted, and with what.
- [ ] `Something went wrong!` :: This does not help anybody.
- [x] `cannot read "/etc/shadow": Permission denied` :: Yes: what, with what, and why.
why: The user should be able to do something after reading it.

Q: An index is outside of the array, because the caller has made a mistake. What do you use?
- [ ] `errno = EINVAL` and -1 :: Possible for a public library. But the caller who calculates wrongly will probably not check this either.
- [x] `assert` :: Yes. This is a mistake in the program, and it must be repaired.
- [ ] Nothing, C reports it by itself :: C does not check any indexes.
why: Mistakes of the programmer: `assert`. Errors of the world: report them.

Q: Why does one store `errno` before clearing up?
- [x] Because the functions that clear up can overwrite it :: Yes. Then the real reason would be lost.
- [ ] Because it is deleted at the end of the function :: It belongs to the whole program.
- [ ] Because `free` needs it :: `free` does not read it.
why: Every call between the failure and the reading is a danger.
```

## Summary [Core]

::: summary
- The return value says *that* something went wrong, and `errno` says *what*.
- Look at `errno` only after a failure, and at once. For `strtol` and the like, set it to 0 before.
- `strerror(errno)` gives the text, and `perror("...")` prints it on `stderr`.
- A good message says what, with what, and why. After it comes a return value that is not 0.
- Your own functions: `bool`, an enum, `NULL`, or -1 with `errno`. The same way everywhere.
- Mistakes in the program: `assert`. Errors of the world: report them to the caller.
- All or nothing: if something fails in the middle, clear up and leave everything as it was.

| To do this | Write this |
|---|---|
| ask for one reason | `if (errno == ENOENT)` |
| keep it | `int error = errno;` |
| text for it | `strerror(error)` |
| quick message | `perror(name);` |
| ambiguous function | `errno = 0; v = strtol(...); if (errno == ERANGE)` |
| end with an error | `return 1;` in `main`, or `exit(EXIT_FAILURE)` |
:::

Now you are prepared. In the next chapter, your programs open files, read them and write them. Every one of these steps can fail, and you know how to find out why.
