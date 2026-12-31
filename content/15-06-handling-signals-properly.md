# Handling signals properly

You have written a service, a program that runs in the background for weeks. When the computer is shut down, the system asks it to end, with the signal `SIGTERM`. You have learned how to deal with that: the handler makes a note, and the main loop looks at it.

But every time you shut down, there is a message: "Waiting for your service to stop ..." After a minute and a half, the system loses patience, and ends your program by force. It has never reached its last lines, in which it was to save the data.

Here is this program in small. It reads its input until the end, or until it is asked to stop. For the test, `sleep 3` stands in front of the pipe. It sends nothing, so our program is waiting in `read` the whole time. In place of the shutdown, we use `timeout -k 1 1`. The last 1 means: after one second, send `SIGTERM`. And `-k 1` means: if the program is still there one second later, send `SIGKILL`, which no program can catch.

```c file=stubborn.c std=gnu17 build-only
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

static volatile sig_atomic_t stop = 0;

static void on_stop(int number)
{
    (void)number;
    stop = 1;
}

int main(void)
{
    char c = 0;

    signal(SIGTERM, on_stop);
    while (!stop && read(STDIN_FILENO, &c, 1) > 0) {
        /* work with c */
    }
    printf("data saved\n");
    return 0;
}
```

```console setup="gcc -std=gnu17 stubborn.c -o stubborn"
$ sleep 3 | (timeout -k 1 1 ./stubborn; echo "result $?")
result 137
```

`data saved` does not appear. The result 137 is 128 + 9: ended by force.

The signal has arrived, the handler has run, and `stop` is 1. Nevertheless, the program does not end. Why? You have all the pieces to find it out. The answer comes directly after the goals.

::: goals
- Use `sigaction` in place of `signal`, and choose what happens to waiting calls
- Say why signals cannot be counted, and what follows from it
- Hold back signals for a while
- Close the gap between checking and waiting
- Collect ended children with `SIGCHLD`
:::

## sigaction: say exactly what you want [Core]

The program is waiting in `read`. The signal comes, the handler sets `stop` to 1, and returns. And then? `signal` has switched on the option `SA_RESTART` without asking: the kernel simply starts the `read` again. The loop never gets to look at `stop`, because `read` never returns.

`signal` decides this for you, and differently on different systems. **`sigaction`** lets you say it yourself:

```c file=polite.c std=gnu17 build-only
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

static volatile sig_atomic_t stop = 0;

static void on_stop(int number)
{
    (void)number;
    stop = 1;
}

int main(void)
{
    struct sigaction action = {0};
    char c = 0;

    action.sa_handler = on_stop;
    action.sa_flags = 0;                /* no SA_RESTART: read returns with EINTR */
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGTERM, &action, NULL) == -1) {
        perror("sigaction");
        return 1;
    }
    while (!stop && read(STDIN_FILENO, &c, 1) > 0) {
        /* work with c */
    }
    printf("data saved\n");
    return 0;
}
```

```console setup="gcc -std=gnu17 polite.c -o polite"
$ sleep 3 | (timeout -k 1 1 ./polite; echo "result $?")
data saved
result 124
```

Now `read` returns with -1 and `EINTR`, the loop ends, and the program can tidy up. (124 is the usual answer of `timeout` when it had to send its signal.)

The structure has the same name as the function, `struct sigaction`. It has three important members:

| Member | Meaning |
|---|---|
| `sa_handler` | the function, or `SIG_IGN` or `SIG_DFL` |
| `sa_flags` | options, combined with `\|`. 0 for none |
| `sa_mask` | which signals are held back while the handler is running, *in addition* to the signal itself |

The third argument of `sigaction` is an address at which it stores the old setting, or `NULL`.

So which one is right, with or without `SA_RESTART`?

| Situation | Choice |
|---|---|
| The signal is meant to end or wake up the program | without: every waiting call returns |
| The signal is unimportant for the rest, for example a counter | with `SA_RESTART`: the rest is not disturbed |

And what about `read_all` from [When reads come up short](15-02-when-reads-come-up-short.md)? After `EINTR`, it simply starts again, just like the kernel with `SA_RESTART`. So a program that waits in `read_all` does not end either. If it should, `read_all` has to look at `stop` after each `EINTR`, and give up if it is set.

## Signals are not counted [Core]

A question: a program is busy for a moment, and holds back all `SIGUSR1` signals. In this time, five of them arrive. How often is the handler called afterwards? (`SIGUSR1` and `SIGUSR2` have no meaning of their own. They are there for your program.)

```c file=five.c std=gnu17
#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t calls = 0;

static void on_signal(int number)
{
    (void)number;
    calls++;
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_signal};
    sigset_t held;
    sigset_t old;

    sigemptyset(&action.sa_mask);
    sigaction(SIGUSR1, &action, NULL);

    sigemptyset(&held);
    sigaddset(&held, SIGUSR1);
    sigprocmask(SIG_BLOCK, &held, &old);        /* hold back from here ... */
    for (int i = 0; i < 5; i++) {
        raise(SIGUSR1);
    }
    printf("held back: %d calls\n", (int)calls);
    sigprocmask(SIG_SETMASK, &old, NULL);       /* ... to here */
    printf("afterwards: %d calls\n", (int)calls);
    return 0;
}
```

```output for=five.c
held back: 0 calls
afterwards: 1 calls
```

One. The kernel keeps only one bit for each signal: "has arrived" or "has not arrived". If it is already set, the second one changes nothing.

::: mental-model The flag on the letter box
In some countries, letter boxes have a small flag. If something is inside, it is raised. You see from the window: there is post. You do not see how many letters. If a second letter comes, the flag is already up.

So when the flag is up, you go there and take out *everything*. Whoever only takes one letter each time leaves some behind.

**Where this breaks down:** a letter remains in the box. A signal has no content. What has really happened, you must look up elsewhere.
:::

Remember this as a rule: **a signal means "something has happened, at least once"**. Never build a counter on it.

### Holding back

The tools from the program are worth a closer look:

- A `sigset_t` is a set of signals. `sigemptyset` empties it, `sigaddset` adds one, and `sigfillset` puts all into it.
- For each process, the kernel keeps a set of the signals that are being held back at the moment. This set is called the **signal mask**, and holding back is called *blocking*. Blocked signals are not lost, but wait.
- `sigprocmask(how, &set, &old)` changes the mask, and stores the previous one in `old`. (`NULL` if you do not need it.) `SIG_BLOCK` adds the signals of the set, `SIG_UNBLOCK` removes them, and `SIG_SETMASK` replaces the whole mask. So at the end, one restores the old one with `SIG_SETMASK`. If a signal has been waiting, its handler runs at once, before `sigprocmask` returns.

You need this when the handler and `main` use the same data, which is more than a single number. In `main`, block the signal around the critical lines. It is the same idea as a mutex, or as switching off an interrupt.

## Collecting children with SIGCHLD [Core]

When a child process ends, its parent gets the signal **`SIGCHLD`**. So a server can go on with its work, and collect the zombies when they appear. Here, the rule from above becomes serious: if three children end at nearly the same time, perhaps only *one* signal arrives. Therefore the loop:

```c file=children.c std=gnu17
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t collected = 0;

static void on_child(int number)
{
    int saved = errno;                          /* waitpid may change it */

    (void)number;
    while (waitpid(-1, NULL, WNOHANG) > 0) {    /* all that have ended */
        collected++;
    }
    errno = saved;
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_child};
    sigset_t child;
    sigset_t old;

    sigemptyset(&action.sa_mask);
    sigaction(SIGCHLD, &action, NULL);
    sigemptyset(&child);
    sigaddset(&child, SIGCHLD);
    sigprocmask(SIG_BLOCK, &child, &old);

    for (int i = 0; i < 3; i++) {
        if (fork() == 0) {
            _exit(0);
        }
    }
    while (collected < 3) {
        sigsuspend(&old);                       /* sleep until a signal comes */
    }
    sigprocmask(SIG_SETMASK, &old, NULL);
    printf("%d children collected\n", (int)collected);
    return 0;
}
```

```output for=children.c
3 children collected
```

Two details in the handler:

- **`while`, and not `if`.** One signal, but perhaps several children.
- **`errno` is saved and restored.** In a larger program, the signal can arrive at any place, also between a failed `open` in `main` and the line that prints `errno`. Without these two lines, the wrong reason would appear there. This mistake is very hard to find.

(If you are not interested in the status at all, there is a shorter way: `signal(SIGCHLD, SIG_IGN)`. On Linux, no zombies arise then.)

## The gap between checking and waiting [Core]

In the last program, there was a new function: `sigsuspend`. It solves a problem that you know from the end of [Signals](13-09-signals.md):

```c
while (!stop) {
    pause();            /* sleeps until a signal comes */
}
```

Imagine that the signal comes exactly between `!stop` and `pause`. The handler sets `stop`, and then the program goes to sleep, and waits for a signal that has already been there.

The solution is always the same, in three steps:

```flow alt="Block the signal, check the note. If it is set, do the work. If not, sigsuspend opens the mask and sleeps in one step, and after the signal, check again."
Block the signal -> Is the note set? -yes-> do the work [good]
Is the note set? -no-> `sigsuspend`: allow and sleep in one step -> The handler makes the note -> The signal is blocked again -> Is the note set?
```

1. **Block the signal.** From now on, it cannot come between checking and sleeping.
2. **Check the note.**
3. **`sigsuspend(&old)`** replaces the mask by `old`, in which the signal is permitted, *and* goes to sleep, in one single step. If a signal is already waiting, its handler runs at once. Then `sigsuspend` puts the blocking mask back, and returns. So during the next check, the signal is blocked again.

This pattern may look familiar: `cnd_wait` with a mutex does the same for threads ([Threads working together](13-12-threads-working-together.md)). There, too, unlocking and sleeping had to be one step.

```quiz
Q: Why is `sigsuspend(&old)` not the same as `sigprocmask(SIG_SETMASK, &old, NULL); pause();`?
- [ ] It is only shorter :: The difference is more than the length.
- [ ] `pause` does not react to signals :: It does, that is what it is for.
- [x] The signal could arrive between the two calls :: Yes. Then `pause` would sleep, although everything has already happened.
why: Two steps have a gap, one step has none.
```

## Without any handler: sigwait [Core]

Most difficulties come from the handler: it interrupts your program at any place, and may do nearly nothing. But often, you do not need one at all. If your program has a moment in which it waits anyway, it can *fetch* the signals:

```c file=service.c std=gnu17 build-only
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    sigset_t wanted;
    int number = 0;

    sigemptyset(&wanted);
    sigaddset(&wanted, SIGTERM);
    sigaddset(&wanted, SIGHUP);
    sigaddset(&wanted, SIGUSR1);
    sigprocmask(SIG_BLOCK, &wanted, NULL);      /* they never interrupt */

    while (sigwait(&wanted, &number) == 0 && number != SIGTERM) {
        if (number == SIGHUP) {
            printf("reading the settings again\n");
        } else {
            printf("everything is fine\n");
        }
        fflush(stdout);
    }
    printf("data saved\n");
    return 0;
}
```

```console setup="gcc -std=gnu17 service.c -o service"
$ ./service & sleep 0.2; kill -USR1 $!; sleep 0.2; kill -HUP $!; sleep 0.2; kill -TERM $!; wait
everything is fine
reading the settings again
data saved
```

(`$!` is the PID of the program started last. `kill` sends a signal. In spite of its name, the program only ends if this is the usual effect of the signal, and nothing has been prepared.)

`sigwait` waits until one of the signals in the set arrives, and hands you its number. They must be blocked beforehand. No handler is needed for this, also not for `SIGCHLD`, which otherwise has no effect at all. Then you are in completely normal code. `printf`, `malloc`, everything is allowed. No `volatile`, no gap, no list of permitted functions. If your program is structured in such a way that this fits, take this solution.

By the way, the signals above have a tradition in services: `SIGTERM` means "end properly", and `SIGHUP` means "read your settings again".

From C, one sends a signal with `kill(pid, SIGTERM)`. `kill(pid, 0)` sends nothing, and only checks whether the process exists.

::: mistake A handler for everything
```c
sigaction(SIGSEGV, &action, NULL);      /* "so that it never crashes" */
```

**What you see:** after a wrong pointer, the program hangs at 100% load, or goes on with wrong data.

**Why:** when the handler returns, the same instruction is executed again. The pointer is still wrong, and the signal comes again.

**How to avoid it:** let the program crash. A crash with a [core file](12-03-after-the-crash.md), which gdb can examine, is much more useful than a program that goes on in a broken state. If you want to report something in the handler, do it with `write`, then set `SIG_DFL`, and send the signal to yourself again with `raise`.
:::

::: tip Ending in a way that others understand
If your program has caught `SIGINT`, tidied up, and wants to end, then do not simply return 0. Set the signal back to `SIG_DFL`, and call `raise(SIGINT)`. Then the shell sees that Ctrl+C has ended your program, and also stops the script in which it was running. Otherwise, the script goes on with the next line, although the user wanted to stop everything.
:::

::: in-firmware The same rules, one floor lower
Interrupts on a microcontroller behave amazingly similarly. For each interrupt, there is a single "pending" bit. If the same event happens twice before the function has run, the second one is lost. So a handler for a serial interface always asks in a loop: is there one more byte? Exactly like the loop with `waitpid`. And the gap between checking and sleeping exists there, too. The solution on a Cortex-M: switch off the interrupts, check the note, and then `wfi`. This instruction wakes up even when interrupts are switched off.
:::

::: wondering Which functions may I call in a handler?
The complete list is in `man 7 signal-safety`. Rule of thumb: most system calls are on it (`write`, `read`, `open`, `close`, `waitpid`, `kill`, `_exit`). Nearly everything that uses a buffer or `malloc` is missing: `printf`, `exit`, `localtime`, `syslog`. What happens otherwise is shown by the story about OpenSSH in [Signals](13-09-signals.md).
:::

## A signal as a file [Deeper]

A server often waits for several things at once: for connections, for input, for the clock. For this, there are functions that watch many file descriptors at the same time. They come in [Waiting for many things](15-11-waiting-for-many-things.md). Signals do not fit in there, because they have no descriptor. There are two ways to give them one.

**The self-pipe trick** works everywhere. Around 1990, Daniel Bernstein had this idea: the program creates a pipe to itself. The handler writes one byte into it, and `write` is permitted there. The main loop watches the reading end together with everything else.

**`signalfd`** exists only on Linux, and needs no handler. One blocks the signals, and gets a descriptor from which one can *read* them:

```c file=sigfd.c std=gnu17
#include <signal.h>
#include <stdio.h>
#include <sys/signalfd.h>
#include <unistd.h>

int main(void)
{
    sigset_t wanted;
    struct signalfd_siginfo info;

    sigemptyset(&wanted);
    sigaddset(&wanted, SIGUSR1);
    sigprocmask(SIG_BLOCK, &wanted, NULL);

    int fd = signalfd(-1, &wanted, 0);

    if (fd == -1) {
        perror("signalfd");
        return 1;
    }
    kill(getpid(), SIGUSR1);
    if (read(fd, &info, sizeof info) == sizeof info) {
        printf("signal %u, %s\n", info.ssi_signo,
               info.ssi_pid == (unsigned)getpid() ? "from myself" : "from somebody else");
    }
    close(fd);
    return 0;
}
```

```output for=sigfd.c
signal 10, from myself
```

As you can see, one also learns who has sent the signal. In a normal handler, the option `SA_SIGINFO` delivers this information. The handler then has three parameters, and the second one points to a `siginfo_t` with the PID of the sender, or with the address of a wrong access.

## Threads, exec, and signals with a queue [Expert]

- **Signals and threads:** a signal for the process is delivered to *any* thread that does not block it. So one blocks the signals in `main`, before the first thread is created (the mask is inherited). Then one single thread calls `sigwait`. In programs with threads, one uses `pthread_sigmask` in place of `sigprocmask`.
- **`exec`** sets all handlers back to `SIG_DFL`, because the functions no longer exist. But ignored signals remain ignored, and the *mask* is kept as well. So whoever blocks signals and then calls `fork` and `exec` must open the mask in the child first. Otherwise, the new program cannot be ended with Ctrl+C or `SIGTERM`, and nobody understands why.
- **Real-time signals:** from `SIGRTMIN` to `SIGRTMAX`, there are signals that are counted and kept in a queue. With `sigqueue`, one can attach a number. They are rarely used, because pipes and sockets can do the same more simply.
- **A stack of its own:** if the stack overflows, there is no room for a handler either. `sigaltstack` with `SA_ONSTACK` gives it memory of its own. Tools such as AddressSanitizer use this to report a stack overflow.
- **`pidfd_open`** delivers a descriptor for a process. It becomes readable when the process ends. This makes `SIGCHLD` unnecessary in new programs, and solves another problem: if a process has ended and was collected, its PID can be given to a new one. Then `kill` hits the wrong process. A descriptor always means the same one.

## Exercises [Core]

::: exercise 1 Who comes, and how often?
The program holds back two signals, and then sends four in all. Which two lines does it print?

```c file=ex1.c std=gnu17
#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t first = 0;
static volatile sig_atomic_t second = 0;

static void on_signal(int number)
{
    if (number == SIGUSR1) {
        first++;
    } else {
        second++;
    }
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_signal};
    sigset_t held;

    sigemptyset(&action.sa_mask);
    sigaction(SIGUSR1, &action, NULL);
    sigaction(SIGUSR2, &action, NULL);
    sigemptyset(&held);
    sigaddset(&held, SIGUSR1);
    sigaddset(&held, SIGUSR2);
    sigprocmask(SIG_BLOCK, &held, NULL);

    raise(SIGUSR1);
    raise(SIGUSR2);
    raise(SIGUSR1);
    raise(SIGUSR1);
    printf("%d %d\n", (int)first, (int)second);
    sigprocmask(SIG_UNBLOCK, &held, NULL);
    printf("%d %d\n", (int)first, (int)second);
    return 0;
}
```

Then remove `sigaddset(&held, SIGUSR1);`, and predict again.

::: hint
One bit for each signal.
:::

::: solution
```output for=ex1.c
0 0
1 1
```

While both are held back, no handler runs. Afterwards, each of them comes once, although `SIGUSR1` was sent three times.

Without the line, `SIGUSR1` is not held back. It comes at once, each time: `3 0`, and then `3 1`.
:::
:::

::: exercise 2 Wait for the alarm
Complete the program. It waits, without using any processor time, until the alarm has come three times. `setitimer` sends `SIGALRM` every 50 milliseconds. (The four numbers are seconds and microseconds, first for the pause between the signals, and then for the first one.) Avoid the gap between checking and waiting.

```c file=ex2-start.c std=gnu17 starter
#include <signal.h>
#include <stdio.h>
#include <sys/time.h>
#include <unistd.h>

static volatile sig_atomic_t alarms = 0;

static void on_alarm(int number)
{
    (void)number;
    alarms++;
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_alarm};
    struct itimerval every = {{0, 50000}, {0, 50000}};

    sigemptyset(&action.sa_mask);
    sigaction(SIGALRM, &action, NULL);
    /* TODO: block SIGALRM */
    setitimer(ITIMER_REAL, &every, NULL);
    /* TODO: wait until alarms is 3 */
    printf("%d alarms\n", (int)alarms);
    return 0;
}
```

::: hint
Block, check in a `while`, and `sigsuspend` with the old mask.
:::

::: solution
```c file=ex2.c std=gnu17
#include <signal.h>
#include <stdio.h>
#include <sys/time.h>
#include <unistd.h>

static volatile sig_atomic_t alarms = 0;

static void on_alarm(int number)
{
    (void)number;
    alarms++;
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_alarm};
    struct itimerval every = {{0, 50000}, {0, 50000}};
    sigset_t alarm_only;
    sigset_t old;

    sigemptyset(&action.sa_mask);
    sigaction(SIGALRM, &action, NULL);
    sigemptyset(&alarm_only);
    sigaddset(&alarm_only, SIGALRM);
    sigprocmask(SIG_BLOCK, &alarm_only, &old);
    setitimer(ITIMER_REAL, &every, NULL);
    while (alarms < 3) {
        sigsuspend(&old);
    }
    printf("%d alarms\n", (int)alarms);
    return 0;
}
```

```output for=ex2.c
3 alarms
```

Because `SIGALRM` is blocked outside of `sigsuspend`, exactly one alarm is counted in each turn. So the number is certainly 3 at the end, and not 4.
:::
:::

::: exercise 3 The forgotten children
This program starts three children, waits until all of them have ended, and only then permits `SIGCHLD`. It should print `3 of 3 collected`, but it reports fewer. Repair the handler. There is a second mistake in it that is not visible in the output. (`waitid` in `main` is only there for the test. It waits for the end of a child, but because of `WNOWAIT`, it does not collect it.)

```c file=ex3-start.c std=gnu17 starter
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

enum { CHILDREN = 3 };

static volatile sig_atomic_t collected = 0;

static void on_child(int number)
{
    (void)number;
    if (wait(NULL) > 0) {
        collected++;
    }
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_child};
    sigset_t child;

    sigemptyset(&action.sa_mask);
    sigaction(SIGCHLD, &action, NULL);
    sigemptyset(&child);
    sigaddset(&child, SIGCHLD);
    sigprocmask(SIG_BLOCK, &child, NULL);
    for (int i = 0; i < CHILDREN; i++) {
        pid_t pid = fork();

        if (pid == 0) {
            _exit(0);
        }
        /* waits, but leaves the zombie where it is */
        waitid(P_PID, (id_t)pid, &(siginfo_t){0}, WEXITED | WNOWAIT);
    }
    sigprocmask(SIG_UNBLOCK, &child, NULL);
    printf("%d of %d collected\n", (int)collected, CHILDREN);
    return 0;
}
```

::: hint
How often is the handler called? And how many children must it then collect?
:::

::: hint
The second mistake: which global variable do all system calls change if they fail? `main` might just be about to read it.
:::

::: solution
```c file=ex3.c std=gnu17
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

enum { CHILDREN = 3 };

static volatile sig_atomic_t collected = 0;

static void on_child(int number)
{
    int saved = errno;

    (void)number;
    while (waitpid(-1, NULL, WNOHANG) > 0) {
        collected++;
    }
    errno = saved;
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_child};
    sigset_t child;

    sigemptyset(&action.sa_mask);
    sigaction(SIGCHLD, &action, NULL);
    sigemptyset(&child);
    sigaddset(&child, SIGCHLD);
    sigprocmask(SIG_BLOCK, &child, NULL);
    for (int i = 0; i < CHILDREN; i++) {
        pid_t pid = fork();

        if (pid == 0) {
            _exit(0);
        }
        /* waits, but leaves the zombie where it is */
        waitid(P_PID, (id_t)pid, &(siginfo_t){0}, WEXITED | WNOWAIT);
    }
    sigprocmask(SIG_UNBLOCK, &child, NULL);
    printf("%d of %d collected\n", (int)collected, CHILDREN);
    return 0;
}
```

```output for=ex3.c
3 of 3 collected
```

Three children, but only one signal. `while (wait(NULL) > 0)` would also give the right number here. But if one of the children were still running, the handler would wait for it, and with it the whole program. `WNOHANG` prevents this.
:::
:::

::: exercise 4 Your own timeout
Write `ex4.c`. `./ex4 SECONDS PROGRAM ARGUMENTS...` starts the program. If it ends in time, `ex4` returns its exit status (or 128 + signal). If not, `ex4` sends it `SIGTERM`, waits for it, prints `too slow` to stderr, and returns 124. SECONDS is a whole number from 1 to 60. Wrong use: `Usage: ex4 SECONDS PROGRAM...` on stderr and 2.

There is a function that fits perfectly here: `sigtimedwait(&set, NULL, &time)` works like `sigwait`, but waits at most as long as `time` says. `time` is a `struct timespec` with the members `tv_sec` (seconds) and `tv_nsec` (nanoseconds). It returns the number of the signal, or -1 when the time is over.

::: hint
Block `SIGCHLD` *before* `fork`. Otherwise, a very fast child could already have ended before you wait.
:::

::: hint
The mask is inherited, also through `exec`. So the child has to restore the old one before `execvp`.
:::

::: solution
```c file=ex4.c std=gnu17 args="5 sh -c 'echo quick; exit 3'" exit=3
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    char *end = NULL;
    long seconds = argc >= 3 ? strtol(argv[1], &end, 10) : 0;
    struct timespec time = {.tv_sec = seconds};
    sigset_t child_only;
    sigset_t old;
    int status = 0;

    if (seconds < 1 || seconds > 60 || *end != '\0') {
        fprintf(stderr, "Usage: ex4 SECONDS PROGRAM...\n");
        return 2;
    }
    sigemptyset(&child_only);
    sigaddset(&child_only, SIGCHLD);
    sigprocmask(SIG_BLOCK, &child_only, &old);

    pid_t child = fork();

    if (child == -1) {
        perror("ex4");
        return 1;
    }
    if (child == 0) {
        sigprocmask(SIG_SETMASK, &old, NULL);
        execvp(argv[2], argv + 2);
        fprintf(stderr, "%s: %s\n", argv[2], strerror(errno));
        _exit(127);
    }

    int number = sigtimedwait(&child_only, NULL, &time);

    if (number == -1) {
        kill(child, SIGTERM);
    }
    if (waitpid(child, &status, 0) == -1) {
        perror("ex4");
        return 1;
    }
    if (number == -1) {
        fprintf(stderr, "too slow\n");
        return 124;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}
```

```output for=ex4.c
quick
```

```output for=ex4.c args="1 sleep 20" exit=124
too slow
```

```output for=ex4.c args="0 echo hi" exit=2
Usage: ex4 SECONDS PROGRAM...
```

A program that ignores `SIGTERM` would still hang here, because `waitpid` waits without a limit. The real `timeout -k` therefore sends `SIGKILL` after a while.
:::
:::

::: challenge 5 The guardian
Write `ex5.c`. `./ex5 PROGRAM ARGUMENTS...` starts a program, and watches over it, as a system does with its services:

- If the program ends with 0, `ex5` prints `finished`, and returns 0.
- If it ends in any other way, `ex5` prints `ended with S, starting again`, with S as in the shell, and starts it again. After the third failure, it prints `ended with S, giving up`, and returns 1. So there are at most three starts.
- If `ex5` itself receives `SIGTERM`, it passes it on to the program, waits for its end, prints `stopped`, and returns 0.
- Wrong use: `Usage: ex5 PROGRAM...` on stderr and 2.

Everything goes to standard output. Use no handler at all.

::: hint
Block `SIGCHLD` and `SIGTERM`, and wait for both with `sigwait`. Which one has come decides what to do.
:::

::: solution
```c file=ex5.c std=gnu17 args="sh -c 'echo working; exit 7'" exit=1
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { MOST = 3, STOPPED = -1 };

static pid_t start(char *argv[], const sigset_t *old)
{
    fflush(stdout);

    pid_t child = fork();

    if (child == 0) {
        sigprocmask(SIG_SETMASK, old, NULL);
        execvp(argv[0], argv);
        fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    return child;
}

/* Waits for the end of the child. Its exit status, or STOPPED. */
static int watch(pid_t child, const sigset_t *wanted)
{
    int number = 0;
    int status = 0;

    while (sigwait(wanted, &number) == 0) {
        if (number == SIGTERM) {
            kill(child, SIGTERM);
            waitpid(child, NULL, 0);
            return STOPPED;
        }
        if (waitpid(child, &status, WNOHANG) == child) {
            break;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

int main(int argc, char *argv[])
{
    sigset_t wanted;
    sigset_t old;

    if (argc < 2) {
        fprintf(stderr, "Usage: ex5 PROGRAM...\n");
        return 2;
    }
    sigemptyset(&wanted);
    sigaddset(&wanted, SIGCHLD);
    sigaddset(&wanted, SIGTERM);
    sigprocmask(SIG_BLOCK, &wanted, &old);

    for (int failures = 1; ; failures++) {
        pid_t child = start(argv + 1, &old);

        if (child == -1) {
            perror("ex5");
            return 1;
        }

        int result = watch(child, &wanted);

        if (result == STOPPED) {
            printf("stopped\n");
            return 0;
        }
        if (result == 0) {
            printf("finished\n");
            return 0;
        }
        if (failures == MOST) {
            printf("ended with %d, giving up\n", result);
            return 1;
        }
        printf("ended with %d, starting again\n", result);
    }
}
```

```output for=ex5.c
working
ended with 7, starting again
working
ended with 7, starting again
working
ended with 7, giving up
```

```output for=ex5.c args="echo done" exit=0
done
finished
```

And with `SIGTERM`:

```console setup="gcc -std=gnu17 ex5.c -o ex5"
$ ./ex5 sleep 20 & sleep 0.3; kill -TERM $!; wait $!; echo "result $?"
stopped
result 0
```

In a real guardian, there would be a pause before each new start, one that gets longer and longer. Otherwise, a program that crashes at once keeps the computer busy with nothing but starting.
:::
:::

## Quiz [Core]

```quiz
Q: A handler was set with `signal`, and the program waits in `read`. The signal comes. What happens on Linux?
- [ ] `read` returns with `EINTR` :: This would be so with `sigaction` without `SA_RESTART`.
- [ ] The program ends :: It has a handler, so it does not.
- [x] The handler runs, and `read` goes on waiting :: Yes. `signal` sets `SA_RESTART`.
why: With `sigaction`, you decide it yourself.

Q: While a signal is blocked, it is sent ten times. How often does the handler run afterwards?
- [x] once :: Yes. There is only one bit for each signal.
- [ ] ten times :: Normal signals are not counted.
- [ ] never :: Blocked signals wait, they are not lost.
why: A signal says "at least once".

Q: Why does a handler for `SIGCHLD` contain a loop?
- [ ] `waitpid` often fails :: Failing is not the reason.
- [x] One signal can stand for several children :: Yes. All that have ended must be collected.
- [ ] so that the handler takes longer :: A handler should be as short as possible.
why: Not counting signals, but looking at what has really happened.

Q: What is the advantage of `sigwait` over a handler?
- [ ] It is faster :: The speed does not matter here.
- [ ] It also catches `SIGKILL` :: Nobody can catch this one.
- [x] The signal is dealt with in normal code, where everything is allowed :: Yes. No interruption at any place.
why: The signals are blocked, and the program fetches them when it is ready.

Q: A program blocks `SIGTERM`, and then starts another one with `fork` and `exec`. What must it not forget?
- [x] to restore the old mask in the child :: Yes. Otherwise, the new program can no longer be ended with `SIGTERM`.
- [ ] to set the handler again :: `exec` sets handlers back, and this is right.
- [ ] to close the signal :: Signals are not files.
why: The mask survives `exec`.
```

::: summary
- Use `sigaction`. Without `SA_RESTART`, waiting calls return with `EINTR`, and the main loop can react.
- Signals are not counted. Take one as "at least once", and look at what has really happened.
- `sigprocmask` holds back signals. `sigsuspend` permits them and sleeps, in one step.
- For `SIGCHLD`: `while (waitpid(-1, NULL, WNOHANG) > 0)`. Save and restore `errno` in the handler.
- Often, `sigwait` is better than any handler.

| Task | Code |
|---|---|
| set a handler | `struct sigaction a = {.sa_handler = f}; sigaction(SIGTERM, &a, NULL);` |
| hold back | `sigprocmask(SIG_BLOCK, &set, &old)` |
| permit again | `sigprocmask(SIG_SETMASK, &old, NULL)` |
| wait for a note without a gap | block, `while (!note) sigsuspend(&old);` |
| fetch in place of handling | block, then `sigwait(&set, &number)` |
| with a time limit | `sigtimedwait(&set, NULL, &time)` |
| send | `kill(pid, SIGTERM)` |
:::

Processes are separated by walls, and need pipes and signals to talk to each other. Threads live in the same room. You know them from Part 13, with `<threads.h>`. On Linux, nearly every program uses something else: [pthreads](15-07-pthreads.md).
