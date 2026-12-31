# Part 15 wrap-up

At the end of October 2016, it was already below zero in the Finnish town of Lappeenranta. In two apartment buildings, the heating failed, and there was no hot water.

Nothing was broken. Boilers, pumps and pipes were all right. But the heating was controlled by a small computer that was connected to the internet, so that the maintenance company could look after it from a distance. Then somebody flooded this connection with senseless packets, so that no other message got through.

The control computer noticed: no connection. Its programmers had thought of this case. If the network fails, start anew, that often helps. So it started anew. After that, there was still no connection. So it started anew. And again, and again. During each start, the heating was off. The residents were sitting in the cold, although nobody had attacked the heating itself.

The company finally put a firewall in front of the connection, a filter that throws away unwanted packets. After that, the heating ran again.

Your thermostat gets a network connection in this chapter, too. So you know the most important rule from the beginning: **the room must stay warm, whatever happens on the network**. The visitors are guests. They may ask and wish for things. But the control does not wait for them, and does not depend on them.

::: goals
- Turn the thermostat into a service on the network
- Combine door, visitors, clock and signals in one single event loop
- Test a finished program from outside, like a stranger
- Run several programs at the same time, and set them a time limit
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| copy a file with `open`, `read` and `write`? | [System calls and file descriptors](15-01-system-calls-and-file-descriptors.md) |
| say what `read_all` does after `EINTR`? | [When reads come up short](15-02-when-reads-come-up-short.md) |
| explain why one can delete a file that one may not read? | [Files and folders on Linux](15-03-files-and-folders-on-linux.md) |
| start another program, and find out how it ended? | [Processes](15-04-processes.md) |
| say why a forgotten `close` makes a reader wait for ever? | [Pipes](15-05-pipes.md) |
| wait for a signal without a gap? | [Handling signals properly](15-06-handling-signals-properly.md) |
| report an error of `pthread_create`? | [pthreads](15-07-pthreads.md) |
| share a number between two processes? | [Mapping and sharing memory](15-08-mapping-and-sharing-memory.md) |
| name the four steps of a TCP server? | [TCP sockets](15-09-tcp-sockets.md) |
| ask again over UDP, without flooding anybody? | [UDP sockets](15-10-udp-sockets.md) |
| build a loop that waits in only one place? | [Waiting for many things](15-11-waiting-for-many-things.md) |
| do something exactly every 10 ms? | [Clocks and serial ports](15-12-clocks-and-serial-ports.md) |
| load a function while the program is running? | [ioctl and plugins](15-13-ioctl-and-plugins.md) |
| say why a driver never uses an address directly? | [Inside the kernel](15-14-inside-the-kernel.md) |

## How do two programs talk to each other? [Core]

In this part, you have met many ways. This table helps with choosing:

| Way | Good for | Not good for |
|---|---|---|
| exit status | "has it worked?" | more than one small number |
| signal | "something has happened", "please end" | contents, counting |
| pipe | a stream between parent and child, or two children | strangers, conversations |
| file | data that should survive | quick exchange |
| shared memory | large amounts, very fast | small tasks, because one needs locks |
| TCP | conversations, also between computers, complete | when only the newest value counts |
| UDP | short questions, the newest value, everybody at once | when nothing may be missing |

And if you are not sure: take TCP or a pipe, with lines of text. You can read along, test by hand, and every language can do it.

## Project: thermostat, version 10 [Core]

With `./thermostat`, everything stays as it was. With the new option `-p`, it becomes a service:

```console setup="gcc -std=gnu17 ex1.c commands.c recorder.c server.c net.c log.c report.c journal.c moment.c storage.c device.c history.c ring.c -o thermostat -lm; gcc -std=gnu17 talk.c net.c -o talk"
$ ./thermostat -p 47120 -s 10 -t "2027-01-15 06:00" & sleep 0.5
THERMOSTAT 10
It is Friday, 15 January 2027, 06:00.
No settings yet.
Waiting on port 47120.
$ (sleep 1; echo status; sleep 0.2) | ./talk 127.0.0.1 47120 | cut -d, -f2,4
 target 20.0, mode auto
$ (echo "target 21.5"; echo "mode warm"; echo help; sleep 0.2) | ./talk 127.0.0.1 47120
ok
not possible
status, target N, mode auto|frost|off, recent, bye
$ kill -TERM %1; wait
Goodbye.
$ cat thermostat.conf
# settings of the thermostat
version = 1
target = 21.5
mode = auto
```

(`talk` is the client from [Waiting for many things](15-11-waiting-for-many-things.md). `cut` leaves out the temperature and the heating here, because they are different each time.)

The pauses with `sleep` are only there so that the visitor stays long enough to hear the answers. `-s 10` means: a simulated minute takes 10 milliseconds. Normally, it is 60,000, so a real minute.

### One loop, four sources

```flow alt="poll waits for four kinds of events: the clock leads to thermostat_tick, a visitor to a command, the door to a new visitor, a signal to ending. After each, back to poll."
`poll`: wait for something -> Is it the clock? -yes-> One tick, then deal with the events -> `poll`: wait for something
Is it the clock? -no-> Is it a visitor? -yes-> read once. Whole line? Execute it -> `poll`: wait for something
Is it a visitor? -no-> Is it the door? -yes-> `accept` -> `poll`: wait for something
Is it the door? -no-> It is a signal: save, and end [good]
```

(In the program, all sources that are ready are dealt with in each round, one after the other.)

Everything in this picture is a file descriptor: the door and the visitors anyway, the clock with `timerfd`, and the signals with `signalfd`. So there is one single place at which the program waits. There are no threads, no locks and no handlers. And because the clock has its own descriptor, it ticks independently of whether somebody visits or not.

::: project 1 A door to the network
Write version 10 in the folder `my-work/15-99/thermostat/`. Begin with your version 9, or with the solution from [Part 14](14-99-wrap-up.md) (its files are in `code/14-99-wrap-up/`).

1. **Options.** `-p PORT` (1 to 65535) switches on the network. `-s MILLISECONDS` (1 to 60000, normally 60000) says how long a simulated minute takes. Wrong values lead to the usage message and 2, as before. The new message:

   ```
   Usage: thermostat [-f FILE] [-j FILE] [-l FILE] [-t "YYYY-MM-DD HH:MM"]
                     [-p PORT] [-s MILLISECONDS]
          thermostat --version
   ```

   With `-p`, `main` prints `Waiting on port 47120.` after loading the settings, and then calls the server. If the port cannot be used, there is a message such as `thermostat: port 22: Permission denied` on stderr, and it returns 1.
2. **`handle_events`** from `commands.c` is now needed by two modules. Make it public as `commands_handle_events`. `struct session` gets a member `quiet`. `main` sets it if `-p` is given. Then this function prints nothing on the screen, but journal, log and recorder continue.
3. **The module `server`** in `app`: `bool server_run(struct session *s, uint16_t port, int minute_ms)`. Take `net.h` and `net.c` from [TCP sockets](15-09-tcp-sockets.md). It returns `false` with `errno` if it could not begin, and otherwise only at the end. The event loop watches the door, up to 20 visitors, the clock, and the signals.
4. **The protocol.** Lines of at most 80 characters without the `\n`. Whoever sends a longer one is thrown out. The answers:

   | Line | Answer |
   |---|---|
   | `status` | `room 19.7, target 20.0, heating off, mode auto` |
   | `target 21.5` | `ok`, or `not possible` |
   | `mode frost` | `ok`, or `not possible` (only the complete words `auto`, `frost`, `off`) |
   | `recent` | one line for each note, `minute 14: heating off at 20.6` (counted from the start), then always `end` |
   | `bye` | `bye`, and the server hangs up |
   | anything else | `status, target N, mode auto\|frost\|off, recent, bye` |

   Changes are saved at once, as before. If this fails, the answer is `ok, but not saved`.
5. **Signals.** `SIGTERM` and `SIGINT` end the service: it saves the settings, prints `Goodbye.`, and returns 0. `SIGHUP` reads the settings file again. If it is damaged, the start values are used, as when starting.
6. **Nobody may stop the room.** A silent visitor, half a line, somebody who does not read the answers, or a hundred visitors at once: the clock goes on ticking. Whoever cannot be served without waiting is thrown out. If all 20 places are taken and somebody new comes, the one who has been silent for the longest time must go. Otherwise, 20 silent visitors could lock out everybody else.
7. **A test from outside.** `test-server.c` in the folder `tests` is a program of its own. It gets the path of the finished thermostat as its argument, and starts it with `fork` and `execl`. It tries to connect until this works, because the server needs a moment to start. Then it talks to it, sends `SIGTERM`, and checks the exit status. In CMake: `add_test(NAME server COMMAND test_server $<TARGET_FILE:thermostat>)`.
8. The version is 10.0.0, and the title `THERMOSTAT 10`. The new functions belong to Linux, so set `CMAKE_C_EXTENSIONS` to `ON` in CMake.

For the check script, copy everything into one folder, as in Part 14. In the Linux terminal, in `my-work/15-99/`:

```
mkdir -p ex1 && cp thermostat/{support,control,data}/{src,include}/* thermostat/app/*.[ch] ex1/
```

Then `python3 ../../tools/try.py 15-99 1`. (Your `main.c` may keep its name.) It only tests the conversation in the terminal and the options. For the network, there is your test from step 7.

::: hint
Fixed places make the array simple: 0 is the door, 1 the signals, 2 the clock, and visitors begin at 3.
:::

::: hint
`read` from the `timerfd` delivers how many periods have passed. Call `thermostat_tick` as many times. So no minute is lost, even if the loop was late once.
:::

::: hint
Write a function `reply(server, i, format, ...)`, which sends with `MSG_DONTWAIT`, and returns `false` if not everything could be sent. Each command returns this result, and `false` means: hang up.
:::

::: hint
Block the signals before you create the `signalfd`. Otherwise, `SIGTERM` still ends the program at once.
:::

::: solution
The new module is the heart of this version:

```c file=server.h
#ifndef SERVER_H
#define SERVER_H

#include <stdbool.h>
#include <stdint.h>
#include "commands.h"

/* Offers the thermostat on this port of this computer, until SIGTERM or
   SIGINT comes. Every minute_ms milliseconds, a simulated minute passes.
   false with errno set if it could not begin. */
bool server_run(struct session *s, uint16_t port, int minute_ms);

#endif
```

```c file=server.c std=gnu17 part
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/signalfd.h>
#include <sys/socket.h>
#include <sys/timerfd.h>
#include <unistd.h>
#include "log.h"
#include "net.h"
#include "server.h"
#include "storage.h"

enum { DOOR, SIGNALS, CLOCK, FIRST_VISITOR };       /* places in fds */
enum { MOST_VISITORS = 20, PLACES = FIRST_VISITOR + MOST_VISITORS, LINE = 80 };

struct visitor {
    unsigned long last_heard;           /* the number of the last line */
    size_t length;
    char line[LINE + 1];
};

/* Place i of fds and place i of visitors belong together. */
struct server {
    struct session *session;
    struct pollfd fds[PLACES];
    struct visitor visitors[PLACES];
    int count;                          /* so many places are in use */
    unsigned long lines;                /* counts all lines and visitors */
    bool stop;
};

/* Sends an answer without ever waiting. false: the visitor must go. */
__attribute__((format(printf, 3, 4)))
static bool reply(const struct server *v, int i, const char *format, ...)
{
    char text[LINE * 2];
    va_list args;

    va_start(args, format);
    int size = vsnprintf(text, sizeof text, format, args);
    va_end(args);
    if (size < 0 || (size_t)size >= sizeof text) {
        return false;
    }
    return send(v->fds[i].fd, text, (size_t)size, MSG_NOSIGNAL | MSG_DONTWAIT) == size;
}

/* ---- the commands of the visitors ---- */

static bool save(const struct server *v)
{
    const struct settings *now = &v->session->thermostat->settings;

    if (!storage_save(v->session->settings_file, now)) {
        log_error("%s not saved: %s", v->session->settings_file, strerror(errno));
        return false;
    }
    log_info("settings saved: target %d, mode %s", now->target, mode_name(now->mode));
    return true;
}

static bool run_status(struct server *v, int i, const char *argument)
{
    const struct thermostat *t = v->session->thermostat;

    (void)argument;
    return reply(v, i, "room %d.%d, target %d.%d, heating %s, mode %s\n",
                 t->room / 10, t->room % 10, t->settings.target / 10,
                 t->settings.target % 10, t->heating ? "on" : "off",
                 mode_name(t->settings.mode));
}

static bool run_target(struct server *v, int i, const char *argument)
{
    struct thermostat *t = v->session->thermostat;
    char *end = NULL;
    double wish = strtod(argument, &end);

    if (end == argument || *end != '\0' || !settings_set_target(&t->settings, wish)) {
        return reply(v, i, "not possible\n");
    }
    recorder_add(&v->session->recorder, t->elapsed, "target %d.%d",
                 t->settings.target / 10, t->settings.target % 10);
    return reply(v, i, save(v) ? "ok\n" : "ok, but not saved\n");
}

static bool run_mode(struct server *v, int i, const char *argument)
{
    struct thermostat *t = v->session->thermostat;

    for (int m = 0; m < MODE_COUNT; m++) {
        if (strcmp(argument, mode_name((enum mode)m)) == 0) {
            t->settings.mode = (enum mode)m;
            recorder_add(&v->session->recorder, t->elapsed, "mode %s", argument);
            return reply(v, i, save(v) ? "ok\n" : "ok, but not saved\n");
        }
    }
    return reply(v, i, "not possible\n");
}

static bool run_recent(struct server *v, int i, const char *argument)
{
    const struct recorder *r = &v->session->recorder;

    (void)argument;
    for (int k = 0; k < recorder_count(r); k++) {
        const struct note *n = recorder_get(r, k);

        if (!reply(v, i, "minute %d: %s\n", n->minute, n->text)) {
            return false;
        }
    }
    return reply(v, i, "end\n");
}

static bool run_bye(struct server *v, int i, const char *argument)
{
    (void)argument;
    reply(v, i, "bye\n");
    return false;
}

static const struct {
    const char *name;
    bool (*run)(struct server *v, int i, const char *argument);
} commands[] = {
    {"status", run_status}, {"target", run_target}, {"mode", run_mode},
    {"recent", run_recent}, {"bye", run_bye}
};

/* false: the visitor goes. */
static bool execute(struct server *v, int i, char *line)
{
    char *argument = strchr(line, ' ');

    if (argument != NULL) {
        *argument = '\0';
        argument++;
    } else {
        argument = line + strlen(line);         /* an empty text */
    }
    for (size_t k = 0; k < sizeof commands / sizeof commands[0]; k++) {
        if (strcmp(line, commands[k].name) == 0) {
            return commands[k].run(v, i, argument);
        }
    }
    return reply(v, i, "status, target N, mode auto|frost|off, recent, bye\n");
}

/* ---- the four sources of events ---- */

static void remove_visitor(struct server *v, int i)
{
    close(v->fds[i].fd);
    v->count--;
    v->fds[i] = v->fds[v->count];
    v->visitors[i] = v->visitors[v->count];
}

/* Whoever has been silent for the longest time makes room. */
static void make_room(struct server *v)
{
    int silent = FIRST_VISITOR;

    for (int i = FIRST_VISITOR + 1; i < v->count; i++) {
        if (v->visitors[i].last_heard < v->visitors[silent].last_heard) {
            silent = i;
        }
    }
    log_warn("too many visitors");
    remove_visitor(v, silent);
}

static void open_door(struct server *v)
{
    int fd = accept(v->fds[DOOR].fd, NULL, NULL);

    if (fd == -1) {
        return;
    }
    if (v->count == PLACES) {
        make_room(v);
    }
    v->lines++;
    v->fds[v->count] = (struct pollfd){.fd = fd, .events = POLLIN};
    v->visitors[v->count] = (struct visitor){.last_heard = v->lines};
    v->count++;
}

/* One read. false: the visitor goes. */
static bool listen_to(struct server *v, int i)
{
    struct visitor *who = &v->visitors[i];
    char data[LINE];
    ssize_t got = read(v->fds[i].fd, data, sizeof data);

    if (got <= 0) {
        return got == -1 && errno == EINTR;
    }
    for (ssize_t k = 0; k < got; k++) {
        if (data[k] == '\n') {
            who->line[who->length] = '\0';
            who->length = 0;
            v->lines++;
            who->last_heard = v->lines;
            if (!execute(v, i, who->line)) {
                return false;
            }
        } else if (who->length == LINE) {
            return false;                       /* too long */
        } else {
            who->line[who->length] = data[k];
            who->length++;
        }
    }
    return true;
}

static void look_at_clock(struct server *v)
{
    uint64_t minutes = 0;

    if (read(v->fds[CLOCK].fd, &minutes, sizeof minutes) != sizeof minutes) {
        return;
    }
    for (; minutes > 0; minutes--) {            /* more than one if we were late */
        thermostat_tick(v->session->thermostat);
        commands_handle_events(v->session);
    }
}

static void deal_with_signal(struct server *v)
{
    struct signalfd_siginfo info;

    if (read(v->fds[SIGNALS].fd, &info, sizeof info) != sizeof info) {
        return;
    }
    if (info.ssi_signo == SIGHUP) {
        storage_load(v->session->settings_file, &v->session->thermostat->settings);
        log_info("settings read again");
    } else {
        v->stop = true;
    }
}

/* ---- beginning and end ---- */

static bool begin(struct server *v, uint16_t port, int minute_ms)
{
    struct timespec minute = {
        .tv_sec = minute_ms / 1000, .tv_nsec = minute_ms % 1000 * 1000000L
    };
    struct itimerspec every = {.it_value = minute, .it_interval = minute};
    sigset_t wanted;

    sigemptyset(&wanted);
    sigaddset(&wanted, SIGTERM);
    sigaddset(&wanted, SIGINT);
    sigaddset(&wanted, SIGHUP);
    if (sigprocmask(SIG_BLOCK, &wanted, NULL) == -1) {
        return false;
    }
    v->fds[DOOR].fd = tcp_listen(port, false);
    v->fds[SIGNALS].fd = signalfd(-1, &wanted, SFD_CLOEXEC);
    v->fds[CLOCK].fd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
    v->count = FIRST_VISITOR;
    for (int i = 0; i < FIRST_VISITOR; i++) {
        if (v->fds[i].fd == -1) {
            return false;
        }
        v->fds[i].events = POLLIN;
    }
    return timerfd_settime(v->fds[CLOCK].fd, 0, &every, NULL) == 0;
}

bool server_run(struct session *s, uint16_t port, int minute_ms)
{
    static struct server v;

    v = (struct server){.session = s};
    if (!begin(&v, port, minute_ms)) {
        return false;
    }
    log_info("waiting for visitors on port %d", port);
    while (!v.stop) {
        if (poll(v.fds, (nfds_t)v.count, -1) == -1) {
            continue;                           /* EINTR */
        }
        for (int i = v.count - 1; i >= FIRST_VISITOR; i--) {
            if (v.fds[i].revents != 0 && !listen_to(&v, i)) {
                remove_visitor(&v, i);
            }
        }
        if (v.fds[CLOCK].revents != 0) {
            look_at_clock(&v);
        }
        if (v.fds[SIGNALS].revents != 0) {
            deal_with_signal(&v);
        }
        if (v.fds[DOOR].revents != 0) {
            open_door(&v);
        }
    }
    while (v.count > 0) {
        v.count--;
        close(v.fds[v.count].fd);
    }
    save(&v);
    return true;
}
```

Look at a few places:

- **`reply`** never waits. If the buffer of a visitor is full, `send` returns less than wanted, and the visitor is thrown out. In a chat, one could leave out a message. Here, half an answer would be worse than none.
- **`make_room`** looks for the visitor with the smallest `last_heard`. This is a number that counts up with every line of anybody, so no clock is needed.
- **`look_at_clock`** catches up if several periods have passed.
- **`save` at the end** also works if nobody has changed anything. This does no harm.
- **The door is opened with `false`**, so only for this computer. There is no password. Whoever wants to reach the thermostat from outside should not simply open it, but for example use an SSH tunnel: `ssh -L 5000:127.0.0.1:5000 home`. This would also have helped the people of Lappeenranta.

In `main`, only the choice between the two kinds of operation is new:

```c
if (o.port == 0) {
    commands_run(&session);
    result = 0;
} else {
    printf("Waiting on port %d.\n", o.port);
    fflush(stdout);
    if (server_run(&session, (uint16_t)o.port, o.minute_ms)) {
        result = 0;
    } else {
        complain("port %d: %s", o.port, strerror(errno));
    }
}
```

The test from outside knows nothing about the inside of the program. It could just as well test a server in another language:

```c file=test-server.c std=gnu17 part
#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "check.h"

/* Starts the finished program, and talks to it like a stranger. */

enum { PORT = 47190 };

static int connect_patiently(void)
{
    struct sockaddr_in to = {.sin_family = AF_INET, .sin_port = htons(PORT)};

    to.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    for (int i = 0; i < 100; i++) {             /* the server needs a moment */
        int fd = socket(AF_INET, SOCK_STREAM, 0);

        if (connect(fd, (struct sockaddr *)&to, sizeof to) == 0) {
            return fd;
        }
        close(fd);
        usleep(20000);
    }
    return -1;
}

/* Sends, and collects until the answer ends with `end`. */
static bool ask(int fd, const char *question, const char *end, char *answer, size_t size)
{
    size_t length = 0;

    if (send(fd, question, strlen(question), MSG_NOSIGNAL) == -1) {
        return false;
    }
    while (length + 1 < size) {
        ssize_t got = read(fd, answer + length, size - 1 - length);

        if (got <= 0) {
            return false;
        }
        length += (size_t)got;
        answer[length] = '\0';
        if (length >= strlen(end) && strcmp(answer + length - strlen(end), end) == 0) {
            return true;
        }
    }
    return false;
}

static void test_conversation(void)
{
    char answer[1000] = "";
    int silent = connect_patiently();           /* says nothing the whole time */
    int fd = connect_patiently();

    CHECK(silent != -1);
    CHECK(fd != -1);
    CHECK(ask(fd, "status\n", "\n", answer, sizeof answer));
    CHECK(strstr(answer, "target 20.0") != NULL);
    CHECK(ask(fd, "target 21", ".5", answer, 1) == false);      /* half a line */
    CHECK(ask(fd, ".5\n", "\n", answer, sizeof answer));
    CHECK(strcmp(answer, "ok\n") == 0);
    CHECK(ask(fd, "target 99\nmode warm\n", "possible\nnot possible\n", answer, sizeof answer));
    CHECK(ask(fd, "status\n", "\n", answer, sizeof answer));
    CHECK(strstr(answer, "target 21.5") != NULL);
    CHECK(ask(fd, "bye\n", "bye\n", answer, sizeof answer));
    CHECK_INT(0, (int)read(fd, answer, 1));     /* the server has closed */
    close(fd);
    close(silent);
}

/* Many silent visitors must not lock out the next one. */
static void test_crowd(void)
{
    enum { CROWD = 30 };
    int silent[CROWD];
    char answer[1000] = "";

    for (int i = 0; i < CROWD; i++) {
        silent[i] = connect_patiently();
    }

    int fd = connect_patiently();

    CHECK(ask(fd, "status\n", "\n", answer, sizeof answer));
    close(fd);
    for (int i = 0; i < CROWD; i++) {
        close(silent[i]);
    }
}

int main(int argc, char *argv[])
{
    int status = 0;

    if (argc != 2) {
        return 2;
    }

    pid_t server = fork();

    if (server == 0) {
        execl(argv[1], argv[1], "-p", "47190", "-f", "test-server.conf",
              "-j", "test-server.log", (char *)NULL);
        _exit(127);
    }
    test_conversation();
    test_crowd();
    kill(server, SIGTERM);
    waitpid(server, &status, 0);
    CHECK(WIFEXITED(status));
    CHECK_INT(0, WEXITSTATUS(status));
    unlink("test-server.conf");
    unlink("test-server.log");
    return check_result("server");
}
```

During the first test, a second visitor is connected and says nothing. If the server waited for this visitor anywhere, the test would hang. In the second test, there are thirty of them.

All files of version 10 are in `code/15-99-wrap-up/`. As before, `ex1.c` is `main.c`.

```c file=ex1.c hidden std=gnu17 with="commands.c recorder.c server.c net.c log.c report.c journal.c moment.c storage.c device.c history.c ring.c" flags="-lm" args="-t '2027-01-15 06:00'" input="wait\n40\ntarget\n21.5\nrecent\nquit\n"
#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commands.h"
#include "device.h"
#include "log.h"
#include "moment.h"
#include "server.h"
#include "storage.h"

/* The build system knows the version. Without one, nobody does. */
#ifndef THERMOSTAT_VERSION
#define THERMOSTAT_VERSION "unknown"
#endif

enum { FAILED = 1, WRONG_USE = 2, MINUTE_MS = 60000 };

struct options {
    const char *settings;
    const char *journal;
    const char *log;                            /* NULL: no log */
    time_t start;
    int port;                                   /* 0: no network */
    int minute_ms;                              /* real time for a minute */
};

/* A message on stderr, with the name of the program in front. */
__attribute__((format(printf, 1, 2)))
static void complain(const char *format, ...)
{
    va_list args;

    fprintf(stderr, "thermostat: ");
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fprintf(stderr, "\n");
}

/* A whole number from 1 to largest. */
static bool parse_number(const char *text, int largest, int *number)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    if (end == text || *end != '\0' || n < 1 || n > largest) {
        return false;
    }
    *number = (int)n;
    return true;
}

/* Changes only what the user has named. false for wrong options. */
static bool read_options(int argc, char *argv[], struct options *o)
{
    for (int i = 1; i < argc; i += 2) {
        if (i + 1 == argc) {
            return false;                       /* the value is missing */
        }
        if (strcmp(argv[i], "-f") == 0) {
            o->settings = argv[i + 1];
        } else if (strcmp(argv[i], "-j") == 0) {
            o->journal = argv[i + 1];
        } else if (strcmp(argv[i], "-l") == 0) {
            o->log = argv[i + 1];
        } else if (strcmp(argv[i], "-p") == 0) {
            if (!parse_number(argv[i + 1], 65535, &o->port)) {
                return false;
            }
        } else if (strcmp(argv[i], "-s") == 0) {
            if (!parse_number(argv[i + 1], MINUTE_MS, &o->minute_ms)) {
                return false;
            }
        } else if (strcmp(argv[i], "-t") != 0 || !moment_parse(argv[i + 1], &o->start)) {
            return false;
        }
    }
    return true;
}

/* false if the program should not go on with this file. */
static bool load(const char *name, struct settings *s)
{
    const char *reason = "";

    switch (storage_load(name, s)) {
    case STORAGE_OK:
        log_info("%s: target %d, mode %s", name, s->target, mode_name(s->mode));
        printf("Settings from %s.\n", name);
        return true;
    case STORAGE_MISSING:
        log_info("%s does not exist yet", name);
        printf("No settings yet.\n");
        return true;
    case STORAGE_DAMAGED:
        log_warn("%s is damaged: now target %d, mode %s", name, s->target,
                 mode_name(s->mode));
        complain("%s is damaged, some start values are used", name);
        return true;
    case STORAGE_NEWER:
        log_error("%s belongs to a newer version", name);
        complain("%s belongs to a newer version", name);
        return false;
    case STORAGE_FAILED:
        reason = strerror(errno);
        log_error("%s: %s", name, reason);
        complain("%s: %s", name, reason);
        return false;
    }
    return false;
}

int main(int argc, char *argv[])
{
    struct thermostat t = {
        .settings = {.target = START_TARGET, .mode = MODE_AUTO},
        .room = START_ROOM
    };
    const char *from_environment = getenv("THERMOSTAT_FILE");
    struct options o = {
        .settings = "thermostat.conf", .journal = "thermostat.log", .start = time(NULL),
        .minute_ms = MINUTE_MS
    };

    if (from_environment != NULL && from_environment[0] != '\0') {
        o.settings = from_environment;
    }
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        printf("thermostat %s, a reading every %d min\n", THERMOSTAT_VERSION, INTERVAL);
        return 0;
    }
    if (!read_options(argc, argv, &o)) {
        fprintf(stderr, "Usage: thermostat [-f FILE] [-j FILE] [-l FILE] [-t \"YYYY-MM-DD HH:MM\"]\n"
                        "                  [-p PORT] [-s MILLISECONDS]\n"
                        "       thermostat --version\n");
        return WRONG_USE;
    }

    FILE *log = NULL;

    if (o.log != NULL) {
        log = fopen(o.log, "a");
        if (log == NULL) {
            complain("%s: %s", o.log, strerror(errno));
            return FAILED;
        }
        log_set_output(log);
        log_set_level(LOG_DEBUG);
    }
    log_info("version %s, a reading every %d min", THERMOSTAT_VERSION, INTERVAL);

    struct session session = {
        .thermostat = &t, .settings_file = o.settings, .journal_file = o.journal,
        .start = o.start, .quiet = o.port != 0
    };

    printf("THERMOSTAT 10\n");
    commands_print_time(&session);

    int result = FAILED;

    if (load(o.settings, &t.settings)) {
        if (o.port == 0) {
            commands_run(&session);
            result = 0;
        } else {
            printf("Waiting on port %d.\n", o.port);
            fflush(stdout);
            if (server_run(&session, (uint16_t)o.port, o.minute_ms)) {
                result = 0;
            } else {
                complain("port %d: %s", o.port, strerror(errno));
            }
        }
        if (result == 0) {
            printf("Goodbye.\n");
        }
    }
    log_info("end after %d simulated minutes", t.elapsed);
    log_set_output(NULL);
    if (log != NULL) {
        fclose(log);
    }
    return result;
}
```

```c file=commands.h hidden
#ifndef COMMANDS_H
#define COMMANDS_H

#include <stdbool.h>
#include <time.h>
#include "device.h"
#include "recorder.h"

/* What every command gets. The last four members begin with 0. */
struct session {
    struct thermostat *thermostat;
    const char *settings_file;
    const char *journal_file;
    time_t start;                       /* when the simulated clock began */
    int minutes_written;                /* minutes of heating in the journal */
    bool journal_failed;                /* the user already knows */
    struct recorder recorder;
    bool quiet;                         /* nothing on the screen */
};

void commands_print_time(const struct session *s);

/* Deals with everything that the control has reported: screen, journal, log,
   recorder. */
void commands_handle_events(struct session *s);

/* Reads commands from stdin until "quit" or the end of the input. */
void commands_run(struct session *s);

#endif
```

```c file=commands.c part hidden
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "commands.h"
#include "journal.h"
#include "log.h"
#include "moment.h"
#include "report.h"
#include "storage.h"

enum { WORD = 10, MAX_MINUTES = 600, TEXT = 60, SHOWN = 12 };

struct command {
    const char *name;
    const char *help;
    bool (*run)(struct session *s);             /* false: end the program */
};

/* Is start the beginning of text? An empty start does not count. */
static bool shortens(const char *start, const char *text)
{
    if (*start == '\0') {
        return false;
    }
    while (*start != '\0') {
        if (*start != *text) {
            return false;
        }
        start++;
        text++;
    }
    return true;
}

static void print_tenths(const char *label, int tenths)
{
    printf("%s%d.%d", label, tenths / 10, tenths % 10);
}

static void print_status(const struct thermostat *t)
{
    print_tenths("Room ", t->room);
    print_tenths(", target ", t->settings.target);
    printf(", heating %s, %d min in total, mode %s\n",
           t->heating ? "on" : "off", t->minutes_on, mode_name(t->settings.mode));
}

/* What the simulated clock shows after so many minutes. */
static time_t after(const struct session *s, int minutes)
{
    return s->start + (time_t)minutes * 60;
}

static void print_clock(time_t when)
{
    char text[TEXT] = "";

    moment_format(text, sizeof text, "%H:%M", when);
    printf("%s ", text);
}

void commands_print_time(const struct session *s)
{
    char text[TEXT] = "";

    moment_format(text, sizeof text, "%A, %d %B %Y, %H:%M",
                  after(s, s->thermostat->elapsed));
    printf("It is %s.\n", text);
}

/* Shows the last SHOWN readings. The summary is about all that are kept. */
static void print_history(const struct session *s)
{
    const struct history *h = &s->thermostat->history;
    int count = history_count(h);

    for (int i = count > SHOWN ? count - SHOWN : 0; i < count; i++) {
        int number = (int)history_total(h) - count + i;     /* counted from the start */
        int value = history_get(h, i);

        print_clock(after(s, (number + 1) * INTERVAL));
        print_tenths("", value);
        printf(" ");
        for (int k = 0; k < value / 10; k++) {
            printf("#");
        }
        printf("\n");
    }

    struct summary sum = history_summary(h);

    printf("%d readings: ", count);
    print_tenths("lowest ", sum.lowest);
    print_tenths(", highest ", sum.highest);
    print_tenths(", average ", sum.average);
    printf("\n");
}

static void save(const struct session *s)
{
    const struct settings *now = &s->thermostat->settings;

    if (storage_save(s->settings_file, now)) {
        log_info("settings saved: target %d, mode %s", now->target, mode_name(now->mode));
        printf("Saved.\n");
    } else {
        const char *reason = strerror(errno);

        log_error("%s not saved: %s", s->settings_file, reason);
        printf("Not saved: %s\n", reason);
    }
}

/* Writes the newest reading into the journal. Complains only once. */
static void write_reading(struct session *s)
{
    const struct thermostat *t = s->thermostat;
    struct reading r = {
        .when = after(s, t->elapsed), .room = t->room,
        .minutes_on = t->minutes_on - s->minutes_written
    };

    s->minutes_written = t->minutes_on;
    if (!journal_append(s->journal_file, &r) && !s->journal_failed) {
        const char *reason = strerror(errno);

        log_error("%s not written: %s", s->journal_file, reason);
        if (!s->quiet) {
            printf("Journal not written: %s\n", reason);
        }
        s->journal_failed = true;
    }
}

/* ---- the commands ---- */

static bool run_help(struct session *s);

static bool run_status(struct session *s)
{
    print_status(s->thermostat);
    return true;
}

static bool run_target(struct session *s)
{
    double wish = 0.0;

    printf("Target (5-30): ");
    if (scanf("%lf", &wish) == 1 && settings_set_target(&s->thermostat->settings, wish)) {
        int target = s->thermostat->settings.target;

        recorder_add(&s->recorder, s->thermostat->elapsed, "target %d.%d",
                     target / 10, target % 10);
        save(s);
    } else {
        printf("Not possible.\n");
    }
    return true;
}

static bool run_mode(struct session *s)
{
    char word[WORD] = "";

    printf("Mode (auto, frost, off): ");
    if (scanf("%9s", word) == 1) {
        for (int i = 0; i < MODE_COUNT; i++) {
            if (shortens(word, mode_name((enum mode)i))) {
                s->thermostat->settings.mode = (enum mode)i;
                recorder_add(&s->recorder, s->thermostat->elapsed, "mode %s",
                             mode_name((enum mode)i));
                save(s);
                return true;
            }
        }
    }
    printf("Not possible.\n");
    return true;
}

void commands_handle_events(struct session *s)
{
    struct thermostat *t = s->thermostat;
    struct event e;

    while (thermostat_next_event(t, &e)) {
        const char *state = e.kind == EVENT_HEATING_ON ? "on" : "off";

        if (e.kind == EVENT_READING) {
            log_debug("minute %d: reading %d, %d min of heating in total",
                      e.minute, e.room, t->minutes_on);
            write_reading(s);
            continue;
        }
        log_info("minute %d: heating %s, room %d, target %d, mode %s", e.minute, state,
                 e.room, t->settings.target, mode_name(t->settings.mode));
        recorder_add(&s->recorder, e.minute, "heating %s at %d.%d", state,
                     e.room / 10, e.room % 10);
        if (s->quiet) {
            continue;
        }
        print_clock(after(s, e.minute));
        printf("heating %s", state);
        print_tenths(" at ", e.room);
        printf("\n");
    }
}

static bool run_wait(struct session *s)
{
    struct thermostat *t = s->thermostat;
    int minutes = 0;

    printf("Minutes (1-%d): ", MAX_MINUTES);
    if (scanf("%d", &minutes) != 1 || minutes < 1 || minutes > MAX_MINUTES) {
        printf("Not possible.\n");
        return true;
    }
    for (int minute = 1; minute <= minutes; minute++) {
        thermostat_tick(t);
        commands_handle_events(s);
    }
    print_status(t);
    return true;
}

static bool run_history(struct session *s)
{
    if (history_count(&s->thermostat->history) == 0) {
        printf("No readings yet.\n");
    } else {
        print_history(s);
    }
    return true;
}

static bool run_recent(struct session *s)
{
    const struct recorder *r = &s->recorder;

    if (recorder_count(r) == 0) {
        printf("Nothing has happened yet.\n");
    }
    if (r->ring.lost > 0) {
        printf("(%u older notes are gone)\n", r->ring.lost);
    }
    for (int i = 0; i < recorder_count(r); i++) {
        const struct note *n = recorder_get(r, i);

        print_clock(after(s, n->minute));
        printf("%s\n", n->text);
    }
    return true;
}

static bool run_time(struct session *s)
{
    commands_print_time(s);
    return true;
}

static bool run_report(struct session *s)
{
    struct journal j = {0};
    struct report r = {0};

    if (!journal_load(s->journal_file, &j)) {
        printf("No report: %s\n", strerror(errno));
    } else {
        if (j.skipped > 0) {
            printf("(%d lines skipped)\n", j.skipped);
        }
        if (j.count == 0) {
            printf("No readings yet.\n");
        } else if (report_make(j.list, j.count, &r)) {
            report_print(&r);
        } else {
            printf("Not enough memory.\n");
        }
    }
    journal_free(&j);
    return true;
}

static bool run_quit(struct session *s)
{
    (void)s;
    return false;
}

static const struct command commands[] = {
    {"status", "show the room and the heating", run_status},
    {"target", "choose the temperature", run_target},
    {"mode", "auto, frost or off", run_mode},
    {"wait", "let some minutes pass", run_wait},
    {"history", "show the last readings", run_history},
    {"report", "statistics from the journal", run_report},
    {"recent", "what has happened lately?", run_recent},
    {"time", "what time is it?", run_time},
    {"help", "show this list", run_help},
    {"quit", "end the program", run_quit}
};

enum { COMMANDS = sizeof commands / sizeof commands[0] };

static bool run_help(struct session *s)
{
    (void)s;
    for (int i = 0; i < COMMANDS; i++) {
        printf("%-8s %s\n", commands[i].name, commands[i].help);
    }
    return true;
}

/* NULL if there is no such command. */
static const struct command *find_command(const char *word)
{
    for (int i = 0; i < COMMANDS; i++) {
        if (shortens(word, commands[i].name)) {
            return &commands[i];
        }
    }
    return NULL;
}

/* ---- the menu ---- */

static void skip_line(void)
{
    int c = getchar();

    while (c != '\n' && c != EOF) {
        c = getchar();
    }
}

void commands_run(struct session *s)
{
    char word[WORD] = "";
    bool running = true;

    printf("Type help for a list of commands.\n");
    while (running) {
        printf("> ");
        if (scanf("%9s", word) != 1) {
            break;
        }

        const struct command *command = find_command(word);

        if (command != NULL) {
            running = command->run(s);
        } else {
            log_warn("unknown command '%s'", word);
            printf("Unknown command.\n");
        }
        skip_line();
    }
}
```

```c file=recorder.h hidden
#ifndef RECORDER_H
#define RECORDER_H

#include "ring.h"

enum { NOTES = 16, NOTE = 40 };

_Static_assert(RING_SIZE_OK(NOTES), "NOTES must be a power of two");

struct note {
    int minute;
    char text[NOTE];
};

/* A flight recorder: the last NOTES things that have happened. Start with {0}. */
struct recorder {
    struct note notes[NOTES];
    struct ring ring;
};

/* Like printf. A text that is too long is cut off. */
__attribute__((format(printf, 3, 4)))
void recorder_add(struct recorder *r, int minute, const char *format, ...);

int recorder_count(const struct recorder *r);

/* i = 0 is the oldest note that is still there. */
const struct note *recorder_get(const struct recorder *r, int i);

#endif
```

```c file=recorder.c part hidden
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include "recorder.h"

void recorder_add(struct recorder *r, int minute, const char *format, ...)
{
    struct note *n = &r->notes[ring_put_over(&r->ring, NOTES)];
    va_list args;

    n->minute = minute;
    va_start(args, format);
    vsnprintf(n->text, sizeof n->text, format, args);
    va_end(args);
}

int recorder_count(const struct recorder *r)
{
    return (int)ring_count(&r->ring);
}

const struct note *recorder_get(const struct recorder *r, int i)
{
    assert(i >= 0);
    return &r->notes[ring_place(&r->ring, NOTES, (unsigned int)i)];
}
```

```c file=ring.h hidden
#ifndef RING_H
#define RING_H

#include <stdbool.h>

/* The arithmetic of a ring buffer. The array belongs to the caller, and its
   size must be a power of two. Begin with {0}. */
struct ring {
    unsigned int in;            /* how many were ever put in */
    unsigned int out;           /* how many were ever taken out or given up */
    unsigned int lost;          /* how many were refused or given up */
};

/* For a _Static_assert at each array. */
#define RING_SIZE_OK(size) ((size) > 0 && ((size) & ((size) - 1)) == 0)

unsigned int ring_count(const struct ring *r);

/* The place for a new entry. If the ring is full, false, and it counts as lost. */
bool ring_put(struct ring *r, unsigned int size, unsigned int *place);

/* The same, but it always succeeds: if the ring is full, the oldest is given up. */
unsigned int ring_put_over(struct ring *r, unsigned int size);

/* The place of the oldest entry, which is taken out. false if there is none. */
bool ring_take(struct ring *r, unsigned int size, unsigned int *place);

/* The place of an entry. 0 is the oldest. It must be below ring_count. */
unsigned int ring_place(const struct ring *r, unsigned int size, unsigned int number);

#endif
```

```c file=ring.c part hidden
#include <assert.h>
#include "ring.h"

unsigned int ring_count(const struct ring *r)
{
    return r->in - r->out;
}

bool ring_put(struct ring *r, unsigned int size, unsigned int *place)
{
    if (ring_count(r) == size) {
        r->lost++;
        return false;
    }
    *place = r->in % size;
    r->in++;
    return true;
}

unsigned int ring_put_over(struct ring *r, unsigned int size)
{
    if (ring_count(r) == size) {
        r->out++;
        r->lost++;
    }

    unsigned int place = r->in % size;

    r->in++;
    return place;
}

bool ring_take(struct ring *r, unsigned int size, unsigned int *place)
{
    if (ring_count(r) == 0) {
        return false;
    }
    *place = r->out % size;
    r->out++;
    return true;
}

unsigned int ring_place(const struct ring *r, unsigned int size, unsigned int number)
{
    assert(number < ring_count(r));
    return (r->out + number) % size;
}
```

```c file=history.h hidden
#ifndef HISTORY_H
#define HISTORY_H

#include "ring.h"

enum { HISTORY = 128 };         /* so many readings are kept */

_Static_assert(RING_SIZE_OK(HISTORY), "HISTORY must be a power of two");

/* The last HISTORY readings. Start with {0}. */
struct history {
    int readings[HISTORY];
    struct ring ring;
};

struct summary {
    int lowest;
    int highest;
    int average;
};

void history_add(struct history *h, int value);
int history_count(const struct history *h);

/* All since the start, also those that were given up. */
unsigned int history_total(const struct history *h);

/* i = 0 is the oldest reading that is still there. */
int history_get(const struct history *h, int i);

/* There must be at least one reading. */
struct summary history_summary(const struct history *h);

#endif
```

```c file=history.c part hidden
#include <assert.h>
#include "history.h"

void history_add(struct history *h, int value)
{
    h->readings[ring_put_over(&h->ring, HISTORY)] = value;
}

int history_count(const struct history *h)
{
    return (int)ring_count(&h->ring);
}

unsigned int history_total(const struct history *h)
{
    return h->ring.in;
}

int history_get(const struct history *h, int i)
{
    assert(i >= 0);
    return h->readings[ring_place(&h->ring, HISTORY, (unsigned int)i)];
}

struct summary history_summary(const struct history *h)
{
    int count = history_count(h);
    int total = 0;
    struct summary s = {0};

    assert(count > 0);
    s.lowest = s.highest = history_get(h, 0);
    for (int i = 0; i < count; i++) {
        int value = history_get(h, i);

        s.lowest = value < s.lowest ? value : s.lowest;
        s.highest = value > s.highest ? value : s.highest;
        total += value;
    }
    s.average = (total + count / 2) / count;
    return s;
}
```

```c file=device.h hidden
#ifndef DEVICE_H
#define DEVICE_H

#include <stdbool.h>
#include "history.h"
#include "ring.h"

/* Minutes between two readings. The build can choose another value. */
#ifndef THERMOSTAT_INTERVAL
#define THERMOSTAT_INTERVAL 10
#endif

_Static_assert(THERMOSTAT_INTERVAL >= 1 && THERMOSTAT_INTERVAL <= 60,
               "THERMOSTAT_INTERVAL must be from 1 to 60");

/* All temperatures are in tenths of a degree. */
enum {
    START_ROOM = 180,
    START_TARGET = 200,
    TARGET_MIN = 50,
    TARGET_MAX = 300,
    FROST_TARGET = 80,
    HYSTERESIS = 5,             /* this much above and below the target */
    WARMING = 2,                /* per minute, with the heating on */
    COOLING = 1,                /* per minute, with the heating off */
    COLDEST = 50,               /* the room never gets colder */
    INTERVAL = THERMOSTAT_INTERVAL
};

enum mode { MODE_AUTO, MODE_FROST, MODE_OFF, MODE_COUNT };

/* What the user has chosen. This part survives a restart. */
struct settings {
    int target;
    enum mode mode;
};

enum event_kind { EVENT_HEATING_ON, EVENT_HEATING_OFF, EVENT_READING };

struct event {
    enum event_kind kind;
    int minute;                 /* since the start */
    int room;                   /* on or off: before switching. Reading: its value */
};

enum { EVENTS = 8 };            /* so many can wait */

_Static_assert(RING_SIZE_OK(EVENTS), "EVENTS must be a power of two");

struct thermostat {
    struct settings settings;
    int room;
    int minutes_on;
    int elapsed;                /* minutes since the start */
    bool heating;
    struct history history;
    struct event events[EVENTS];
    struct ring events_ring;
};

/* Lets one minute pass. What happens is put into t->events. If nobody takes
   the events out in time, new ones are lost, and events_ring.lost counts them. */
void thermostat_tick(struct thermostat *t);

/* Takes out the oldest event. false if there is none. */
bool thermostat_next_event(struct thermostat *t, struct event *e);

/* false if the wish is not from 5 to 30 degrees. Then, *s stays as it is. */
bool settings_set_target(struct settings *s, double degrees);

/* "auto", "frost" or "off". */
const char *mode_name(enum mode mode);

#endif
```

```c file=device.c part hidden
#include <assert.h>
#include "device.h"

/* Should the heating be on now? Between the limits, nothing changes. */
static bool decide(int room, int target, bool heating)
{
    if (room < target - HYSTERESIS) {
        return true;
    }
    if (room > target + HYSTERESIS) {
        return false;
    }
    return heating;
}

/* The temperature of the room one minute later. */
static int next_room(int room, bool heating)
{
    int next = heating ? room + WARMING : room - COOLING;

    return next < COLDEST ? COLDEST : next;
}

static bool wants_heat(const struct thermostat *t)
{
    switch (t->settings.mode) {
    case MODE_AUTO:
        return decide(t->room, t->settings.target, t->heating);
    case MODE_FROST:
        return decide(t->room, FROST_TARGET, t->heating);
    case MODE_OFF:
    case MODE_COUNT:
        return false;
    }
    return false;
}

static void report_event(struct thermostat *t, enum event_kind kind)
{
    unsigned int place = 0;

    if (ring_put(&t->events_ring, EVENTS, &place)) {
        t->events[place] = (struct event){
            .kind = kind, .minute = t->elapsed, .room = t->room
        };
    }
}

void thermostat_tick(struct thermostat *t)
{
    bool wanted = wants_heat(t);

    t->elapsed++;
    if (wanted != t->heating) {
        t->heating = wanted;
        report_event(t, wanted ? EVENT_HEATING_ON : EVENT_HEATING_OFF);
    }
    if (t->heating) {
        t->minutes_on++;
    }
    t->room = next_room(t->room, t->heating);
    if (t->elapsed % INTERVAL == 0) {
        history_add(&t->history, t->room);
        report_event(t, EVENT_READING);
    }
}

bool thermostat_next_event(struct thermostat *t, struct event *e)
{
    unsigned int place = 0;

    if (!ring_take(&t->events_ring, EVENTS, &place)) {
        return false;
    }
    *e = t->events[place];
    return true;
}

bool settings_set_target(struct settings *s, double degrees)
{
    if (!(degrees >= TARGET_MIN / 10.0 && degrees <= TARGET_MAX / 10.0)) {
        return false;                           /* also for NaN */
    }
    s->target = (int)(degrees * 10.0 + 0.5);
    return true;
}

const char *mode_name(enum mode mode)
{
    static const char *const names[MODE_COUNT] = {
        [MODE_AUTO] = "auto",
        [MODE_FROST] = "frost",
        [MODE_OFF] = "off"
    };

    assert(mode < MODE_COUNT);
    return names[mode];
}
```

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

```c file=net.c part hidden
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

```c file=log.h hidden
#ifndef LOG_H
#define LOG_H

#include <stdio.h>

enum log_level { LOG_ERROR, LOG_WARN, LOG_INFO, LOG_DEBUG, LOG_LEVELS };

/* Messages with a larger number than this are not even built into the
   program. This is independent of the level while running. */
#ifndef LOG_BUILD_LEVEL
#define LOG_BUILD_LEVEL LOG_DEBUG
#endif

/* At the start, nobody listens: without an output, nothing is written.
   The level at the start is LOG_INFO. */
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

```c file=log.c part hidden
#include "log.h"

#include <assert.h>
#include <stdarg.h>
#include <string.h>

static enum log_level current = LOG_INFO;
static FILE *output = NULL;             /* NULL: nobody listens */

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

    if (output == NULL || level > current) {
        return;
    }

    const char *slash = strrchr(file, '/');
    va_list args;

    fprintf(output, "%s %s:%d: ", names[level], slash == NULL ? file : slash + 1, line);
    va_start(args, format);
    vfprintf(output, format, args);
    va_end(args);
    fputc('\n', output);
    fflush(output);
}
```

```c file=report.h hidden
#ifndef REPORT_H
#define REPORT_H

#include <stdbool.h>
#include <stddef.h>
#include "journal.h"

/* All temperatures are in degrees here. */
struct report {
    size_t count;
    time_t first;
    time_t last;
    double average;
    double median;
    double spread;              /* standard deviation */
    struct reading lowest;
    struct reading highest;
    double heating;             /* share of the time, 0 to 1 */
    int busiest_hour;           /* 0 to 23. Only if heating is more than 0 */
    int busiest_minutes;
};

/* false if there are no readings, or not enough memory. */
bool report_make(const struct reading *list, size_t count, struct report *r);

void report_print(const struct report *r);

#endif
```

```c file=report.c part hidden
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "device.h"
#include "moment.h"
#include "report.h"

enum { HOURS = 24, TEXT = 40 };

static int compare_doubles(const void *a, const void *b)
{
    const double *x = a;
    const double *y = b;

    return (*x > *y) - (*x < *y);
}

/* Sorts the values. */
static double median_of(double *values, size_t count)
{
    size_t middle = count / 2;

    qsort(values, count, sizeof values[0], compare_doubles);
    if (count % 2 == 1) {
        return values[middle];
    }
    return (values[middle - 1] + values[middle]) / 2.0;
}

static double average_of(const double *values, size_t count)
{
    double total = 0.0;

    for (size_t i = 0; i < count; i++) {
        total += values[i];
    }
    return total / (double)count;
}

static double spread_of(const double *values, size_t count, double average)
{
    double total = 0.0;

    for (size_t i = 0; i < count; i++) {
        double difference = values[i] - average;

        total += difference * difference;
    }
    return sqrt(total / (double)count);
}

static void find_extremes(const struct reading *list, size_t count, struct report *r)
{
    r->first = r->last = list[0].when;
    r->lowest = r->highest = list[0];
    for (size_t i = 1; i < count; i++) {
        const struct reading *x = &list[i];

        r->first = x->when < r->first ? x->when : r->first;
        r->last = x->when > r->last ? x->when : r->last;
        r->lowest = x->room < r->lowest.room ? *x : r->lowest;
        r->highest = x->room > r->highest.room ? *x : r->highest;
    }
}

static void find_heating(const struct reading *list, size_t count, struct report *r)
{
    int minutes[HOURS] = {0};
    double total = 0.0;

    for (size_t i = 0; i < count; i++) {
        /* a reading at 07:00 is about the minutes before it */
        minutes[moment_hour(list[i].when - 60)] += list[i].minutes_on;
        total += list[i].minutes_on;
    }
    r->heating = total / ((double)count * INTERVAL);
    r->busiest_hour = 0;
    for (int hour = 1; hour < HOURS; hour++) {
        if (minutes[hour] > minutes[r->busiest_hour]) {
            r->busiest_hour = hour;
        }
    }
    r->busiest_minutes = minutes[r->busiest_hour];
}

bool report_make(const struct reading *list, size_t count, struct report *r)
{
    double *degrees = count == 0 ? NULL : malloc(count * sizeof *degrees);

    if (degrees == NULL) {
        return false;
    }
    for (size_t i = 0; i < count; i++) {
        degrees[i] = list[i].room / 10.0;
    }
    r->count = count;
    r->average = average_of(degrees, count);
    r->spread = spread_of(degrees, count, r->average);
    r->median = median_of(degrees, count);
    free(degrees);
    find_extremes(list, count, r);
    find_heating(list, count, r);
    return true;
}

static void print_extreme(const char *label, const struct reading *x)
{
    char when[TEXT] = "";

    moment_format(when, sizeof when, "%a %F %H:%M", x->when);
    printf("%-9s%.1f on %s\n", label, x->room / 10.0, when);
}

void report_print(const struct report *r)
{
    char first[TEXT] = "";
    char last[TEXT] = "";

    moment_format(first, sizeof first, "%F %H:%M", r->first);
    moment_format(last, sizeof last, "%F %H:%M", r->last);
    printf("%zu readings from %s to %s\n", r->count, first, last);
    printf("%-9saverage %.1f, median %.1f, spread %.2f\n", "room",
           r->average, r->median, r->spread);
    print_extreme("lowest", &r->lowest);
    print_extreme("highest", &r->highest);
    printf("%-9s%.0f%% of the time", "heating", r->heating * 100.0);
    if (r->busiest_minutes > 0) {
        printf(", most from %02d:00 to %02d:00 (%d min)", r->busiest_hour,
               (r->busiest_hour + 1) % HOURS, r->busiest_minutes);
    }
    printf("\n");
}
```

```c file=journal.h hidden
#ifndef JOURNAL_H
#define JOURNAL_H

#include <stdbool.h>
#include <stdio.h>
#include <time.h>

/* One line of the journal. */
struct reading {
    time_t when;
    int room;                   /* tenths of a degree */
    int minutes_on;             /* heating, since the reading before */
};

/* Start with {0}. */
struct journal {
    struct reading *list;
    size_t count;
    size_t capacity;
    int skipped;                /* lines that were not usable */
};

/* false if it did not work. See errno. */
bool journal_append(const char *name, const struct reading *r);
bool journal_read(FILE *in, struct journal *j);

/* A file that does not exist yet is an empty journal. */
bool journal_load(const char *name, struct journal *j);

void journal_free(struct journal *j);

#endif
```

```c file=journal.c part hidden
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "journal.h"

enum { LINE_SIZE = 80, FIRST_CAPACITY = 64, ROOM_MIN = -500, ROOM_MAX = 1000 };

static const long long last_moment = 253402300799;      /* end of the year 9999 */

/* Reads one number, and moves *text behind it. */
static bool next_number(const char **text, long long low, long long high,
                        long long *result)
{
    char *end = NULL;

    errno = 0;
    long long n = strtoll(*text, &end, 10);

    if (end == *text || errno == ERANGE || n < low || n > high) {
        return false;
    }
    *text = end;
    *result = n;
    return true;
}

static bool parse_reading(const char *line, struct reading *r)
{
    long long when = 0;
    long long room = 0;
    long long on = 0;

    if (!next_number(&line, 0, last_moment, &when)
        || !next_number(&line, ROOM_MIN, ROOM_MAX, &room)
        || !next_number(&line, 0, INTERVAL, &on)
        || line[strspn(line, " \r\n")] != '\0') {
        return false;
    }
    *r = (struct reading){.when = (time_t)when, .room = (int)room, .minutes_on = (int)on};
    return true;
}

static bool add(struct journal *j, const struct reading *r)
{
    if (j->count == j->capacity) {
        size_t capacity = j->capacity == 0 ? FIRST_CAPACITY : j->capacity * 2;
        struct reading *larger = realloc(j->list, capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        j->list = larger;
        j->capacity = capacity;
    }
    j->list[j->count] = *r;
    j->count++;
    return true;
}

bool journal_append(const char *name, const struct reading *r)
{
    FILE *file = fopen(name, "a");

    if (file == NULL) {
        return false;
    }

    bool ok = fprintf(file, "%lld %d %d\n", (long long)r->when, r->room,
                      r->minutes_on) > 0;

    return fclose(file) == 0 && ok;
}

bool journal_read(FILE *in, struct journal *j)
{
    char line[LINE_SIZE] = "";

    while (fgets(line, sizeof line, in) != NULL) {
        struct reading r = {0};

        if (!parse_reading(line, &r)) {
            j->skipped++;
        } else if (!add(j, &r)) {
            return false;
        }
    }
    return !ferror(in);
}

bool journal_load(const char *name, struct journal *j)
{
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return errno == ENOENT;
    }

    bool ok = journal_read(file, j);
    int error = errno;

    fclose(file);
    errno = error;
    return ok;
}

void journal_free(struct journal *j)
{
    free(j->list);
    *j = (struct journal){0};
}
```

```c file=moment.h hidden
#ifndef MOMENT_H
#define MOMENT_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

/* Reads "2027-01-15 06:00" as local time. false if there is no such moment. */
bool moment_parse(const char *text, time_t *result);

/* Writes a moment as local time, with a format as for strftime. */
void moment_format(char *out, size_t size, const char *format, time_t when);

/* 0 to 23, local time. */
int moment_hour(time_t when);

#endif
```

```c file=moment.c part hidden
#include <stdio.h>
#include "moment.h"

bool moment_parse(const char *text, time_t *result)
{
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    char rest = '\0';

    if (sscanf(text, "%4d-%2d-%2d %2d:%2d%c",
               &year, &month, &day, &hour, &minute, &rest) != 5) {
        return false;
    }

    struct tm date = {
        .tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day,
        .tm_hour = hour, .tm_min = minute, .tm_isdst = -1
    };
    time_t when = mktime(&date);

    if (when == (time_t)-1 || date.tm_mday != day || date.tm_mon != month - 1
        || date.tm_hour != hour || date.tm_min != minute) {
        return false;                   /* mktime had to tidy up */
    }
    *result = when;
    return true;
}

void moment_format(char *out, size_t size, const char *format, time_t when)
{
    const struct tm *local = localtime(&when);

    if (local == NULL || strftime(out, size, format, local) == 0) {
        snprintf(out, size, "?");
    }
}

int moment_hour(time_t when)
{
    const struct tm *local = localtime(&when);

    return local == NULL ? 0 : local->tm_hour;
}
```

```c file=storage.h hidden
#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stdio.h>
#include "device.h"

enum storage_result {
    STORAGE_OK,
    STORAGE_MISSING,            /* there is no such file yet */
    STORAGE_DAMAGED,            /* some lines were not usable, the rest was read */
    STORAGE_NEWER,              /* from a newer program: nothing was read */
    STORAGE_FAILED              /* the file could not be read. See errno. */
};

/* Changes *s only where the file has a usable value. */
enum storage_result storage_read(FILE *in, struct settings *s);
enum storage_result storage_load(const char *name, struct settings *s);

/* false if something went wrong. Then, the old file is still there. */
bool storage_write(FILE *out, const struct settings *s);
bool storage_save(const char *name, const struct settings *s);

#endif
```

```c file=storage.c part hidden
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "storage.h"

enum { VERSION = 1, LINE_SIZE = 80, WORD_SIZE = 20, NAME_SIZE = 256 };

static bool set_target(const char *text, struct settings *s)
{
    char *end = NULL;
    double degrees = strtod(text, &end);

    return end != text && *end == '\0' && settings_set_target(s, degrees);
}

static bool set_mode(const char *text, struct settings *s)
{
    for (int i = 0; i < MODE_COUNT; i++) {
        if (strcmp(text, mode_name((enum mode)i)) == 0) {
            s->mode = (enum mode)i;
            return true;
        }
    }
    return false;
}

static bool is_empty(const char *line)
{
    char first = '\0';

    return sscanf(line, " %c", &first) != 1;    /* nothing but spaces */
}

/* Reads "key = value". Both must have room for WORD_SIZE characters. */
static bool split(const char *line, char *key, char *value)
{
    char rest = '\0';

    return sscanf(line, "%19[a-z] = %19s %c", key, value, &rest) == 2;
}

enum storage_result storage_read(FILE *in, struct settings *s)
{
    struct settings result = *s;
    enum storage_result state = STORAGE_OK;
    bool version_seen = false;
    char line[LINE_SIZE] = "";

    while (fgets(line, sizeof line, in) != NULL) {
        char key[WORD_SIZE] = "";
        char value[WORD_SIZE] = "";
        bool good = true;

        if (is_empty(line) || line[0] == '#') {
            continue;
        }
        if (!split(line, key, value)) {
            good = false;
        } else if (strcmp(key, "version") == 0) {
            long version = strtol(value, NULL, 10);

            if (version > VERSION) {
                return STORAGE_NEWER;
            }
            good = version == VERSION;
            version_seen = true;
        } else if (strcmp(key, "target") == 0) {
            good = set_target(value, &result);
        } else if (strcmp(key, "mode") == 0) {
            good = set_mode(value, &result);
        }                                       /* unknown keys are passed over */
        if (!good) {
            state = STORAGE_DAMAGED;
        }
    }
    if (ferror(in)) {
        return STORAGE_FAILED;
    }
    *s = result;
    return version_seen ? state : STORAGE_DAMAGED;
}

enum storage_result storage_load(const char *name, struct settings *s)
{
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return errno == ENOENT ? STORAGE_MISSING : STORAGE_FAILED;
    }

    enum storage_result result = storage_read(file, s);
    int error = errno;

    fclose(file);
    errno = error;                              /* fclose may have changed it */
    return result;
}

bool storage_write(FILE *out, const struct settings *s)
{
    return fprintf(out, "# settings of the thermostat\nversion = %d\n", VERSION) > 0
           && fprintf(out, "target = %d.%d\n", s->target / 10, s->target % 10) > 0
           && fprintf(out, "mode = %s\n", mode_name(s->mode)) > 0;
}

/* Either the new content is there completely, or the old one still is. */
bool storage_save(const char *name, const struct settings *s)
{
    char temporary[NAME_SIZE] = "";
    int length = snprintf(temporary, sizeof temporary, "%s.new", name);

    if (length < 0 || length >= NAME_SIZE) {
        errno = ENAMETOOLONG;
        return false;
    }

    FILE *file = fopen(temporary, "w");

    if (file == NULL) {
        return false;
    }

    bool ok = storage_write(file, s);

    if (fclose(file) != 0) {
        ok = false;
    }
    if (ok && rename(temporary, name) == 0) {
        return true;
    }

    int error = errno;

    remove(temporary);
    errno = error;                              /* the reason, for the caller */
    return false;
}
```

```c file=check.h hidden
#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>
#include <string.h>

static int check_count = 0;
static int check_failures = 0;

static inline void check_report(int ok, const char *file, int line)
{
    check_count++;
    if (!ok) {
        check_failures++;
        printf("%s:%d: FAILED: ", file, line);
    }
}

/* Is the condition true? */
#define CHECK(condition) \
    do { \
        int ok_ = (condition) ? 1 : 0; \
        check_report(ok_, __FILE__, __LINE__); \
        if (!ok_) { \
            printf("%s\n", #condition); \
        } \
    } while (0)

/* Are the two whole numbers equal? Prints both if not. */
#define CHECK_INT(expected, actual) \
    do { \
        long long want_ = (expected); \
        long long got_ = (actual); \
        check_report(want_ == got_, __FILE__, __LINE__); \
        if (want_ != got_) { \
            printf("%s is %lld, expected %lld\n", #actual, got_, want_); \
        } \
    } while (0)

/* At the end of main: return check_result("name"); */
static inline int check_result(const char *name)
{
    printf("%s: %d checks, %d failed\n", name, check_count, check_failures);
    return check_failures == 0 ? 0 : 1;
}

#endif
```

```c file=test-control.c part hidden
#include "check.h"
#include "device.h"
#include "history.h"
#include "ring.h"

static void test_history(void)
{
    struct history h = {0};

    for (int i = 0; i < HISTORY; i++) {
        history_add(&h, 100 + i);
    }
    CHECK_INT(HISTORY, history_count(&h));
    CHECK_INT(100, history_get(&h, 0));
    history_add(&h, 500);                       /* the oldest is overwritten */
    CHECK_INT(HISTORY, history_count(&h));
    CHECK_INT(101, history_get(&h, 0));
    CHECK_INT(500, history_summary(&h).highest);
}

/* Takes out all events, and counts those of one kind. */
static int count_events(struct thermostat *t, enum event_kind kind)
{
    struct event e;
    int count = 0;

    while (thermostat_next_event(t, &e)) {
        if (e.kind == kind) {
            count++;
        }
    }
    return count;
}

static void test_device(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    int outside = 0;

    thermostat_tick(&t);
    CHECK_INT(1, count_events(&t, EVENT_HEATING_ON));
    CHECK(t.heating);
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
        if (t.room < START_ROOM || t.room > START_TARGET + HYSTERESIS + WARMING) {
            outside++;
        }
    }
    CHECK_INT(0, outside);
    t.settings.mode = MODE_OFF;
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    CHECK_INT(COLDEST, t.room);
    CHECK(!t.heating);
}

/* Must hold for every THERMOSTAT_INTERVAL, not only for 10. */
static void test_interval(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    int stored = 0;

    for (int i = 0; i < 5 * INTERVAL; i++) {
        thermostat_tick(&t);
        if (count_events(&t, EVENT_READING) == 1) {
            stored++;
            CHECK_INT(0, t.elapsed % INTERVAL);
        }
    }
    CHECK_INT(5, stored);
    CHECK_INT(5, history_count(&t.history));
}

/* ---- new after the hunt ---- */

/* A history that is not full yet. */
static void test_summary_of_two(void)
{
    struct history h = {0};

    history_add(&h, 180);
    history_add(&h, 201);

    struct summary s = history_summary(&h);

    CHECK_INT(180, s.lowest);
    CHECK_INT(201, s.highest);
    CHECK_INT(191, s.average);                  /* 190.5, rounded up */
}

/* Heating may start only below the lower limit, in every mode. */
static void test_frost_keeps_distance(void)
{
    struct thermostat t = {.settings = {.mode = MODE_FROST}, .room = START_ROOM};
    int starts = 0;
    int too_early = 0;

    for (int i = 0; i < 1000; i++) {
        int before = t.room;

        thermostat_tick(&t);
        if (count_events(&t, EVENT_HEATING_ON) == 1) {
            starts++;
            if (before >= FROST_TARGET - HYSTERESIS) {
                too_early++;
            }
        }
    }
    CHECK(starts > 0);
    CHECK_INT(0, too_early);
}

/* ---- new in version 9 ---- */

enum { SMALL = 4 };

/* The counters begin shortly before they wrap around. */
static void test_ring(void)
{
    struct ring r = {.in = 0u - 2u, .out = 0u - 2u};
    int items[SMALL] = {0};
    unsigned int place = 0;

    for (int i = 1; i <= SMALL; i++) {
        CHECK(ring_put(&r, SMALL, &place));
        items[place] = i;
    }
    CHECK_INT(SMALL, (int)ring_count(&r));
    CHECK(!ring_put(&r, SMALL, &place));                /* full */
    CHECK_INT(1, (int)r.lost);
    items[ring_put_over(&r, SMALL)] = 5;                /* the 1 is given up */
    CHECK_INT(2, items[ring_place(&r, SMALL, 0)]);
    CHECK_INT(5, items[ring_place(&r, SMALL, SMALL - 1)]);
    for (int i = 2; i <= 5; i++) {
        CHECK(ring_take(&r, SMALL, &place));
        CHECK_INT(i, items[place]);
    }
    CHECK(!ring_take(&r, SMALL, &place));               /* empty */
}

/* If nobody takes the events out, the oldest ones are kept, the others counted. */
static void test_events_are_counted(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    struct event e = {0};

    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    CHECK(t.events_ring.lost > 0);
    CHECK_INT(EVENTS, (int)ring_count(&t.events_ring));
    CHECK(thermostat_next_event(&t, &e));
    CHECK_INT(EVENT_HEATING_ON, (int)e.kind);
    CHECK_INT(1, e.minute);
    CHECK_INT(START_ROOM, e.room);
}

int main(void)
{
    test_ring();
    test_events_are_counted();
    test_history();
    test_device();
    test_interval();
    test_summary_of_two();
    test_frost_keeps_distance();
    return check_result("control");
}
```

```c file=test-data.c part hidden
#include <math.h>
#include <stdlib.h>
#include "check.h"
#include "device.h"
#include "journal.h"
#include "moment.h"
#include "report.h"
#include "storage.h"

static bool near(double a, double b)
{
    return fabs(a - b) < 1e-9;
}

static time_t at(const char *text)
{
    time_t when = 0;

    CHECK(moment_parse(text, &when));
    return when;
}

/* A temporary file with this content, ready for reading. */
static FILE *file_with(const char *text)
{
    FILE *file = tmpfile();

    if (file == NULL) {
        perror("tmpfile");
        exit(EXIT_FAILURE);                     /* without it, no test makes sense */
    }
    fputs(text, file);
    rewind(file);
    return file;
}

static void test_moment(void)
{
    char text[40] = "";
    time_t when = 7;

    moment_format(text, sizeof text, "%Y-%m-%d %H:%M", at("2028-02-29 23:59"));
    CHECK(strcmp(text, "2028-02-29 23:59") == 0);
    CHECK_INT(600, at("2027-01-01 00:00") - at("2026-12-31 23:50"));
    CHECK_INT(6, moment_hour(at("2027-01-15 07:00") - 60));

    CHECK(!moment_parse("2027-02-29 10:00", &when));
    CHECK(!moment_parse("2027-01-15 24:00", &when));
    CHECK(!moment_parse("2027-01-15", &when));
    CHECK(!moment_parse("2027-01-15 10:00 or so", &when));
    CHECK_INT(7, when);
}

static void test_journal(void)
{
    struct journal j = {0};
    char text[300] = "";

    snprintf(text, sizeof text,
             "1800000000 200 0\n1800000600 -15 %d\n1800001200 20\nnonsense\n"
             "1800001200 200 %d\n-5 200 0\n1800001200 200 1 more\n1800001200 201 1",
             INTERVAL, INTERVAL + 1);

    FILE *file = file_with(text);

    CHECK(journal_read(file, &j));
    fclose(file);
    CHECK_INT(3, j.count);
    CHECK_INT(5, j.skipped);
    if (j.count == 3) {
        CHECK_INT(-15, j.list[1].room);
        CHECK_INT(INTERVAL, j.list[1].minutes_on);
        CHECK_INT(1800001200, j.list[2].when);
        CHECK_INT(201, j.list[2].room);
    }
    journal_free(&j);
    CHECK(j.list == NULL && j.count == 0);
}

static void test_report(void)
{
    /* not in order, neither the times nor the temperatures */
    const struct reading list[] = {
        {at("2027-01-15 07:10"), 230, 5},
        {at("2027-01-15 06:50"), 200, 10},
        {at("2027-01-15 07:00"), 210, 10},
        {at("2027-01-16 07:20"), 200, 0}
    };
    struct report r = {0};

    CHECK(report_make(list, 4, &r));
    CHECK(near(r.average, 21.0) && near(r.median, 20.5));
    CHECK(near(r.spread, sqrt(1.5)));
    CHECK(r.first == list[1].when && r.last == list[3].when);
    CHECK(r.lowest.when == list[1].when && r.highest.room == 230);
    CHECK(near(r.heating, 25.0 / (4.0 * INTERVAL)));
    CHECK_INT(6, r.busiest_hour);
    CHECK_INT(20, r.busiest_minutes);

    CHECK(report_make(list, 1, &r));
    CHECK(near(r.median, 23.0) && near(r.spread, 0.0));
    CHECK(!report_make(list, 0, &r));
}

/* Lets storage_read read this text. */
static enum storage_result read_text(const char *text, struct settings *s)
{
    FILE *file = file_with(text);
    enum storage_result result = storage_read(file, s);

    fclose(file);
    return result;
}

static void test_reading(void)
{
    struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};

    CHECK_INT(STORAGE_OK, read_text("version = 1\ntarget = 21.5\nmode = frost\n", &s));
    CHECK_INT(215, s.target);
    CHECK_INT(MODE_FROST, s.mode);

    /* comments, empty lines, other spaces, a key that nobody knows */
    CHECK_INT(STORAGE_OK, read_text("# hello\n\nversion=1\nfan = 3\ntarget=18\n", &s));
    CHECK_INT(180, s.target);
    CHECK_INT(MODE_FROST, s.mode);

    /* wrong values change nothing, the good line still counts */
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\ntarget = 500\nmode = off\n", &s));
    CHECK_INT(180, s.target);
    CHECK_INT(MODE_OFF, s.mode);
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\ntarget = nan\n", &s));
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\ntarget = 21,5\n", &s));
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\nnonsense\n", &s));
    CHECK_INT(STORAGE_DAMAGED, read_text("", &s));
    CHECK_INT(180, s.target);

    /* from the future: hands off */
    CHECK_INT(STORAGE_NEWER, read_text("version = 2\ntarget = 25\n", &s));
    CHECK_INT(180, s.target);
}

static void test_there_and_back(void)
{
    for (int target = TARGET_MIN; target <= TARGET_MAX; target++) {
        struct settings original = {.target = target, .mode = (enum mode)(target % MODE_COUNT)};
        struct settings back = {.target = START_TARGET};
        FILE *file = file_with("");

        CHECK(storage_write(file, &original));
        rewind(file);
        CHECK_INT(STORAGE_OK, storage_read(file, &back));
        CHECK_INT(original.target, back.target);
        CHECK_INT(original.mode, back.mode);
        fclose(file);
    }
}

/* ---- new after the hunt ---- */

/* More readings than fit into the first piece of memory, and the second. */
static void test_long_journal(void)
{
    enum { MANY = 1000 };
    struct journal j = {0};
    FILE *file = file_with("");

    for (int i = 0; i < MANY; i++) {
        fprintf(file, "%lld %d 0\n", 1800000000LL + i * 600LL, i % 300);
    }
    rewind(file);
    CHECK(journal_read(file, &j));
    fclose(file);
    CHECK_INT(MANY, j.count);
    if (j.count == MANY) {
        CHECK_INT((MANY - 1) % 300, j.list[MANY - 1].room);
    }
    journal_free(&j);
}

/* A folder can be opened on Linux, but not read. The file must be closed
   all the same. Otherwise, no file is left at some time: there is a limit
   for open files (ulimit -n), and TRIES should be larger than it. */
static void test_unreadable_journal(void)
{
    enum { TRIES = 20000 };
    int loaded = 0;

    for (int i = 0; i < TRIES; i++) {
        struct journal j = {0};

        if (journal_load(".", &j)) {
            loaded++;
        }
        journal_free(&j);
    }
    CHECK_INT(0, loaded);

    FILE *file = tmpfile();

    CHECK(file != NULL);
    if (file != NULL) {
        fclose(file);
    }
}

/* The last hour of the day counts like all others. */
static void test_late_evening(void)
{
    const struct reading list[] = {
        {at("2027-01-15 12:10"), 200, 2},
        {at("2027-01-15 23:30"), 200, 9}
    };
    struct report r = {0};

    CHECK(report_make(list, 2, &r));
    CHECK_INT(23, r.busiest_hour);
    CHECK_INT(9, r.busiest_minutes);
}

/* Words that are longer than the room for them. */
static void test_long_words(void)
{
    struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};

    CHECK_INT(STORAGE_DAMAGED,
              read_text("version = 1\n"
                        "targettargettargettargettargettarget = 22\n", &s));
    CHECK_INT(STORAGE_DAMAGED,
              read_text("version = 1\n"
                        "target = 22.0000000000000000000000000000000000\n", &s));
    CHECK_INT(START_TARGET, s.target);
}

int main(void)
{
    test_moment();
    test_journal();
    test_report();
    test_reading();
    test_there_and_back();
    test_long_journal();
    test_late_evening();
    test_long_words();
    test_unreadable_journal();
    return check_result("data");
}
```

```c file=talk.c std=gnu17 part hidden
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

```c file=root.cmake part hidden
cmake_minimum_required(VERSION 3.25)
project(thermostat VERSION 10.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)

set(THERMOSTAT_INTERVAL 10 CACHE STRING "Minutes between two readings (1-60)")

option(THERMOSTAT_ANALYZE "Examine each file with cppcheck while building" OFF)
if(THERMOSTAT_ANALYZE)
    set(CMAKE_C_CPPCHECK cppcheck --quiet --enable=warning)
endif()

add_subdirectory(control)

if(CMAKE_CROSSCOMPILING)
    message(STATUS "Building only the library control for ${CMAKE_SYSTEM_PROCESSOR}")
    return()
endif()

add_subdirectory(support)
add_subdirectory(data)
add_subdirectory(app)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
```

```c file=app.cmake part hidden
add_executable(thermostat main.c commands.c recorder.c server.c net.c)
target_link_libraries(thermostat PRIVATE data control support)
target_compile_definitions(thermostat
    PRIVATE THERMOSTAT_VERSION="${PROJECT_VERSION}")
```

```c file=control.cmake part hidden
add_library(control src/device.c src/history.c src/ring.c)
target_include_directories(control PUBLIC include)
target_compile_definitions(control
    PUBLIC THERMOSTAT_INTERVAL=${THERMOSTAT_INTERVAL})
```

```c file=data.cmake part hidden
add_library(data src/journal.c src/moment.c src/report.c src/storage.c)
target_include_directories(data PUBLIC include)
target_link_libraries(data
    PUBLIC control
    PRIVATE m)
```

```c file=support.cmake part hidden
add_library(support src/log.c)
target_include_directories(support PUBLIC include)
```

```c file=tests.cmake part hidden
add_executable(test_control test-control.c)
target_link_libraries(test_control PRIVATE control)
add_test(NAME control COMMAND test_control)

add_executable(test_data test-data.c)
target_link_libraries(test_data PRIVATE data m)
add_test(NAME data COMMAND test_data)

add_executable(test_server test-server.c)
add_test(NAME server COMMAND test_server $<TARGET_FILE:thermostat>)

add_test(NAME version COMMAND thermostat --version)
set_tests_properties(version PROPERTIES
    PASS_REGULAR_EXPRESSION "^thermostat ${PROJECT_VERSION}, a reading every ${THERMOSTAT_INTERVAL} min")

add_test(NAME refuses_wrong_date COMMAND thermostat -t "2027-02-29 06:00")
set_tests_properties(refuses_wrong_date PROPERTIES WILL_FAIL ON)
```

```c file=cortex-m3.cmake part hidden
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m3 -mthumb -ffunction-sections -fdata-sections")
```

```c file=presets.json part hidden
{
  "version": 6,
  "configurePresets": [
    {
      "name": "debug",
      "binaryDir": "${sourceDir}/build/debug",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug",
        "CMAKE_C_FLAGS": "-fsanitize=address,undefined -fno-sanitize-recover=all",
        "CMAKE_EXPORT_COMPILE_COMMANDS": "ON"
      }
    },
    {
      "name": "release",
      "binaryDir": "${sourceDir}/build/release",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "RelWithDebInfo"
      }
    },
    {
      "name": "chip",
      "binaryDir": "${sourceDir}/build/chip",
      "toolchainFile": "${sourceDir}/cortex-m3.cmake",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "MinSizeRel"
      }
    }
  ],
  "buildPresets": [
    { "name": "debug", "configurePreset": "debug" },
    { "name": "release", "configurePreset": "release" },
    { "name": "chip", "configurePreset": "chip" }
  ],
  "testPresets": [
    {
      "name": "debug",
      "configurePreset": "debug",
      "output": { "outputOnFailure": true }
    },
    {
      "name": "release",
      "configurePreset": "release",
      "output": { "outputOnFailure": true }
    }
  ],
  "workflowPresets": [
    {
      "name": "debug",
      "steps": [
        { "type": "configure", "name": "debug" },
        { "type": "build", "name": "debug" },
        { "type": "test", "name": "debug" }
      ]
    }
  ]
}
```

```output for=ex1.c
THERMOSTAT 10
It is Friday, 15 January 2027, 06:00.
No settings yet.
Type help for a list of commands.
> wait
Minutes (1-600): 40
06:01 heating on at 18.0
06:14 heating off at 20.6
06:26 heating on at 19.4
06:32 heating off at 20.6
Room 19.7, target 20.0, heating off, 19 min in total, mode auto
> target
Target (5-30): 21.5
Saved.
> recent
06:01 heating on at 18.0
06:14 heating off at 20.6
06:26 heating on at 19.4
06:32 heating off at 20.6
06:40 target 21.5
> quit
Goodbye.
```

```output for=ex1.c args="-p 70000" input="" exit=2
Usage: thermostat [-f FILE] [-j FILE] [-l FILE] [-t "YYYY-MM-DD HH:MM"]
                  [-p PORT] [-s MILLISECONDS]
       thermostat --version
```

```output for=ex1.c args="-p 5000 -s 0" input="" exit=2
Usage: thermostat [-f FILE] [-j FILE] [-l FILE] [-t "YYYY-MM-DD HH:MM"]
                  [-p PORT] [-s MILLISECONDS]
       thermostat --version
```

```output for=ex1.c args="--version" input=""
thermostat unknown, a reading every 10 min
```

With CMake, five tests are running now:

```console setup="export CLICOLOR=0; mkdir -p support/include support/src control/include control/src data/include data/src app tests; cp root.cmake CMakeLists.txt; cp presets.json CMakePresets.json; for d in support control data app tests; do cp $d.cmake $d/CMakeLists.txt; done; cp log.h support/include; cp log.c support/src; cp device.h history.h ring.h control/include; cp device.c history.c ring.c control/src; cp storage.h moment.h journal.h report.h data/include; cp storage.c moment.c journal.c report.c data/src; cp ex1.c app/main.c; cp commands.h commands.c recorder.h recorder.c server.h server.c net.h net.c app; cp check.h test-control.c test-data.c test-server.c tests; cmake --preset debug > /dev/null; cmake --build --preset debug > /dev/null" match="Test #3: server \.+ +Passed[\s\S]*100% tests passed"
$ ctest --preset debug | grep -E 'Test #|tests passed'
1/5 Test #1: control ..........................   Passed    0.01 sec
2/5 Test #2: data .............................   Passed    0.22 sec
3/5 Test #3: server ...........................   Passed    0.12 sec
4/5 Test #4: version ..........................   Passed    0.01 sec
5/5 Test #5: refuses_wrong_date ...............   Passed    0.01 sec
100% tests passed, 0 tests failed out of 5
```
:::
:::

::: mistake The restart that does harm
Look once more at the story at the beginning. Starting anew when something is wrong is a good idea. But two questions were not asked:

1. **Is the thing that failed necessary for the task?** For heating, no network is needed.
2. **What happens if starting anew does not help?** Then the cure is worse than the illness.

**How to avoid it:** separate what must run from what would be nice to have. If you restart automatically, let the pauses get longer, and at some time stay in a simple, safe mode. For a heating system, for example: the last known settings, without any network.
:::

::: in-firmware From the service to the device
Your version 10 is already built like a real device. The event loop with a clock, inputs and outputs, and a control that knows nothing about any of them: this is what you will find again on a chip, without Linux. `poll` becomes `wfi`, the instruction with which the processor sleeps until an interrupt comes, `timerfd` a hardware timer, the socket a serial port. The library `control` can be taken over without a single change. In Part 16, you begin to build what lies below it.
:::

## A second task: many at once, with a time limit [Core]

::: exercise 2 The morning round
Every morning, a few checks are to be run: is there enough room on the disk, does the server answer, is the backup there? Each check is a command. Some take long, and some hang.

Write `ex2.c`. `./ex2 SECONDS COMMAND...` starts all commands *at the same time*, each with `/bin/sh -c`. More than 10 count as wrong use. SECONDS (1 to 60) is a common time limit for all. At the end, it prints one line per command, in the order of the arguments:

- `1: ok TEXT`: ended with 0. TEXT is the first line of its output, at most 60 characters. It can be empty.
- `2: failed (3) TEXT`: ended in another way, with the status as in the shell in brackets.
- `3: too slow`: it had not finished when the time was over. The command is killed, together with everything that it has started.

For example, `./ex2 1 'echo 42 percent free' 'echo no answer; exit 3' 'sleep 20'` prints after one second:

```
1: ok 42 percent free
2: failed (3) no answer
3: too slow
```

It returns 0 if all are `ok`, otherwise 1. Wrong use: `Usage: ex2 SECONDS COMMAND...` on stderr and 2. The error output of the commands simply goes to the screen. No zombies, and no command may hang because its output is not read.

::: hint
One pipe for each command, and `poll` for all of them, as in exercise 4 of [Waiting for many things](15-11-waiting-for-many-things.md).
:::

::: hint
Kill everything that a command has started: `setpgid(0, 0)` in the child makes it the leader of a new process group, and `kill(-pid, SIGKILL)` with a negative number reaches the whole group.
:::

::: solution
```c file=ex2.c std=gnu17 args="1 'echo 42 percent free' 'sleep 20' 'echo no answer; exit 3'" exit=1
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum { MOST = 10, LINE = 60 };

struct job {
    pid_t pid;
    char line[LINE + 1];                /* the first line of the output */
    int length;
    bool line_complete;
    bool too_slow;
};

static int64_t now_ms(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

/* Starts a command in a group of its own. The reading end, or -1. */
static int start(struct job *j, const char *command)
{
    int ends[2];

    if (pipe(ends) == -1) {
        return -1;
    }
    j->pid = fork();
    if (j->pid == -1) {
        close(ends[0]);
        close(ends[1]);
        return -1;
    }
    if (j->pid == 0) {
        setpgid(0, 0);
        dup2(ends[1], STDOUT_FILENO);
        close(ends[0]);
        close(ends[1]);
        execl("/bin/sh", "sh", "-c", command, (char *)NULL);
        _exit(127);
    }
    setpgid(j->pid, j->pid);            /* in both: nobody knows who is first */
    close(ends[1]);
    return ends[0];
}

/* One read. false: the output has ended. */
static bool collect(struct job *j, int fd)
{
    char data[500];
    ssize_t got = read(fd, data, sizeof data);

    if (got == -1 && errno == EINTR) {
        return true;
    }
    for (ssize_t i = 0; i < got && !j->line_complete; i++) {
        if (data[i] == '\n' || j->length == LINE) {
            j->line_complete = true;
        } else {
            j->line[j->length] = data[i];
            j->length++;
        }
    }
    return got > 0;
}

static void collect_all(struct job jobs[], struct pollfd fds[], int count, int64_t end)
{
    int running = count;

    while (running > 0) {
        int64_t left = end - now_ms();

        if (left <= 0) {
            break;
        }
        if (poll(fds, (nfds_t)count, (int)left) <= 0) {
            continue;                   /* time over or EINTR: look again */
        }
        for (int i = 0; i < count; i++) {
            if (fds[i].revents != 0 && !collect(&jobs[i], fds[i].fd)) {
                close(fds[i].fd);
                fds[i].fd = -1;
                running--;
            }
        }
    }
    for (int i = 0; i < count; i++) {
        if (fds[i].fd != -1) {
            close(fds[i].fd);           /* its output is still open */
        }
    }
}

/* Waits until the end of the time, and then kills the whole group. */
static int finish(struct job *j, int64_t end)
{
    int status = 0;

    while (waitpid(j->pid, &status, WNOHANG) == 0) {
        if (now_ms() < end) {
            usleep(5000);
            continue;
        }
        j->too_slow = true;
        kill(-j->pid, SIGKILL);
        waitpid(j->pid, &status, 0);
        break;
    }
    return status;
}

/* true if everything is fine with this job. */
static bool report(int number, struct job *j, int64_t end)
{
    int status = finish(j, end);

    if (j->too_slow) {
        printf("%d: too slow\n", number);
        return false;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        printf("%d: ok %s\n", number, j->line);
        return true;
    }
    printf("%d: failed (%d) %s\n", number,
           WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status), j->line);
    return false;
}

int main(int argc, char *argv[])
{
    static struct job jobs[MOST];
    struct pollfd fds[MOST];
    char *rest = NULL;
    long seconds = argc >= 3 ? strtol(argv[1], &rest, 10) : 0;
    int count = argc - 2;
    bool fine = true;

    if (count > MOST || seconds < 1 || seconds > 60 || *rest != '\0') {
        fprintf(stderr, "Usage: ex2 SECONDS COMMAND...\n");
        return 2;
    }

    int64_t end = now_ms() + seconds * 1000;

    for (int i = 0; i < count; i++) {
        fds[i] = (struct pollfd){.fd = start(&jobs[i], argv[i + 2]), .events = POLLIN};
        if (fds[i].fd == -1) {
            perror("ex2");
            return 1;
        }
    }
    collect_all(jobs, fds, count, end);
    for (int i = 0; i < count; i++) {
        fine = report(i + 1, &jobs[i], end) && fine;
    }
    return fine ? 0 : 1;
}
```

```output for=ex2.c
1: ok 42 percent free
2: too slow
3: failed (3) no answer
```

```output for=ex2.c args="5 'seq 1 100000' 'printf abc'" exit=0
1: ok 1
2: ok abc
```

```output for=ex2.c args="1 'exec >&-; sleep 20'" exit=1
1: too slow
```

```output for=ex2.c args="0 true" exit=2
Usage: ex2 SECONDS COMMAND...
```

- `seq 1 100000` writes far more than fits into a pipe. `collect` goes on reading, although only the first line counts. Otherwise, the command would wait for ever for room.
- `setpgid` is called in the parent *and* in the child. If the parent calls `kill` before the child has got that far, the group must already exist. So both do it, and one of them is first.
- A command can close its output and go on running. So the end of the output is not enough: `finish` asks with `WNOHANG` whether the process has really ended, until the time is over.
- The three commands need one second altogether, and not one after the other.
:::
:::

::: tip Make it yours
- **A web page.** If a visitor's first line begins with `GET `, answer with a small HTML page with the temperature. Then your browser is a client.
- **Announcing itself.** Every ten minutes, the thermostat sends its reading over UDP. A second program collects them.
- **Restart by itself.** Let the guardian from exercise 5 of [Handling signals properly](15-06-handling-signals-properly.md) watch over the service. What should happen if the port is taken?
- **As a real service.** With a small text file, *systemd* starts your program with the computer. Look for `man systemd.service`.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 15.

```quiz
Q: A service reacts to `SIGTERM`, but only after the next visitor comes. What is the most likely reason?
- [ ] `SIGTERM` is lost sometimes :: Signals are not counted, but one is never lost.
- [x] The handler was set with `signal`, and the waiting call is simply repeated :: Yes. `SA_RESTART`. Only the next event leads out of the call.
- [ ] The visitor sends the signal :: Visitors cannot send any.
why: `sigaction` without `SA_RESTART`, or a `signalfd` in the event loop.

Q: `write(fd, data, 1000)` returns 600. What about the other 400 bytes?
- [ ] They are lost :: They are still in your memory.
- [ ] The kernel sends them later :: It has only taken 600.
- [x] You have to write them yourself, from `data + 600` on :: Yes. `write_all` does this.
why: The return value says how much has been taken over.

Q: What is `sizeof(text)` in `void f(char text[80])`?
- [ ] 80 :: The number in the brackets has no effect here.
- [x] the size of a pointer :: Yes. An array as a parameter is a pointer.
- [ ] the length of the text :: This would be `strlen`.
why: So one passes the size as a second parameter, as in `read_line(fd, line, size)`.

Q: Two threads increase the same `int` one million times each. What is the result?
- [ ] 2,000,000 :: Only with a mutex or an atomic.
- [ ] at least 1,000,000 :: Not even this is guaranteed.
- [x] undefined behaviour: a data race :: Yes. In practice, usually some number below 2,000,000.
why: Whether threads or processes with shared memory: common data needs protection.

Q: A child is to write into a file, and not onto the screen. Where does `dup2` belong?
- [x] into the child, after `fork` and before `exec` :: Yes. There, your own code is running, but already in the new process.
- [ ] into the parent, before `fork` :: Then the output of the parent goes into the file, too.
- [ ] behind `exec` :: This line is never reached.
why: The table of open files survives `exec`.

Q: Which expression checks whether bit 3 is set in `flags`?
- [ ] `flags && (1u << 3)` :: This is true for every `flags` that is not 0.
- [x] `(flags & (1u << 3)) != 0` :: Yes.
- [ ] `flags | (1u << 3)` :: This sets the bit in the result.
why: `&` for bits, `&&` for yes and no. In this way, you also look at `revents` and `st_mode`.

Q: The server works on your computer. From another one, there is `Connection refused`. Why?
- [ ] The port needs `htons` :: Then it would not work on your computer either.
- [x] It listens with `INADDR_LOOPBACK`, so only for the computer itself :: Yes.
- [ ] TCP only works on one computer :: It was made for networks.
why: And before you open it to all: is there a protection?

Q: `malloc` returns memory. When is its content 0?
- [ ] always :: It contains anything.
- [ ] at the first call :: This often looks so, but nothing guarantees it.
- [x] never guaranteed, `calloc` does this :: Yes.
why: The same with fresh local variables. But memory from `mmap` with `MAP_ANONYMOUS` is always 0.

Q: A program does something every second with `sleep(1)` at the end of the loop. After a day, it is some minutes behind. What helps?
- [ ] `sleep(0.99)` :: `sleep` takes whole seconds, and the error would only be smaller.
- [ ] a higher priority :: The work still needs time.
- [x] sleeping until a calculated moment, with `TIMER_ABSTIME` :: Yes. Then the time for the work does not add up.
why: Until, not for.

Q: What does `perror` print if `pthread_create` has failed?
- [x] any reason, for example "Success" :: Yes. The function returns the error, and does not set `errno`.
- [ ] always the right reason :: It asks `errno`, and this has not been set.
- [ ] nothing :: It always prints something.
why: `strerror(error)` with the returned number.

Q: A visitor sends `target 21` and `.5\n` in two pieces. What must the server do with the first one?
- [ ] execute it :: Then the target would be 21.
- [ ] wait in `read` for the rest :: Then all others would stand still.
- [x] keep it in the buffer of this visitor, and go back to `poll` :: Yes. The rest is a new event.
why: TCP has no borders, and an event loop never waits anywhere else.

Q: Which of these is *not* possible with a `static` function in `server.c`?
- [ ] calling it in `server.c` :: That is what it is there for.
- [x] calling it by name from `commands.c` :: Yes, this is not possible. The name is only valid in its own file.
- [ ] handing its address to another module :: Possible, and the table of commands does exactly this in its own file.
why: `static` hides the name, and not the function itself.
```

## Summary [Core]

::: summary
- What must run must not depend on what would be nice to have.
- With `timerfd` and `signalfd`, clock and signals become descriptors. Then one `poll` is enough for everything.
- A server throws out visitors for whom it would have to wait.
- A test from outside starts the finished program, and talks to it like a stranger.
- Between programs: exit status, signals, pipes, files, shared memory, TCP or UDP, depending on what is to be said.

| Building block | Where it is in the solution |
|---|---|
| event loop | `server_run` in `server.c` |
| never wait when sending | `reply` |
| catching up lost minutes | `look_at_clock` |
| ending properly | `deal_with_signal`, `save` |
| test from outside | `test-server.c` |
| time limit for many programs | `collect_all` in `ex2.c` |
:::

Up to here, there was always an operating system below your program. It gave you memory, files, a clock and a network. In Part 16, all of this is gone. A small chip, a few hundred kilobytes of memory, and not even a `printf`. The first question is then: who actually calls `main`?
