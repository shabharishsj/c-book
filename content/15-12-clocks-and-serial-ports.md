# Clocks and serial ports

A small device is connected to your computer by a cable. It sends seven bytes: 65, 13, 66, 3, 17, 67, 10. Your program opens the connection, and reads. In place of a real device, the program below uses a pair of connected ends, which Linux can create for tests with `openpty`. What the program writes into `device` arrives at `port`, as if there were a cable in between. (With the three `NULL`, we give up special wishes.)

```c file=astray.c std=gnu17
#include <pty.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    const unsigned char sent[] = {65, 13, 66, 3, 17, 67, 10};
    unsigned char got[50];
    int device = -1;
    int port = -1;

    if (openpty(&device, &port, NULL, NULL, NULL) == -1) {
        perror("openpty");
        return 1;
    }
    if (write(device, sent, sizeof sent) != sizeof sent) {
        return 1;
    }

    ssize_t count = read(port, got, sizeof got);

    for (ssize_t i = 0; i < count; i++) {
        printf("%d ", got[i]);
    }
    printf("\n");
    close(port);
    close(device);
    return 0;
}
```

```output for=astray.c
67 10
```

Seven bytes were sent, and only the last two arrived. Where are the other five?

The cable is all right. Nobody has made a mistake in the transmission. The bytes were swallowed *on purpose*, by your own system, because it believes that a human being is typing at the other end. How to switch this off is the subject of the second half of this chapter.

The first half is about clocks. Whoever talks with devices needs both: bytes that arrive unchanged, and things that happen at the right time.

::: goals
- Choose the right clock for each purpose
- Do something regularly, without falling behind
- Say what a serial connection is, and how long a byte takes
- Open a serial port and set it up properly
- Test programs for devices without any device
:::

## Which clock? [Core]

In [Time](10-07-time.md), you saw what happens if one measures durations with the wrong clock: time can go backwards. Here is the complete picture. `clock_gettime(which, &t)` asks one of these clocks:

| Clock | Shows | For |
|---|---|---|
| `CLOCK_REALTIME` | date and time. Can be set, and jump | time stamps, appointments with people |
| `CLOCK_MONOTONIC` | time since some fixed moment. Never jumps | durations, time limits, pauses |
| `CLOCK_BOOTTIME` | the same, but also counts while the computer is asleep | "no message from the device for an hour" |
| `CLOCK_PROCESS_CPUTIME_ID` | how much the processor has worked for this process | finding slow parts of a program |

The result is a `struct timespec` with seconds and nanoseconds. For calculating, one number is more practical. An `int64_t` with nanoseconds is enough for 292 years:

```c file=ns.h
#ifndef NS_H
#define NS_H

#include <stdint.h>
#include <time.h>

#define NS_PER_S 1000000000LL
#define NS_PER_MS 1000000LL

static inline int64_t now_ns(clockid_t clock)
{
    struct timespec t = {0};

    clock_gettime(clock, &t);
    return (int64_t)t.tv_sec * NS_PER_S + t.tv_nsec;
}

static inline struct timespec to_timespec(int64_t ns)
{
    return (struct timespec){.tv_sec = ns / NS_PER_S, .tv_nsec = ns % NS_PER_S};
}

#endif
```

The difference between waiting and working becomes visible if one asks two clocks:

```c file=clocks.c std=gnu17
#include <stdio.h>
#include "ns.h"

int main(void)
{
    struct timespec pause = {.tv_nsec = 200 * NS_PER_MS};
    int64_t wall = now_ns(CLOCK_MONOTONIC);
    int64_t work = now_ns(CLOCK_PROCESS_CPUTIME_ID);

    nanosleep(&pause, NULL);
    wall = now_ns(CLOCK_MONOTONIC) - wall;
    work = now_ns(CLOCK_PROCESS_CPUTIME_ID) - work;
    printf("waited at least 200 ms: %s\n", wall >= 200 * NS_PER_MS ? "yes" : "no");
    printf("worked more than 50 ms: %s\n", work > 50 * NS_PER_MS ? "yes" : "no");
    return 0;
}
```

```output for=clocks.c
waited at least 200 ms: yes
worked more than 50 ms: no
```

`nanosleep` sleeps *at least* as long as you say. It can be longer: usually by about 0.05 to 0.1 milliseconds, and if the computer is busy, by a lot more.

## Every ten milliseconds, and not every eleven [Core]

A program is to do something every 10 milliseconds, twenty times. The work itself takes 5 milliseconds. Many write: work, then sleep for 10 milliseconds. How long does this take altogether?

```c file=drift.c std=gnu17
#include <stdio.h>
#include "ns.h"

enum { TIMES = 20 };

#define PERIOD (10 * NS_PER_MS)

/* Takes 5 ms, in place of real work. */
static void work(void)
{
    int64_t end = now_ns(CLOCK_MONOTONIC) + 5 * NS_PER_MS;

    while (now_ns(CLOCK_MONOTONIC) < end) {
        /* busy */
    }
}

static void print_total(const char *name, int64_t start)
{
    int64_t ms = (now_ns(CLOCK_MONOTONIC) - start) / NS_PER_MS;

    printf("%-10s about %lld ms\n", name, (long long)((ms + 25) / 50 * 50));
}

int main(void)
{
    int64_t start = now_ns(CLOCK_MONOTONIC);

    for (int i = 0; i < TIMES; i++) {
        struct timespec pause = to_timespec(PERIOD);

        work();
        nanosleep(&pause, NULL);                /* for 10 ms, from now on */
    }
    print_total("for", start);

    start = now_ns(CLOCK_MONOTONIC);

    int64_t next = start;

    for (int i = 0; i < TIMES; i++) {
        work();
        next += PERIOD;

        struct timespec until = to_timespec(next);

        /* until this moment, no matter what time it is now */
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &until, NULL);
    }
    print_total("until", start);
    return 0;
}
```

```output for=drift.c
for        about 300 ms
until      about 200 ms
```

Twenty times 10 milliseconds should be 200. The first way needs 300, because the work is added to the pause each time. The second way does not sleep *for* a time, but *until* a moment. `next` always moves on by exactly 10 milliseconds, no matter how long the work took. So after 5 milliseconds of work, only the remaining 5 are slept, and small delays do not add up. (The output is rounded to 50 ms.)

`clock_nanosleep` with `TIMER_ABSTIME` is the right tool for everything regular: reading a sensor, controlling a motor, playing sounds.

::: mental-model The bus and the walk
Somebody goes for a walk every day, and starts "24 hours after coming back". After a week, the walk takes place in the middle of the night. Somebody else takes the bus that leaves at 8:00. If the ride takes a bit longer today, this changes nothing for tomorrow.

**Where this breaks down:** if the work takes longer than the period, the bus has already left. `clock_nanosleep` then returns at once, and the program runs behind its appointments without any pause. One must notice this, and leave out some of them, for example with `while (next < now_ns(CLOCK_MONOTONIC)) next += PERIOD;`.
:::

```quiz
Q: A program should measure how long a visitor needs for an answer. Which clock?
- [ ] `CLOCK_REALTIME` :: If the clock is set in between, the duration is wrong or even negative.
- [x] `CLOCK_MONOTONIC` :: Yes. It only goes forward.
- [ ] `CLOCK_PROCESS_CPUTIME_ID` :: It stands still while the program is waiting.
why: Durations with the monotonic clock, dates with the real one.
```

## One wire, bit by bit [Core]

A **serial port** is the simplest connection between two devices. There are three wires: one for the data in each direction, and a third one called *ground*, which connects the zero points of both devices, so that they mean the same by "0 volts". On each data wire, the bits run one after the other: a high voltage, for example 3.3 volts, is a 1, and 0 volts are a 0. There is no wire for a clock. So both sides must know *beforehand* how long a bit takes. This is the **speed**, in bits per second, also called *baud rate*. 9600 and 115200 are usual.

And how does the receiver know when a byte begins? The line is high when nothing happens. Each byte begins with a **start bit**, which is low. Then follow eight bits of data, the lowest first, and a **stop bit**, which is high again:

```layers alt="One byte on the wire, the letter A, 65, binary 01000001: start bit 0, then the data bits 1 0 0 0 0 0 1 0 with the lowest first, then the stop bit 1."
**bit** | start | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | stop
**wire** | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 1
```

So 10 bits are sent for each byte. This form is called **8N1**: 8 data bits, no parity bit, 1 stop bit. (A *parity bit* is an additional bit that makes the number of ones even. So the receiver can notice a single wrong bit. It is rarely used today.) From this, one can calculate everything: with 9600 bits per second, there are 960 bytes per second, and one byte takes 1.04 milliseconds. With 115200, it is 11,520 bytes per second.

The hardware in the chip that does this is called a *UART*. Modern computers have no socket for it any more. One uses a small adapter for USB. Then a file appears in Linux:

| File | What it is |
|---|---|
| `/dev/ttyUSB0` | an adapter from USB to serial |
| `/dev/ttyACM0` | a development board that speaks USB itself, for example an Arduino |
| `/dev/ttyS0` | a built-in port |
| `/dev/tty` | your terminal. Yes, it is treated as a serial port, too |

The last line leads to the solution of the riddle.

## The terminal believes in people [Core]

Fifty years ago, a terminal was a device with a keyboard at the end of a serial cable. Linux still treats all such connections as if somebody were typing there. The part of the kernel that does this is called the *line discipline*. It is quite helpful for people:

| Byte | What the kernel does with it |
|---|---|
| 13 (Enter) | turns it into 10, `\n` |
| 3 (Ctrl+C) | sends `SIGINT` to the program that is running in this terminal, and throws away everything that has arrived so far and was not read yet |
| 19 (Ctrl+S), 17 (Ctrl+Q) | swallows them. They stop the output on the screen, and let it go on |
| 21 (Ctrl+U) | deletes the whole line typed so far |
| 4 (Ctrl+D) | swallows it. At the beginning of a line, it means the end of the input |
| 127 (Backspace) | deletes the character before it |
| all others | holds them back until the line is complete. And it sends each one back to the other end, as an *echo*, so that people see what they type |

Now you can follow our seven bytes. 65 was accepted, and 13 was turned into 10. After that, 66 was accepted. Then came the 3, so Ctrl+C: everything up to there was thrown away. (No `SIGINT` reached our program, because `port` is not the terminal from which it was started.) The 17 was swallowed. Only 67 and 10 remained.

For a device, all of this is poison. A temperature of 13 degrees would become 10, and one of 3 degrees would delete the readings before it. So one switches it off. This state is called **raw**, and the normal one *cooked*. The settings are in a `struct termios`:

```c file=serial.h
#ifndef SERIAL_H
#define SERIAL_H

#include <stdbool.h>

/* Every byte unchanged and at once, 8N1. speed: 9600, 19200, 38400,
   57600 or 115200. false with errno set if it does not work. */
bool serial_set_raw(int fd, int speed);

/* Opens a port such as "/dev/ttyUSB0" and sets it up. -1 for an error. */
int serial_open(const char *name, int speed);

#endif
```

```c file=serial.c std=gnu17 part
#include <errno.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include "serial.h"

/* The constant for a speed, B0 if we do not know it. */
static speed_t speed_constant(int speed)
{
    switch (speed) {
    case 9600:
        return B9600;
    case 19200:
        return B19200;
    case 38400:
        return B38400;
    case 57600:
        return B57600;
    case 115200:
        return B115200;
    default:
        return B0;
    }
}

bool serial_set_raw(int fd, int speed)
{
    struct termios t;
    speed_t constant = speed_constant(speed);

    if (constant == B0) {
        errno = EINVAL;
        return false;
    }
    if (tcgetattr(fd, &t) == -1) {              /* first read what is set */
        return false;
    }
    cfmakeraw(&t);                              /* no help for people */
    t.c_cflag |= CLOCAL | CREAD;                /* no telephone modem, receive */
    t.c_cflag &= ~(tcflag_t)(CSTOPB | CRTSCTS); /* 1 stop bit, no extra wires */
    t.c_cc[VMIN] = 1;                           /* read waits for 1 byte */
    t.c_cc[VTIME] = 0;                          /* and without a time limit */
    cfsetispeed(&t, constant);
    cfsetospeed(&t, constant);
    return tcsetattr(fd, TCSAFLUSH, &t) == 0;   /* and throw away old input */
}

int serial_open(const char *name, int speed)
{
    int fd = open(name, O_RDWR | O_NOCTTY | O_CLOEXEC);

    if (fd != -1 && !serial_set_raw(fd, speed)) {
        int reason = errno;

        close(fd);
        errno = reason;
        return -1;
    }
    return fd;
}
```

- **The structure** has several members for flags: `c_iflag` for input, `c_oflag` for output, `c_cflag` for the connection itself (bits, speed, wires), and `c_lflag` for the help for people. `c_cc` is an array with special characters and numbers. `man 3 termios` explains all of them.
- **First `tcgetattr`, then change, then `tcsetattr`.** The structure contains many settings. So read them, change only what you know, and write them back.
- **`cfmakeraw`** switches off everything from the table above: turning 13 into 10, the special meaning of 3 and 17, the collecting of lines, the echo. It also sets 8 bits without parity.
- **The speed** is a constant such as `B115200`, and not the number itself.
- **`O_NOCTTY`:** the port must not become the terminal of your program. Otherwise, a 3 on the wire could send it a `SIGINT`, as long as the raw mode is not set yet.

Now all seven bytes arrive:

```c file=arrived.c std=gnu17 with="serial.c"
#include <pty.h>
#include <stdio.h>
#include <unistd.h>
#include "serial.h"

int main(void)
{
    const unsigned char sent[] = {65, 13, 66, 3, 17, 67, 10};
    unsigned char got[50];
    size_t done = 0;
    int device = -1;
    int port = -1;

    if (openpty(&device, &port, NULL, NULL, NULL) == -1 || !serial_set_raw(port, 115200)) {
        perror("arrived");
        return 1;
    }
    if (write(device, sent, sizeof sent) != sizeof sent) {
        return 1;
    }
    while (done < sizeof sent) {
        ssize_t count = read(port, got + done, sizeof got - done);

        if (count <= 0) {
            return 1;
        }
        done += (size_t)count;
    }
    for (size_t i = 0; i < done; i++) {
        printf("%d ", got[i]);
    }
    printf("\n");
    close(port);
    close(device);
    return 0;
}
```

```output for=arrived.c
65 13 66 3 17 67 10
```

## A device made of software [Core]

`openpty` creates a pair of connected ends. What one side writes, the other one reads, and one end, here `port`, behaves like a serial port in nearly every way. (Only the speed does not matter. So you cannot test a wrong speed with it.) This is called a **pseudo-terminal**. Every terminal window on your computer uses one.

For you, it is the best test device: it can do everything that a real one does, and also what a real one does only once a month. Here, a "thermometer" sends something every 50 milliseconds, once only half a line, and then falls silent:

```c file=thermometer.c std=gnu17 with="serial.c"
#include <poll.h>
#include <pty.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "serial.h"

/* The device: three readings, one of them in two pieces, then silence. */
static void device_program(int fd)
{
    const char *pieces[] = {"T=19.7\n", "T=19", ".9\n", "T=20.1\n"};

    for (int i = 0; i < 4; i++) {
        usleep(50000);
        if (write(fd, pieces[i], strlen(pieces[i])) == -1) {
            return;
        }
    }
    sleep(1);
}

/* Collects a line, and waits at most ms for each piece. */
static bool read_line_for(int fd, char *line, size_t size, int ms)
{
    struct pollfd p = {.fd = fd, .events = POLLIN};
    size_t length = 0;

    while (length + 1 < size) {
        char c = 0;

        if (poll(&p, 1, ms) <= 0 || read(fd, &c, 1) != 1) {
            return false;
        }
        if (c == '\n') {
            line[length] = '\0';
            return true;
        }
        line[length] = c;
        length++;
    }
    return false;
}

int main(void)
{
    char line[50];
    double value = 0.0;
    int device = -1;
    int port = -1;

    if (openpty(&device, &port, NULL, NULL, NULL) == -1 || !serial_set_raw(port, 9600)) {
        perror("thermometer");
        return 1;
    }

    pid_t child = fork();

    if (child == 0) {
        close(port);
        device_program(device);
        _exit(0);
    }
    close(device);
    while (read_line_for(port, line, sizeof line, 300)) {
        if (sscanf(line, "T=%lf", &value) == 1) {
            printf("%.1f degrees\n", value);
        } else {
            printf("not understood: %s\n", line);
        }
    }
    printf("the device is silent\n");
    close(port);
    waitpid(child, NULL, 0);
    return 0;
}
```

```output for=thermometer.c
19.7 degrees
19.9 degrees
20.1 degrees
the device is silent
```

With a real device, the child and `openpty` disappear. In their place, there is one line: `int port = serial_open("/dev/ttyUSB0", 9600);`. The receiving part stays as it is: short reads, collecting lines, time limits.

NOT TESTED with a real cable: for this chapter, no device was connected. `serial_open` was compiled, and `serial_set_raw` was tested with the virtual pair, which accepts every speed.

## Mistakes everyone makes [Core]

::: mistake Permission denied
**What you see:** `/dev/ttyUSB0: Permission denied`.

**Why:** the file belongs to a certain group, on Ubuntu `dialout`. Your user is not in it.

**How to avoid it:** add your user to the group with `sudo usermod -aG dialout $USER`, and then log out and in again. Do not run your program as administrator only because of this.
:::

::: mistake Only strange characters arrive
**What you see:** in place of `T=19.7`, there is something like `x��f`.

**Why:** nearly always, the speed is wrong. The receiver looks at the wire at the wrong moments. If the text is *nearly* right, but some characters are not, it is more likely that the raw mode is missing, or that one side sends 7 bits with parity.

**How to avoid it:** look into the manual of the device. If you do not know it, try the usual speeds, beginning with 115200 and 9600. And test the way without your program first: `picocom -b 115200 /dev/ttyUSB0`.
:::

::: mistake The device starts anew when I open the port
**What you see:** each time your program opens the port, the first readings are missing, and a welcome text arrives.

**Why:** when opening, Linux changes the voltage on an additional wire (*DTR*), which means "I am ready". On many boards, it is connected with the reset button, so that a new program can be loaded easily.

**How to avoid it:** wait after opening, about two seconds, and then throw away with `tcflush(fd, TCIFLUSH)` what has come so far. And open the port only once, not for each question.
:::

::: tip In Windows with WSL
WSL does not see USB devices by itself. The tool *usbipd-win* passes a single device on to Linux. After that, it appears there as `/dev/ttyUSB0`. (Not tested for this book.) Without it, a program on the Windows side can use the port as `COM3`, but with completely different functions.
:::

::: in-firmware The other end of the cable
In [Part 17](17-08-uart.md), you will sit at the other end: you program the chip that sends `T=19.7`. There, you set the same speed in a register. And you will see that the two clocks are never quite the same. Up to about 2 percent of difference does no harm, because the receiver begins anew with each start bit.

A warning if you connect wires yourself: many chips use 3.3 volts, and older ones 5 volts. An adapter for 5 volts can destroy a chip for 3.3 volts. And always cross the data wires: the output of the one goes to the input of the other.
:::

::: wondering Why `tty`?
From *teletypewriter*. This was a typewriter with an electric connection. What was typed at one place was printed at another one, over a serial line. The first Unix computers used such machines as terminals, with paper in place of a screen. The name has remained in the system.
:::

## A single key, and a clock as a descriptor [Deeper]

The same settings also hold for your own keyboard. If you want to react to a single key without Enter, you switch off the collecting of lines (`ICANON`) and the echo (`ECHO`), but leave the rest, so that Ctrl+C goes on working:

```c file=key.c std=gnu17 build-only
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

static struct termios before;

static void restore(void)
{
    tcsetattr(STDIN_FILENO, TCSANOW, &before);
}

int main(void)
{
    struct termios t;
    char key = 0;

    if (tcgetattr(STDIN_FILENO, &before) == -1) {
        printf("this is not a terminal\n");
        return 1;
    }
    atexit(restore);                    /* otherwise, the shell stays strange */
    t = before;
    t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &t);
    printf("Press a key: ");
    fflush(stdout);
    if (read(STDIN_FILENO, &key, 1) == 1) {
        printf("it was number %d\n", key);
    }
    return 0;
}
```

```console setup="gcc -std=gnu17 key.c -o key"
$ echo x | ./key
this is not a terminal
```

(Here, there is a pipe, and not a terminal. Try it yourself with the keyboard, also with the arrow keys: one key sends three bytes.) If a program crashes in this state, your terminal remains without an echo. The command `reset` helps.

**`timerfd`** turns a clock into a descriptor. Each time the period is over, it becomes readable, and `read` delivers how many periods have passed since the last time. So it fits into an event loop, and tells you by itself if you were too slow:

```c file=timer.c std=gnu17
#include <stdint.h>
#include <stdio.h>
#include <sys/timerfd.h>
#include <unistd.h>

int main(void)
{
    struct itimerspec every = {
        .it_value = {.tv_nsec = 50000000}, .it_interval = {.tv_nsec = 50000000}
    };
    uint64_t passed = 0;
    int fd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);

    if (fd == -1 || timerfd_settime(fd, 0, &every, NULL) == -1) {
        perror("timer");
        return 1;
    }
    for (int i = 0; i < 3; i++) {
        if (read(fd, &passed, sizeof passed) != sizeof passed) {
            return 1;
        }
        printf("%d periods\n", (int)passed);
        if (i == 0) {
            usleep(175000);             /* too slow this time */
        }
    }
    close(fd);
    return 0;
}
```

```output for=timer.c
1 periods
3 periods
1 periods
```

The second line says 3: during the long work, three periods have passed.

## How exact can it be? [Expert]

- **Linux is not a real-time system.** Normally, your program wakes up some 50 microseconds late. But if the computer is busy, it can be 10 milliseconds. With `sched_setscheduler` and `SCHED_FIFO`, your program goes ahead of all normal ones, and with a kernel that was built with `PREEMPT_RT`, the worst case is usually below 100 microseconds. The tool `cyclictest` measures it.
- **`CLOCK_MONOTONIC` never jumps, but it is slightly adjusted:** if the clock is to be corrected by a small amount, it runs a tiny bit faster or slower for a while. `CLOCK_MONOTONIC_RAW` shows the pure hardware. For durations, take the normal one, because it is more correct in the long run.
- **`VMIN` and `VTIME`** offer a small time limit without `poll`: with `VMIN = 0` and `VTIME = 5`, `read` waits at most half a second. With `VMIN = 10` and `VTIME = 1`, it collects up to 10 bytes, and stops if there is a gap of 0.1 seconds between two of them.
- **Flow control:** if the receiver is too slow, bytes are lost. Two additional wires (RTS and CTS) let it say "wait". One switches this on with `CRTSCTS`. The old way with the bytes 17 and 19 only works for text.
- **USB adapters collect.** Many of them wait up to 16 milliseconds before they pass on a few bytes. If you ask a device with short questions, this makes everything slow. For some adapters, the value can be changed in `/sys/bus/usb-serial/devices/ttyUSB0/latency_timer`.
- **RS-485** uses the same bytes with different voltages, over up to 1200 metres and with many devices on one cable. Only one may speak at a time. This is usual in industry, often with the protocol Modbus.

## Exercises [Core]

::: exercise 1 How long does it take?
What does this program print? Remember that 10 bits are sent for each byte.

```c file=ex1.c std=gnu17
#include <stdio.h>

int main(void)
{
    const int speeds[] = {9600, 115200, 1000000};

    for (int i = 0; i < 3; i++) {
        int bytes_per_second = speeds[i] / 10;

        printf("%d %d us\n", bytes_per_second, 1000000 / bytes_per_second);
    }
    return 0;
}
```

And now by hand: a sensor sends a line with 12 characters 100 times per second. Is 9600 fast enough?

::: hint
The second number is how long one byte takes, in whole microseconds.
:::

::: solution
```output for=ex1.c
960 1041 us
11520 86 us
100000 10 us
```

100 lines of 12 bytes are 1200 bytes per second. 9600 only manages 960. So the values would come later and later, and at some time, some would be lost. With 19200, it would work, with some reserve.
:::
:::

::: exercise 2 The difference between two moments
Complete `difference`. It calculates `b - a` as a `struct timespec`. `tv_nsec` must always be from 0 to 999,999,999. `b` is never earlier than `a`. Do not use `ns.h`.

```c file=ex2-start.c std=gnu17 starter
#include <stdio.h>
#include <time.h>

static struct timespec difference(struct timespec a, struct timespec b)
{
    struct timespec d = {0};

    /* TODO */
    (void)a;
    (void)b;
    return d;
}

static void test(struct timespec a, struct timespec b)
{
    struct timespec d = difference(a, b);

    printf("%lld s %ld ns\n", (long long)d.tv_sec, d.tv_nsec);
}

int main(void)
{
    test((struct timespec){10, 100}, (struct timespec){12, 500});
    test((struct timespec){10, 900000000}, (struct timespec){12, 100000000});
    test((struct timespec){5, 7}, (struct timespec){5, 7});
    return 0;
}
```

::: hint
As with subtracting by hand: if the nanoseconds get below 0, borrow one second.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdio.h>
#include <time.h>

static struct timespec difference(struct timespec a, struct timespec b)
{
    struct timespec d = {.tv_sec = b.tv_sec - a.tv_sec, .tv_nsec = b.tv_nsec - a.tv_nsec};

    if (d.tv_nsec < 0) {
        d.tv_nsec += 1000000000;
        d.tv_sec--;
    }
    return d;
}

static void test(struct timespec a, struct timespec b)
{
    struct timespec d = difference(a, b);

    printf("%lld s %ld ns\n", (long long)d.tv_sec, d.tv_nsec);
}

int main(void)
{
    test((struct timespec){10, 100}, (struct timespec){12, 500});
    test((struct timespec){10, 900000000}, (struct timespec){12, 100000000});
    test((struct timespec){5, 7}, (struct timespec){5, 7});
    return 0;
}
```

```output for=ex2.c
2 s 400 ns
1 s 200000000 ns
0 s 0 ns
```

In the second test, 100,000,000 - 900,000,000 is negative. With one borrowed second, it is 200,000,000, and of the 2 seconds, 1 remains.
:::
:::

::: exercise 3 The wrong temperature
A sensor sends its temperature as a single byte, five times: 21, 13, 3, 17, 10. The program prints something else. Repair it, so that `21 13 3 17 10` appears. You may use `serial.h` and `serial.c`.

```c file=ex3-start.c std=gnu17 starter with="serial.c"
#include <poll.h>
#include <pty.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    const unsigned char sent[] = {21, 13, 3, 17, 10};
    unsigned char c = 0;
    int device = -1;
    int port = -1;

    if (openpty(&device, &port, NULL, NULL, NULL) == -1) {
        return 1;
    }
    if (write(device, sent, sizeof sent) != sizeof sent) {
        return 1;
    }

    struct pollfd p = {.fd = port, .events = POLLIN};

    while (poll(&p, 1, 200) > 0 && read(port, &c, 1) == 1) {
        printf("%d ", c);
    }
    printf("\n");
    close(port);
    close(device);
    return 0;
}
```

::: hint
One call is missing, and it must happen before anything is sent.
:::

::: solution
```c file=ex3.c std=gnu17 with="serial.c"
#include <poll.h>
#include <pty.h>
#include <stdio.h>
#include <unistd.h>
#include "serial.h"

int main(void)
{
    const unsigned char sent[] = {21, 13, 3, 17, 10};
    unsigned char c = 0;
    int device = -1;
    int port = -1;

    if (openpty(&device, &port, NULL, NULL, NULL) == -1 || !serial_set_raw(port, 9600)) {
        return 1;
    }
    if (write(device, sent, sizeof sent) != sizeof sent) {
        return 1;
    }

    struct pollfd p = {.fd = port, .events = POLLIN};

    while (poll(&p, 1, 200) > 0 && read(port, &c, 1) == 1) {
        printf("%d ", c);
    }
    printf("\n");
    close(port);
    close(device);
    return 0;
}
```

```output for=ex3.c
21 13 3 17 10
```

Without the raw mode, 3 is Ctrl+C, 17 is Ctrl+Q, and 21 is Ctrl+U, which deletes the whole line. If one did it only after sending, `TCSAFLUSH` would throw away what has already arrived.
:::
:::

::: exercise 4 The metronome
Write `ex4.c`. `./ex4 BPM BEATS` gives a steady beat: BPM is the number of beats per minute (30 to 6000), BEATS their number (1 to 1000). The first beat comes at once. For each beat, it prints `tick`, but `TOCK` for the first one of each group of four, each in a line of its own and at once. At the end, it prints `BEATS beats in S s`, with one decimal place. So it measures the time from the first to the last beat. Small delays must not add up. Wrong use: `Usage: ex4 BPM BEATS` on stderr and 2.

::: hint
Between N beats, there are N - 1 pauses.
:::

::: solution
```c file=ex4.c std=gnu17 args="600 6"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "ns.h"

static long parse(const char *text, long smallest, long largest)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= smallest && n <= largest ? n : -1;
}

int main(int argc, char *argv[])
{
    long bpm = argc == 3 ? parse(argv[1], 30, 6000) : -1;
    long beats = argc == 3 ? parse(argv[2], 1, 1000) : -1;

    if (bpm == -1 || beats == -1) {
        fprintf(stderr, "Usage: ex4 BPM BEATS\n");
        return 2;
    }

    int64_t start = now_ns(CLOCK_MONOTONIC);

    for (long i = 0; i < beats; i++) {
        /* always calculated from the start: no rounding error adds up */
        struct timespec until = to_timespec(start + i * 60 * NS_PER_S / bpm);

        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &until, NULL);
        printf("%s\n", i % 4 == 0 ? "TOCK" : "tick");
        fflush(stdout);
    }

    double seconds = (double)(now_ns(CLOCK_MONOTONIC) - start) / NS_PER_S;

    printf("%ld beats in %.1f s\n", beats, seconds);
    return 0;
}
```

```output for=ex4.c
TOCK
tick
tick
tick
TOCK
tick
6 beats in 0.5 s
```

```output for=ex4.c args="6000 1"
TOCK
1 beats in 0.0 s
```

```output for=ex4.c args="20 5" exit=2
Usage: ex4 BPM BEATS
```

With 700 beats per minute, a pause is 85.714285... milliseconds. If one rounded it and added it up each time, the error would grow. Here, each moment is calculated anew from the start.
:::
:::

::: challenge 5 A noisy cable
Write `ex5.c`. A device (a child, over a pseudo-terminal) sends frames in this form: byte 0x7E as the beginning, the length of the content (1 to 8), the content, and a checksum: the sum of the length and all bytes of the content, modulo 256. In between, there is noise: any bytes.

Write the receiver as a state machine, which gets one byte at a time. For each right frame, it prints `ok: ` and the bytes of the content as decimal numbers. If the checksum is wrong, `damaged`. A wrong length is not reported. The receiver then simply waits for the next beginning. (But if the wrong length is itself a 0x7E, this can already be the beginning.) If nothing comes for 200 milliseconds, it prints `end`.

The device sends these bytes: `1 2 7E 2 0A 14 20 FF 7E 1 7E 7F 7E 3 1 2 3 4 7E 7E 1 5 6 7E 0 9` (all hexadecimal). Which frames are in there? Find it out by hand first.

::: hint
Four states: waiting for the beginning, waiting for the length, collecting the content, waiting for the checksum.
:::

::: hint
A 0x7E in the middle of the content is a normal byte. The state machine only looks for the beginning in the first state.
:::

::: solution
```c file=ex5.c std=gnu17 with="serial.c"
#include <poll.h>
#include <pty.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>
#include "serial.h"

enum { BEGIN = 0x7E, MOST = 8 };

enum state { WAIT_BEGIN, WAIT_LENGTH, COLLECT, WAIT_SUM };

struct receiver {
    enum state state;
    uint8_t content[MOST];
    uint8_t length;
    uint8_t count;
    uint8_t sum;
};

static void print_frame(const struct receiver *r)
{
    printf("ok:");
    for (int i = 0; i < r->length; i++) {
        printf(" %d", r->content[i]);
    }
    printf("\n");
}

static void receive(struct receiver *r, uint8_t c)
{
    switch (r->state) {
    case WAIT_BEGIN:
        if (c == BEGIN) {
            r->state = WAIT_LENGTH;
        }
        break;
    case WAIT_LENGTH:
        if (c >= 1 && c <= MOST) {
            r->length = c;
            r->count = 0;
            r->sum = c;
            r->state = COLLECT;
        } else if (c != BEGIN) {        /* a second BEGIN: wait on */
            r->state = WAIT_BEGIN;
        }
        break;
    case COLLECT:
        r->content[r->count] = c;
        r->count++;
        r->sum = (uint8_t)(r->sum + c);
        if (r->count == r->length) {
            r->state = WAIT_SUM;
        }
        break;
    case WAIT_SUM:
        if (c == r->sum) {
            print_frame(r);
        } else {
            printf("damaged\n");
        }
        r->state = WAIT_BEGIN;
        break;
    }
}

int main(void)
{
    const uint8_t sent[] = {
        0x01, 0x02, 0x7E, 0x02, 0x0A, 0x14, 0x20, 0xFF, 0x7E, 0x01, 0x7E, 0x7F, 0x7E,
        0x03, 0x01, 0x02, 0x03, 0x04, 0x7E, 0x7E, 0x01, 0x05, 0x06, 0x7E, 0x00, 0x09
    };
    struct receiver r = {.state = WAIT_BEGIN};
    int device = -1;
    int port = -1;

    if (openpty(&device, &port, NULL, NULL, NULL) == -1 || !serial_set_raw(port, 115200)) {
        perror("ex5");
        return 1;
    }

    pid_t child = fork();

    if (child == 0) {
        close(port);
        for (size_t i = 0; i < sizeof sent; i++) {      /* byte by byte, slowly */
            if (write(device, &sent[i], 1) != 1) {
                _exit(1);
            }
            usleep(1000);
        }
        sleep(1);
        _exit(0);
    }
    close(device);

    struct pollfd p = {.fd = port, .events = POLLIN};
    uint8_t c = 0;

    while (poll(&p, 1, 200) > 0 && read(port, &c, 1) == 1) {
        receive(&r, c);
    }
    printf("end\n");
    close(port);
    waitpid(child, NULL, 0);
    return 0;
}
```

```output for=ex5.c
ok: 10 20
ok: 126
damaged
ok: 5
end
```

- `7E 2 0A 14 20`: 2 + 10 + 20 = 32 = 0x20, right.
- `7E 1 7E 7F`: the content is a 0x7E. 1 + 126 = 127, right.
- `7E 3 1 2 3 4`: 3 + 1 + 2 + 3 = 9, and not 4. Damaged.
- `7E 7E 1 5 6`: the first 7E was noise, and the second one is the real beginning.
- `7E 0`: the length 0 is not permitted.

A weakness: if noise happens to look like a beginning, the receiver may swallow a part of the next real frame. After that, it finds its way again. A simple sum also does not notice if two bytes have changed places. A CRC is better.
:::
:::

## Quiz [Core]

```quiz
Q: What is the difference between `nanosleep` and `clock_nanosleep` with `TIMER_ABSTIME`?
- [ ] The second one is more exact :: Both wake up similarly late.
- [ ] The first one also works with `CLOCK_REALTIME` :: This is not the point.
- [x] The first one waits for a time, the second one until a moment :: Yes. So with the second one, delays do not add up.
why: For everything regular: until, not for.

Q: How many bits run over the wire for one byte with 8N1?
- [ ] 8 :: The start bit and the stop bit are missing.
- [ ] 9 :: One is still missing.
- [x] 10 :: Yes. Start, 8 data bits, stop.
why: So speed / 10 is the number of bytes per second.

Q: A device sends binary data. Sometimes, a byte 13 becomes a 10. What is missing?
- [x] the raw mode :: Yes. The kernel treats the 13 as Enter.
- [ ] a higher speed :: With a wrong speed, nearly all bytes would be wrong.
- [ ] a parity bit :: It would only notice errors on the wire, and there are none.
why: `cfmakeraw`, and nothing is changed any more.

Q: Why does one call `tcgetattr` before `tcsetattr`?
- [ ] in order to open the port :: `open` does this.
- [x] so that all settings that one does not know remain as they were :: Yes. Read, change, write back.
- [ ] so that the device is ready :: The device notices nothing of it.
why: The structure has many members, and others may be added.

Q: How can you test a program for a serial device without the device?
- [ ] not at all :: Then the rare cases would never be tested.
- [ ] with a file :: A file has no pauses, and `tcgetattr` fails.
- [x] with a pseudo-terminal, at whose other end a program plays the device :: Yes. It can also send noise and pauses on purpose.
why: `openpty` gives you both ends of a cable made of software.
```

::: summary
- `CLOCK_MONOTONIC` for durations and pauses, `CLOCK_REALTIME` for date and time.
- For regular work: calculate the next moment, and sleep until then with `TIMER_ABSTIME`.
- A serial connection sends 10 bits per byte. Both sides must know the speed.
- Linux treats a serial port like a terminal for people. For devices, switch on the raw mode.
- With `openpty`, a program can play the device, with all its bad habits.

| Task | Code |
|---|---|
| measure a duration | `clock_gettime(CLOCK_MONOTONIC, &t)` before and after |
| regular work | `clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &until, NULL)` |
| open a port | `open("/dev/ttyUSB0", O_RDWR \| O_NOCTTY)` |
| every byte unchanged | `tcgetattr`, `cfmakeraw`, `tcsetattr` |
| speed | `cfsetispeed(&t, B115200)`, `cfsetospeed(&t, B115200)` |
| throw away old input | `tcflush(fd, TCIFLUSH)` |
| test without a device | `openpty(&device, &port, NULL, NULL, NULL)` |
:::

`tcgetattr` and `tcsetattr` only make sense for terminals, and not for files. Every kind of device has such special wishes: a camera has a brightness, a network card an address. It would not be possible to invent a system call of its own for each of them. So there is one for everything that fits nowhere else. This one, and a way to load additional functions into a running program, come next: [ioctl and plugins](15-13-ioctl-and-plugins.md).
