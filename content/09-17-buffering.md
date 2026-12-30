# Buffering

This program prints two texts, and then it crashes. (The function `abort` from `stdlib.h` ends a program at once, like a crash.) What appears on the screen?

```c file=lost.c broken exit=SIGABRT
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    printf("step 1 done\n");
    printf("step 2 begins ...");
    abort();
}
```

```output for=lost.c
step 1 done
```

The second text is missing. And now the same program, only with its output going into a file:

```console varying-output
$ gcc -std=c17 lost.c -o lost
$ ./lost > output.txt
bash: line 3: 181112 Aborted                    ./lost > output.txt
$ wc -c output.txt
0 output.txt
```

0 bytes. Now, not even "step 1 done" has arrived! Suppose that you are looking for the crash, and you only see this empty file. You would believe that the program crashes before step 1, and you would look in the wrong place.

But both `printf` calls were executed. They have only not written their text into the file. They have put it into a waiting room in memory, and with the crash, this memory was gone.

::: goals
- Know where your output is before it arrives
- Predict when the waiting room is emptied
- Empty it on purpose, with `fflush`, and set it up differently, with `setvbuf`
- Know how much a program can lose in a crash, and how to prevent it
:::

## The waiting room [Core]

To write something into a file or onto the screen, a program must call the operating system, as you have seen in [Loading a program](09-05-loading-a-program.md) with `strace`. Such a call takes perhaps a hundred times as long as putting a character into memory. If `fputc` did this for each single character, a program that writes a million of them would be terribly slow.

So each stream has a **buffer**, a piece of memory in the C library. `printf` and its relatives only write *there*. When the buffer is full, everything is handed over at once, with a single call. This is called **flushing**.

When reading, it is the same the other way round: the first `fgetc` fetches a few thousand characters at once, and the next ones come out of the buffer.

How much this brings, you can count. The program writes 100,000 characters, one by one. If it is called with any argument, it switches off its buffer. `strace` then lists each call of `write`, the call with which data is handed over to the operating system, and `grep -c` counts them. (The list of `strace` comes on `stderr`. `2>&1 >/dev/null` sends this list into the pipe, and throws the many `x` away. `/dev/null` is a special file in which everything disappears.)

```c file=many.c part
#include <stdio.h>

int main(int argc, char *argv[])
{
    (void)argv;
    if (argc > 1) {
        setvbuf(stdout, NULL, _IONBF, 0);       /* without a buffer */
    }
    for (int i = 0; i < 100000; i++) {
        putchar('x');
    }
    return 0;
}
```

```console varying-output match="1000\d\d"
$ gcc -std=c17 many.c -o many
$ strace -e trace=write ./many 2>&1 >/dev/null | grep -c write
25
$ strace -e trace=write ./many slow 2>&1 >/dev/null | grep -c write
100000
```

A few dozen calls against 100,000. That is what the waiting room is good for.

::: mental-model The letter box in the house
You have written a letter. You do not take it to the post office at once, but put it into the basket by the front door. When the basket is full, somebody takes everything there in one go. This saves a lot of walking.

If you ask "Have you sent the letter?", then the answer is "Yes!", and it is still lying in the basket. Usually, that does not matter. But if the house burns down tonight, all the letters in the basket are gone, although you believed that they had long been on their way.

`fflush` means: "Take the basket to the post office now, even if there is only one letter in it."

**Where this breaks down:** the post office is not the recipient either. Behind the buffer of the C library, there is another one in the operating system. More about it below.
:::

## When is it emptied? [Core]

It depends on where the stream goes. There are three kinds:

| Kind | Is emptied | Normally for |
|---|---|---|
| **fully buffered** | when the buffer is full (often 4096 bytes or more) | files, pipes |
| **line buffered** | also at every `\n` | `stdout` if it is a terminal |
| **unbuffered** | at once | `stderr` |

This explains the beginning. On the screen, "step 1 done\n" appeared because of the `\n`. In the file, the buffer was not full by a long way. So everything was lost.

In addition, the buffer is emptied

- with **`fflush(stream)`**,
- with **`fclose(stream)`**,
- at the **normal** end of the program: `return` from `main`, or `exit`.

But **not** with a crash, with `abort`, or if somebody kills the program. Then the memory of the program is gone, and with it everything that was still waiting in it.

And this also explains why messages belong on `stderr`: it has no waiting room. What is written there has arrived.

```c file=order.c part
#include <stdio.h>

int main(void)
{
    printf("first\n");
    fprintf(stderr, "second\n");
    printf("third\n");
    return 0;
}
```

```console continue
$ gcc -std=c17 order.c -o order
$ ./order > both.txt 2>&1; cat both.txt
second
first
third
```

`second` comes first! Both streams go into the same file. But `stderr` writes at once, and `stdout` only at the end. If the order is important, put `fflush(stdout)` in front of the message.

## fflush at the right places [Core]

```c file=progress.c
#include <stdio.h>

int main(void)
{
    printf("Working ");
    for (int i = 0; i < 5; i++) {
        /* ... a long calculation would be here ... */
        printf(".");
        fflush(stdout);
    }
    printf(" done\n");
    return 0;
}
```

```output for=progress.c
Working ..... done
```

Without `fflush`, all the dots would appear at once at the very end, because there is no `\n` in between. So, use `fflush`

- after a text without a newline that the user should see *now*: a question, a progress bar;
- before something risky that could crash;
- after an entry in a log file that must not be lost.

And *not* after every `printf`. Then the waiting room would be pointless, and the program slow.

When you look for a crash with `printf`, there are three good ways: write to `stderr`; put a `\n` at the end and run it in a terminal; or switch off the buffer at the beginning of `main`: `setvbuf(stdout, NULL, _IONBF, 0);`.

```quiz
Q: A program writes `printf("Password: ");` and then waits for the input. On some systems, the question does not appear. What is missing?
- [x] `fflush(stdout)` :: Yes. There is no newline, so the text may still be waiting.
- [ ] `fclose(stdout)` :: After this, one can no longer print anything at all.
- [ ] A longer text :: Only with thousands of characters would the buffer be full.
why: The user has to see the question before they can answer.
```

## fflush only for writing [Core]

`fflush(stdin)` is often recommended on the internet for "emptying the keyboard buffer". According to the standard, this is **undefined behaviour**. On some systems it works, on others it does nothing. The right way is to read the rest of the line:

```c part
for (int c = getchar(); c != '\n' && c != EOF; c = getchar()) {
    /* throw it away */
}
```

`fflush(NULL)`, on the other hand, is allowed and useful: it empties *all* output streams.

## Setting the buffer yourself [Core]

`setvbuf(stream, memory, kind, size)` changes the kind and the size of the buffer:

- **stream**: which stream? One that you have just opened, or `stdout`.
- **memory**: an array of your own as the buffer. With `NULL`, the library gets the memory itself. That is nearly always right.
- **kind**: `_IOFBF` for fully buffered, `_IOLBF` for line buffered, and `_IONBF` for not buffered at all.
- **size**: how many bytes? `BUFSIZ` from `stdio.h` is a sensible size. Without a buffer, the size does not matter, and one writes 0.

It returns 0 if it worked. It must be called before the first reading or writing on this stream, so directly after `fopen`, or for `stdout` at the beginning of `main`:

```c file=setvbuf.c
#include <stdio.h>

int main(void)
{
    FILE *log = fopen("run.log", "w");

    if (log == NULL) {
        perror("run.log");
        return 1;
    }
    if (setvbuf(log, NULL, _IOLBF, BUFSIZ) != 0) {      /* line by line */
        fprintf(stderr, "cannot set the buffer\n");
    }
    fprintf(log, "started\n");                          /* is written now */
    fprintf(log, "no newline yet");                     /* is waiting */
    fclose(log);
    remove("run.log");
    printf("ok\n");
    return 0;
}
```

```output for=setvbuf.c
ok
```

(You cannot see the difference here. In exercise 1, you look into such a file while it is being written.)

For log files, "line by line" is a good compromise: each finished line is handed over at once, and yet it is not one call per character.

## Behind the buffer comes another one [Core]

`fflush` hands the data over to the **operating system**. But this does not write it to the disk at once either! It has a buffer of its own, for the same reason: disks are slow. It writes everything after some seconds, or when it has time.

```layers alt="The way of the data. Your program calls printf. The data goes into the buffer of the C library. With fflush it goes into the buffer of the operating system. With fsync it goes to the disk."
Station | sent on by | the data here are
Your program | `printf`, `fputs` | 
Buffer of the C library | `fflush`, `fclose`, or when it is full | lost if the program crashes
Buffer of the operating system | `fsync`, or after some time | lost in a power failure
Disk | | safe
```

So there are two different kinds of "safe":

- **After `fflush`**, the data survives a crash of your *program*. The operating system has it.
- **After `fsync`** (POSIX, in `unistd.h`), it also survives a crash of the *computer* or a power failure. One writes `if (fflush(f) != 0 || fsync(fileno(f)) != 0)` and reports an error. (`fileno(f)` gives the number under which the operating system knows the file.)

For most programs, the first one is enough. Whoever writes a database, or stores money, needs the second one. It is expensive: it can take several thousandths of a second each time.

::: in-firmware The log that must survive
A device restarts by itself, once a week, and nobody knows why. So one writes a log. But the interesting lines are always the *last* ones before the crash, and exactly those are in the waiting room. For this, there are two tricks. The first: a restart does not erase the memory by itself. The variables are set to 0 by a small piece of code at the start of the program. So one can keep one small area out of this. The last messages are put there, and after the restart, the program reads them and stores them. The second trick: the message is sent character by character over a cable to a PC, without any buffer, and the program waits until each one is out. That is slow. But what has been sent has been sent.
:::

## Mistakes everyone makes [Core]

::: mistake Looking for a crash in the wrong place
```c file=wrong-place.c broken exit=SIGABRT
#include <stdio.h>
#include <stdlib.h>

static void load(void)
{
    printf("load ... ");
}

static void calculate(void)
{
    printf("calculate ... ");
    abort();                    /* a crash, somewhere in here */
}

int main(void)
{
    fprintf(stderr, "start\n");
    load();
    calculate();
    return 0;
}
```

```output for=wrong-place.c
start
```

**What you see:** only `start`. So the crash seems to be in `load`, or even before it.

**Why:** both texts have no `\n`, and were waiting in the buffer when the program died.

**Fixed:** for messages while searching, `fprintf(stderr, ...)`.

**How to avoid it:** conclude "the program never got to this line" only if the message was written to `stderr`, or if a `fflush` came after it. Better still: ask the debugger. It knows the line.
:::

::: mistake The same output twice after fork
On Linux, a program can create a copy of itself, which then goes on by itself (with `fork`, see Part 15). Its memory is copied as well, and with it the waiting room with everything that is in it. Later, both empty it.

**What you see:** lines appear twice, but only if the output goes into a file.

**Why:** on the terminal, the buffer was already empty because of the `\n`. In the file, not.

**Fixed:** `fflush(NULL);` directly before `fork()`.

**How to avoid it:** always empty everything before copying a process.
:::

Some shorter ones:

- **`fflush(stdin)`.** Undefined. Read the rest of the line.
- **Mixing `printf` and `write`** on the same output. `write` (POSIX) goes directly to the operating system, past the waiting room. Then the order is wrong.
- **`setvbuf` after the first `printf`.** Too late. The behaviour is undefined.
- **Giving `setvbuf` a local array as the buffer.** When the function ends, the array is gone. If the stream is still open then, it writes into memory that no longer belongs to it.
- **A progress bar without `fflush`.** Nothing appears for a long time, and then everything at once.

::: wondering
**Why does `scanf` make the question appear, although there is no `fflush`?** Many libraries empty `stdout` when they read from the keyboard, if both are a terminal. The standard recommends this, but does not guarantee it. Write the `fflush`, and you are on the safe side.

**How large is the buffer?** `BUFSIZ` is the usual size, often 8192 bytes. For files, the C library of Linux mostly takes 4096 bytes, because the disk is also divided into pieces of this size.

**Does the buffer cost memory for every open file?** Yes, it is created at the first access. With a thousand open files, that is several megabytes.
:::

::: tip Watch it live
Open a second terminal. There, `tail -f run.log` shows a file, and waits for new lines, until you press Ctrl+C. With it, you see immediately whether your program really writes line by line, or whether nothing comes for a long time, and then a whole block. The command `stdbuf -oL ./program` starts a program with a line-buffered `stdout` (`-o` for output, `L` for line), without compiling it again.
:::

::: bug-story Twenty years of asking wrongly
PostgreSQL is one of the most careful databases in the world. When it says "stored", it has called `fsync` before that, and waited until the operating system has confirmed: everything is on the disk.

In 2018, Craig Ringer, one of its developers, reported a case in which data had been lost all the same. It went like this:

1. The database wrote its data. As you know, it was then in the buffer of the operating system.
2. The database called `fsync`. While writing to the disk, there was an error, and `fsync` reported it.
3. The database tried again. That seems sensible. The second `fsync` reported success. So the database believed that everything was on the disk.

But it was not. After the first error, Linux no longer regarded this data as "still to be written". So the second call had nothing to do, and nothing went wrong. The data never reached the disk, and nobody was told a second time.

The database had believed that one may simply repeat `fsync` after an error. Nobody had ever promised this. It had been like this for many years, and other programs had the same mistake. The discussion about it is known as "fsyncgate". Today, PostgreSQL does not try again. It stops at once. Before each change, it writes into a second file, its log, what it is going to do. So at the next start, it can repeat the last changes from this log.

So the last buffer of all can fail, too. And sometimes, a return value tells the truth only once.
:::

## What happens at the end of the program [Deeper]

The order at a normal end is fixed: first the functions that were registered with `atexit`, the last one first. Then all streams are emptied and closed. Then the temporary files are deleted that the program has created with the function `tmpfile`. Only after that does the operating system take over.

There are several ways to end a program, and they differ exactly in this. (`_Exit` and `quick_exit` end it at once, nearly without clearing up. One hardly ever needs them.)

| Way | `atexit` functions | Buffers are emptied |
|---|---|---|
| `return` from `main`, `exit(n)` | yes | yes |
| `quick_exit(n)` | only those from `at_quick_exit` | no |
| `_Exit(n)` | no | no |
| `abort()`, crash | no | no |

For `abort`, the standard leaves it to the implementation whether the buffers are emptied. With glibc, they are not.

## The exact rules [Expert]

- For `stderr`, the standard only demands that it is not fully buffered. (In practice, it has no buffer.) `stdin` and `stdout` may be fully buffered only if it is certain that they do not lead to a terminal or something similar.
- What "line buffered" means in detail can be different in each C library (implementation-defined).
- A memory area handed over to `setvbuf` must live until the stream has been closed. Its content must not be touched by you.
- `setbuf(stream, buffer)` is an older, simpler form. With `NULL`, it switches off the buffer. Otherwise, the array must have `BUFSIZ` bytes.
- After writing, `fflush`, `rewind` or `fseek` is needed before you read from the same stream.
- For texts of `wchar_t`, there are functions of their own, for example `wprintf`. The first call decides whether a stream is for normal characters or for wide ones. After that, functions of the other kind must not be used. `fwide(stream, 0)` tells you which kind it is, and `freopen` opens the stream anew without a decision.
- `fsync(fileno(file))` needs a `fflush(file)` before it. Otherwise, the data is still in the first buffer.

## Exercises [Core]

Save your answers in `my-work/09-17/`, and check them from there with
`python3 ../../tools/try.py 09-17 1`.

::: exercise 1 Predict, then change
The program writes to a file. In between, it opens the same file a second time for reading, and counts the bytes that have really arrived. What does it print?

```c file=ex1-start.c
#include <stdio.h>

/* How many bytes are in the file, as somebody else sees it? */
static int bytes_in(const char *name)
{
    FILE *file = fopen(name, "r");
    int count = 0;

    if (file == NULL) {
        return -1;
    }
    while (fgetc(file) != EOF) {
        count++;
    }
    fclose(file);
    return count;
}

int main(void)
{
    FILE *out = fopen("ex1.tmp", "w");

    if (out == NULL) {
        return 1;
    }
    printf("%d\n", bytes_in("ex1.tmp"));
    fputs("12345\n", out);
    printf("%d\n", bytes_in("ex1.tmp"));
    fflush(out);
    printf("%d\n", bytes_in("ex1.tmp"));
    fputs("67890\n", out);
    printf("%d\n", bytes_in("ex1.tmp"));
    fclose(out);
    printf("%d\n", bytes_in("ex1.tmp"));
    remove("ex1.tmp");
    return 0;
}
```

```output for=ex1-start.c predict
0
0
6
6
12
```

Save it as `ex1.c`. Add one line directly after the check for `NULL`, so that the output becomes 0, 6, 6, 12, 12.

::: hint
For a file, the buffer is only emptied when it is full. A `\n` plays no role.
:::

::: hint
Unless you change this with `setvbuf`.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

/* How many bytes are in the file, as somebody else sees it? */
static int bytes_in(const char *name)
{
    FILE *file = fopen(name, "r");
    int count = 0;

    if (file == NULL) {
        return -1;
    }
    while (fgetc(file) != EOF) {
        count++;
    }
    fclose(file);
    return count;
}

int main(void)
{
    FILE *out = fopen("ex1.tmp", "w");

    if (out == NULL) {
        return 1;
    }
    setvbuf(out, NULL, _IOLBF, BUFSIZ);
    printf("%d\n", bytes_in("ex1.tmp"));
    fputs("12345\n", out);
    printf("%d\n", bytes_in("ex1.tmp"));
    fflush(out);
    printf("%d\n", bytes_in("ex1.tmp"));
    fputs("67890\n", out);
    printf("%d\n", bytes_in("ex1.tmp"));
    fclose(out);
    printf("%d\n", bytes_in("ex1.tmp"));
    remove("ex1.tmp");
    return 0;
}
```

```output for=ex1.c
0
6
6
12
12
```

Line by line: at each `\n`, everything goes out.
:::
:::

::: exercise 2 Complete your own buffer
Build the waiting room yourself. `struct out` collects characters, and hands them over to `deliver` only in packets. Complete `out_flush` and `out_char`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>
#include <stddef.h>

enum { ROOM = 8 };

struct out {
    char buffer[ROOM];
    size_t used;
};

/* This is the expensive call. It must happen as rarely as possible. */
static void deliver(const char *data, size_t size)
{
    printf("[%.*s]", (int)size, data);
}

/* Hands over what is waiting. If nothing is waiting, it does nothing. */
static void out_flush(struct out *o)
{
    /* your code here */
}

/* Stores one character. If the buffer is full, everything is handed over. */
static void out_char(struct out *o, char c)
{
    /* your code here */
}

int main(void)
{
    struct out o = {.used = 0};

    for (const char *p = "The quick brown fox"; *p != '\0'; p++) {
        out_char(&o, *p);
    }
    out_flush(&o);
    out_flush(&o);
    printf("\n");
    return 0;
}
```

The output should be `[The quic][k brown ][fox]`.

::: hint
In `out_char`: store, count, and if it is full now, `out_flush`.
:::

::: hint
After handing over, `used` is 0 again.
:::

::: solution
```c file=ex2.c
#include <stdio.h>
#include <stddef.h>

enum { ROOM = 8 };

struct out {
    char buffer[ROOM];
    size_t used;
};

/* This is the expensive call. It must happen as rarely as possible. */
static void deliver(const char *data, size_t size)
{
    printf("[%.*s]", (int)size, data);
}

/* Hands over what is waiting. If nothing is waiting, it does nothing. */
static void out_flush(struct out *o)
{
    if (o->used > 0) {
        deliver(o->buffer, o->used);
        o->used = 0;
    }
}

/* Stores one character. If the buffer is full, everything is handed over. */
static void out_char(struct out *o, char c)
{
    o->buffer[o->used] = c;
    o->used++;
    if (o->used == ROOM) {
        out_flush(o);
    }
}

int main(void)
{
    struct out o = {.used = 0};

    for (const char *p = "The quick brown fox"; *p != '\0'; p++) {
        out_char(&o, *p);
    }
    out_flush(&o);
    out_flush(&o);
    printf("\n");
    return 0;
}
```

```output for=ex2.c
[The quic][k brown ][fox]
```

This is the core of every `stdio` library, and exactly what one writes for the serial interface of a chip.
:::
:::

::: exercise 3 Repair the log
The program writes three lines into a log file. Then `show` reads this file and prints what has really arrived in it: all three lines should be there. The question `Ready? ` should appear before the answer. At the end, the program stops with `_Exit(0)`, which does not empty any buffer. This stands for a crash.

There are three mistakes. The third one only shows if the output goes into a file. So test it with `./ex3 > all.txt 2>&1`, and look at the result with `cat all.txt`. Save the program as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <stdlib.h>

static void log_line(FILE *log, const char *text)
{
    fprintf(log, "%s\n", text);
}

/* Prints the content of the file. */
static void show(const char *name)
{
    FILE *file = fopen(name, "r");
    char line[80] = "";

    while (file != NULL && fgets(line, sizeof line, file) != NULL) {
        printf("%s", line);
    }
    if (file != NULL) {
        fclose(file);
    }
}

int main(void)
{
    FILE *log = fopen("ex3.tmp", "w");

    if (log == NULL) {
        return 1;
    }
    log_line(log, "started");
    printf("Ready? ");
    fflush(stdin);
    fprintf(stderr, "(yes)\n");
    log_line(log, "answered");
    log_line(log, "crash");

    show("ex3.tmp");
    remove("ex3.tmp");
    _Exit(0);
}
```

The output should be:

```
Ready? (yes)
started
answered
crash
```

::: hint
Which `fflush` is undefined, and which one was meant?
:::

::: hint
Where must a log line be handed over? And what else is still waiting when `_Exit` comes, if the output goes into a file?
:::

::: solution
```c file=ex3.c
#include <stdio.h>
#include <stdlib.h>

static void log_line(FILE *log, const char *text)
{
    fprintf(log, "%s\n", text);
    fflush(log);
}

/* Prints the content of the file. */
static void show(const char *name)
{
    FILE *file = fopen(name, "r");
    char line[80] = "";

    while (file != NULL && fgets(line, sizeof line, file) != NULL) {
        printf("%s", line);
    }
    if (file != NULL) {
        fclose(file);
    }
}

int main(void)
{
    FILE *log = fopen("ex3.tmp", "w");

    if (log == NULL) {
        return 1;
    }
    log_line(log, "started");
    printf("Ready? ");
    fflush(stdout);
    fprintf(stderr, "(yes)\n");
    log_line(log, "answered");
    log_line(log, "crash");

    show("ex3.tmp");
    remove("ex3.tmp");
    fflush(stdout);
    _Exit(0);
}
```

```output for=ex3.c
Ready? (yes)
started
answered
crash
```

The three: no `fflush` in `log_line`, `stdin` in place of `stdout`, and no `fflush` before `_Exit`. On a terminal, the last one does not show, because every line ends with `\n`.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that compares the three kinds of buffering. It simulates a stream: the characters come from the standard input, up to its end. For each kind, it counts how many times data would be handed over:

- *none*: for each character
- *line*: at each `\n`, and when the buffer is full
- *full*: only when the buffer is full

At the end, whatever is left is handed over once more. The size of the buffer is given as an argument (1 to 1000).

```
$ printf 'one\ntwo\nthree four five\n' | ./ex4 10
none 24
line 4
full 3
```

::: hint
Three structures with `used` and `flushes`, and for each character, treat all three.
:::

::: hint
For *line*: "full" and "newline" can happen at the same character. Then it is only handed over once.
:::

::: solution
```c file=ex4.c args="10" input="one\ntwo\nthree four five\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct counter {
    const char *name;
    long used;
    long flushes;
};

static void add(struct counter *c, bool flush_now)
{
    c->used++;
    if (flush_now) {
        c->flushes++;
        c->used = 0;
    }
}

int main(int argc, char *argv[])
{
    struct counter none = {.name = "none"};
    struct counter line = {.name = "line"};
    struct counter full = {.name = "full"};
    const struct counter *all[] = {&none, &line, &full};
    long size = argc == 2 ? strtol(argv[1], NULL, 10) : 0;

    if (size < 1 || size > 1000) {
        fprintf(stderr, "Usage: ex4 size (1 to 1000)\n");
        return 1;
    }
    for (int c = getchar(); c != EOF; c = getchar()) {
        add(&none, true);
        add(&line, c == '\n' || line.used + 1 == size);
        add(&full, full.used + 1 == size);
    }
    for (int i = 0; i < 3; i++) {
        long rest = all[i]->used > 0 ? 1 : 0;

        printf("%s %ld\n", all[i]->name, all[i]->flushes + rest);
    }
    return 0;
}
```

```output for=ex4.c
one
two
three four five
none 24
line 4
full 3
```

```output for=ex4.c args="1000" input="one\ntwo\n"
one
two
none 8
line 2
full 1
```

```output for=ex4.c args="1" input="ab"
ab
none 3
line 3
full 3
```

With a real buffer of 4096 bytes, the difference is even much larger.
:::
:::

::: challenge 5 Your own stream for reading
Write a small module for reading with your own buffer, all in one file. The "expensive" source is a function that hands back at most `size` bytes, sometimes fewer, and 0 at the end:

```c part
typedef size_t Source(void *context, char *buffer, size_t size);
```

Write:

- `struct reader` with the source, its context, a buffer of 16 bytes, a position and a fill level
- `int reader_char(struct reader *r)`: the next character, or `EOF`
- `bool reader_line(struct reader *r, char *line, size_t size)`: like `fgets`, but without the newline. Lines that are too long are cut off, and the rest is thrown away. `false` at the end.

(`Source` is the name of the function type, so the member is `Source *source;`.) As a source, take a text that is delivered in pieces of at most 7 bytes. Count its calls. For the text `"first line\nsecond, a longer line\n\nlast"` and lines of at most 15 characters:

```
[first line]
[second, a longe]
[]
[last]
7 calls
```

::: hint
In `reader_char`: if the position has reached the fill level, call the source again. If it delivers 0, it is the end. Remember the end, so that the source is not called again after it.
:::

::: hint
In `reader_line`: `false` only if there was no character at all before the end. The last line has no newline here.
:::

::: solution
```c file=ex5.c
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef size_t Source(void *context, char *buffer, size_t size);

struct reader {
    Source *source;
    void *context;
    char buffer[16];
    size_t position;
    size_t filled;
    bool ended;
};

static int reader_char(struct reader *r)
{
    if (r->position == r->filled) {
        if (!r->ended) {
            r->filled = r->source(r->context, r->buffer, sizeof r->buffer);
            r->position = 0;
            r->ended = r->filled == 0;
        }
        if (r->ended) {
            return EOF;
        }
    }
    r->position++;
    return (unsigned char)r->buffer[r->position - 1];
}

/* Like fgets, but without the newline. Too long lines are cut off. */
static bool reader_line(struct reader *r, char *line, size_t size)
{
    size_t used = 0;
    int c = reader_char(r);

    if (c == EOF) {
        return false;
    }
    while (c != EOF && c != '\n') {
        if (used + 1 < size) {
            line[used] = (char)c;
            used++;
        }
        c = reader_char(r);
    }
    line[used] = '\0';
    return true;
}

/* A source for testing: a text, delivered in small pieces. */
struct text_source {
    const char *rest;
    int calls;
};

static size_t text_read(void *context, char *buffer, size_t size)
{
    struct text_source *t = context;
    size_t length = strlen(t->rest);

    if (length > 7) {
        length = 7;
    }
    if (length > size) {
        length = size;
    }
    memcpy(buffer, t->rest, length);
    t->rest += length;
    t->calls++;
    return length;
}

int main(void)
{
    struct text_source text = {.rest = "first line\nsecond, a longer line\n\nlast"};
    struct reader r = {.source = text_read, .context = &text};
    char line[16] = "";

    while (reader_line(&r, line, sizeof line)) {
        printf("[%s]\n", line);
    }
    printf("%d calls\n", text.calls);
    return 0;
}
```

```output for=ex5.c
[first line]
[second, a longe]
[]
[last]
7 calls
```

With another source, the same reader works for a file, a serial cable or a network connection. The buffer does not know where the data comes from. That is the whole secret of `FILE`.
:::
:::

## Quiz [Core]

```quiz
Q: Why does the C library buffer the output?
- [ ] So that it can be corrected before printing :: Nobody corrects anything there.
- [x] Because one large call of the operating system is much cheaper than many small ones :: Yes.
- [ ] Because files can only be written line by line :: They can be written byte by byte.
why: Collect first, and then go once.

Q: `./program > file.txt` crashes, and the file is empty, although there was a `printf` before the crash. Why?
- [ ] `printf` does not work with files :: It does not even know where its output goes.
- [x] The text was still in the buffer, and disappeared with the program :: Yes.
- [ ] The operating system has deleted the file :: It never got the data.
why: Into a file, the output is fully buffered, and a newline does not help.

Q: Which of these does *not* empty the buffer?
- [ ] `return 0;` from `main` :: At the normal end, all streams are emptied.
- [x] `abort()` :: Yes, not with glibc. The program ends without clearing up.
- [ ] `fclose(file)` :: Closing empties it first.
why: Only a normal end clears up.

Q: You have called `fflush`. Is the data safe on the disk?
- [ ] Yes, in any case :: There is one more buffer behind it.
- [x] It survives a crash of the program, but not necessarily a power failure :: Yes. For this, `fsync` is needed.
- [ ] No, `fflush` does nothing with files :: It hands the data over to the operating system.
why: Two waiting rooms, one behind the other.
```

## Summary [Core]

::: summary
- `printf` writes into a buffer. The data only goes on when this is emptied.
- On a terminal, `stdout` is emptied at each `\n`. In a file or a pipe, only when it is full. `stderr` has no buffer.
- `fflush`, `fclose` and a normal end empty it. A crash does not.
- `fflush` after questions, before risky things, and after log lines. Never `fflush(stdin)`.
- `setvbuf` changes the kind of buffering, directly after opening.
- After `fflush`, the operating system has the data. Only after `fsync` does the disk have it.

| To do this | Write this |
|---|---|
| hand over now | `fflush(stdout);` |
| everything | `fflush(NULL);` |
| line by line | `setvbuf(log, NULL, _IOLBF, BUFSIZ);` |
| no buffer | `setvbuf(stdout, NULL, _IONBF, 0);` |
| messages when searching | `fprintf(stderr, ...)` |
| safely onto the disk | `fflush(f); fsync(fileno(f));` (POSIX, `unistd.h`; `fileno` gives the number of the file for the operating system) |
:::

All files until now have consisted of text: digits, letters, lines. But a picture, a piece of music or a program is something else: raw bytes, without lines. And up to now, you could only read from the front to the back. In the next chapter, you jump around in files.
