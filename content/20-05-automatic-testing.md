# Automatic testing

Anna has added a module to a small program. She builds it, all tests pass, and she commits. Then she goes on holiday. An hour later, Ben gets the project:

```c file=count.h
#ifndef COUNT_H
#define COUNT_H

/* How many times does c occur in text? */
int count_char(const char *text, char c);

#endif
```

```c file=count.c part flags="-Wconversion -Wshadow"
#include "count.h"

int count_char(const char *text, char c)
{
    int count = 0;

    for (; *text != '\0'; text++) {
        if (*text == c) {
            count++;
        }
    }
    return count;
}
```

```c file=test.c with="count.c" flags="-Wconversion -Wshadow"
#include <stdio.h>

#include "count.h"

int main(void)
{
    int failed = 0;

    failed += count_char("banana", 'a') != 3;
    failed += count_char("", 'a') != 0;
    failed += count_char("xyz", 'a') != 0;
    printf("%d failed\n", failed);
    return failed == 0 ? 0 : 1;
}
```

```output for=test.c
0 failed
```

```console setup="export GIT_CONFIG_GLOBAL=$PWD/.gitrules GIT_CONFIG_NOSYSTEM=1; printf '[user]\n name = Anna\n email = anna@example.com\n[init]\n defaultBranch = main\n[advice]\n detachedHead = false\n' > .gitrules; mkdir anna; cp count.h count.c test.c anna; cd anna; git init -q; git add count.c test.c; git commit -q -m 'Count characters'"
$ gcc -std=c17 -Wall test.c count.c -o test && ./test
0 failed
$ cd ..; git clone -q anna ben; cd ben
$ gcc -std=c17 -Wall test.c count.c -o test && ./test
test.c:3:10: fatal error: count.h: No such file or directory
    3 | #include "count.h"
      |          ^~~~~~~~~
compilation terminated.
count.c:1:10: fatal error: count.h: No such file or directory
    1 | #include "count.h"
      |          ^~~~~~~~~
compilation terminated.
```

At Anna's, everything works. At Ben's, not even the first file compiles. She forgot `git add count.h`. On her computer, the file is there, of course. `git status` would have told her, but she did not look.

"But it works on my machine!" You will hear this sentence often, and say it yourself. The cure is a machine that belongs to nobody. It gets only what was really committed, and it tries it out after *every* change, also on Friday evening, and also if everybody is in a hurry.

::: goals
- Put all checks of a project into one command
- Understand continuous integration, and read a file with its steps
- Test the real firmware on a board, with a second computer that asks and measures
- Deal with tests that fail only now and then
- Know when a green light means nothing
:::

## One command for everything [Core]

In this book, you have met many tools that check a program: warnings, tests, sanitizers, clang-format, cppcheck. Nobody starts five tools by hand before each commit. So put them into one script:

```bash file=check.sh
#!/bin/bash
# Runs all checks. Ends with 0 only if everything is all right.
set -euo pipefail

step() { echo "== $1"; }

step "layout"
clang-format --dry-run -Werror ./*.c ./*.h

step "build without warnings"
gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
    test.c count.c -o /tmp/count-test

step "tests"
/tmp/count-test

step "tests with sanitizers"
gcc -std=c17 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
    test.c count.c -o /tmp/count-test-san
/tmp/count-test-san

step "static analysis"
cppcheck --quiet --error-exitcode=1 --enable=warning,style count.c

echo "ALL CHECKS PASSED"
```

```yaml file=.clang-format
BasedOnStyle: LLVM
IndentWidth: 4
BreakBeforeBraces: Linux
```

The third line is the most important one. Normally, a shell script simply goes on if a command fails. (This is how the [Steam bug](01-03-the-terminal.md) could happen.) It switches on three rules:

- `-e`: as soon as a command fails, the script ends, with the exit status of this command.
- `-u`: using a variable that was never set is also a failure.
- `-o pipefail`: in a pipe such as `a | b`, it is a failure if `a` fails. Normally, only the last command counts.

```console needs="clang-format cppcheck" setup="mkdir p; cp count.h count.c test.c check.sh .clang-format p; cd p"
$ bash check.sh
== layout
== build without warnings
== tests
0 failed
== tests with sanitizers
0 failed
== static analysis
ALL CHECKS PASSED
$ sed -i 's/count = 0;/count = 1;/' count.c
$ bash check.sh; echo "exit status $?"
== layout
== build without warnings
== tests
3 failed
exit status 1
```

After the change, the script has stopped at the third step, and the exit status is 1. The later steps were not even tried.

The order is not chance. First comes what is fast and fails often, and last what takes long. Whoever has only forgotten a space should find out after one second, and not after ten minutes.

(In a project with CMake, the script calls `cmake --workflow`, or `ctest`, as in [CMake options](11-09-cmake-options-tests-presets.md). The idea is the same: *one* command, and one exit status.)

## Continuous integration [Core]

Now we need the machine that starts this script by itself. This is called **continuous integration**, or **CI** for short. The word comes from a time in which each programmer worked alone for weeks, and then everybody tried to put the parts together. That was terrible. The answer was: put them together all the time, many times a day, and test each time.

```flow alt="Somebody pushes a commit. A fresh, empty computer clones the project and runs the check script. If all is right, the change may be merged. If not, the author gets a message."
git push -> A fresh computer clones the project -> check.sh
check.sh -> Exit status 0?
Exit status 0? -yes-> Green: may be merged [good]
Exit status 0? -no-> Red: the author gets a message [bad]
```

All large websites for Git offer such computers: GitHub, GitLab and others. What they should do stands in a file in your project. On GitHub, this service is called *GitHub Actions*, and the file could be `.github/workflows/checks.yml`. It is called a **workflow file**. What belongs together is indented by the same amount, and each `-` begins a new entry of a list:

```yaml file=checks.yml
name: checks
on: [push, pull_request]

jobs:
  pc:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - run: sudo apt-get update && sudo apt-get install -y clang-format cppcheck
      - run: bash check.sh

  firmware:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - run: sudo apt-get update && sudo apt-get install -y gcc-arm-none-eabi qemu-system-arm
      - run: bash check-board.sh
```

(NOT TESTED: this file was written from the documentation, because the book has no access to such a server. The script `check.sh` was run, as you have seen. The version behind `checkout@` changes from time to time.)

| Line | Meaning |
|---|---|
| `name:` | the name that is shown on the website. You choose it |
| `on: [push, pull_request]` | when: after each push, and for each pull request (see below) |
| `jobs:` | two independent tasks. We have called them `pc` and `firmware`. They run at the same time, on two computers |
| `runs-on: ubuntu-latest` | what kind of computer: the newest Ubuntu that GitHub offers. GCC and CMake are already installed there |
| `steps:` | one after the other. If one fails, the job stops |
| `uses: actions/checkout` | a finished building block: clones your project |
| `run:` | a command, as in the terminal. `sudo apt-get install` installs what is missing, as on [your own Ubuntu](01-02-set-up-your-computer.md) |

(The script `check-board.sh` comes later in this chapter.) A **pull request** is a question: "I have changed something in a branch of my own. May it go into the main branch?" The others look at it on the website, and somebody presses the button that *merges* it, so takes it over into the main branch. The CI runs before that, and its result stands next to the button.

Look at how little is in it. The checks themselves are in `check.sh`. This is on purpose: you can run the same script on your own computer, and if you change to another website, you only rewrite these few lines.

The computer is *fresh* for each run: it has the usual tools, but nothing of you, and it is thrown away afterwards. That is why the forgotten `count.h` would have been noticed within a minute.

### Rules that make it work

1. **Red is repaired at once**, before anything new. If it is red for three days, nobody looks at it any more.
2. **Only green changes get into the main branch.** One can set up the website so that the button does not work otherwise.
3. **It must be fast.** Five to ten minutes. Slow tests run at night.
4. **Every mistake that slips through gets a test.** So the net becomes tighter each time.

::: mental-model The smoke detector
You could walk through all rooms every hour and sniff for smoke. For two days, you would do it. A smoke detector does it for years, also at night, without getting bored. It does not put out a fire. It only makes sure that you know about it *early*, when it is still small.

And exactly because one relies on it, one must test it from time to time: press the button. If the battery is empty, it is just as quiet as if everything were fine.

**Where this breaks down:** a smoke detector finds every fire. CI finds only what somebody has written a test for.
:::

::: bug-story The backup that wrote to nobody
On 31 January 2017, a tired engineer at GitLab, a website for Git projects, was working on two computers. The first one held all the data of the website, the second one a copy. The copy was out of date. So the engineer wanted to delete it, and fetch it again. But the window in which they typed the command belonged to the *first* computer. After a second or two, they noticed it and stopped. But of 300 gigabytes, nearly nothing was left.

"No problem, there is a backup every day." The team went to look:

1. The place on the internet where the daily backups should be was *empty*.
2. The reason: the backup was made with version 9.2 of a program, but the data had been stored with version 9.6. The program did not accept this. It stopped each day with an error message.
3. These messages were sent by email. But the mails were missing a certain confirmation of who had sent them. So the mail server of the receiver refused them. Nobody had ever seen one.

By pure chance, an engineer had made another copy by hand six hours earlier, for a test. With it, the website came back after about 18 hours. What had been written in those six hours was gone, for about 5,000 projects.

GitLab wrote all this down publicly, and many teams have learned from it. An automatic job that fails silently is worse than none, because you *believe* that you have it. So ask not only "is there an alarm?", but also "when did I last see it work?" For backups, this means: play one back regularly. For CI: build in a mistake on purpose, and see whether it turns red.
:::

```quiz
Q: The CI has been red since Monday, because one test needs a server that is switched off. What is the best thing to do?
- [ ] Ignore it, everybody knows the reason :: Then nobody notices the next, real mistake.
- [x] Repair the test or take it out today, and write down that it is missing :: Yes. Red must always mean: something is wrong *now*.
- [ ] Switch the CI off until the server is back :: Then everything is unwatched.
why: An alarm that rings all the time is no alarm any more.
```

## Hardware in the loop [Core]

All this happens on PCs. But your product is a board with a chip. Is the driver right? Does the firmware start at all? For this, the board itself must become part of the automatic test. This is called **hardware-in-the-loop** testing, or **HIL** for short.

A PC plays the world around the board. It gives the board something, looks at how it reacts, and gives it the next thing. So the real hardware stands in the middle of a circle, a loop.

```flow alt="The test program on the PC starts everything. It switches the power supply, loads the firmware with the debug probe, sends commands over the serial port, and plays sensor signals. It measures the pins of the board and compares."
Test program on the PC -> Debug probe: loads the new firmware -> Board
Test program on the PC -> Relay: switches the power off and on -> Board
Test program on the PC -> Serial port: commands and answers -> Board
Test program on the PC -> Signals: plays a sensor, measures pins -> Board
```

| Part | What for | Simple form |
|---|---|---|
| **debug probe** | load the firmware that was just built | the one on your desk, with OpenOCD |
| **power switch** | begin from zero, and rescue a board that hangs | a relay: a switch that is operated by a signal and not by a finger |
| **serial port** | ask and command | the USB cable of the board |
| **signals** | play a button, a voltage, a sensor. Measure outputs | a *second* cheap board that does only this |

The most important part is the power switch. Sooner or later, a new firmware will hang. If nobody can switch the board off and on again without walking to it, the whole system stands still over the weekend.

### A small test bench

The place where a device is tested, with everything connected to it, is called a **test bench**. We build a small one. Here is firmware for a lamp. It understands a few commands over the UART, and one of them returns its version:

```c file=device.c std=gnu17 part compiler=arm-none-eabi-gcc
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define VERSION "lamp 1.4"

#define UART_DATA    (*(volatile uint32_t *)0x40004000)
#define UART_STATE   (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL (*(volatile uint32_t *)0x40004008)
#define UART_DIVIDER (*(volatile uint32_t *)0x40004010)
#define LEDS         (*(volatile uint32_t *)0x40028000)

enum { SENDER_FULL = 1u << 0, HAS_BYTE = 1u << 1 };     /* bits of UART_STATE */
enum { SENDER_ON = 1u << 0, RECEIVER_ON = 1u << 1 };    /* bits of UART_CONTROL */

static void answer(const char *text)
{
    for (; *text != '\0'; text++) {
        while (UART_STATE & SENDER_FULL) {
            /* wait until there is room */
        }
        UART_DATA = (unsigned char)*text;
    }
}

static bool same(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

/* Waits for a whole line. What does not fit is dropped. */
static void read_line(char *line, size_t size)
{
    size_t length = 0;

    for (;;) {
        while (!(UART_STATE & HAS_BYTE)) {
            /* nothing there yet */
        }
        char c = (char)UART_DATA;

        if (c == '\n') {
            line[length] = '\0';
            return;
        }
        if (length + 1 < size) {
            line[length] = c;
            length++;
        }
    }
}

int main(void)
{
    char line[20];

    UART_DIVIDER = 217;                 /* 25 MHz / 115200 */
    UART_CONTROL = SENDER_ON | RECEIVER_ON;
    answer("ready\n");
    for (;;) {
        read_line(line, sizeof line);
        if (same(line, "version")) {
            answer(VERSION "\n");
        } else if (same(line, "lamp 1")) {
            LEDS |= 1u;
            answer("ok\n");
        } else if (same(line, "lamp 0")) {
            LEDS &= ~1u;
            answer("ok\n");
        } else if (same(line, "lamp?")) {
            answer(LEDS & 1u ? "on\n" : "off\n");
        } else {
            answer("unknown\n");
        }
    }
}
```

And this is the test bench, a program for the PC. It speaks to the board, and compares each answer with the expected one. It must be prepared for everything: a wrong answer, half an answer, or none at all.

```c file=bench.c std=gnu17 part flags="-Wconversion -Wshadow"
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

struct board {
    pid_t pid;
    int to;                     /* we write here */
    int from;                   /* we read here */
};

/* Starts a program that behaves like a cable to the board. */
static bool board_connect(struct board *b, char *command[])
{
    int down[2];
    int up[2];

    if (pipe(down) != 0 || pipe(up) != 0) {
        return false;
    }
    b->pid = fork();
    if (b->pid == 0) {
        dup2(down[0], STDIN_FILENO);
        dup2(up[1], STDOUT_FILENO);
        close(down[0]);
        close(down[1]);
        close(up[0]);
        close(up[1]);
        execvp(command[0], command);
        _exit(127);
    }
    close(down[0]);
    close(up[1]);
    b->to = down[1];
    b->from = up[0];
    return b->pid > 0;
}

static void board_disconnect(struct board *b)
{
    kill(b->pid, SIGTERM);
    waitpid(b->pid, NULL, 0);
    close(b->to);
    close(b->from);
}

/* Reads one line without the new line. false: too long, silence or the end. */
static bool board_line(struct board *b, char *line, size_t size, int wait_ms)
{
    size_t length = 0;

    while (length + 1 < size) {
        struct pollfd source = {.fd = b->from, .events = POLLIN};
        char c = '\0';

        if (poll(&source, 1, wait_ms) <= 0 || read(b->from, &c, 1) != 1) {
            break;
        }
        if (c == '\n') {
            line[length] = '\0';
            return true;
        }
        line[length] = c;
        length++;
    }
    line[length] = '\0';
    return false;
}

/* Sends a line (or nothing, if send is NULL), and compares the answer. */
static bool ask(struct board *b, const char *send, const char *want)
{
    char got[80];

    if (send != NULL) {
        dprintf(b->to, "%s\n", send);
    }
    if (!board_line(b, got, sizeof got, 2000)) {
        snprintf(got, sizeof got, "no answer");
    }

    bool ok = strcmp(got, want) == 0;

    printf("%-6s %-10s %s\n", ok ? "ok" : "FAILED", send != NULL ? send : "(start)", got);
    return ok;
}

int main(int argc, char *argv[])
{
    static const struct {
        const char *send;
        const char *want;
    } steps[] = {
        {NULL, "ready"}, {"version", "lamp 1.4"}, {"lamp?", "off"},
        {"lamp 1", "ok"}, {"lamp?", "on"}, {"lamp 0", "ok"},
        {"lamp?", "off"}, {"lamp 7", "unknown"},
    };
    struct board b;
    int failed = 0;

    if (argc < 2 || !board_connect(&b, argv + 1)) {
        fprintf(stderr, "usage: bench COMMAND...\n");
        return 2;
    }
    signal(SIGPIPE, SIG_IGN);           /* the board may disappear at any time */
    for (size_t i = 0; i < sizeof steps / sizeof steps[0] && failed == 0; i++) {
        failed += !ask(&b, steps[i].send, steps[i].want);
    }
    board_disconnect(&b);
    printf("%s\n", failed == 0 ? "board is all right" : "STOPPED");
    return failed == 0 ? 0 : 1;
}
```

You know all the pieces: `pipe`, `fork` and `exec` from [Pipes](15-05-pipes.md), and `poll` with a time limit from [Waiting for many things](15-11-waiting-for-many-things.md). The most important number is the 2000 in `ask`: if the board is silent for 2000 ms, it counts as "no answer". A test bench never waits without a limit.

The program does not know what is at the other end. Everything that stands behind `./bench` on the command line is a command. `board_connect` starts it, writes to its input (through the pipe `down`), and reads its output (through the pipe `up`). Here, this command is a script that starts QEMU with our firmware. For a real board, it could be a small program that passes everything on to the serial port.

```c file=startup.c hidden std=gnu17 part compiler=arm-none-eabi-gcc
#include <stdint.h>

/* Places from the linker script. Only their addresses are interesting. */
extern uint32_t stack_top;
extern uint32_t data_source;                    /* in the flash */
extern uint32_t data_begin;
extern uint32_t data_end;
extern uint32_t bss_begin;
extern uint32_t bss_end;

int main(void);
void stop(void);

/* The first function of all. */
void reset(void)
{
    const uint32_t *from = &data_source;

    for (uint32_t *to = &data_begin; to < &data_end; to++) {
        *to = *from;
        from++;
    }
    for (uint32_t *to = &bss_begin; to < &bss_end; to++) {
        *to = 0;
    }
    main();
    stop();                                     /* only for our experiments */
    for (;;) {
        /* main must not return. If it does, stay here. */
    }
}

/* For everything for which the program has no function of its own. */
void unexpected(void)
{
    for (;;) {
        /* stay here, so that the debugger can find us */
    }
}

/* weak: if the program defines a function with this name, it wins. */
__attribute__((weak, alias("unexpected"))) void nmi(void);
__attribute__((weak, alias("unexpected"))) void fault(void);
__attribute__((weak, alias("unexpected"))) void svc(void);
__attribute__((weak, alias("unexpected"))) void pendsv(void);
__attribute__((weak, alias("unexpected"))) void systick(void);

/* The peripherals of our board, in the order of its manual. */
__attribute__((weak, alias("unexpected"))) void uart0_receive(void);
__attribute__((weak, alias("unexpected"))) void uart0_send(void);
__attribute__((weak, alias("unexpected"))) void timer0(void);
__attribute__((weak, alias("unexpected"))) void timer1(void);
__attribute__((weak, alias("unexpected"))) void dualtimer(void);

typedef void (*handler)(void);

__attribute__((section(".vectors"), used))
static const union {
    const void *stack;
    handler function;
} vectors[16 + 32] = {
    [0] = {.stack = &stack_top},
    [1] = {.function = reset},
    [2] = {.function = nmi},
    [3] = {.function = fault},                  /* HardFault */
    [4] = {.function = fault},                  /* memory protection */
    [5] = {.function = fault},                  /* bus */
    [6] = {.function = fault},                  /* invalid instruction */
    [11] = {.function = svc},
    [14] = {.function = pendsv},
    [15] = {.function = systick},
    [16 + 0] = {.function = uart0_receive},
    [16 + 1] = {.function = uart0_send},
    [16 + 8] = {.function = timer0},
    [16 + 9] = {.function = timer1},
    [16 + 10] = {.function = dualtimer}
};
```

```c file=say.h hidden
#ifndef SAY_H
#define SAY_H

#include <stdint.h>

void say(const char *text);
void say_hex(const char *name, uint32_t value);         /* name 0x0000002a */
void say_number(const char *name, uint32_t value);      /* name 42 */

/* Ends the program, and QEMU with it. Only for trying things out. */
void stop(void);

#endif
```

```c file=say.c hidden std=gnu17 part compiler=arm-none-eabi-gcc
#include "say.h"

#define UART_DATA (*(volatile uint32_t *)0x40004000)
#define UART_STATE (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL (*(volatile uint32_t *)0x40004008)
#define UART_DIVIDER (*(volatile uint32_t *)0x40004010)

enum { SENDER_FULL = 1u << 0, SENDER_ON = 1u << 0 };

void say(const char *text)
{
    UART_DIVIDER = 217;                 /* 25 MHz / 115200 */
    UART_CONTROL = SENDER_ON;
    for (; *text != '\0'; text++) {
        while (UART_STATE & SENDER_FULL) {
            /* wait until there is room */
        }
        UART_DATA = (unsigned char)*text;
    }
}

void say_hex(const char *name, uint32_t value)
{
    char text[] = " 0x00000000\n";

    for (int i = 0; i < 8; i++) {
        text[10 - i] = "0123456789abcdef"[value & 15];
        value >>= 4;
    }
    say(name);
    say(text);
}

void say_number(const char *name, uint32_t value)
{
    char text[13];
    int place = 11;

    text[11] = '\n';
    text[12] = '\0';
    do {
        place--;
        text[place] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0);
    say(name);
    say(" ");
    say(text + place);
}

/* Semihosting: asks the debugger, here QEMU, to end the program. */
void stop(void)
{
    register int operation __asm__("r0") = 0x18;
    register int reason __asm__("r1") = 0x20026;

    __asm__ volatile ("bkpt 0xAB" : "+r" (operation) : "r" (reason) : "memory");
    for (;;) {
        /* without a debugger, we stay here */
    }
}

/* The core comes here after a fault. See startup.c. */
void fault(void)
{
    uint32_t reason = *(volatile uint32_t *)0xE000ED28;

    say("fault");
    if (reason & 1u << 15) {
        say_hex(" at", *(volatile uint32_t *)0xE000ED38);
    } else {
        say_hex(", reason", reason);
    }
    stop();
}
```

```c file=placement.ld hidden part
/* As small.ld from chapter 16-09, plus .ramfunc and the two names for the flash. */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
ENTRY(reset)
flash_begin = ORIGIN(flash);
flash_end = ORIGIN(flash) + LENGTH(flash);
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash
    .data :
    {
        data_begin = .;
        *(.data*)
        . = ALIGN(4);
        *(.ramfunc*)
        . = ALIGN(4);
        data_end = .;
    } > ram AT > flash
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
}
```

```bash file=build-firmware.sh
#!/bin/bash
# Usage: build-firmware.sh DEVICE.c OUTPUT.elf
set -euo pipefail
arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -Werror \
    -ffreestanding -nostdlib -T placement.ld startup.c say.c "$1" -lgcc -o "$2"
```

```bash file=board.sh
#!/bin/bash
# The "cable" to the board. Here, the board is played by QEMU.
# exec: QEMU takes the place of this script, so that bench can end it.
exec qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio \
    -kernel "$1" 2>/dev/null
```

```console needs="qemu-system-arm arm-none-eabi-gcc" timeout=60
$ gcc -std=gnu17 -Wall -Wextra bench.c -o bench
$ bash build-firmware.sh device.c good.elf
$ ./bench bash board.sh good.elf
ok     (start)    ready
ok     version    lamp 1.4
ok     lamp?      off
ok     lamp 1     ok
ok     lamp?      on
ok     lamp 0     ok
ok     lamp?      off
ok     lamp 7     unknown
board is all right
```

(`startup.c`, `say.c` and `placement.ld` are the files from [Timers](17-03-timers.md).) The complete firmware was started, and asked seven questions, in about a second. Now a new version with a mistake: somebody has written a loop that never ends into the part that switches the lamp off.

```console needs="qemu-system-arm arm-none-eabi-gcc" continue timeout=60
$ sed 's/LEDS &= ~1u;/for (;;) { }/' device.c > hangs.c
$ bash build-firmware.sh hangs.c bad.elf
$ ./bench bash board.sh bad.elf; echo "exit status $?"
ok     (start)    ready
ok     version    lamp 1.4
ok     lamp?      off
ok     lamp 1     ok
ok     lamp?      on
FAILED lamp 0     no answer
STOPPED
exit status 1
```

The bench waits two seconds, gives up, and says exactly at which step the silence began. The exit status is 1. So these three commands can become one more script for the CI. This is `check-board.sh`, which the job `firmware` in our workflow file calls:

```bash file=check-board.sh
#!/bin/bash
set -euo pipefail
gcc -std=gnu17 -Wall -Wextra -Werror bench.c -o bench
bash build-firmware.sh device.c good.elf
./bench bash board.sh good.elf
```

On the computers of GitHub, there is no real board. There, QEMU must do. For a real one, you put a PC of your own beside it, and install a small program from the website, a so-called *runner*. It asks the website for work. Then a job with `runs-on: self-hosted` runs on your PC, and `board.sh` speaks to the real serial port.

What our bench cannot see: whether the lamp really shines. It only asks the firmware, and the firmware could lie. A real bench would measure the voltage at the pin with a second board. **Do not ask the patient whether they are healthy. Measure.**

::: tip Always ask for the version first
The most embarrassing mistake in this kind of test: the new firmware was not loaded, and the test happily runs with the old one. So give every build its own version, and let the first question be `version`. The build can pass the Git commit as a macro: `gcc -DVERSION="\"$(git describe --always)\"" ...`.
:::

::: in-firmware How much on the board?
The board is slow, there is only one of it, and loading costs seconds. So test there only what cannot be tested elsewhere: does it start? Do the drivers speak to the real chips? Is the timing right? Does it survive a power cut during an update? The hundreds of cases for the logic stay on the PC. Many teams run ten minutes on the board for each change, and a long test every night: thousands of restarts, or eight hours of normal work.
:::

## Tests that fail only sometimes [Core]

::: mistake Press the button again
A test passes nineteen times, and fails the twentieth time. Nothing was changed. Such a test is called **flaky**. Here is one. To make the rare case visible, the program repeats the test 2000 times:

```c file=flaky.c broken varying-output exit=1
/* BROKEN - do not copy */
#include <stdio.h>
#include <time.h>

/* The function that should be tested: how many ms have passed? */
static long elapsed_ms(struct timespec from, struct timespec to)
{
    return (to.tv_nsec - from.tv_nsec) / 1000000;
}

int main(void)
{
    int failed = 0;

    for (int run = 0; run < 2000; run++) {
        struct timespec start;
        struct timespec end;

        timespec_get(&start, TIME_UTC);
        do {
            timespec_get(&end, TIME_UTC);
        } while (end.tv_nsec / 1000000 == start.tv_nsec / 1000000);
        if (elapsed_ms(start, end) < 0) {
            failed++;
        }
    }
    printf("%s\n", failed == 0 ? "never failed" : "failed now and then");
    return failed == 0 ? 0 : 1;
}
```

```output for=flaky.c match="failed now and then"
failed now and then
```

**What you see:** each run measures a very short time, about a millisecond. In about one of a thousand runs, a *negative* time comes out. If the CI ran it only once, it would be red about once in a thousand times. The usual reaction is to press "run again". It becomes green, and everybody goes on working.

**Why:** the test is right. The function that it tests, `elapsed_ms`, is wrong. `tv_nsec` starts again at 0 with each new second. If the measurement goes over the border of a second, the seconds in `tv_sec` are missing in the calculation. And so it would also happen in the finished product.

**Fixed:** `(to.tv_sec - from.tv_sec) * 1000 + (to.tv_nsec - from.tv_nsec) / 1000000`

**How to avoid it:** a flaky test is always a mistake: either in the test, or in the program. Find out which. The usual reasons are the time, results that come in a different order each time, a value that was never set, two threads, or something left over from the test before. If you cannot search today, switch this one test off, and write it into a list of open problems. Let the test repeat itself many times, as here. Then "sometimes" becomes "always".
:::

::: bug-story This chapter had a flaky test, too
While this book was being finished, all of its programs were checked once more, several chapters at the same time. The board test from above had passed many times. Now, it failed once: `lamp 0` was answered with `unknown`.

It would have been easy to start it again. But the reason was a real mistake in the firmware of the lamp. Its function for printing switched the UART on for sending, and in doing so switched the *receiver* off for a moment. Directly after the answer, the receiver was switched on again. Normally, this was fast enough. But the computer was very busy that day. The test bench had already sent the first letters of the next command, and they were lost. The rest was no longer a known command.

The firmware that you see above is the corrected one: the receiver is switched on once at the start, and stays on. On a real board, this mistake would have shown itself perhaps once a month, at the customer's.
:::

Some shorter ones:

- **The test needs the internet.** Then the CI is red when a stranger's website is slow. Bring what you need along, or play it.
- **Only one compiler.** Let the CI build with GCC *and* Clang, and for the PC *and* for the chip. Each finds something that the others overlook.
- **`|| true` behind a command**, as in `./test || true`. It means "if this fails, do `true`", and `true` always succeeds. Somebody added it for one day, and since then this step can never be red.
- **Passwords in the workflow file.** Everybody can read them. On GitHub, one enters them under "Settings", "Secrets", and the workflow only gets their names.
- **The CI knows more than the README.** If one needs six steps that stand only in the workflow file, a new colleague will not find them. Put them into the script.

::: wondering
**Is this worth it for me alone?** The script `check.sh` always, from the first week on. The CI costs nothing for public projects on GitHub, and takes half an hour to set up. The first time it finds a forgotten file, it has paid for itself.

**Who tests the tests?** You, by breaking the program on purpose. There are even tools for it. They change a `<` into a `<=` and look whether any test notices. This is called *mutation testing*.

**What is CD?** Often one reads "CI/CD". CD stands for *continuous delivery*: if everything is green, the finished product is also built and made ready by itself, or even sent out. For firmware, a human being should still press the last button, and send it to a few devices first. You know why from [Firmware update](19-10-firmware-update.md).
:::

## When did it break? [Deeper]

The night test is red. Since yesterday, there have been 30 commits. Which one was it? Because you have *one* command with *one* exit status, Git can search by itself. In this example, `quick.sh` builds the program and runs only the fast tests. `HEAD~29` is the commit 29 steps before the newest one. We tell Git: the newest one is bad, and that old one was good.

```console setup="export GIT_CONFIG_GLOBAL=$PWD/.gitrules GIT_CONFIG_NOSYSTEM=1 GIT_AUTHOR_DATE='2026-05-01T12:00:00Z' GIT_COMMITTER_DATE='2026-05-01T12:00:00Z'; git config --global user.name Anna; git config --global user.email anna@example.org; git config --global init.defaultBranch main; mkdir p; cp count.h count.c test.c p; cd p; echo 'gcc -std=c17 test.c count.c -o /tmp/bisect-test && /tmp/bisect-test > /dev/null' > quick.sh; git init -q; git add .; git commit -q -m 'Change 1'; for i in $(seq 2 30); do echo $i >> notes.txt; if [ $i = 19 ]; then sed -i 's/count = 0;/count = 1;/' count.c; fi; git add .; git commit -q -m Change-$i; done" match="Change-19"
$ git log --oneline | wc -l
30
$ git bisect start HEAD HEAD~29 > /dev/null
$ git bisect run bash quick.sh 2>/dev/null | grep -A 5 'first'
4235d697374225b204c0e6b8be9ab676dd144447 is the first bad commit
commit 4235d697374225b204c0e6b8be9ab676dd144447
Author: Anna <anna@example.org>
Date:   Fri May 1 12:00:00 2026 +0000

    Change-19
--
bisect found first bad commit
```

`git bisect run` jumped into the middle, ran the script, and halved the rest each time. After five steps, commit 19 was found. This works well only if each commit can be built. That is one more reason for small, complete commits.

## A board that strangers can use [Expert]

For a public project, everybody can propose a change, and the CI runs it. This means: *a stranger's code runs on your computer.* The computers of the websites are thrown away after each run, so this does little harm. But the PC beside your board, with the *runner* on it, is a normal computer in your network. If it runs every proposal without a question, you have opened a door. (You know this kind of thinking from [Secure code](20-03-secure-code.md).) So let the jobs with hardware run only for the main branch, or after somebody has looked at the proposal and pressed a button. And give this PC no access to anything else.

## Exercises [Core]

Save your answers in `my-work/20-05/`, and check them from there with
`python3 ../../tools/try.py 20-05 1`.

::: exercise 1 Predict, then count correctly
A test program runs in the CI. What does it print? And will the CI be green or red?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    const int results[] = {1, 0, 1, 1, 0};      /* 1: passed, 0: failed */
    int failed = 0;

    for (int i = 0; i < 5; i++) {
        if (results[i] == 0) {
            failed++;
        }
    }
    printf("%d of 5 failed\n", failed);
    return 0;
}
```

```output for=ex1-start.c predict
2 of 5 failed
```

The CI only looks at the exit status, so it is green. Save the program as `ex1.c`, and repair it. It should also print the numbers of the failed tests, counted from 1:

```
test 2 failed
test 5 failed
2 of 5 failed
```

::: hint
What does `main` have to return if something has failed?
:::

::: solution
```c file=ex1.c exit=1
#include <stdio.h>

int main(void)
{
    const int results[] = {1, 0, 1, 1, 0};      /* 1: passed, 0: failed */
    int failed = 0;

    for (int i = 0; i < 5; i++) {
        if (results[i] == 0) {
            failed++;
            printf("test %d failed\n", i + 1);
        }
    }
    printf("%d of 5 failed\n", failed);
    return failed == 0 ? 0 : 1;
}
```

```output for=ex1.c
test 2 failed
test 5 failed
2 of 5 failed
```

Do not write `return failed;`. On Linux, only the lowest 8 bits of the exit status arrive. With exactly 256 failures, the CI would be green.
:::
:::

::: exercise 2 Complete the waiting
The board needs some time to answer. `wait_for_answer` asks again and again, until there is an answer or the time is over. Complete it. The time is played: `pause_ms` lets it pass. Between two questions, wait 10 ms. Never wait longer than allowed. Save the program as `ex2.c`. It should print `All tests passed.`

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

#define STEP_MS 10

static int now_ms;              /* the played time */
static int ready_at_ms;         /* from then on, the board answers */
static int questions;

static void pause_ms(int ms)
{
    now_ms += ms;
}

static bool has_answer(void)
{
    questions++;
    return now_ms >= ready_at_ms;
}

/* Asks at once, and then every STEP_MS.
   Returns false if there is no answer after limit_ms.
   limit_ms is a multiple of STEP_MS, and the last question is asked exactly then. */
static bool wait_for_answer(int limit_ms)
{
    /* your code here */
    (void)limit_ms;
    return has_answer();
}

static void board_starts(int needs_ms)
{
    now_ms = 0;
    questions = 0;
    ready_at_ms = needs_ms;
}

int main(void)
{
    board_starts(0);
    assert(wait_for_answer(50) && now_ms == 0 && questions == 1);
    board_starts(25);
    assert(wait_for_answer(50) && now_ms == 30 && questions == 4);
    board_starts(50);
    assert(wait_for_answer(50) && now_ms == 50 && questions == 6);
    board_starts(51);
    assert(!wait_for_answer(50) && now_ms == 50 && questions == 6);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
A loop over the waited time: 0, 10, 20, up to and including the limit.
:::

::: hint
Do not wait after the last question. Otherwise, `now_ms` is 60 at the end.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

#define STEP_MS 10

static int now_ms;              /* the played time */
static int ready_at_ms;         /* from then on, the board answers */
static int questions;

static void pause_ms(int ms)
{
    now_ms += ms;
}

static bool has_answer(void)
{
    questions++;
    return now_ms >= ready_at_ms;
}

/* Asks at once, and then every STEP_MS.
   Returns false if there is no answer after limit_ms.
   The last question is asked exactly at limit_ms. */
static bool wait_for_answer(int limit_ms)
{
    for (int waited = 0;; waited += STEP_MS) {
        if (has_answer()) {
            return true;
        }
        if (waited + STEP_MS > limit_ms) {
            return false;
        }
        pause_ms(STEP_MS);
    }
}

static void board_starts(int needs_ms)
{
    now_ms = 0;
    questions = 0;
    ready_at_ms = needs_ms;
}

int main(void)
{
    board_starts(0);
    assert(wait_for_answer(50) && now_ms == 0 && questions == 1);
    board_starts(25);
    assert(wait_for_answer(50) && now_ms == 30 && questions == 4);
    board_starts(50);
    assert(wait_for_answer(50) && now_ms == 50 && questions == 6);
    board_starts(51);
    assert(!wait_for_answer(50) && now_ms == 50 && questions == 6);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

This is better than the frequent `sleep(5)` in a test. It is as fast as the board allows, and still has a limit.
:::
:::

::: exercise 3 Repair the test that depends on its neighbours
These three tests pass in this order. But the CI runs them in the opposite order, and then one fails. The function `next_ticket` is right. Repair the tests so that both orders print the same three lines `ok`, and save the program as `ex3.c`. Do not change `next_ticket` and `main`.

```
ok
ok
ok
ok
ok
ok
```

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>

static int last_ticket = 0;

/* 1, 2, 3 ... up to 999, and then again 1. */
static int next_ticket(void)
{
    last_ticket = last_ticket == 999 ? 1 : last_ticket + 1;
    return last_ticket;
}

static bool test_first(void)
{
    return next_ticket() == 1;
}

static bool test_second(void)
{
    return next_ticket() == 2;
}

static bool test_after_999(void)
{
    last_ticket = 999;
    return next_ticket() == 1;
}

int main(void)
{
    bool (*const tests[])(void) = {test_first, test_second, test_after_999};

    for (int i = 0; i < 3; i++) {
        printf("%s\n", tests[i]() ? "ok" : "FAILED");
    }
    for (int i = 2; i >= 0; i--) {
        printf("%s\n", tests[i]() ? "ok" : "FAILED");
    }
    return 0;
}
```

::: hint
Which tests rely on what the tests before them have left behind? Each test must prepare everything that it needs.
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stdio.h>

static int last_ticket = 0;

/* 1, 2, 3 ... up to 999, and then again 1. */
static int next_ticket(void)
{
    last_ticket = last_ticket == 999 ? 1 : last_ticket + 1;
    return last_ticket;
}

static bool test_first(void)
{
    last_ticket = 0;
    return next_ticket() == 1;
}

static bool test_second(void)
{
    last_ticket = 0;
    next_ticket();
    return next_ticket() == 2;
}

static bool test_after_999(void)
{
    last_ticket = 999;
    return next_ticket() == 1;
}

int main(void)
{
    bool (*const tests[])(void) = {test_first, test_second, test_after_999};

    for (int i = 0; i < 3; i++) {
        printf("%s\n", tests[i]() ? "ok" : "FAILED");
    }
    for (int i = 2; i >= 0; i--) {
        printf("%s\n", tests[i]() ? "ok" : "FAILED");
    }
    return 0;
}
```

```output for=ex3.c
ok
ok
ok
ok
ok
ok
```

Many test tools can run the tests in a random order. For CTest, the option is `--schedule-random`. It finds such secret friendships between tests.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, which turns the output of a long test run into a short report. It reads lines from the standard input. Each has the form `ok NAME MS` or `FAILED NAME MS`. The name has up to 30 characters without spaces, and MS is the time in milliseconds. All other lines are ignored. It prints:

1. for each failed test, a line `FAILED NAME`, in the order of the input
2. the slowest test, with its time (if several are equally slow, the first one)
3. the numbers of all and of the failed tests

```
$ printf 'hello\nok start 120\nFAILED lamp 2004\nok version 15\n' | ./ex4
FAILED lamp
slowest: lamp (2004 ms)
3 tests, 1 failed
```

The program returns 1 if a test has failed. And think of the smoke detector: what if there is not a single test in the input? Then it prints only `no tests found`, and also returns 1.

::: hint
`sscanf(line, "%9s %30s %9d", ...)` gives 3 for a line that could be right. Then compare the first word.
:::

::: solution
```c file=ex4.c input="hello\nok start 120\nFAILED lamp 2004\nok version 15\n" exit=1 flags="-Wconversion -Wshadow"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[200];
    char slowest[31] = "";
    int slowest_ms = -1;
    int tests = 0;
    int failed = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char result[10];
        char name[31];
        int ms = 0;

        if (sscanf(line, "%9s %30s %9d", result, name, &ms) != 3) {
            continue;
        }

        bool is_failed = strcmp(result, "FAILED") == 0;

        if (!is_failed && strcmp(result, "ok") != 0) {
            continue;
        }
        tests++;
        if (is_failed) {
            failed++;
            printf("FAILED %s\n", name);
        }
        if (ms > slowest_ms) {
            slowest_ms = ms;
            memcpy(slowest, name, sizeof slowest);
        }
    }
    if (tests == 0) {
        printf("no tests found\n");
        return 1;
    }
    printf("slowest: %s (%d ms)\n", slowest, slowest_ms);
    printf("%d tests, %d failed\n", tests, failed);
    return failed == 0 ? 0 : 1;
}
```

```output for=ex4.c stream=stdout
FAILED lamp
slowest: lamp (2004 ms)
3 tests, 1 failed
```

```output for=ex4.c stream=stdout input="the board is silent\n" exit=1
no tests found
```

```output for=ex4.c stream=stdout input="ok a 5\nok b 5\n" exit=0
slowest: a (5 ms)
2 tests, 0 failed
```

"0 tests, 0 failed" would be a green light for a test run in which nothing ran at all. This happens more often than one thinks, for example after a typing mistake in the name of a folder.
:::
:::

::: challenge 5 Find the flaky ones
From the last weeks, there is a list of all test results: in each line the commit, the name of the test, and `ok` or `FAILED`. A test is *flaky* if it had both results **for the same commit**. (With different commits, the program may really have been broken in between.)

Write `ex5.c`. It reads the list from the standard input, and prints the names of all flaky tests, each one once, in alphabetical order. At the end, it prints how many there are. There are at most 1000 lines. Commits have up to 10 characters, and names up to 30.

For the input

```
a1f lamp ok
a1f net FAILED
a1f net ok
b72 lamp FAILED
b72 clock ok
b72 clock FAILED
b72 net ok
b72 clock ok
```

it prints:

```
clock
net
2 flaky
```

::: hint
Sort all lines by name, then by commit, then by result ([qsort](10-06-sorting-and-searching-with-the-library.md)). Then everything that belongs together stands directly below each other.
:::

::: hint
After sorting, compare each line with the one before it: same name, same commit, different result? Then print the name, if it was not the last one printed.
:::

::: solution
```c file=ex5.c input="a1f lamp ok\na1f net FAILED\na1f net ok\nb72 lamp FAILED\nb72 clock ok\nb72 clock FAILED\nb72 net ok\nb72 clock ok\n" flags="-Wconversion -Wshadow"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINES 1000

struct result {
    char commit[11];
    char name[31];
    char outcome[7];            /* "ok" or "FAILED" */
};

static int compare(const void *a, const void *b)
{
    const struct result *x = a;
    const struct result *y = b;
    int order = strcmp(x->name, y->name);

    if (order == 0) {
        order = strcmp(x->commit, y->commit);
    }
    if (order == 0) {
        order = strcmp(x->outcome, y->outcome);
    }
    return order;
}

int main(void)
{
    static struct result results[MAX_LINES];
    char line[200];
    const char *printed = "";
    size_t count = 0;
    int flaky = 0;

    while (count < MAX_LINES && fgets(line, sizeof line, stdin) != NULL) {
        struct result *r = &results[count];

        if (sscanf(line, "%10s %30s %6s", r->commit, r->name, r->outcome) == 3) {
            count++;
        }
    }
    qsort(results, count, sizeof results[0], compare);

    for (size_t i = 1; i < count; i++) {
        const struct result *before = &results[i - 1];
        const struct result *r = &results[i];

        if (strcmp(before->name, r->name) == 0 && strcmp(before->commit, r->commit) == 0
            && strcmp(before->outcome, r->outcome) != 0 && strcmp(printed, r->name) != 0) {
            printf("%s\n", r->name);
            printed = r->name;
            flaky++;
        }
    }
    printf("%d flaky\n", flaky);
    return 0;
}
```

```output for=ex5.c stream=stdout
clock
net
2 flaky
```

```output for=ex5.c stream=stdout input="a x ok\nb x FAILED\n"
0 flaky
```

`lamp` is not in the list: it failed for `b72`, and passed for `a1f`. Somebody has broken it, and this is something quite different.
:::
:::

## Quiz [Core]

```quiz
Q: Why does the CI use a fresh, empty computer for each run?
- [ ] So that it is faster :: On the contrary, everything has to be installed first.
- [x] So that it gets only what was really committed :: Yes. A forgotten file is noticed at once.
- [ ] Because old computers have viruses :: This is not the reason.
why: "It works on my machine" is no longer enough.

Q: What does `set -e` do in a shell script?
- [x] The script stops at the first command that fails :: Yes, and it returns a status that is not 0.
- [ ] It shows each command before it runs :: This is `set -x`.
- [ ] It ignores errors :: Without it, errors are more or less ignored.
why: Otherwise, a failed test in the middle would be forgotten at the end.

Q: What do you need for a test on the real board that runs at night, without people?
- [ ] A camera in any case :: Sometimes useful, but not the most important thing.
- [ ] A very fast PC :: The PC mostly waits.
- [x] A way to switch the power off and on by program :: Yes. Sooner or later, a firmware hangs.
why: And a time limit for every single answer.

Q: A test fails about once in 50 runs. What does this mean?
- [ ] The CI computer is bad. Start it again :: It would become green, and the mistake would stay.
- [ ] Nothing, 49 of 50 is good enough :: With 100 such tests, the CI is nearly always red.
- [x] There is a mistake in the test or in the program. Repeat it 1000 times, and search :: Yes.
why: In `flaky.c`, the program was wrong, and not the test.

Q: The nightly test run reports: "0 tests, 0 failed", exit status 0. What do you think?
- [ ] Good, nothing has failed :: Nothing was tested either.
- [x] The alarm is broken: no tests is also a failure :: Yes. As with the backups that did not exist.
- [ ] The program needs no tests :: Every program does.
why: When did you last see the alarm ring?
```

## Summary [Core]

::: summary
- One script runs all checks, and ends with 0 only if everything is all right. `set -euo pipefail`.
- CI: after each push, a fresh computer clones the project and runs this script.
- Red is repaired at once. Fast checks first, and long ones at night.
- HIL: a PC plays the world around the real board: load, switch, ask, measure.
- Every wait has a limit, and the board has a power switch. Ask for the version first.
- A flaky test shows a real mistake, in the test or in the program.
- Test the alarm: build in a mistake, and see it turn red.

| To do this | Write this |
|---|---|
| a script that stops at an error | `set -euo pipefail` |
| warnings are errors in the CI | `-Werror` |
| cppcheck with an exit status | `cppcheck --error-exitcode=1` |
| tests in a random order | `ctest --schedule-random` |
| find the commit that broke it | `git bisect start BAD GOOD`, then `git bisect run bash quick.sh` |
| wait with a limit | `poll(&source, 1, 2000)` |
:::

Your program is now right, and it stays right. But is it also fast enough? If it is not, most people begin to change the place that *looks* slow. The next chapter shows why this is nearly always the wrong place.
