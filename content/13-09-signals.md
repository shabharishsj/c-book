# Signals

A program has been calculating for three hours. Then somebody presses Ctrl+C, and it is gone, with everything that it had found out. Could it not at least have written down its results first?

It could. It only has to be prepared:

```c file=work.c part
#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t stop = 0;

static void on_stop(int signal_number)
{
    (void)signal_number;
    stop = 1;
}

int main(void)
{
    long rounds = 0;

    signal(SIGINT, on_stop);            /* Ctrl+C */
    signal(SIGTERM, on_stop);           /* "please end", for example when shutting down */
    printf("working\n");
    fflush(stdout);
    while (!stop && rounds < 2000000000) {
        rounds++;                       /* the work */
    }
    printf("results saved\n");
    return 0;
}
```

In this experiment, no person presses a key. Another command sends a similar message: `kill -TERM` asks a program to end. (The name `kill` sounds worse than it is.) The loop only plays the work, and the last `printf` plays the saving. (`&` starts the program in the background, `$!` is its number, and `wait` waits until it has ended.)

```console
$ gcc -std=c17 -O0 work.c -o work
$ ./work & sleep 0.2; kill -TERM $!; wait $!; echo "exit status $?"
working
results saved
exit status 0
```

The program was interrupted in the middle of its loop. It noticed that, finished its round, and ended in an orderly way. The function `on_stop` does nothing but store a 1, and this is no accident. In a function like this, nearly everything is forbidden. In this chapter, you see why.

::: goals
- React to Ctrl+C and to the request to end
- Explain what `volatile sig_atomic_t` is good for
- Name the few things that a handler may do in standard C
- Know the traps of `signal`, among them one that depends on the compiler option
:::

## A message from outside [Core]

A **signal** is a short message to a running program. It contains nothing but a number. It can come from different sides:

| Signal | Who sends it, and why | Without preparation |
|---|---|---|
| `SIGINT` | Ctrl+C in the terminal ("interrupt") | the program ends |
| `SIGTERM` | another program: "please end" (number 15) | the program ends |
| `SIGSEGV` | the system: forbidden access to memory (number 11) | crash |
| `SIGFPE` | the system: for example an integer division by 0 | crash |
| `SIGILL` | the system: an instruction that does not exist | crash |
| `SIGABRT` | the program itself, with `abort()`, or a failed `assert` | crash |

These six belong to standard C. Linux has many more, such as `SIGALRM` for a timer. `kill -l` lists all of them.

With `signal(SIGINT, on_stop);`, you say: "If this signal comes, call my function." Such a function is called a **signal handler**. In place of a function, you can also give:

- `SIG_IGN`: ignore it
- `SIG_DFL`: as it was at the beginning ("default")

And with `raise(SIGINT)`, a program sends a signal to *itself*. This is practical for trying things out, because then the moment is fixed.

One signal cannot be caught: `SIGKILL`, number 9. `kill -9` ends each program at once, without asking it. This is on purpose, so that nobody can write a program that never lets itself be ended.

::: mental-model A tap on the shoulder
You are sitting at your desk, and writing a sentence. Somebody taps you on the shoulder. You stop in the middle of the sentence, perhaps in the middle of a *word*, listen, and then go on writing exactly where you were.

What can you do sensibly at such a moment? Write a note: "Ada was here, call back." What you should *not* do: clear up your desk. You are in the middle of something, and half of the papers lie in your hand.

That is why the handler only makes a note. When you have finished the sentence, you look at your notes, and do what is necessary.

**Where this breaks down:** a person can say "one moment, please". A program is not asked. The handler runs between any two instructions of the machine.
:::

## The note: volatile sig_atomic_t [Core]

Each part of this declaration has a reason:

```c part
static volatile sig_atomic_t stop = 0;
```

- **`volatile`**: the loop in `main` never changes `stop`. Without the word, the compiler would look only once. You have seen this in [What the optimiser may do](09-02-what-the-optimiser-may-do.md) and in [Volatile](13-07-volatile.md).
- **`sig_atomic_t`**: a whole-number type that is always written in *one* step. With a larger type, the signal could come when only half of the number has been written. The standard only promises room for small numbers, up to 127. On Linux, it is an `int`.
- **`static`**, outside of all functions: the handler gets only the number of the signal. So handler and `main` can meet only in a global variable.

And this is nearly everything that a handler may do in standard C. If the signal came from outside, there are only these possibilities:

| Allowed in a handler | |
|---|---|
| write a value into a `volatile sig_atomic_t` | the usual way |
| use certain atomic variables | see [Atomics](13-13-atomics.md) |
| call `signal` for *this* signal | "call me next time as well" |
| call `abort` or `_Exit` | end at once, without tidying up (see [Ending a program](10-08-ending-a-program.md)) |

Everything else is undefined behaviour. **No `printf`, no `malloc`, no `exit`**, and not even *reading* another global variable.

(Two remarks for careful readers. Counting with `count++` in a handler also *reads* the variable, so it goes a little beyond the text of the standard. On all usual systems, it works, as long as only the handler changes the variable, and we use it in this chapter. And if a program sends the signal to *itself* with `raise`, the standard allows more, because then the moment is known. In our examples, `raise` stands in for a person at the keyboard. So we keep to the strict rules.)

```flow alt="A signal arrives. The handler writes a note, and returns. The program goes on exactly where it was. At a quiet place, main looks at the note. Is there something? Yes: now everything is allowed: print, save, free, end. No: go on working."
A signal arrives, at any moment -> The handler writes a note, and returns -> The program goes on exactly where it was -> At a quiet place, `main` looks: is there a note?
At a quiet place, `main` looks: is there a note? -yes-> Now everything is allowed: print, save, tidy up [good]
At a quiet place, `main` looks: is there a note? -no-> Go on working
```

```quiz
Q: A handler for Ctrl+C contains `save_results(); exit(0);`. In all tests, it works. What do you think of it?
- [ ] It is right, since nothing comes after it :: The program was interrupted at any place, for example in the middle of writing the results.
- [x] It is a mistake that only shows itself if the signal comes at an unfavourable moment :: Yes. In the tests, this hardly ever happens.
- [ ] `exit` is allowed, only `save_results` is not :: `exit` calls functions and empties buffers. It is not on the list either.
why: The handler does not know what was going on at that moment.
```

## Why so little? [Core]

A small experiment shows the danger. The program keeps a sum and a number, and both belong together. With `raise`, we let the signal come exactly at the worst moment, between two lines:

```c file=between.c part
#include <signal.h>
#include <stdio.h>

static int total = 40;          /* four values of 10 */
static int count = 4;

static void on_signal(int signal_number)
{
    (void)signal_number;
    printf("average %d\n", total / count);      /* reads globals, and calls printf */
}

int main(void)
{
    signal(SIGINT, on_signal);

    /* add another value of 10 */
    total += 10;
    raise(SIGINT);              /* here, the signal arrives */
    count++;

    printf("average %d\n", total / count);
    return 0;
}
```

```console
$ gcc -std=c17 between.c -o between && ./between
average 12
average 10
```

All values are 10, and the handler calculates 12. (Because of `raise`, this program is even allowed. With a real Ctrl+C, it would be undefined.) The data was in a *half-finished* state. In your own program, you could perhaps still look out for this. But `malloc` also has such half-finished states: it takes a piece out of a list, and for a moment, the list is not in order. If the signal comes just then, and the handler calls `malloc`, or `printf`, which may use `malloc`, it works with a damaged list.

Functions that may be called in a handler are called **async-signal-safe**. In POSIX, there is a list of them (`man 7 signal-safety`). `write` is on it, and `printf` and `malloc` are not.

::: bug-story The mistake that came back
OpenSSH is the program with which administrators all over the world log in to distant computers. If somebody connects, and does not log in within a certain time, usually two minutes, the server ends the connection. For this, it uses a timer, which sends the signal `SIGALRM`.

In 2006, somebody noticed that the handler for this signal did too much. It called functions that are not allowed there. The mistake was repaired with a few lines: in the handler, the program now ended at once. (The server has a separate process, a running copy of the program, for each connection. Only this one ended.)

In October 2020, somebody rearranged the code for the log. In doing so, just this protection was removed by accident. Again, the handler wrote a message with `syslog`, and `syslog` uses `malloc`.

Nobody noticed it for nearly four years. On 1 July 2024, the company Qualys showed what one can do with it. An attacker connects again and again, does not log in, and arranges things so that the signal arrives just when the server is in the middle of `malloc` or `free`. Then `malloc` works with a damaged list, and writes to places that the attacker has prepared. With much patience, this can be used to run code of their own. In the laboratory, this took six to eight hours on average. After that, the attacker had complete control of the computer, without any password. According to Qualys, more than 14 million servers on the internet were possibly affected.

The mistake got the name *regreSSHion*, because it was a "regression": something that had already been repaired came back. A test for the old mistake would perhaps have helped, and a comment above the protecting lines as well: "must stay here, because we are in a handler".
:::

::: tip Three lines are enough
If your handler has more than three lines, stop and think. Write the note, and nothing else. All the interesting things happen in `main`.
:::

## Traps of signal [Core]

`signal` is the oldest and simplest way, and it is the only one in standard C. It leaves important questions open. The most unpleasant one: does the handler still hold after the *first* signal?

```c file=twice.c part
#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t count = 0;

static void on_signal(int signal_number)
{
    (void)signal_number;
    count++;
}

int main(void)
{
    signal(SIGINT, on_signal);
    raise(SIGINT);
    printf("first: %d\n", (int)count);
    fflush(stdout);
    raise(SIGINT);
    printf("second: %d\n", (int)count);
    return 0;
}
```

```console
$ gcc -std=c17 twice.c -o twice && ./twice; echo "exit status $?"
first: 1
exit status 130
$ gcc -std=gnu17 twice.c -o twice && ./twice; echo "exit status $?"
first: 1
second: 2
exit status 0
```

The same file, the same library, only another option. How can an option of the compiler change that? The header `<signal.h>` looks at it, and turns the name `signal` into one of two different functions of the library. With `-std=c17`, it is the one that behaves like the oldest Unix systems: before the handler is called, this signal is set back to `SIG_DFL`. The second Ctrl+C then ends the program at once. (130 is 128 + 2, and `SIGINT` has the number 2.) With `-std=gnu17`, the handler stays.

Both are allowed. The standard says that it is implementation-defined. If you want to be certain, let the handler register itself again as its first action. This is one of the few permitted calls:

```c file=again.c
#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t count = 0;

static void on_signal(int signal_number)
{
    signal(signal_number, on_signal);   /* for the next time */
    count++;
}

int main(void)
{
    signal(SIGINT, on_signal);
    raise(SIGINT);
    raise(SIGINT);
    raise(SIGINT);
    printf("%d\n", (int)count);
    return 0;
}
```

```output for=again.c
3
```

A small gap remains: between the start of the handler and this line, the next signal could already arrive. On Linux, one therefore uses `sigaction` in real programs. It has no such gaps, and answers all open questions. It belongs to POSIX, and is the subject of [Handling signals properly](15-06-handling-signals-properly.md).

And sometimes, a second Ctrl+C that ends the program at once is just what one *wants*. If tidying up takes too long, the user can still get out.

::: in-firmware Interrupts are the big sisters of signals
On a chip, there is no operating system that sends signals. But there are **interrupts**: a key is pressed, a character has arrived, a timer has run out. The hardware interrupts the program between two instructions, and calls a function.

The most important rules of this chapter hold there as well: as short as possible, only a note, `volatile`, and no `printf`. There is even more need for them, because interrupts come thousands of times per second. Whoever has understood signals has already learned the most difficult part of interrupts. You write them in [Interrupt basics](16-13-interrupt-basics.md).
:::

## Mistakes everyone makes [Core]

::: mistake The handler that repairs a crash
```c file=repair.c part
#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t crashes = 0;

static void on_crash(int signal_number)
{
    (void)signal_number;
    crashes++;                          /* noticed! And now go on */
}

int main(void)
{
    int *p = NULL;

    signal(SIGSEGV, on_crash);
    *p = 5;
    printf("still alive\n");
    return 0;
}
```

```console match="exit status 139[\s\S]*exit status 124"
$ gcc -std=c17 repair.c -o repair && ./repair; echo "exit status $?"
bash: line 1:   668 Segmentation fault         ./repair
exit status 139
$ gcc -std=gnu17 repair.c -o repair && timeout 1 ./repair; echo "exit status $?"
exit status 124
```

**What you see:** "still alive" never appears. With `-std=c17`, the program crashes, and with `-std=gnu17`, it hangs. (`timeout` ends it after a second, with 124.)

**Why:** after the handler, the program goes on *where it was*: at the same instruction. It crashes again. With `-std=gnu17`, the handler is called again, and so on for ever. With `-std=c17`, the handler was reset, so the second time, the system ends the program. If a handler returns after a real `SIGSEGV`, `SIGFPE` or `SIGILL`, the behaviour is undefined.

**How to avoid it:** such a handler may only say goodbye, and must then end the program, as in [After the crash](12-03-after-the-crash.md). A crash cannot be repaired. Only its cause can.
:::

::: mistake The note that nobody reads
```c part
while (read_line(line)) {           /* our own function. Waits for the user. */
    if (stop) {
        break;
    }
    work(line);
}
```

**What you see:** the user presses Ctrl+C, and nothing happens. Only when they press Enter does the program end. (On Linux, this is so with `-std=gnu17`. With `-std=c17`, the reading is broken off, and looks like the end of the input.)

**Why:** the program is waiting in `read_line`. The handler has made its note, but nobody looks at it.

**How to avoid it:** think about where your program *waits*. Whether a signal ends the waiting depends on the system. With `sigaction`, one can choose it.
:::

Some shorter ones:

- **`int` in place of `volatile sig_atomic_t`.** It usually works without the optimiser, and hangs with it.
- **Relying on the number of signals.** The system only remembers *that* a signal is waiting, and not how many of the same kind. If five arrive while the program cannot run, the handler may be called only once.
- **Changing `errno` in the handler.** This concerns handlers that call functions such as `write`, as POSIX allows. `main` may be just about to look at `errno`. So the handler must store the old value first, and put it back at the end.
- **`signal(SIGKILL, ...)`.** It returns `SIG_ERR`. This one cannot be caught.

::: wondering
**Does `signal` return something?** Yes, the handler that was there before, or `SIG_ERR` if it did not work. So one can put the old one back later.

**What does the strange prototype of `signal` mean?** `void (*signal(int sig, void (*handler)(int)))(int);` It is a function that gets a number and a pointer to a function, and returns such a pointer. In [Reading declarations](06-07-reading-declarations.md), you learned how to take it apart.

**Can I use a signal for sending data from one program to another?** A signal carries only its number, and some of them get lost. In Part 15, you learn better ways.
:::

## The gap between looking and waiting [Deeper]

This loop is meant to sleep until a signal arrives (`pause` belongs to POSIX, and waits for any signal):

```c part
while (!stop) {
    pause();
}
```

It has a mistake that shows itself very rarely. If the signal arrives *after* `!stop` was checked, but *before* `pause` begins, the note is made, and nobody looks. Then `pause` waits for a signal that has already been there.

Two steps that belong together, and something comes in between: you have already seen this pattern with `visitors++`. It is called a **race**, because the result depends on who is faster. For this case, POSIX has `sigsuspend`, which does both in one step. Remember the pattern. In the chapters about threads, it comes up at every corner.

## The exact rules [Expert]

- The rules for handlers stand in 7.14.1.1. The strict limits hold for signals that do *not* come from `abort` or `raise`. If the signal comes from one of these two, only calling `raise` in the handler is forbidden.
- What the default is, whether other signals are held back while a handler is running, and which further signals exist: all of this is implementation-defined.
- In a program with several threads, using `signal` is undefined in standard C. POSIX describes it.
- At the start of a program, each signal is set to `SIG_DFL` or `SIG_IGN`, depending on the system. A program that is started with `nohup`, for example, ignores `SIGHUP`. So a careful program checks: `if (signal(SIGINT, SIG_IGN) != SIG_IGN) { signal(SIGINT, on_stop); }`. If somebody has started it so that Ctrl+C is ignored, this remains so.
- If a program ends because of a signal, the shell reports 128 plus its number. If it catches the signal, and ends by itself, it has to decide what it reports. If its work is not complete, `return EXIT_FAILURE;` tells the shell so. Our `work.c` should do that as well.

## Exercises [Core]

Save your answers in `my-work/13-09/`, and check them from there with
`python3 ../../tools/try.py 13-09 1`. All of them send the signals to themselves, with `raise`.

::: exercise 1 Predict, then react
What does this program print?

```c file=ex1-start.c
#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t stop = 0;

static void on_stop(int signal_number)
{
    (void)signal_number;
    stop = 1;
}

int main(void)
{
    signal(SIGTERM, on_stop);
    for (int i = 1; i <= 5 && !stop; i++) {
        if (i == 3) {
            raise(SIGTERM);
        }
        printf("page %d\n", i);
    }
    printf("end\n");
    return 0;
}
```

```output for=ex1-start.c predict
page 1
page 2
page 3
end
```

Save it as `ex1.c`, and change it: `SIGTERM` should be ignored, but `SIGINT` should end the loop. The program sends itself `SIGTERM` at page 2, and `SIGINT` at page 4. At the end, in place of `end`, it prints `stopped after page 4` (or `finished` if there was no `SIGINT`).

::: hint
`SIG_IGN` takes the place of a handler.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t stop = 0;

static void on_stop(int signal_number)
{
    (void)signal_number;
    stop = 1;
}

int main(void)
{
    int page = 0;

    signal(SIGINT, on_stop);
    signal(SIGTERM, SIG_IGN);
    while (page < 5 && !stop) {
        page++;
        if (page == 2) {
            raise(SIGTERM);
        }
        if (page == 4) {
            raise(SIGINT);
        }
        printf("page %d\n", page);
    }
    if (stop) {
        printf("stopped after page %d\n", page);
    } else {
        printf("finished\n");
    }
    return 0;
}
```

```output for=ex1.c
page 1
page 2
page 3
page 4
stopped after page 4
```

Page 4 is still printed completely, although the signal came before it. This is the point: the program decides itself when it looks.
:::
:::

::: exercise 2 Complete the counter
This program should end only at the *third* `SIGINT`. After each of the first two, it says how many are still missing. Complete the handler, and the reaction in `main`. The program must work with `-std=c17`, where the handler is reset each time. The handler may not print anything. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <signal.h>
#include <stdio.h>

enum { NEEDED = 3 };

static volatile sig_atomic_t presses = 0;

static void on_interrupt(int signal_number)
{
    /* your code here */
    (void)signal_number;
}

int main(void)
{
    int known = 0;

    signal(SIGINT, on_interrupt);
    for (int round = 1; round <= 10; round++) {
        if (round % 2 == 0) {
            raise(SIGINT);              /* somebody presses Ctrl+C */
        }
        if (presses != known) {
            known = presses;
            /* your code here */
        }
    }
    printf("all rounds done\n");
    return 0;
}
```

It should print `2 more to stop`, `1 more to stop` and `stopped in round 6`, and nothing else.

::: hint
First action in the handler: `signal(signal_number, on_interrupt);`
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <signal.h>
#include <stdio.h>

enum { NEEDED = 3 };

static volatile sig_atomic_t presses = 0;

static void on_interrupt(int signal_number)
{
    signal(signal_number, on_interrupt);        /* for the next time */
    presses++;
}

int main(void)
{
    int known = 0;

    signal(SIGINT, on_interrupt);
    for (int round = 1; round <= 10; round++) {
        if (round % 2 == 0) {
            raise(SIGINT);              /* somebody presses Ctrl+C */
        }
        if (presses != known) {
            known = presses;
            if (known >= NEEDED) {
                printf("stopped in round %d\n", round);
                return 0;
            }
            printf("%d more to stop\n", NEEDED - known);
        }
    }
    printf("all rounds done\n");
    return 0;
}
```

```output for=ex2.c
2 more to stop
1 more to stop
stopped in round 6
```

`presses++` in the handler is fine here, although it consists of three steps: nobody else *writes* to this variable, and while the handler for `SIGINT` is running, `main` is standing still.
:::
:::

::: exercise 3 The talkative handler
In this program, the handler does nearly everything that it must not do. Rewrite it so that the handler only makes a note, and `main` does the rest, after it has finished the present line. Two things in the output change by this: the third line is now completely written before the program ends, and so three numbers are counted as saved, and not two. Save the program as `ex3.c`.

```c file=ex3-starter.c starter quiet
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

static int *numbers;
static int count = 0;

static void on_stop(int signal_number)
{
    printf("signal %d, %d numbers saved\n", signal_number, count);
    free(numbers);
    exit(0);
}

int main(void)
{
    numbers = malloc(5 * sizeof *numbers);
    if (numbers == NULL) {
        return EXIT_FAILURE;
    }
    signal(SIGTERM, on_stop);
    while (count < 5) {
        numbers[count] = count * count;
        printf("number %d", numbers[count]);
        if (count == 2) {
            raise(SIGTERM);
        }
        printf(" stored\n");
        count++;
    }
    free(numbers);
    return 0;
}
```

It should print:

```
number 0 stored
number 1 stored
number 4 stored
signal 15, 3 numbers saved
```

::: hint
The note can also be the *number* of the signal. 0 means: none yet.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

static volatile sig_atomic_t received = 0;      /* 0: no signal yet */

static void on_stop(int signal_number)
{
    received = signal_number;
}

int main(void)
{
    int count = 0;
    int *numbers = malloc(5 * sizeof *numbers);

    if (numbers == NULL) {
        return EXIT_FAILURE;
    }
    signal(SIGTERM, on_stop);
    while (count < 5 && received == 0) {
        numbers[count] = count * count;
        printf("number %d", numbers[count]);
        if (count == 2) {
            raise(SIGTERM);
        }
        printf(" stored\n");
        count++;
    }
    if (received != 0) {
        printf("signal %d, %d numbers saved\n", (int)received, count);
    }
    free(numbers);
    return 0;
}
```

```output for=ex3.c
number 0 stored
number 1 stored
number 4 stored
signal 15, 3 numbers saved
```

`numbers` and `count` no longer have to be global. This is a typical side effect: a handler that does little needs to know little.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, a small server without a network. It reads commands from the standard input, one word per line, and has two signals: `SIGTERM` means "end after this command", and `SIGINT` means "read the settings again" (many real servers use `SIGHUP` for this).

| Command | Does |
|---|---|
| `work` | prints `job N`, with N counted from 1 |
| `term` | sends itself `SIGTERM`, and then prints `term sent` |
| `reload` | sends itself `SIGINT`, and then prints `reload sent` |

After *each* command, `main` looks at the notes: if there is one for reloading, it prints `settings read again`, and deletes the note. If there is one for ending, it prints `shutting down after N jobs`, and ends. If the input ends without a signal, it prints `end of input`. Several `reload` must work.

```
work
reload
work
reload
term
work
```

gives

```
job 1
reload sent
settings read again
job 2
reload sent
settings read again
term sent
shutting down after 2 jobs
```

::: hint
One handler is enough for both. It gets the number of the signal.
:::

::: hint
First delete the note for reloading, and *then* read the settings. Why this order?
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="work\nreload\nwork\nreload\nterm\nwork\n"
#include <signal.h>
#include <stdio.h>
#include <string.h>

static volatile sig_atomic_t end_wanted = 0;
static volatile sig_atomic_t reload_wanted = 0;

static void on_signal(int signal_number)
{
    signal(signal_number, on_signal);           /* for the next time */
    if (signal_number == SIGTERM) {
        end_wanted = 1;
    } else {
        reload_wanted = 1;
    }
}

int main(void)
{
    char command[20] = "";
    int jobs = 0;

    signal(SIGTERM, on_signal);
    signal(SIGINT, on_signal);
    while (scanf("%19s", command) == 1) {
        if (strcmp(command, "work") == 0) {
            jobs++;
            printf("job %d\n", jobs);
        } else if (strcmp(command, "term") == 0) {
            raise(SIGTERM);
            printf("term sent\n");
        } else if (strcmp(command, "reload") == 0) {
            raise(SIGINT);
            printf("reload sent\n");
        }
        if (reload_wanted) {
            reload_wanted = 0;                  /* first delete, then act */
            printf("settings read again\n");
        }
        if (end_wanted) {
            printf("shutting down after %d jobs\n", jobs);
            return 0;
        }
    }
    printf("end of input\n");
    return 0;
}
```

```output for=ex4.c
work
job 1
reload
reload sent
settings read again
work
job 2
reload
reload sent
settings read again
term
term sent
shutting down after 2 jobs
```

```output for=ex4.c input="work\n"
work
job 1
end of input
```

Why delete first? If a new signal arrives while the settings are being read, it sets the note again, and they are read once more. In the other order, this second wish would be deleted without having been fulfilled.
:::
:::

::: challenge 5 The inspector of handlers
Write `ex5.c`, a program that examines handlers. The input describes the functions of a program:

```
handler on_stop
function on_stop note save
function save printf fclose
function note
safe write
```

- `handler NAME`: the function NAME is used as a signal handler.
- `function NAME CALLED CALLED ...`: NAME calls these functions. (Perhaps none.)
- `safe NAME`: this function of the library is allowed in handlers.

A function of the library is one for which there is no `function` line. The program prints each function of the library that can be *reached* from a handler, directly or through other functions, and is not safe. One per line, in the order of the alphabet, and each only once. If there is none, it prints `all handlers are fine`. For the example:

```
fclose
printf
```

- At most 100 different names with at most 29 characters each, at most 10 calls per function, and at most 299 characters per line. The lines can come in any order.
- Functions may call each other in a circle.

::: hint
Give each name a number, by looking it up in a table, and adding it if it is new. Then a call is only a pair of numbers.
:::

::: hint
"Reached" is a mark at each name. A function `visit(i)` returns if the mark is already set. Otherwise, it sets it, and visits everything that `i` calls. With this, circles do no harm.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="handler on_stop\nfunction on_stop note save\nfunction save printf fclose\nfunction note\nsafe write\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_NAMES = 100, NAME_SIZE = 30, MAX_CALLS = 10, LINE = 300 };

struct function {
    char name[NAME_SIZE];
    bool is_ours;               /* there is a function line for it */
    bool is_safe;
    bool is_handler;
    bool reached;
    int calls[MAX_CALLS];
    int call_count;
};

struct program {
    struct function list[MAX_NAMES];
    int count;
};

/* The number of this name. Adds it if it is new. */
static int find(struct program *p, const char *name)
{
    for (int i = 0; i < p->count; i++) {
        if (strcmp(p->list[i].name, name) == 0) {
            return i;
        }
    }
    if (p->count == MAX_NAMES) {
        fprintf(stderr, "too many names\n");
        exit(EXIT_FAILURE);
    }
    snprintf(p->list[p->count].name, NAME_SIZE, "%s", name);
    return p->count++;
}

static void read_line(struct program *p, char *line)
{
    const char *what = strtok(line, " \n");
    const char *name = strtok(NULL, " \n");

    if (what == NULL || name == NULL) {
        return;
    }

    struct function *f = &p->list[find(p, name)];

    if (strcmp(what, "handler") == 0) {
        f->is_handler = true;
    } else if (strcmp(what, "safe") == 0) {
        f->is_safe = true;
    } else if (strcmp(what, "function") == 0) {
        f->is_ours = true;
        for (name = strtok(NULL, " \n"); name != NULL && f->call_count < MAX_CALLS;
             name = strtok(NULL, " \n")) {
            f->calls[f->call_count] = find(p, name);
            f->call_count++;
        }
    }
}

static void visit(struct program *p, int i)
{
    struct function *f = &p->list[i];

    if (f->reached) {
        return;                         /* also ends circles */
    }
    f->reached = true;
    for (int k = 0; k < f->call_count; k++) {
        visit(p, f->calls[k]);
    }
}

static int compare(const void *a, const void *b)
{
    const struct function *x = a;
    const struct function *y = b;

    return strcmp(x->name, y->name);
}

int main(void)
{
    static struct program p;
    char line[LINE] = "";
    bool fine = true;

    while (fgets(line, sizeof line, stdin) != NULL) {
        read_line(&p, line);
    }
    for (int i = 0; i < p.count; i++) {
        if (p.list[i].is_handler) {
            visit(&p, i);
        }
    }
    /* From here on, the numbers in calls are no longer valid. */
    qsort(p.list, (size_t)p.count, sizeof p.list[0], compare);
    for (int i = 0; i < p.count; i++) {
        const struct function *f = &p.list[i];

        if (f->reached && !f->is_ours && !f->is_safe) {
            printf("%s\n", f->name);
            fine = false;
        }
    }
    if (fine) {
        printf("all handlers are fine\n");
    }
    return 0;
}
```

```output for=ex5.c
handler on_stop
function on_stop note save
function save printf fclose
function note
safe write
fclose
printf
```

```output for=ex5.c input="safe write\nhandler h\nfunction h a write\nfunction a b\nfunction b a\nfunction main printf\n"
safe write
handler h
function h a write
function a b
function b a
function main printf
all handlers are fine
```

The mistake in OpenSSH was just of this kind: the handler called a function for the log, this one called `syslog`, and this one `malloc`. In the handler itself, one could not see it.
:::
:::

## Quiz [Core]

```quiz
Q: Why does the handler in this chapter only set a variable?
- [ ] Because a handler may have only one line :: Several notes would be allowed.
- [x] Because the program was interrupted at any place, and nobody knows what is half-finished :: Yes. Only a note is always harmless.
- [ ] Because it has no time :: The time is not the main problem here.
why: `main` does the work, at a moment that it chooses itself.

Q: What does `sig_atomic_t` add to `volatile`?
- [x] That the value is written in one step :: Yes. So nobody sees half a number.
- [ ] That several threads may use it :: It is not made for this.
- [ ] That `stop++` is one single step :: It still consists of reading, adding and writing.
why: `volatile` for looking again, `sig_atomic_t` for whole values.

Q: A program with `signal(SIGINT, h);` was built with `-std=c17` on Linux. The user presses Ctrl+C twice. `h` only sets a note. What happens?
- [ ] `h` is called twice :: With `-std=gnu17`, yes.
- [x] `h` is called once, and the second time, the program ends at once :: Yes. The handler is reset, unless it registers itself again.
- [ ] The second one is ignored :: For this, there would have to be `SIG_IGN`.
why: Whether the handler stays is implementation-defined.

Q: Which signal can a program not catch?
- [ ] `SIGSEGV` :: One can catch it. One only cannot go on sensibly afterwards.
- [ ] `SIGTERM` :: It is made for being caught.
- [x] `SIGKILL` :: Yes. So each program can be ended for certain.
why: `kill` asks. `kill -9` does not ask.

Q: What is the first question if somebody shows you a handler with `printf`?
- [ ] Is there a `\n` at the end? :: This is not the problem.
- [x] What happens if the signal arrives in the middle of another `printf` or `malloc`? :: Yes. This is what makes it dangerous.
- [ ] Is the text short enough? :: The length does not matter.
why: `printf` is not async-signal-safe.
```

## Summary [Core]

::: summary
- A signal interrupts the program between any two instructions. After the handler, it goes on where it was.
- The handler makes a note in a `volatile sig_atomic_t`, and `main` does the rest.
- No `printf`, no `malloc`, no `exit` in a handler, and not in the functions that it calls either.
- With `-std=c17` on Linux, a handler set with `signal` holds only once. It can register itself again.
- After a real crash, a handler must not return.
- Two steps with a gap in which something can come: this is a race.

| To do this | Write this |
|---|---|
| the note | `static volatile sig_atomic_t stop = 0;` |
| register a handler | `signal(SIGINT, on_stop);` |
| ignore, or set back | `signal(SIGINT, SIG_IGN);`, `signal(SIGINT, SIG_DFL);` |
| send one to yourself | `raise(SIGINT);` |
| send one to another program | `kill -TERM NUMBER` in the shell |
| keep the handler | `signal(n, handler);` as its first line |
:::

A signal jumps into your program from outside, and comes back to the same place. There is also a jump in the other direction: out of a function that is nested deeply, over all its callers, directly to a place that was marked before. It is called `longjmp`, and has traps of its own.
