# Waiting for many things

A small quiz program asks a question, and gives you three seconds for the answer. How would you write this?

`fgets` or `read` waits until somebody types something, if necessary the whole night. `sleep(3)` waits three seconds, and does not look at the keyboard in the meantime. You need both at once: "wake me when something is typed, *or* when the time is over, whichever comes first".

With threads or with signals, one could build this somehow. But there is a system call that does exactly this:

```c file=quiz.c std=gnu17 build-only
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    struct pollfd keyboard = {.fd = STDIN_FILENO, .events = POLLIN};
    char answer[50] = "";

    printf("What is 7 * 8? You have 3 seconds: ");
    fflush(stdout);
    if (poll(&keyboard, 1, 3000) == 0) {
        printf("too late!\n");
        return 1;
    }

    ssize_t got = read(STDIN_FILENO, answer, sizeof answer - 1);

    printf("%s\n", got > 0 && strcmp(answer, "56\n") == 0 ? "right" : "wrong");
    return 0;
}
```

```console setup="gcc -std=gnu17 quiz.c -o quiz"
$ (sleep 1; echo 56) | ./quiz
What is 7 * 8? You have 3 seconds: right
$ (sleep 4; echo 56) | ./quiz
What is 7 * 8? You have 3 seconds: too late!
```

In the second run, the answer was right, too, but it came after four seconds.

What works for the keyboard and a clock also works for a hundred visitors on the network. In this chapter, you will build a chat server in which any number of people can write to each other. It consists of a single thread, without any lock.

::: goals
- Wait for several descriptors at once with `poll`, also with a time limit
- Build an event loop
- Collect incomplete messages for each visitor separately
- Avoid the three classic mistakes: blocking, spinning and slow visitors
- Say what `select` and `epoll` are, and when one needs them
:::

## poll: which one is ready? [Core]

`poll` gets an array. Each element names a descriptor, and what you are waiting for:

```c
struct pollfd {
    int fd;                 /* you fill this in: which descriptor */
    short events;           /* and this: what you are waiting for */
    short revents;          /* poll fills this in: what has happened */
};
```

`poll(array, count, milliseconds)` sleeps until something happens with at least one of them. It returns how many are ready, 0 if the time is over, or -1 for an error (also `EINTR`). -1 for the time means: wait without a limit.

| Flag | In `events` | In `revents` |
|---|---|---|
| `POLLIN` | "I want to read" | `read` will not wait now |
| `POLLOUT` | "I want to write" | there is room for writing |
| `POLLHUP` | (need not be asked for) | the other side has closed |
| `POLLERR` | (need not be asked for) | there is an error, for example nobody reads any more |

Here, two children send something, with different pauses. The parent does not know who will be first:

```c file=two.c std=gnu17
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { SOURCES = 2 };

/* A child that writes two words, each after a pause. Returns the reading end. */
static int start(const char *word, unsigned int pause_ms)
{
    int ends[2];

    if (pipe(ends) == -1) {
        return -1;
    }
    if (fork() == 0) {
        for (int i = 0; i < 2; i++) {
            usleep(pause_ms * 1000);
            if (write(ends[1], word, strlen(word)) == -1) {
                _exit(1);
            }
        }
        _exit(0);
    }
    close(ends[1]);
    return ends[0];
}

int main(void)
{
    struct pollfd sources[SOURCES] = {
        {.fd = start("fast", 100), .events = POLLIN},
        {.fd = start("slow", 250), .events = POLLIN}
    };
    int open_sources = SOURCES;

    while (open_sources > 0) {
        if (poll(sources, SOURCES, -1) == -1) {
            perror("poll");
            return 1;
        }
        for (int i = 0; i < SOURCES; i++) {
            char text[50];

            if (sources[i].revents == 0) {
                continue;                       /* nothing new here */
            }

            ssize_t got = read(sources[i].fd, text, sizeof text);

            if (got > 0) {
                printf("%d: %.*s\n", i, (int)got, text);
            } else {
                printf("%d: end\n", i);
                close(sources[i].fd);
                sources[i].fd = -1;             /* poll skips it from now on */
                open_sources--;
            }
        }
    }
    while (wait(NULL) > 0) {
        /* until all children have ended */
    }
    return 0;
}
```

```output for=two.c
0: fast
0: fast
0: end
1: slow
1: slow
1: end
```

```timeline alt="The fast child writes at 100 and 200 ms and then ends. The slow one writes at 250 and 500 ms and then ends. The parent sleeps in poll between these moments."
unit: ms
fast | 0-100 pause, 100-200 pause
slow | 0-250 pause, 250-500 pause
parent | 0-100 poll, 100-200 poll, 200-250 poll, 250-500 poll
```

Between the events, the program sleeps, and needs no processor time. Two details:

- **Ready means: one `read` does not wait.** It does not say how much will come. A second `read` directly afterwards could wait again. So call `read` once, and then go back to `poll`.
- **The end is also an event.** If the other side closes, `poll` reports it, with `POLLHUP` for a pipe, or with `POLLIN` for a network connection. That is why the program only asks whether `revents` is different from 0. Then `read` returns 0, and the descriptor must be removed. `poll` ignores a negative number for `fd`, and sets its `revents` to 0.

::: mental-model The night porter
A night porter sits at the reception, with a board with many small lamps, one for each room. The porter does not walk from door to door and knock ("do you need something?"). And there is not a porter for every room either. The one porter sleeps. When a lamp goes on, the porter wakes up, looks at the board, deals with *all* rooms whose lamps are on, and goes to sleep again.

**Where this breaks down:** if the porter starts a long conversation in room 7, nobody looks at the board any more. This is the most important rule of this chapter: never wait anywhere except in `poll`.
:::

## The event loop [Core]

Programs of this kind all have the same form. It is called an **event loop**:

```flow alt="poll waits for something. Then each ready descriptor is dealt with quickly: a new visitor, a message, the end. Then back to poll."
`poll`: wait until something happens -> Is it the door? -yes-> `accept`, and add the visitor to the array -> `poll`: wait until something happens
Is it the door? -no-> Did `read` bring something? -yes-> deal with it quickly -> `poll`: wait until something happens
Did `read` bring something? -no-> `close`, and remove the visitor -> `poll`: wait until something happens
```

Web servers such as nginx, the database Redis, and nearly every graphical program are built like this. The mouse, the keyboard and the clock are then simply further sources of events.

## A chat server [Core]

Everybody who connects can write lines, and all others get them. The door is a descriptor, too: `poll` reports `POLLIN` for it when a visitor is waiting. Then `accept` returns at once. (`net.h` and `net.c` are the files from [TCP sockets](15-09-tcp-sockets.md).)

```c file=net.h hidden
#ifndef NET_H
#define NET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Waits for visitors on this port. Port 0: the kernel chooses a free one.
   Only this computer can connect, unless open_to_all. -1 for an error. */
int tcp_listen(uint16_t port, bool open_to_all);

/* The port on which fd is waiting. 0 for an error. */
uint16_t tcp_port(int fd);

/* Connects to an address such as "127.0.0.1". -1 for an error. */
int tcp_connect(const char *address, uint16_t port);

/* Sends everything. false if the other side is gone, or for another error. */
bool send_all(int fd, const char *data, size_t size);

/* Reads one line. The '\n' is not stored, and there is a 0 at the end.
   false: the end, an error, or a line that is too long for size. */
bool read_line(int fd, char *line, size_t size);

#endif
```

```c file=net.c std=gnu17 part hidden
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

/* Closes fd, and leaves errno as it was. */
static int give_up(int fd)
{
    int reason = errno;

    close(fd);
    errno = reason;
    return -1;
}

int tcp_listen(uint16_t port, bool open_to_all)
{
    struct sockaddr_in address = {.sin_family = AF_INET};
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;

    if (fd == -1) {
        return -1;
    }
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(open_to_all ? INADDR_ANY : INADDR_LOOPBACK);
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) == -1
        || bind(fd, (struct sockaddr *)&address, sizeof address) == -1
        || listen(fd, 10) == -1) {
        return give_up(fd);
    }
    return fd;
}

uint16_t tcp_port(int fd)
{
    struct sockaddr_in address = {0};
    socklen_t size = sizeof address;

    if (getsockname(fd, (struct sockaddr *)&address, &size) == -1) {
        return 0;
    }
    return ntohs(address.sin_port);
}

int tcp_connect(const char *text, uint16_t port)
{
    struct sockaddr_in address = {.sin_family = AF_INET};
    int fd = -1;

    address.sin_port = htons(port);
    if (inet_pton(AF_INET, text, &address.sin_addr) != 1) {
        errno = EINVAL;                 /* not an address */
        return -1;
    }
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) {
        return -1;
    }
    if (connect(fd, (struct sockaddr *)&address, sizeof address) == -1) {
        return give_up(fd);
    }
    return fd;
}

bool send_all(int fd, const char *data, size_t size)
{
    size_t done = 0;

    while (done < size) {
        ssize_t sent = send(fd, data + done, size - done, MSG_NOSIGNAL);

        if (sent >= 0) {
            done += (size_t)sent;
        } else if (errno != EINTR) {
            return false;
        }
    }
    return true;
}

bool read_line(int fd, char *line, size_t size)
{
    size_t length = 0;

    for (;;) {
        char c = 0;
        ssize_t got = read(fd, &c, 1);  /* simple, but one call for each byte */

        if (got == -1 && errno == EINTR) {
            continue;
        }
        if (got <= 0) {
            return false;
        }
        if (c == '\n') {
            line[length] = '\0';
            return true;
        }
        if (length + 1 == size) {
            return false;               /* no room left for c and the 0 */
        }
        line[length] = c;
        length++;
    }
}
```

But we cannot use `read_line` here. It waits until a line is complete. If a visitor sends `hel` and then goes for a coffee, the whole server would stand still. So each visitor needs a buffer of its own, in which the beginning of the line is kept until the rest comes:

```c file=chat.c std=gnu17 build-only with="net.c"
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

enum { MOST = 50, LINE = 200 };

struct visitor {
    int number;                 /* for the others */
    size_t length;              /* so much of the line is already there */
    char line[LINE];
};

/* Place 0 is the door. Place i of both arrays belongs together. */
static struct pollfd fds[MOST + 1];
static struct visitor visitors[MOST + 1];
static int count = 1;

static void remove_visitor(int i)
{
    printf("%d has left\n", visitors[i].number);
    close(fds[i].fd);
    count--;
    fds[i] = fds[count];                /* the last one fills the gap */
    visitors[i] = visitors[count];
}

static void add_visitor(void)
{
    static int numbers = 0;
    int fd = accept(fds[0].fd, NULL, NULL);

    if (fd == -1) {
        return;
    }
    if (count > MOST) {
        close(fd);                      /* the room is full */
        return;
    }
    numbers++;
    fds[count] = (struct pollfd){.fd = fd, .events = POLLIN};
    visitors[count] = (struct visitor){.number = numbers};
    count++;
    printf("%d has come\n", numbers);
}

/* Sends the line of visitor i to all others. */
static void tell_others(int i)
{
    char text[LINE + 20];
    int size = snprintf(text, sizeof text, "%d: %.*s\n", visitors[i].number,
                        (int)visitors[i].length, visitors[i].line);

    for (int k = 1; k < count; k++) {
        if (k != i) {
            /* never wait: whoever does not read fast enough misses something */
            send(fds[k].fd, text, (size_t)size, MSG_NOSIGNAL | MSG_DONTWAIT);
        }
    }
}

/* true: the visitor stays. false: has gone, or has sent too long a line. */
static bool read_from(int i)
{
    struct visitor *v = &visitors[i];
    char data[LINE];
    ssize_t got = read(fds[i].fd, data, sizeof data);

    if (got <= 0) {
        return got == -1 && errno == EINTR;     /* only interrupted: stays */
    }
    for (ssize_t k = 0; k < got; k++) {
        if (data[k] == '\n') {
            tell_others(i);
            v->length = 0;
        } else if (v->length == LINE) {
            return false;
        } else {
            v->line[v->length] = data[k];
            v->length++;
        }
    }
    return true;
}

int main(int argc, char *argv[])
{
    int port = argc == 2 ? atoi(argv[1]) : 0;

    if (port < 1 || port > 65535) {
        fprintf(stderr, "Usage: chat PORT\n");
        return 2;
    }
    fds[0].events = POLLIN;
    fds[0].fd = tcp_listen((uint16_t)port, false);
    if (fds[0].fd == -1) {
        perror("chat");
        return 1;
    }
    for (;;) {
        if (poll(fds, (nfds_t)count, -1) == -1 && errno != EINTR) {
            perror("poll");
            return 1;
        }
        for (int i = count - 1; i >= 1; i--) {  /* backwards, because of removing */
            if (fds[i].revents != 0 && !read_from(i)) {
                remove_visitor(i);
            }
        }
        if (fds[0].revents != 0) {
            add_visitor();
        }
        fflush(stdout);
    }
}
```

Three details:

- **Why backwards?** When visitor `i` is removed, the last one moves into the gap. If the loop runs backwards, this last one has already been dealt with. Forwards, it would be skipped in this round.
- **A line with more than 200 characters** is not accepted. The visitor is thrown out, as with `read_line`.
- **`MSG_DONTWAIT`** means: if there is no room, do not wait, but return at once. Then this visitor misses the message, or a part of it. For a chat, we accept this.

The client has the same problem in small: it must listen to the keyboard *and* to the server. So it uses `poll`, too:

```c file=talk.c std=gnu17 build-only with="net.c"
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

int main(int argc, char *argv[])
{
    int fd = argc == 3 ? tcp_connect(argv[1], (uint16_t)atoi(argv[2])) : -1;
    struct pollfd fds[2] = {
        {.fd = STDIN_FILENO, .events = POLLIN}, {.fd = fd, .events = POLLIN}
    };
    char data[1000];

    if (fd == -1) {
        fprintf(stderr, "Usage: talk ADDRESS PORT (and the server must be running)\n");
        return 2;
    }
    while (poll(fds, 2, -1) != -1) {
        if (fds[1].revents != 0) {              /* from the server to the screen */
            ssize_t got = read(fd, data, sizeof data);

            if (got <= 0 || write(STDOUT_FILENO, data, (size_t)got) != got) {
                break;
            }
        }
        if (fds[0].revents != 0) {              /* from the keyboard to the server */
            ssize_t got = read(STDIN_FILENO, data, sizeof data);

            if (got <= 0 || !send_all(fd, data, (size_t)got)) {
                break;
            }
        }
    }
    close(fd);
    return 0;
}
```

Three people meet. Two of them write, and run in the background. Their screens are switched off with `> /dev/null`. The third one only listens, and here you see what appears there:

```console setup="gcc -std=gnu17 chat.c net.c -o chat; gcc -std=gnu17 talk.c net.c -o talk"
$ ./chat 47111 > /dev/null & sleep 0.3
$ (sleep 0.6; printf "hel"; sleep 0.6; echo "lo") | ./talk 127.0.0.1 47111 > /dev/null &
$ (sleep 0.9; echo "good morning"; sleep 0.6) | ./talk 127.0.0.1 47111 > /dev/null &
$ sleep 0.2; sleep 1.8 | ./talk 127.0.0.1 47111; kill %1
2: good morning
1: hello
```

The one who writes `hello` begins at 0.6 seconds, pauses in the middle of the word, and finishes only at 1.2 seconds. In between, somebody else has said `good morning`, and this line came first. The half word waited in its own buffer in the meantime, and nobody was held up.

There is no mutex anywhere, although many visitors use the same arrays. It is not necessary, because everything happens in one single thread, one after the other.

## Three mistakes everyone makes [Core]

::: mistake 100 percent load, although nothing is happening
**What you see:** the server works. But after the first visitor has left, the fan of the computer gets loud, and one processor core is completely busy.

**Why:** the descriptor of this visitor is still in the array. It has reached its end, and this is an event that does not go away: `poll` returns at once, `read` returns 0, and so on, a million times per second.

**How to avoid it:** if `read` returns 0, close the descriptor, and remove it from the array.
:::

::: mistake One slow visitor stops everybody
**What you see:** the server stands still for all as soon as somebody closes the lid of their laptop.

**Why:** the server sends something to this visitor. Nobody fetches it there, the buffer in the kernel gets full, and the next `send` *waits*. So the whole loop is waiting.

**How to avoid it:** never wait except in `poll`. With `MSG_DONTWAIT`, or with `O_NONBLOCK` for the descriptor, `send` returns -1 with `EAGAIN` when the buffer is full. Then you have to decide: throw the message away, as our chat does, or throw the visitor out, or keep the rest in a buffer of your own, and ask `poll` for `POLLOUT` until there is room again. This last way is the most complete one, and also the most work.
:::

::: mistake A long calculation in the loop
**What you see:** usually, the server answers at once. Sometimes, all visitors have to wait for a second.

**Why:** one message has started something long: a large calculation, or a file on a slow disk.

**How to avoid it:** give long work to a thread or a process, and have the result sent back through a pipe. Its reading end is one more descriptor for `poll`.
:::

```quiz
Q: `poll` reports `POLLIN` for a connection. You call `read` in a loop until 200 bytes are there. What is wrong with that?
- [ ] nothing, `poll` has said that data is there :: It has not said how much.
- [x] The second `read` can wait, and the whole server with it :: Yes. Read once, keep the piece in a buffer, and back to `poll`.
- [ ] `read` does not work together with `poll` :: They belong together.
why: Ready means: one `read` will not wait.
```

## A time limit for everything [Core]

An event loop often also has to do something at certain times: blink a lamp, throw out silent visitors, send a sign of life. For this, there is the third argument of `poll`. One calculates how long it is until the next appointment, and sleeps at most for this time. (`clock_gettime` with `CLOCK_MONOTONIC` delivers seconds and nanoseconds of a clock that only goes forward, as in [Time](10-07-time.md). The output is rounded down to 100 ms.)

```c file=ticks.c std=gnu17
#include <poll.h>
#include <stdio.h>
#include <time.h>

/* Milliseconds from a clock that never jumps. */
static long long now_ms(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

int main(void)
{
    long long start = now_ms();
    long long next = start + 100;               /* the next appointment */

    for (int ticks = 0; ticks < 3; ) {
        long long left = next - now_ms();

        /* a real program has its descriptors here in place of NULL, 0 */
        if (left > 0 && poll(NULL, 0, (int)left) != 0) {
            continue;       /* a descriptor was the reason, or a signal */
        }
        ticks++;
        printf("tick %d after about %lld ms\n", ticks, (now_ms() - start) / 100 * 100);
        next += 100;                            /* not: now + 100 */
    }
    return 0;
}
```

```output for=ticks.c
tick 1 after about 100 ms
tick 2 after about 200 ms
tick 3 after about 300 ms
```

Look at the line `next += 100`. If one wrote `next = now_ms() + 100`, each small delay would be added, and after an hour, the clock would be wrong by seconds. In this way, a delay only concerns a single tick. With several appointments, one takes the earliest one, and a heap from [Part 14](14-09-balanced-trees-and-heaps.md) delivers it immediately. `clock_gettime` comes in detail in [the next chapter](15-12-clocks-and-serial-ports.md).

## select, poll, epoll [Core]

There are three generations of this system call on Linux:

| | `select` (1983) | `poll` | `epoll` (Linux, 2002) |
|---|---|---|---|
| how one says what one is waiting for | sets of bits | an array | a list in the kernel |
| how many descriptors | only numbers below 1024 | any number | any number |
| effort for each call | all are examined | all are examined | only the ready ones |
| where | everywhere, also on Windows | Linux, macOS and others | only Linux |

You will see **`select`** in older programs. It gets sets of descriptors, in which each descriptor is one bit, and changes them: afterwards, only the ready ones are still in there. So one has to build them anew before each call:

```c file=old.c std=gnu17
#include <stdio.h>
#include <sys/select.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    fd_set readable;
    struct timeval limit = {.tv_usec = 50000};

    if (pipe(ends) == -1 || write(ends[1], "x", 1) != 1) {
        return 1;
    }
    FD_ZERO(&readable);
    FD_SET(ends[0], &readable);
    /* the first argument is the largest number + 1 */
    if (select(ends[0] + 1, &readable, NULL, NULL, &limit) > 0
        && FD_ISSET(ends[0], &readable)) {
        printf("the pipe is ready\n");
    }
    close(ends[0]);
    close(ends[1]);
    return 0;
}
```

```output for=old.c
the pipe is ready
```

It has a dangerous limit: with a descriptor from 1024 on, `FD_SET` writes behind the end of the set, and this is undefined behaviour. So do not use it in new programs.

**`epoll`** is for large numbers. With `poll`, the kernel examines the whole array each time, and so do you afterwards. With 10,000 connections of which three have something to say, this is a lot of work for nothing. `epoll` turns it round: one registers each descriptor once, and then only gets the ready ones.

```c file=modern.c std=gnu17
#include <stdio.h>
#include <sys/epoll.h>
#include <unistd.h>

enum { PIPES = 100, EVENTS = 10 };

int main(void)
{
    int ends[PIPES][2];
    struct epoll_event events[EVENTS];
    int watcher = epoll_create1(EPOLL_CLOEXEC);

    if (watcher == -1) {
        perror("epoll");
        return 1;
    }
    for (int i = 0; i < PIPES; i++) {
        struct epoll_event wish = {.events = EPOLLIN, .data.u32 = (unsigned)i};

        if (pipe(ends[i]) == -1
            || epoll_ctl(watcher, EPOLL_CTL_ADD, ends[i][0], &wish) == -1) {
            perror("epoll");
            return 1;
        }
    }
    if (write(ends[7][1], "x", 1) != 1 || write(ends[42][1], "x", 1) != 1) {
        return 1;
    }

    int ready = epoll_wait(watcher, events, EVENTS, 1000);

    for (int i = 0; i < ready; i++) {
        printf("pipe %u is ready\n", events[i].data.u32);
    }
    for (int i = 0; i < PIPES; i++) {
        close(ends[i][0]);
        close(ends[i][1]);
    }
    close(watcher);
    return 0;
}
```

```output for=modern.c
pipe 7 is ready
pipe 42 is ready
```

`epoll_create1` creates the list in the kernel, and returns a descriptor for it. `epoll_ctl` with `EPOLL_CTL_ADD` puts a descriptor onto the list, together with your wishes. `epoll_wait` fills an array with the events, at most as many as fit.

Of 100 pipes, only two are reported. In `data`, you store what you want, for example a pointer to the structure of the visitor. You get it back unchanged with the event. So searching is not necessary either.

As a rule: up to some hundred descriptors, take `poll`. It is simple, and runs on many systems. For thousands, take `epoll`, or a library such as *libuv* or *libevent*, which chooses the best way for each system.

::: fun-fact Ten thousand visitors
Around 2000, a web server used one process or one thread for each visitor. With some thousand visitors, the computers of that time broke down under it. The programmer Dan Kegel collected all known ways out on a web page, under the title "The C10K problem": ten thousand clients at once. In 1999, he wrote, one of the largest servers for downloads had really reached this number. The page became famous, and systems such as `epoll` were created in these years. Today, a single computer manages millions.
:::

::: tip Everything becomes a descriptor
On Linux, nearly every source of events can be turned into a descriptor: signals with `signalfd`, clocks with `timerfd_create`, changes in a folder with `inotify_init`, the end of a process with `pidfd_open`, and messages from another thread with `eventfd` or a pipe. Then a single `poll` is enough for the whole program.
:::

::: in-firmware The loop in the device
Nearly every firmware without an operating system is an event loop. The interrupts set bits ("a byte has arrived", "10 milliseconds are over", "a button was pressed"). The main loop looks at the bits, deals with each one quickly, and then sends the processor to sleep with `wfi`. This is `poll`, in very small. And the same rule holds: whoever waits in the middle of the loop with `delay(500)` stops everything else.
:::

::: wondering Threads or an event loop?
Both are good. With threads, each conversation is written simply from top to bottom, but everything common needs locks. In an event loop, there are no locks, but each conversation is cut into pieces, and one must remember for each visitor how far one has come. If the visitors have a lot to do with each other (chat, game), the loop is usually simpler. If each one needs long calculations, take threads. Large servers combine both: one loop per processor core.
:::

## Edge and level [Deeper]

`poll` and `epoll` normally report a *state*: "there is something to read". If you do not read everything, they report it again the next time. This is called **level-triggered**.

With the option `EPOLLET`, `epoll` only reports the *change*: "something new has come". This is called **edge-triggered**. It saves calls, but it has a trap. If you read only a part, nothing more is reported for the rest, until something new comes. So one has to read until `EAGAIN` each time, and for this, the descriptor must have `O_NONBLOCK`.

The two words come from electronics. For an interrupt of a button, you have the same choice: "as long as the line is low" or "at the moment in which it falls". And the same mistake: whoever misses an edge waits in vain.

Take the normal way, without `EPOLLET`, until a measurement shows that you need the other one.

## Special cases [Expert]

- **Normal files are always ready**, even if the disk needs 10 milliseconds. So `poll` does not help with them, and `epoll_ctl` even refuses them with `EPERM`. For this, one takes threads or *io_uring*.
- **`accept` can wait in spite of `poll`:** between the report and `accept`, the visitor may already have hung up. Then `accept` waits for the next one. So the door, too, should have `O_NONBLOCK`.
- **`ppoll`** also gets a signal mask, and changes it in the same step, like `sigsuspend`. So it closes the gap between checking a `stop` variable and sleeping, and its time limit is in nanoseconds.
- **Several processes at one door:** if all of them wait in `poll` for the same socket, all of them wake up for a single visitor. With `EPOLLEXCLUSIVE`, or with a door of its own for each process (`SO_REUSEPORT`), this is avoided.
- **A closed descriptor in `epoll`** disappears from the list by itself, but only if no other descriptor points to the same opening (after `dup` or `fork`). Otherwise, there are events for a number that no longer exists. So remove it with `EPOLL_CTL_DEL` before `close`.
- **`POLLHUP` and remaining data:** with a pipe, there can still be data when the other side closes. So first read until 0, and only then close.

## Exercises [Core]

::: exercise 1 What does poll return?
Which four numbers does this program print?

```c file=ex1.c std=gnu17
#include <poll.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int a[2];
    int b[2];
    char c = 0;

    if (pipe(a) == -1 || pipe(b) == -1) {
        return 1;
    }

    struct pollfd fds[2] = {
        {.fd = a[0], .events = POLLIN}, {.fd = b[0], .events = POLLIN}
    };

    printf("%d\n", poll(fds, 2, 50));
    if (write(b[1], "xy", 2) != 2) {
        return 1;
    }
    printf("%d\n", poll(fds, 2, 50));
    if (read(b[0], &c, 1) != 1) {
        return 1;
    }
    close(a[1]);
    printf("%d\n", poll(fds, 2, 50));
    fds[0].fd = -1;
    if (read(b[0], &c, 1) != 1) {
        return 1;
    }
    printf("%d\n", poll(fds, 2, 50));
    return 0;
}
```

How long does the program run, approximately?

::: hint
`poll` returns the number of descriptors with an event, and not the number of bytes. A closed writing end is an event, too.
:::

::: solution
```output for=ex1.c
0
1
2
0
```

- 0: nothing is there, and after 50 ms, the time is over.
- 1: only `b` has something. That it is two bytes does not matter.
- 2: in `b`, one byte is still left, and `a` reports the end.
- 0: `a` is skipped because of the -1, and `b` is empty now.

It runs for about 100 ms, because only the first and the last `poll` really wait.
:::
:::

::: exercise 2 Reading with patience
Complete `read_with_limit`. It reads at most `size` bytes, but waits at most `ms` milliseconds for something to come. It returns what `read` returns, or `TIMED_OUT` if the time is over. After `EINTR`, it may simply wait again for the whole time.

```c file=ex2-start.c std=gnu17 starter
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <unistd.h>

enum { TIMED_OUT = -2 };

static ssize_t read_with_limit(int fd, void *buffer, size_t size, int ms)
{
    /* TODO */
    (void)ms;
    return size == 0 ? TIMED_OUT : read(fd, buffer, size);
}

int main(void)
{
    int ends[2];
    char text[20];

    if (pipe(ends) == -1 || write(ends[1], "tea", 3) != 3) {
        return 1;
    }
    printf("%zd\n", read_with_limit(ends[0], text, sizeof text, 100));
    alarm(2);                           /* ends the program if it hangs */
    printf("%zd\n", read_with_limit(ends[0], text, sizeof text, 100));
    close(ends[1]);
    printf("%zd\n", read_with_limit(ends[0], text, sizeof text, 100));
    return 0;
}
```

::: hint
Three results of `poll`: 0, -1 and more than 0.
:::

::: solution
```c file=ex2.c std=gnu17
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <unistd.h>

enum { TIMED_OUT = -2 };

static ssize_t read_with_limit(int fd, void *buffer, size_t size, int ms)
{
    struct pollfd one = {.fd = fd, .events = POLLIN};
    int ready = 0;

    do {
        ready = poll(&one, 1, ms);
    } while (ready == -1 && errno == EINTR);
    if (ready == 0) {
        return TIMED_OUT;
    }
    if (ready == -1) {
        return -1;
    }
    return read(fd, buffer, size);
}

int main(void)
{
    int ends[2];
    char text[20];

    if (pipe(ends) == -1 || write(ends[1], "tea", 3) != 3) {
        return 1;
    }
    printf("%zd\n", read_with_limit(ends[0], text, sizeof text, 100));
    alarm(2);                           /* ends the program if it hangs */
    printf("%zd\n", read_with_limit(ends[0], text, sizeof text, 100));
    close(ends[1]);
    printf("%zd\n", read_with_limit(ends[0], text, sizeof text, 100));
    return 0;
}
```

```output for=ex2.c
3
-2
0
```

With the socket option `SO_RCVTIMEO`, you had something similar. But this function works with everything: pipes, terminals and serial interfaces, too.
:::
:::

::: exercise 3 It never rests
This program adds up numbers from two pipes until both have ended. It prints the right sum, but it never ends, and keeps a processor core completely busy. (For the test, it gives up after 1000 rounds and prints `spinning`.) Repair the loop. It should print `sum 60` and `finished`.

```c file=ex3-start.c std=gnu17 starter
#include <poll.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static int start(int first, int second)
{
    int ends[2];
    int numbers[2] = {first, second};

    if (pipe(ends) == -1) {
        return -1;
    }
    if (fork() == 0) {
        _exit(write(ends[1], numbers, sizeof numbers) == sizeof numbers ? 0 : 1);
    }
    close(ends[1]);
    return ends[0];
}

int main(void)
{
    struct pollfd fds[2] = {
        {.fd = start(10, 20), .events = POLLIN}, {.fd = start(25, 5), .events = POLLIN}
    };
    int sum = 0;
    int rounds = 0;

    while (rounds < 1000) {
        rounds++;
        poll(fds, 2, -1);
        for (int i = 0; i < 2; i++) {
            int number = 0;

            if (fds[i].revents & (POLLIN | POLLHUP)) {
                if (read(fds[i].fd, &number, sizeof number) == sizeof number) {
                    sum += number;
                }
            }
        }
    }
    printf("sum %d\n", sum);
    printf("%s\n", rounds < 1000 ? "finished" : "spinning");
    return 0;
}
```

::: hint
What does `read` return at the end, and what has to happen then? And when may the loop end?
:::

::: solution
```c file=ex3.c std=gnu17
#include <poll.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static int start(int first, int second)
{
    int ends[2];
    int numbers[2] = {first, second};

    if (pipe(ends) == -1) {
        return -1;
    }
    if (fork() == 0) {
        _exit(write(ends[1], numbers, sizeof numbers) == sizeof numbers ? 0 : 1);
    }
    close(ends[1]);
    return ends[0];
}

int main(void)
{
    struct pollfd fds[2] = {
        {.fd = start(10, 20), .events = POLLIN}, {.fd = start(25, 5), .events = POLLIN}
    };
    int sum = 0;
    int rounds = 0;
    int open_pipes = 2;

    while (rounds < 1000 && open_pipes > 0) {
        rounds++;
        poll(fds, 2, -1);
        for (int i = 0; i < 2; i++) {
            int number = 0;

            if (fds[i].revents & (POLLIN | POLLHUP)) {
                if (read(fds[i].fd, &number, sizeof number) == sizeof number) {
                    sum += number;
                } else {
                    close(fds[i].fd);
                    fds[i].fd = -1;             /* poll ignores it now */
                    open_pipes--;
                }
            }
        }
    }
    while (wait(NULL) > 0) {
        /* no zombies */
    }
    printf("sum %d\n", sum);
    printf("%s\n", rounds < 1000 ? "finished" : "spinning");
    return 0;
}
```

```output for=ex3.c
sum 60
finished
```

If `fd` is negative, `poll` sets `revents` to 0. So the condition in the loop is false from then on, and the descriptor is not read again.
:::
:::

::: exercise 4 Who said that?
Write `ex4.c`. `./ex4 PROGRAM ARGUMENTS...` starts a program, and catches its standard output and its error output with two pipes. Whatever comes is printed at once to standard output, each line with `out: ` or `err: ` in front. At the end, it prints `exit status S`, with 128 + signal if a signal has killed the program, and returns 0. You need `dup2` and `execvp` from [Pipes](15-05-pipes.md). Lines have at most 500 characters. Longer ones are divided. If a stream ends without `\n`, the last piece is printed as a line all the same. Wrong use: `Usage: ex4 PROGRAM...` on stderr and 2.

Test: `./ex4 sh -c 'echo one; sleep 0.2; echo two >&2; sleep 0.2; printf three'`

::: hint
Each of the two streams needs its own buffer, just as each visitor of the chat.
:::

::: solution
```c file=ex4.c std=gnu17 args="sh -c 'echo one; sleep 0.2; echo two >&2; sleep 0.2; printf three'"
#include <errno.h>
#include <poll.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { LINE = 500 };

struct stream {
    const char *label;
    size_t length;
    char line[LINE];
};

static void print_line(struct stream *s)
{
    printf("%s: %.*s\n", s->label, (int)s->length, s->line);
    s->length = 0;
}

/* One read. false: this stream has ended. */
static bool read_some(struct stream *s, int fd)
{
    char data[1000];
    ssize_t got = read(fd, data, sizeof data);

    if (got == -1 && errno == EINTR) {
        return true;
    }
    for (ssize_t i = 0; i < got; i++) {
        if (data[i] == '\n') {
            print_line(s);
            continue;
        }
        if (s->length == LINE) {
            print_line(s);
        }
        s->line[s->length] = data[i];
        s->length++;
    }
    if (got <= 0 && s->length > 0) {
        print_line(s);
    }
    fflush(stdout);
    return got > 0;
}

static pid_t start(char *argv[], int out[2], int err[2])
{
    pid_t child = fork();

    if (child != 0) {
        return child;
    }
    dup2(out[1], STDOUT_FILENO);
    dup2(err[1], STDERR_FILENO);
    close(out[0]);
    close(out[1]);
    close(err[0]);
    close(err[1]);
    execvp(argv[0], argv);
    fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
    _exit(127);
}

int main(int argc, char *argv[])
{
    int out[2];
    int err[2];
    int status = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: ex4 PROGRAM...\n");
        return 2;
    }
    if (pipe(out) == -1 || pipe(err) == -1) {
        perror("ex4");
        return 1;
    }

    pid_t child = start(argv + 1, out, err);

    close(out[1]);
    close(err[1]);
    if (child == -1) {
        perror("ex4");
        return 1;
    }

    struct pollfd fds[2] = {
        {.fd = out[0], .events = POLLIN}, {.fd = err[0], .events = POLLIN}
    };
    struct stream streams[2] = {{.label = "out"}, {.label = "err"}};
    int open_streams = 2;

    while (open_streams > 0) {
        if (poll(fds, 2, -1) == -1) {
            continue;                           /* EINTR */
        }
        for (int i = 0; i < 2; i++) {
            if (fds[i].revents != 0 && !read_some(&streams[i], fds[i].fd)) {
                close(fds[i].fd);
                fds[i].fd = -1;
                open_streams--;
            }
        }
    }
    waitpid(child, &status, 0);
    printf("exit status %d\n",
           WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status));
    return 0;
}
```

```output for=ex4.c
out: one
err: two
out: three
exit status 0
```

```output for=ex4.c args="no-such-program"
err: no-such-program: No such file or directory
exit status 127
```

```output for=ex4.c args="" exit=2
Usage: ex4 PROGRAM...
```

Without `poll`, one would have to read first one pipe until the end, and then the other one. If the program writes a lot into the second one in the meantime, this one gets full, the program waits, and `ex4` waits for the first one: a deadlock. This mistake is in many real programs.
:::
:::

::: challenge 5 A chat with names
Extend the chat server to `ex5.c`, called with `./ex5 PORT`:

- At first, each visitor is called `guest1`, `guest2` and so on, numbered in the order of their coming.
- `/name Ann` changes the name: 1 to 20 characters, no spaces. The others get `* guest1 is now Ann`. If the name is wrong or already taken, only the visitor gets `* not possible`.
- `/who` lists all present, including oneself, in one line, in the order of the array: `* here: Ann guest2`.
- All other lines, also unknown commands, go to all others, as `Ann: text`. An empty line is ignored.
- When somebody comes or goes, the others get `* guest3 has come` or `* Ann has left`.
- Wrong use: `Usage: ex5 PORT` on stderr and 2.

::: hint
Write a function `send_to_others(int except, const char *format, ...)`, similar to `printf`, with `vsnprintf` inside. Then each rule is one or two lines.
:::

::: hint
If somebody leaves, first take over the name, then remove, and only then tell the others.
:::

::: solution
```c file=ex5.c std=gnu17 with="net.c" args="" exit=2
#include <errno.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

enum { MOST = 50, LINE = 200, NAME = 21, NOBODY = 0 };

struct visitor {
    char name[NAME];
    size_t length;
    char line[LINE + 1];                /* + 1 for the 0 at the end */
};

/* Place 0 is the door. Place i of both arrays belongs together. */
static struct pollfd fds[MOST + 1];
static struct visitor visitors[MOST + 1];
static int count = 1;

static void send_text(int i, const char *text)
{
    send(fds[i].fd, text, strlen(text), MSG_NOSIGNAL | MSG_DONTWAIT);
}

/* To all except one. NOBODY: really to all. */
__attribute__((format(printf, 2, 3)))
static void send_to_others(int except, const char *format, ...)
{
    char text[LINE + 100];
    va_list args;

    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);
    for (int i = 1; i < count; i++) {
        if (i != except) {
            send_text(i, text);
        }
    }
}

static void add_visitor(void)
{
    static int numbers = 0;
    int fd = accept(fds[0].fd, NULL, NULL);

    if (fd == -1) {
        return;
    }
    if (count > MOST) {
        close(fd);
        return;
    }
    numbers++;
    fds[count] = (struct pollfd){.fd = fd, .events = POLLIN};
    visitors[count] = (struct visitor){.length = 0};
    snprintf(visitors[count].name, NAME, "guest%d", numbers);
    count++;
    send_to_others(count - 1, "* guest%d has come\n", numbers);
}

static void remove_visitor(int i)
{
    char name[NAME];

    memcpy(name, visitors[i].name, NAME);
    close(fds[i].fd);
    count--;
    fds[i] = fds[count];
    visitors[i] = visitors[count];
    send_to_others(NOBODY, "* %s has left\n", name);
}

static bool name_is_possible(const char *name)
{
    size_t length = strlen(name);

    if (length < 1 || length >= NAME || strchr(name, ' ') != NULL) {
        return false;
    }
    for (int i = 1; i < count; i++) {
        if (strcmp(visitors[i].name, name) == 0) {
            return false;
        }
    }
    return true;
}

static void show_all(int i)
{
    char text[MOST * NAME + 20] = "* here:";
    size_t length = strlen(text);

    for (int k = 1; k < count; k++) {
        length += (size_t)snprintf(text + length, sizeof text - length, " %s",
                                   visitors[k].name);
    }
    snprintf(text + length, sizeof text - length, "\n");
    send_text(i, text);
}

static void execute(int i)
{
    struct visitor *v = &visitors[i];

    if (strcmp(v->line, "/who") == 0) {
        show_all(i);
    } else if (strncmp(v->line, "/name ", 6) == 0) {
        if (!name_is_possible(v->line + 6)) {
            send_text(i, "* not possible\n");
            return;
        }
        send_to_others(i, "* %s is now %s\n", v->name, v->line + 6);
        memcpy(v->name, v->line + 6, strlen(v->line + 6) + 1);  /* it fits: checked */
    } else if (v->line[0] != '\0') {
        send_to_others(i, "%s: %s\n", v->name, v->line);
    }
}

/* false: the visitor has gone, or has sent too long a line. */
static bool read_from(int i)
{
    struct visitor *v = &visitors[i];
    char data[LINE];
    ssize_t got = read(fds[i].fd, data, sizeof data);

    if (got <= 0) {
        return got == -1 && errno == EINTR;
    }
    for (ssize_t k = 0; k < got; k++) {
        if (data[k] == '\n') {
            v->line[v->length] = '\0';
            v->length = 0;
            execute(i);
        } else if (v->length == LINE) {
            return false;
        } else {
            v->line[v->length] = data[k];
            v->length++;
        }
    }
    return true;
}

int main(int argc, char *argv[])
{
    int port = argc == 2 ? atoi(argv[1]) : 0;

    if (port < 1 || port > 65535) {
        fprintf(stderr, "Usage: ex5 PORT\n");
        return 2;
    }
    fds[0].events = POLLIN;
    fds[0].fd = tcp_listen((uint16_t)port, false);
    if (fds[0].fd == -1) {
        perror("ex5");
        return 1;
    }
    for (;;) {
        if (poll(fds, (nfds_t)count, -1) == -1) {
            continue;                           /* EINTR */
        }
        for (int i = count - 1; i >= 1; i--) {
            if (fds[i].revents != 0 && !read_from(i)) {
                remove_visitor(i);
            }
        }
        if (fds[0].revents != 0) {
            add_visitor();
        }
    }
}
```

```output for=ex5.c
Usage: ex5 PORT
```

Two guests, seen from the first one:

```console setup="gcc -std=gnu17 ex5.c net.c -o ex5; gcc -std=gnu17 talk.c net.c -o talk"
$ ./ex5 47112 & sleep 0.3
$ (sleep 0.5; echo "/name Bob"; echo "/name x y"; echo hello; sleep 1) | ./talk 127.0.0.1 47112 > /dev/null &
$ (echo "/name Ann"; sleep 0.8; echo "/who"; sleep 0.2) | ./talk 127.0.0.1 47112
* guest1 is now Bob
Bob: hello
* here: Bob Ann
$ kill %1
```
:::
:::

## Quiz [Core]

```quiz
Q: What does `poll(fds, 5, 1000)` return if nothing happens within a second?
- [ ] -1 :: This would be an error.
- [x] 0 :: Yes. No descriptor is ready, the time is over.
- [ ] 1000 :: The time is not returned.
why: More than 0: so many are ready. 0: time over. -1: error.

Q: A server with an event loop needs 100% of a core, although nobody writes. What is the most likely reason?
- [x] a closed connection is still in the array :: Yes. The end is reported again and again.
- [ ] too many visitors :: Sleeping visitors cost hardly anything.
- [ ] the time limit is too long :: Then it would sleep even longer.
why: After `read` returns 0: close and remove.

Q: Where may a program with an event loop wait?
- [ ] everywhere, but only briefly :: Many short pauses add up.
- [ ] in `send`, because it is fast :: With a slow receiver, it is not.
- [x] only in `poll` :: Yes. Everywhere else, all others would wait, too.
why: One porter for all rooms.

Q: Why does each visitor of the chat have a buffer of its own?
- [ ] so that the lines get longer :: The length is not the reason.
- [ ] because of the threads :: There is only one.
- [x] because a line can arrive in several pieces, mixed with those of others :: Yes. Each half line waits for its own rest.
why: TCP knows no borders, and `read_line` must not wait here.

Q: When is `epoll` worth it?
- [ ] always, because it is newer :: For a few descriptors, `poll` is simpler and just as fast.
- [x] with thousands of descriptors, of which only a few are ready :: Yes. Then it does not have to examine all of them each time.
- [ ] for files on the disk :: `epoll` does not accept these.
why: The effort depends on the ready ones, and not on all.
```

::: summary
- `poll` sleeps until one of many descriptors is ready, or until the time is over.
- An event loop: `poll`, deal with all ready ones quickly, back to `poll`. Never wait anywhere else.
- For each visitor, one keeps what has arrived so far. One `read` per event.
- If `read` returns 0: close and remove, otherwise the loop spins.
- When sending, never wait for slow receivers: `MSG_DONTWAIT` or `POLLOUT`.
- `select` is old and limited to numbers below 1024. `epoll` is for thousands.

| Task | Code |
|---|---|
| wait for reading | `struct pollfd p = {.fd = fd, .events = POLLIN};` |
| wait at most 3 s | `poll(&p, 1, 3000)` returns 0 |
| new visitor | `POLLIN` for the door, then `accept` |
| skip a descriptor | `p.fd = -1;` |
| appointments | time limit = next appointment - now, `next += 100` |
| thousands of descriptors | `epoll_create1`, `epoll_ctl`, `epoll_wait` |
:::

In the program with the ticks, a clock appeared that "never jumps". What does that mean, and which clocks are there? And among the things for which one can wait, one is still missing that is on nearly every desk of a firmware developer: the serial interface. Both follow in [Clocks and serial ports](15-12-clocks-and-serial-ports.md).
