# After the crash

It is Monday morning. On the server, a program should have worked through all orders during the night. In its log, there is only this:

```console setup="gcc -std=c17 -g night.c -o night" match="Segmentation fault"
$ ./night
job 3: name with 10 letters
bash: line 3:  9025 Segmentation fault         ./night
```

One job was finished, number 3. What about the others? Nobody was there. It cannot be repeated either: the program read the orders of the night from another computer, and they are gone. With those of this morning, it runs perfectly well.

But the people who run this server have switched on something useful. If a program crashes, Linux writes a file, here `core.2741`. In it lies the program as it was at the moment of its death: every variable, every open call, the whole memory. You open it, and look at the last moment, as if you had been there.

```console match="#0 +0x[0-9a-f]+ in length[\s\S]*#1 .*report[\s\S]*file = 0x0" setup="gcc -std=c17 -g night.c -o night; ulimit -c unlimited; ./night > /dev/null 2>&1; mv core* core.2741"
$ gdb -q -batch -ex backtrace -ex 'frame 1' -ex 'print *j' ./night core.2741 2>&1 | tail -n 6
#0  0x000057e67ee3e243 in length (text=0x0) at night.c:27
#1  0x000057e67ee3e270 in report (j=0x57e68ac9a030) at night.c:35
#2  0x000057e67ee3e2ee in main () at night.c:44
#1  0x000057e67ee3e270 in report (j=0x57e68ac9a030) at night.c:35
35	    printf("job %d: name with %zu letters\n", j->number, length(j->file));
$1 = {number = 2, file = 0x0, next = 0x57e68ac9a010}
```

The first three lines are the open calls. Then we go to number 1, the function `report` (GDB prints it once more), and look at its job. It is number 2, and it has no file name: `file` is `NULL`. The function `length` tried to read the text at this address, and crashed. This chapter is about what a program leaves behind when it crashes, and how you read it. And it is about a tool that shows what a program and the operating system say to each other.

::: goals
- Read a backtrace, and find the frame that matters
- Switch on core dumps, and open them with GDB
- Let a program print its own backtrace, and turn addresses into line numbers
- See with `strace` which files a program opens, and what the system answers
:::

## The program of the night [Core]

Here is the source text. So that you can try everything yourself, the three orders of this night are written into `main`, in place of the other computer. The jobs hang in a linked list, as in [Hiding the details](08-08-hiding-the-details.md). `add` puts each new job at the *front*, so the last one is done first:

```c file=night.c part
#include <stdio.h>
#include <stdlib.h>

struct job {
    int number;
    const char *file;
    struct job *next;
};

static struct job *first = NULL;

static void add(int number, const char *file)
{
    struct job *j = malloc(sizeof *j);

    if (j == NULL) {
        exit(EXIT_FAILURE);
    }
    *j = (struct job){number, file, first};
    first = j;
}

static size_t length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

static void report(const struct job *j)
{
    printf("job %d: name with %zu letters\n", j->number, length(j->file));
}

int main(void)
{
    add(1, "a.txt");
    add(2, NULL);               /* an order without a file */
    add(3, "orders.txt");
    for (const struct job *j = first; j != NULL; j = j->next) {
        report(j);
        fflush(stdout);
    }
    return 0;
}
```

(`fflush` writes each line at once. Without it, the last lines would be lost in the crash, as you know from [Buffering](09-17-buffering.md).)

## How to read a backtrace [Core]

A backtrace is the list of all calls that were open at this moment. You find it in GDB, in the reports of the sanitizers and of Valgrind, and in the error messages of many other languages. It always has the same shape:

```console match="#0 [\s\S]*#1 [\s\S]*#2 " setup="gcc -std=c17 -g night.c -o night; ulimit -c unlimited; ./night > /dev/null 2>&1; mv core* core.2741"
$ gdb -q -batch -ex backtrace ./night core.2741 2>&1 | grep '^#' | tail -n 3
#0  0x000062b9e8196243 in length (text=0x0) at night.c:27
#1  0x000062b9e8196270 in report (j=0x62b9f9acb030) at night.c:35
#2  0x000062b9e81962ee in main () at night.c:44
```

- **Number 0** is where the program was when it died. Below stands who called this function, and at the bottom, `main`.
- Each line names the function, its **arguments**, the file and the line. (The long number is the address in the machine code. You need it only if there are no line numbers.)

You read it in three steps:

```flow alt="Begin at number 0. Is this function your own? No: go one frame down. Yes: is the wrong value already in its arguments? Yes: go one frame down. No: here it was made."
Begin at number 0 -> Is this function your own? -yes-> Did it already *get* the wrong value? -no-> It was made here, or read from memory: search from here on [good]
Is this function your own? -no-> Go one frame down
Did it already *get* the wrong value? -yes-> Go one frame down, and ask again
```

For our crash, this means:

1. **What happened at number 0?** `length` was called with `text=0x0`. So a `NULL` pointer was followed.
2. **Is this function to blame?** `length` expects a string. It did not get one. It is a small helper that does what it is told.
3. **Follow the wrong value down.** `length` got the `NULL` from `report`. And `report`? It got a pointer to a job, which is fine. But *in* this job, `file` is `NULL`. Here, the trail leaves the backtrace: the job was made earlier, by a call of `add` that is long finished. A backtrace shows only calls that are still open. So search in the source text for the place where jobs are made. There it is: `add(2, NULL)`.

So there are two places where one could repair something. Should `add` refuse a job without a file? Or should `report` cope with it? The backtrace cannot answer that. It depends on whether an order without a file is allowed. Often, that is the real question behind a crash.

::: mental-model The black box of an aeroplane
After an accident, nobody asks the pilots first. One looks for the flight recorder. It does not know why something happened. It contains what was *measured* in the last moments: height, speed, position of the levers. The investigators find the reason themselves.

A core dump is such a box. It says: here stood the program, these were all its values. It does not say how they came to be. If a value was already wrong an hour before, the box only shows that it *is* wrong.

**Where this breaks down:** a flight recorder contains the last *hours*. A core dump contains only one single moment. For what came before, you need a log. This is the topic of the next chapter.
:::

Two special cases save a lot of time if you know them:

- **`#0 0x00007f... in ?? ()`**, and nothing sensible below. The program has jumped to an address where there is no function, or the stack was overwritten. Look for an array on the stack that was overrun. If you can bring the crash about again, build with AddressSanitizer, and it will name the line.
- **Hundreds of lines with the same function.** This is a recursion without an end. `bt -5` shows the outermost five, and there you see who began.

```quiz
Q: The backtrace is `#0 __strlen_avx2 ()` (a fast version of `strlen`), `#1 print_name (p=0x5555...) at list.c:40`, `#2 print_all () at list.c:55`. Where do you look first?
- [ ] in `strlen`, because the crash is there :: It belongs to the C library, and got a wrong pointer.
- [x] in `list.c`, line 40: what does it hand to `strlen`? :: Yes. The first frame of your own is the interesting one. Then `print *p`.
- [ ] in `main`, because everything begins there :: You go there only if the frames in between look fine.
why: From the top down to the first line of your own, and from there on, follow the wrong value.
```

## Core dumps [Core]

When a program crashes, Linux can write its memory into a file, the **core dump**. Usually, this is switched off, because the files can be large. In the shell, there is a limit for their size, and it is 0:

```console setup="gcc -std=c17 -g night.c -o night; ulimit -S -c 0" match="core dumped[\s\S]*core"
$ ulimit -c
0
$ ulimit -c unlimited
$ ./night
job 3: name with 10 letters
bash: line 7:  9097 Segmentation fault         (core dumped) ./night
$ ls core*
core.9097
```

**`ulimit -c unlimited`** switches it on, for this shell and everything that you start from it. Now, `(core dumped)` stands behind the message, and the file is there.

Where the file goes, and what it is called, is decided by the system. `cat /proc/sys/kernel/core_pattern` shows it:

| What stands there | What it means |
|---|---|
| `core` | a file `core` or `core.PID` in the folder in which the program was running |
| `/var/crash/core.%e.%p` | there, with the name of the program (`%e`) and its PID (`%p`) |
| `\|/usr/share/apport/apport ...` | the dump goes to a program. On a normal Ubuntu, this is `apport`. It puts the dumps of your own programs into `/var/lib/apport/coredump`. |
| `\|/usr/lib/systemd/systemd-coredump ...` | on many other systems. `coredumpctl list` shows all dumps, and `coredumpctl gdb` opens the last one. |

(For practice, it is easiest to let the files appear beside the program. The administrator can choose this until the next restart: `echo core | sudo tee /proc/sys/kernel/core_pattern`.)

Then you open it. GDB needs both, the program and the dump:

`gdb ./night core.2741`

From here on, everything is as in the last chapter: `backtrace`, `up`, `print`, `info locals`, `x`. Only one thing is not possible: `continue`, `next` or calling a function. The program is dead. You are looking at a photograph.

Because the whole memory is in it, you can also ask for things that have nothing to do with the crash. How long was the list? Which jobs were still waiting?

```console match="number = 3[\s\S]*number = 2[\s\S]*number = 1" setup="gcc -std=c17 -g night.c -o night; ulimit -c unlimited; ./night > /dev/null 2>&1; mv core* core.2741"
$ gdb -q -batch -ex 'print *first' -ex 'print *first->next' -ex 'print *first->next->next' ./night core.2741 2>&1 | grep '^\$'
$1 = {number = 3, file = 0x5652736c202d "orders.txt", next = 0x56528ec70030}
$2 = {number = 2, file = 0x0, next = 0x56528ec70010}
$3 = {number = 1, file = 0x5652736c2027 "a.txt", next = 0x0}
```

Three rules, so that it works when you need it:

1. **Keep the exact program** that was delivered, with its table from `-g`. A dump fits only to *this* file. A new build from the same source text can already have other addresses. That is why one builds with `-O2 -g`, keeps this file, and gives a copy without the table (`strip`) to the customers.
2. **Write the version into the log**, as your thermostat does with `--version`.
3. **A dump contains everything**, also passwords and the data of customers. Treat it like a secret. Do not simply send it by e-mail.

::: tip A dump without a crash
You can also take a photograph of a program that is *running*, for example because it is hanging. In GDB, `generate-core-file` writes a dump, and the program lives on. On the command line, `gcore PID` does the same. Then you can restart the server at once, and examine the dump in peace.
:::

::: fun-fact Why "core"?
The word is older than Unix. In the 1950s and 1960s, the memory of a computer consisted of tiny rings of magnetic material, the *cores*, threaded on wires. Each ring held one bit. When a program failed, one printed the content of all rings on paper, as long columns of numbers: a "core dump". The programmers then sat over it with a pencil.

You have met relatives of these rings already: the memory of the Apollo computer, in [How memory behaves](07-01-how-memory-behaves.md). There have been no rings in computers for a long time. The name has remained.
:::

## When there is no dump [Core]

At a customer's, often neither GDB nor a dump is available. What one can always ask for is a text. So some programs print their own backtrace when they crash. The C library of Linux has functions for that, in `execinfo.h`:

```c file=witness.c part
#include <execinfo.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>

/* Runs when the program is already broken: use as little as possible. */
static void on_crash(int signal_number)
{
    static const char message[] = "crash! please send us these lines:\n";
    void *addresses[20];
    int count = backtrace(addresses, 20);

    (void)signal_number;
    write(STDERR_FILENO, message, strlen(message));
    backtrace_symbols_fd(addresses, count, STDERR_FILENO);
    _exit(1);
}

static void store(int *place, int value)
{
    *place = value;
}

int main(void)
{
    void *warm_up[1];

    backtrace(warm_up, 1);              /* loads what it needs, in good time */
    signal(SIGSEGV, on_crash);
    store(NULL, 42);
    return 0;
}
```

`write` and `STDERR_FILENO` come from POSIX, and so does `_exit`. (That is why this program needs `-std=gnu17`.) `write` hands text directly to the system, without any buffer. `signal(SIGSEGV, on_crash)` says: "if this signal comes, do not end the program, but call my function." (More about signals comes in [13-09](13-09-signals.md).) `backtrace` collects the return addresses from the stack, here at most 20, and `backtrace_symbols_fd` prints them. (At its first call, `backtrace` loads a library. This should not happen in the middle of a crash. Hence the harmless call at the beginning of `main`.)

```console match="crash![\s\S]*witness\(\+0x[0-9a-f]+\)" setup="gcc -std=gnu17 -g witness.c -o witness"
$ gcc -std=gnu17 -g witness.c -o witness
$ ./witness
crash! please send us these lines:
./witness(+0x1241) [0x5d64741bf241]
/usr/lib/x86_64-linux-gnu/libc.so.6(+0x45d10) [0x7a323f845d10]
./witness(+0x12a9) [0x5d64741bf2a9]
./witness(+0x12fd) [0x5d64741bf2fd]
/usr/lib/x86_64-linux-gnu/libc.so.6(+0x2a601) [0x7a323f82a601]
/usr/lib/x86_64-linux-gnu/libc.so.6(__libc_start_main+0x88) [0x7a323f82a718]
./witness(+0x1145) [0x5d64741bf145]
```

The innermost call stands at the top. The first line is `on_crash` itself, and the second one belongs to the C library, which has called it. Then come `store` and `main`, and below them the start code. But one sees only addresses: "so many bytes behind the beginning of the program". The customer cannot do anything with them. But *you* can, because you have kept the file with the table. **`addr2line`** translates an address into a function and a line:

```console match="store[\s\S]*witness\.c:2\d[\s\S]*main[\s\S]*witness\.c:" setup="gcc -std=gnu17 -g witness.c -o witness"
$ ./witness 2>&1 | grep -oE '\+0x[0-9a-f]+\)' | tr -d '+)' > places.txt
$ addr2line -f -e witness $(sed -n '3,4p' places.txt)
store
~/12-03-after-the-crash/witness.c:21
main
~/12-03-after-the-crash/witness.c:31
```

(`-e` names the program, and `-f` also prints the function. The first command writes all addresses into a file, one in each line. `$(sed -n '3,4p' places.txt)` puts the third and the fourth into the command. You could also type them by hand: `addr2line -f -e witness 0x12a9`.)

There it is: `store`, called by `main`, with line numbers, from a program that ran far away. Two things to know about it:

- For all frames except the innermost one, the address is that of the *return*, so directly behind the call. The line can therefore be the one after the call, as here in `main`.
- In a function such as `on_crash`, very little is allowed. The program is broken, and perhaps it crashed in the middle of `malloc`. So: no `printf`, no `malloc`. `write` and `_exit` are allowed. `backtrace` itself is not officially on the list of safe functions, but it usually works if it was called once before.

AddressSanitizer does all of this for you, and better. So use such a witness only for programs that are delivered without sanitizers.

## strace: what does the program say to the system? [Core]

Not every failure is a crash. A program says "using start values", although you have written a settings file. Everything looks right. What is it doing?

```c file=settings.c
#include <stdio.h>

int main(void)
{
    FILE *file = fopen("App.conf", "r");

    if (file == NULL) {
        printf("no settings, using start values\n");
        return 0;
    }
    printf("settings read\n");
    fclose(file);
    return 0;
}
```

```output for=settings.c
no settings, using start values
```

Whatever a program wants to do outside of its own memory, it must ask the operating system: open a file, read, write, connect to another computer. Such a request is called a **system call**. The tool `strace` stands between the two, and writes down each request, together with the answer:

```console setup="gcc -std=c17 settings.c -o settings; echo 'limit = 20' > app.conf"
$ ls *.conf
app.conf
$ strace -e trace=openat ./settings 2>&1 | grep conf
openat(AT_FDCWD, "App.conf", O_RDONLY)  = -1 ENOENT (No such file or directory)
```

(If `strace` is missing: `sudo apt install strace`.) Read it like a call in C: the name of the request, its arguments, and behind the `=` the result. The request behind `fopen` is called `openat`. `AT_FDCWD` means "beginning in the current folder", and `O_RDONLY` means "only for reading". The program has asked for `App.conf`, and the system answered: -1, `ENOENT`, no such file. And the file is called `app.conf`. On Linux, capital and small letters are different.

You did not need the source text for that, and no `-g`. `strace` works with *every* program, also with those that others have written. These are the questions for which it is good:

| Question | Command |
|---|---|
| Which files does it look for, and where? | `strace -e trace=file ./program` |
| What does it read and write? | `strace -e trace=read,write ./program` |
| Why does it hang? | `strace -p PID`: the last line is the request that gets no answer |
| Where does the time go? | `strace -c ./program`: a table with the number of calls |
| Also programs that it starts itself | `-f` in addition |
| Into a file | `-o trace.txt` |

On the first look, the output is overwhelming. Even the smallest program makes dozens of requests before `main` begins, because the C library has to be loaded. So go to the *end* first, or search for a word that you know, such as the name of your file.

These are the answers that you will see most often. They are the names of `errno` from [Errno and reporting errors](09-15-errno-and-reporting-errors.md):

| Answer | Meaning |
|---|---|
| `ENOENT` | no such file. Before a success, it is often harmless: the program tries several places. |
| `EACCES` | the file is there, but you may not use it |
| `EAGAIN` | nothing there at the moment, try again later |
| `ECONNREFUSED` | the other computer was reached, but there is no program that takes the call |

```quiz
Q: A program that you have not written ends at once, with the message "cannot start". You have no source text. What do you try first?
- [ ] GDB with `break main` :: Without `-g` and the source text, you see only machine code.
- [x] `strace ./program`, and then read the last lines before the message :: Yes. Often the last request that failed is the reason: a missing file, a missing right.
- [ ] Build it again with sanitizers :: For that, you would need the source text.
why: The message is written with a system call, too. The cause usually stands a few lines above it.
```

::: bug-story Crashes that could not happen
When a program crashes on Windows, it can send a report to the maker, with the registers and a piece of the memory. In 2005, Raymond Chen, a developer at Microsoft, wrote about reports that made no sense.

In one of them, a program had compared two registers. It then went on as if they were different. But in the report, both contained the same value. One of Chen's colleagues had hundreds of other reports. In all of them, a program had crashed at one certain instruction: `xor eax, eax`. This instruction only sets a register to 0. It does not touch the memory. It *cannot* crash.

This colleague read the list of known mistakes in the processor, and found nothing. So he asked ten of the affected users for their e-mail address, and wrote to them. One of his questions was: do you run your processor faster than its maker allows? (This is called *overclocking*. It makes games faster. But if one overdoes it, the processor does not finish its work in time, and now and then, a wrong result comes out.) Five answered: yes, is that a problem? The other five did not know the word. He telephoned with them, and looked at their settings together with them. It turned out that all ten computers were overclocked. The five who did not know the word had bought theirs from small shops, and nobody had told them.

He advised them to set the normal speed again, and the crashes stopped.

What can you learn from this? Trust the dump more than your expectations. If it shows something impossible, then one of the things that you take for granted is not true, here "the processor calculates correctly". But first ask the simple questions. For every crash of this kind, there are thousands that were caused by an ordinary wrong pointer.
:::

::: in-firmware The last words of a chip
On a chip, there is no operating system that writes a file. But the idea works just as well. If something goes wrong, for example an access to a wrong address, a Cortex-M processor jumps to a special function, the *fault handler*. Before that, it puts the most important registers on the stack by itself, also the place at which it happened.

Good firmware saves these few numbers in a part of the memory that is not cleared at a restart, together with a mark "there was a crash". Then it restarts, because the device should go on working. At the next opportunity, it reports them: over the cable, or over the network. In your office, `arm-none-eabi-addr2line` turns the address into a line. With about 40 bytes, you know more than with "it sometimes restarts". You will build this in Part 19.
:::

## Mistakes everyone makes [Core]

::: mistake The dump does not fit to the program
You open the dump of a customer with the program that you have just built.

**What you see:** GDB says `warning: core file may not match specified executable file`, or the backtrace makes no sense: functions that never call each other, and strange values.

**Why:** the addresses in the dump belong to the *old* program. In yours, other functions lie there.

**Fixed:** take exactly the file that was delivered. If you no longer have it: fetch the commit, and build it with the same compiler and the same options. If your build is reproducible ([Part 11 wrap-up](11-99-wrap-up.md)), it is the same file.

**How to avoid it:** keep every delivered program together with its table, sorted by version.
:::

::: mistake Repairing number 0
In the crash of the night, somebody writes into `length`: `if (text == NULL) return 0;`. Now nothing crashes any more, and the report says "job 2: name with 0 letters".

**What you see:** it looks repaired.

**Why this is a problem:** an order without a file is still in the system. Now it goes on its way in silence, and causes damage somewhere else, perhaps where nobody notices it.

**Fixed:** decide what such an order means, and do it where it comes *into* the program: refuse it in `add`, with a message.

**How to avoid it:** ask at each repair: have I repaired the cause, or have I only made the crash impossible?
:::

Some shorter ones:

- **`ulimit -c unlimited` in one window, and the program in another.** The setting holds only for this shell.
- **A program that is started by the system** has its own limits. For a service under `systemd`, it is `LimitCORE=infinity`.
- **A catcher for SIGSEGV that simply goes on.** If your function returns, the same instruction is carried out again, and crashes again, without end. End the program.
- **`strace` in a program that must be fast.** It becomes many times slower.
- **Expecting every variable in a dump of a release build.** With `-O2`, some are `<optimized out>` there, too. Then look at the calling functions. Often the value is still to be found there.

::: wondering
**The program does not crash, but ends with "Aborted". Is there a dump as well?** Yes. `abort`, and so also a failed `assert`, sends the signal SIGABRT, and this writes a dump. That is one of the reasons why `abort` exists. Then number 0 is somewhere in the C library, and your function is a few lines below.

**How large does such a file become?** About as large as the memory that the program uses. For our small one, it is less than a megabyte. For a browser, it can be gigabytes.

**Does this work on Windows and macOS?** The idea is the same everywhere. Windows calls it a *minidump*, and one opens it with Visual Studio or WinDbg. macOS writes crash reports with a finished backtrace.
:::

## Following calls into the library [Deeper]

**`strace -k`** prints the backtrace for each request. So you see which part of the *program* wanted to open this file. For a large foreign program, this is worth a lot.

**`ltrace`** works like `strace`, but shows calls of library functions, such as `strcmp("secret", "secrte")`. It is a package of its own, and does not work with every program today.

**`perf trace`** and tools with eBPF, such as `opensnoop`, do the same as `strace`, but cost much less time. They can also watch the whole system: "which program is opening this file all the time?"

**Your own answers.** `strace` can also change the answer: `strace -e inject=openat:error=ENOSPC ./program` lets every opening fail with "no space left on the disk". In this way, you test what your program does in a case that is hard to bring about otherwise.

This time, there *is* an `App.conf`. First the program runs normally, and then with a wrong answer:

```console setup="gcc -std=c17 settings.c -o settings; cp /dev/null App.conf" match="settings read[\s\S]*no settings"
$ ./settings
settings read
$ strace -e trace=openat -e inject=openat:error=EACCES:when=3 -o trace.txt ./settings
no settings, using start values
$ grep conf trace.txt
openat(AT_FDCWD, "App.conf", O_RDONLY)  = -1 EACCES (Permission denied) (INJECTED)
```

(`when=3` means: only the third opening. The first two belong to the loading of the C library.)

## The exact rules [Expert]

- Which signals write a dump by default: SIGQUIT, SIGILL, SIGTRAP, SIGABRT, SIGBUS, SIGFPE, SIGSEGV, SIGXCPU, SIGXFSZ and SIGSYS. Ctrl+\\ sends SIGQUIT. So you can end a hanging program with a dump.
- A program with special rights (set-user-ID) writes no dump by default, because secrets could be in it.
- What gets into the dump is controlled by `/proc/PID/coredump_filter`. With `madvise(address, length, MADV_DONTDUMP)`, a program can exclude an area, for example one with keys.
- The functions that are allowed in a signal handler stand in `man 7 signal-safety`. If a handler was called because of a real SIGSEGV and returns, the behaviour is undefined according to the C standard.
- An address in a PIE program has a different start at each run. `backtrace_symbols_fd` therefore prints the distance from the beginning, `(+0x11e1)`, and `addr2line` needs exactly this distance.

## Exercises [Core]

Save your answers in `my-work/12-03/`, and check them from there with
`python3 ../../tools/try.py 12-03 1`.

::: exercise 1 Predict, then change
This program prints a message when it crashes. Which lines appear, and in which order?

```c file=ex1-start.c std=gnu17 exit=1 sanitize-off="handles SIGABRT itself"
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void say(const char *text)
{
    if (write(STDOUT_FILENO, text, strlen(text)) < 0) {
        _exit(2);
    }
}

static void on_abort(int signal_number)
{
    (void)signal_number;
    say("last words\n");
    _exit(1);
}

int main(void)
{
    signal(SIGABRT, on_abort);
    say("working\n");
    abort();
    say("finished\n");
    return 0;
}
```

```output for=ex1-start.c predict
working
last words
```

Save it as `ex1.c`. The last words should say what the program was doing. For this, there is a global variable `static const char *volatile doing`. The program has three steps, `"reading"`, `"calculating"` and `"writing"`. At the beginning of each step, it stores the name in `doing`, and prints `working on` and the name. The old texts `working` and `finished` are no longer needed. Call `abort` between the second and the third step. The output should be:

```
working on reading
working on calculating
crashed while calculating
```

::: hint
`on_abort` can call `say` several times, for the pieces of the line.
:::

::: hint
Write a function `step(const char *name)` that sets the variable and prints the line.
:::

::: solution
```c file=ex1.c std=gnu17 exit=1 flags="-Wshadow -Wconversion" sanitize-off="handles SIGABRT itself"
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *volatile doing = "nothing";

static void say(const char *text)
{
    if (write(STDOUT_FILENO, text, strlen(text)) < 0) {
        _exit(2);
    }
}

static void on_abort(int signal_number)
{
    (void)signal_number;
    say("crashed while ");
    say(doing);
    say("\n");
    _exit(1);
}

static void step(const char *name)
{
    doing = name;
    say("working on ");
    say(name);
    say("\n");
}

int main(void)
{
    signal(SIGABRT, on_abort);
    step("reading");
    step("calculating");
    abort();
    step("writing");
    return 0;
}
```

```output for=ex1.c
working on reading
working on calculating
crashed while calculating
```

`volatile` stands behind the `*`, because the *pointer* changes, and somebody reads it whom the compiler does not see. Such a variable costs nothing, and is often worth more than a long log.
:::
:::

::: exercise 2 Complete the reader of backtraces
This program reads a backtrace of GDB, and prints the first frame that belongs to your own source files. A frame has the form `#1  0x000055 in report (j=0x5) at night.c:33`. The address and the word `in` can be missing. Frames of a library have no ` at FILE:LINE`. Complete `parse_frame`. It finds the function, the file and the line, and hands back `false` if there is no ` at `. Save the program as `ex2.c`.

```c file=ex2-starter.c starter input="#0  __strlen_avx2 () from libc.so.6\n#1  0x000055 in report (j=0x5) at night.c:33\n#2  0x000056 in main () at night.c:42\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct frame {
    char function[60];
    char file[60];
    int line;
};

static bool parse_frame(const char *text, struct frame *f)
{
    /* your code here */
    return false;
}

int main(void)
{
    char line[300] = "";
    struct frame f = {"", "", 0};

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (parse_frame(line, &f)) {
            printf("look at %s, line %d, in %s\n", f.file, f.line, f.function);
            return 0;
        }
    }
    printf("nothing of yours\n");
    return 1;
}
```

For the three lines

```
#0  __strlen_avx2 () from libc.so.6
#1  0x000055 in report (j=0x5) at night.c:33
#2  0x000056 in main () at night.c:42
```

it should print `look at night.c, line 33, in report`.

::: hint
Look for ` at ` with `strstr`. Behind it, `sscanf` with `%59[^:]:%d` reads the file and the line.
:::

::: hint
There are two forms for the beginning. Try the longer one first: `"#%*d %*s in %59s"`. If this does not give 1, try `"#%*d %59s"`.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion" input="#0  __strlen_avx2 () from libc.so.6\n#1  0x000055 in report (j=0x5) at night.c:33\n#2  0x000056 in main () at night.c:42\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct frame {
    char function[60];
    char file[60];
    int line;
};

static bool parse_frame(const char *text, struct frame *f)
{
    const char *place = strstr(text, " at ");

    if (place == NULL
        || sscanf(place, " at %59[^:]:%d", f->file, &f->line) != 2) {
        return false;
    }
    return sscanf(text, "#%*d %*s in %59s", f->function) == 1
        || sscanf(text, "#%*d %59s", f->function) == 1;
}

int main(void)
{
    char line[300] = "";
    struct frame f = {"", "", 0};

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (parse_frame(line, &f)) {
            printf("look at %s, line %d, in %s\n", f.file, f.line, f.function);
            return 0;
        }
    }
    printf("nothing of yours\n");
    return 1;
}
```

```output for=ex2.c
#0  __strlen_avx2 () from libc.so.6
#1  0x000055 in report (j=0x5) at night.c:33
look at night.c, line 33, in report
```

```output for=ex2.c input="#0  length (text=0x0) at night.c:27\n" exit=0
#0  length (text=0x0) at night.c:27
look at night.c, line 27, in length
```

```output for=ex2.c input="#0  0x00007f in ?? ()\n#1  0x000000 in ?? ()\n" exit=1
#0  0x00007f in ?? ()
#1  0x000000 in ?? ()
nothing of yours
```

A text argument that contains ` at ` would confuse this simple reader. For looking through hundreds of reports, that is good enough.
:::
:::

::: exercise 3 The crash of the night
The program from this chapter should be repaired at the *cause*. An order without a file, or with an empty name, must not get into the list. For each refused order, a line should appear on `stderr`. At the end, the program reports how many were accepted and refused. The memory must be freed. There is one more mistake in it, which you see with `valgrind` or with AddressSanitizer. Save it as `ex3.c`. It should print:

```
order 2 has no file
order 4 has no file
job 1: a.txt
job 3: orders.txt
2 accepted, 2 refused
```

```c file=ex3-starter.c starter
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct job {
    int number;
    char *file;
    struct job *next;
};

static struct job *first = NULL;

static void add(int number, const char *file)
{
    struct job *j = malloc(sizeof *j);
    char *copy = malloc(strlen(file));

    if (j == NULL || copy == NULL) {
        exit(EXIT_FAILURE);
    }
    strcpy(copy, file);
    *j = (struct job){number, copy, first};
    first = j;
}

int main(void)
{
    add(1, "a.txt");
    add(2, NULL);
    add(3, "orders.txt");
    add(4, "");
    for (const struct job *j = first; j != NULL; j = j->next) {
        printf("job %d: %s\n", j->number, j->file);
    }
    return 0;
}
```

::: hint
`add` can hand back a `bool`: was the order accepted?
:::

::: hint
Job 1 should come before job 3. So new jobs belong at the *end* of the list. A pointer to the last `next` helps, as in [Pointers to pointers](06-06-pointers-to-pointers.md).
:::

::: hint
For how many characters does `malloc(strlen(file))` have room, and how many does `strcpy` write?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct job {
    int number;
    char *file;
    struct job *next;
};

static struct job *first = NULL;
static struct job **end = &first;       /* where the next job is hung in */

/* false if the order is not usable. */
static bool add(int number, const char *file)
{
    if (file == NULL || file[0] == '\0') {
        fprintf(stderr, "order %d has no file\n", number);
        return false;
    }

    struct job *j = malloc(sizeof *j);
    char *copy = malloc(strlen(file) + 1);

    if (j == NULL || copy == NULL) {
        fprintf(stderr, "no memory\n");
        exit(EXIT_FAILURE);
    }
    strcpy(copy, file);
    *j = (struct job){number, copy, NULL};
    *end = j;
    end = &j->next;
    return true;
}

static void free_all(void)
{
    while (first != NULL) {
        struct job *next = first->next;

        free(first->file);
        free(first);
        first = next;
    }
    end = &first;
}

int main(void)
{
    static const char *const files[] = {"a.txt", NULL, "orders.txt", ""};
    int accepted = 0;
    int refused = 0;

    for (int i = 0; i < 4; i++) {
        if (add(i + 1, files[i])) {
            accepted++;
        } else {
            refused++;
        }
    }
    for (const struct job *j = first; j != NULL; j = j->next) {
        printf("job %d: %s\n", j->number, j->file);
    }
    printf("%d accepted, %d refused\n", accepted, refused);
    free_all();
    return 0;
}
```

```output for=ex3.c
order 2 has no file
order 4 has no file
job 1: a.txt
job 3: orders.txt
2 accepted, 2 refused
```

The additional mistake was the missing `+ 1` for the end mark: one byte too few. Without a sanitizer, this usually goes well, until it does not. And notice where the check stands now: at the door, and not in the function that crashed.
:::
:::

::: exercise 4 From an empty file
`strace` prints so much that one wants to filter it. Write `ex4.c`. It reads the output of `strace` from the standard input, and lists every request that has failed, with the number of times:

```
openat(AT_FDCWD, "/etc/app.conf", O_RDONLY) = -1 ENOENT (No such file or directory)
openat(AT_FDCWD, "app.conf", O_RDONLY) = 3
read(3, "limit = 20\n", 4096) = 11
openat(AT_FDCWD, "/etc/app.conf", O_RDONLY) = -1 ENOENT (No such file or directory)
connect(4, {sa_family=AF_INET}, 16) = -1 ECONNREFUSED (Connection refused)
```

gives

```
2 openat ENOENT "/etc/app.conf"
1 connect ECONNREFUSED
```

- A failed request contains `) = -1 `, and behind it the name of the error.
- The name of the request ends in front of the first `(`.
- If there is a text in quotes, the first one is printed as well, with its quotes. At most 99 characters are needed.
- Equal lines are counted together, in the order in which they appear first. At most 100 different ones.
- If nothing has failed, print `no failures`.

::: hint
Build the text without the number first, for example `openat ENOENT "/etc/app.conf"`. Then you only have to compare and count texts.
:::

::: hint
Behind the brackets, `strace` sometimes puts several spaces, so that the `=` stand in one column. So look for `= -1 ` only.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="openat(AT_FDCWD, \"/etc/app.conf\", O_RDONLY) = -1 ENOENT (No such file or directory)\nopenat(AT_FDCWD, \"app.conf\", O_RDONLY) = 3\nread(3, \"limit = 20\\n\", 4096) = 11\nopenat(AT_FDCWD, \"/etc/app.conf\", O_RDONLY) = -1 ENOENT (No such file or directory)\nconnect(4, {sa_family=AF_INET}, 16) = -1 ECONNREFUSED (Connection refused)\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_ENTRIES 100
#define TEXT_SIZE 200

struct entry {
    char text[TEXT_SIZE];
    int count;
};

/* Builds NAME ERROR "TEXT". false if this request has not failed. */
static bool describe(const char *line, char out[TEXT_SIZE])
{
    char name[40] = "";
    char error[40] = "";
    char argument[100] = "";
    const char *failure = strstr(line, "= -1 ");
    const char *quote = strchr(line, '"');

    if (failure == NULL || sscanf(line, "%39[^(]", name) != 1
        || sscanf(failure, "= -1 %39s", error) != 1) {
        return false;
    }
    if (quote != NULL && quote < failure
        && sscanf(quote, "\"%99[^\"]", argument) == 1) {
        snprintf(out, TEXT_SIZE, "%s %s \"%s\"", name, error, argument);
    } else {
        snprintf(out, TEXT_SIZE, "%s %s", name, error);
    }
    return true;
}

/* Hands back how many entries are in use now. */
static int count_text(struct entry *list, int used, const char *text)
{
    for (int i = 0; i < used; i++) {
        if (strcmp(list[i].text, text) == 0) {
            list[i].count++;
            return used;
        }
    }
    if (used < MAX_ENTRIES) {
        strcpy(list[used].text, text);
        list[used].count = 1;
        used++;
    }
    return used;
}

int main(void)
{
    static struct entry list[MAX_ENTRIES];
    char line[2000] = "";
    char text[TEXT_SIZE] = "";
    int used = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (describe(line, text)) {
            used = count_text(list, used, text);
        }
    }
    for (int i = 0; i < used; i++) {
        printf("%d %s\n", list[i].count, list[i].text);
    }
    if (used == 0) {
        printf("no failures\n");
    }
    return 0;
}
```

```output for=ex4.c
openat(AT_FDCWD, "/etc/app.conf", O_RDONLY) = -1 ENOENT (No such file or directory)
openat(AT_FDCWD, "app.conf", O_RDONLY) = 3
read(3, "limit = 20
", 4096) = 11
openat(AT_FDCWD, "/etc/app.conf", O_RDONLY) = -1 ENOENT (No such file or directory)
connect(4, {sa_family=AF_INET}, 16) = -1 ECONNREFUSED (Connection refused)
2 openat ENOENT "/etc/app.conf"
1 connect ECONNREFUSED
```

```output for=ex4.c input="close(3) = 0\n"
close(3) = 0
no failures
```

Try it with a real program: `strace ls 2>&1 > /dev/null | ./ex4`. (The order matters: first `stderr`, on which `strace` writes, goes to where the output went until now, into the pipe. Only then is the output of `ls` thrown away.)
:::
:::

::: challenge 5 addr2line in small
With a table of functions, one can find out to which one an address belongs. The input consists of lines as `nm` prints them (address, kind and name, not sorted), a line with `---`, and then addresses in hexadecimal, one in each line:

```
00001200 T main
00001139 t store
00001180 t on_crash
---
0x1145
1200
0x11ff
0x1000
```

Write `ex5.c`. For each address, it prints the function to which it belongs, and the distance from its beginning as a decimal number, as GDB does it:

```
0x1145 store+12
0x1200 main+0
0x11ff on_crash+127
0x1000 ??
```

- An address belongs to the function with the largest address that is not larger than itself. If there is none, print `??`.
- Only the kinds `T` and `t` count, all others are ignored. At most 1000 functions, with names of at most 59 characters.
- The `0x` may be missing. The answer always has it. Lines that are not an address are ignored.
- Sort the table once, and then use a binary search.

::: hint
`qsort` with a comparison of the addresses, without subtraction. For the search, `bsearch` does not fit, because it finds only equal ones. Write your own loop, as in exercise 2 of [12-01](12-01-a-debugging-method.md).
:::

::: hint
`strtoul(text, &end, 16)` accepts both forms, with and without `0x`.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="00001200 T main\n00001139 t store\n00001180 t on_crash\n00004010 D limit\n---\n0x1145\n1200\n0x11ff\n0x1000\n"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FUNCTIONS 1000

struct function {
    unsigned long address;
    char name[60];
};

static int compare(const void *a, const void *b)
{
    const struct function *x = a;
    const struct function *y = b;

    return (x->address > y->address) - (x->address < y->address);
}

static size_t read_table(struct function *table)
{
    char line[200] = "";
    size_t count = 0;

    while (fgets(line, sizeof line, stdin) != NULL
           && strcmp(line, "---\n") != 0) {
        struct function f = {0, ""};
        char kind[4] = "";

        if (sscanf(line, "%lx %3s %59s", &f.address, kind, f.name) == 3
            && (strcmp(kind, "T") == 0 || strcmp(kind, "t") == 0)
            && count < MAX_FUNCTIONS) {
            table[count] = f;
            count++;
        }
    }
    return count;
}

/* The last function that does not begin behind the address, or NULL. */
static const struct function *find(const struct function *table, size_t count,
                                   unsigned long address)
{
    size_t low = 0;                     /* all before low begin early enough */
    size_t high = count;                /* all from high on begin too late */

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (table[middle].address <= address) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low == 0 ? NULL : &table[low - 1];
}

int main(void)
{
    static struct function table[MAX_FUNCTIONS];
    char line[200] = "";
    size_t count = read_table(table);

    qsort(table, count, sizeof table[0], compare);
    while (fgets(line, sizeof line, stdin) != NULL) {
        char *end = NULL;
        unsigned long address = strtoul(line, &end, 16);

        if (end == line || *end != '\n') {
            continue;
        }

        const struct function *f = find(table, count, address);

        if (f == NULL) {
            printf("0x%lx ??\n", address);
        } else {
            printf("0x%lx %s+%lu\n", address, f->name, address - f->address);
        }
    }
    return 0;
}
```

```output for=ex5.c
00001200 T main
00001139 t store
00001180 t on_crash
00004010 D limit
---
0x1145
0x1145 store+12
1200
0x1200 main+0
0x11ff
0x11ff on_crash+127
0x1000
0x1000 ??
```

```output for=ex5.c input="---\n0x10\nhello\n"
---
0x10
0x10 ??
hello
```

The real `addr2line` also knows the lines, because the table from `-g` contains an entry for each piece of machine code. The search is the same.
:::
:::

## Quiz [Core]

```quiz
Q: In a backtrace, what stands at number 0?
- [ ] the function in which the mistake is :: Often it is not. It is only where the program noticed it.
- [x] the function in which the program was at the last moment :: Yes. From there, you go down, to the callers.
- [ ] `main` :: It stands at the bottom, because it was called first.
why: The place of the crash and the place of the mistake are two things.

Q: `./night` crashes, and there is no file `core`. What is the most likely reason?
- [ ] The program was built without `-g` :: The dump is written all the same. Only the names would be missing.
- [x] The limit is 0, or the system sends the dumps somewhere else :: Yes. `ulimit -c`, and `cat /proc/sys/kernel/core_pattern`.
- [ ] The crash was not bad enough :: Each SIGSEGV counts.
why: By default, core dumps are usually switched off.

Q: Which command is not possible with a core dump?
- [ ] `print *first` :: The memory is in the dump.
- [ ] `up` :: The stack is in there, too.
- [x] `continue` :: Yes. The program no longer exists. You see only its last moment.
why: A dump is a photograph, and not a film.

Q: A program does not find its settings file, and you do not know where it looks. What helps the quickest?
- [ ] `nm ./program` :: This shows names of functions, and not of files.
- [x] `strace -e trace=file ./program` :: Yes. Each attempt is listed, with the complete path and the answer.
- [ ] a core dump :: The program does not crash.
why: To open a file, every program must ask the system.

Q: Why should you keep the exact file of each delivered program?
- [x] The addresses in a dump or a backtrace belong only to this build :: Yes. With another one, you get wrong functions and lines.
- [ ] So that you need not build it again if somebody loses it :: This is practical, but not the main reason.
- [ ] Because Git cannot store programs :: It could, but one does not do that.
why: Program, table and version belong together.
```

## Summary [Core]

::: summary
- Read a backtrace from the top to the first frame of your own. Then follow the wrong value to the place where it comes from.
- `ulimit -c unlimited` switches core dumps on. `gdb ./program core` opens them.
- Keep the delivered program with its table. A dump fits only to this file, and it contains secrets.
- A program can print its own addresses. `addr2line` makes lines out of them.
- `strace` shows each request to the system, and the answer. It works without any source text.
- Repair the cause, and not number 0.

| To do this | Write this |
|---|---|
| allow dumps in this shell | `ulimit -c unlimited` |
| where do they go? | `cat /proc/sys/kernel/core_pattern` |
| open one | `gdb ./night core.2741`, then `backtrace` |
| dump of a running program | `gcore PID` |
| address to line | `addr2line -f -e program 0x11e1` |
| which files? | `strace -e trace=file ./program` |
| why does it hang? | `strace -p PID` |
| what if the disk is full? | `strace -e inject=write:error=ENOSPC ./program` |
:::

A dump shows the last moment. But often, you want to know what happened *before*: which order came in, which way did the program take, what was unusual an hour ago? Only the program itself can write this down, while it is running. How to do that without drowning in text is the topic of the next chapter.
