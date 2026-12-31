# UDP sockets

This program sends three messages to port 47999 of your own computer. Nobody is waiting there:

```c file=nobody.c std=gnu17
#include <arpa/inet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    struct sockaddr_in to = {.sin_family = AF_INET, .sin_port = htons(47999)};
    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    if (fd == -1) {
        perror("socket");
        return 1;
    }
    to.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    for (int i = 1; i <= 3; i++) {
        ssize_t sent = sendto(fd, "hello", 5, 0, (struct sockaddr *)&to, sizeof to);

        printf("message %d: %zd bytes sent\n", i, sent);
    }
    close(fd);
    return 0;
}
```

```output for=nobody.c
message 1: 5 bytes sent
message 2: 5 bytes sent
message 3: 5 bytes sent
```

Three times success. `sendto` only reports that your own system has accepted the message. With TCP, the program would not have come so far: `connect` would have reported `Connection refused`. Here, there was no `connect`. The program has sent off its messages, and does not learn what becomes of them.

That sounds like a bad idea. Nevertheless, this is how computers ask for the addresses belonging to names, how they set their clocks, how voices are transmitted in phone calls, and how many games work. This chapter is about what one gains, and about what one has to do for it.

::: goals
- Send and receive single messages with UDP
- Say what TCP does for you, and UDP does not
- Build a message byte by byte, so that every computer understands it
- Notice lost messages, and ask again without flooding anybody
- Choose between TCP and UDP
:::

## Postcards in place of a phone call [Core]

TCP is a connection: a stream of bytes, complete and in order. **UDP** knows no connection. It only knows single messages, called **datagrams**. Each one has its address with it, and travels alone.

| | TCP | UDP |
|---|---|---|
| before sending | `connect` and `accept` | nothing |
| unit | a stream without borders | one message. One `sendto` is one `recvfrom` |
| can something be lost? | no, it is sent again | yes |
| order | as sent | can be different |
| can something arrive twice? | no | yes, rarely |
| too fast for the receiver | the sender is slowed down | messages are lost |
| one server, many clients | one descriptor for each | one descriptor for all |

::: mental-model The postcard
A phone call is TCP: you dial, somebody answers, and then you talk in turns. UDP is a postcard. You write the address on it, throw it into the box, and go on with your day. Perhaps it arrives tomorrow, perhaps only after the one that you send the day after, and perhaps never. Nobody tells you.

But each card is complete in itself. There is no half a postcard. And you can write to a hundred people without calling any of them.

**Where this breaks down:** a postcard needs days. A datagram needs milliseconds, and in a wired network at home, hardly any of them gets lost. This is just what is dangerous: during testing, everything seems to work.
:::

The two new functions carry the address with them:

- `sendto(fd, data, size, 0, &to, sizeof to)` sends one message to this address.
- `recvfrom(fd, buffer, size, 0, &from, &from_size)` waits for one message, and also writes down who has sent it. So you can answer. If this does not interest you, take `recv(fd, buffer, size, 0)`.

A receiver needs a fixed port, so `bind`. But no `listen` and no `accept`. This is a complete server that returns each message:

```c file=mirror.c std=gnu17 build-only
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>

int main(int argc, char *argv[])
{
    struct sockaddr_in here = {.sin_family = AF_INET};
    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    here.sin_port = htons((uint16_t)(argc == 2 ? atoi(argv[1]) : 0));
    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (fd == -1 || bind(fd, (struct sockaddr *)&here, sizeof here) == -1) {
        perror("mirror");
        return 1;
    }
    for (;;) {
        char data[1500];
        struct sockaddr_in from;
        socklen_t from_size = sizeof from;
        ssize_t got = recvfrom(fd, data, sizeof data, 0,
                               (struct sockaddr *)&from, &from_size);

        if (got >= 0) {
            sendto(fd, data, (size_t)got, 0, (struct sockaddr *)&from, from_size);
        }
    }
}
```

One descriptor and one loop serve all visitors at the same time. It needs no processes, no threads and no `accept`.

## Each message stays whole [Core]

With TCP, three `write` calls could arrive as one piece, because a stream has no borders between messages. With UDP, each message stays separate. But there is a trap when receiving:

```c file=borders.c std=gnu17
#include <arpa/inet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    struct sockaddr_in here = {.sin_family = AF_INET};      /* port 0: any */
    socklen_t size = sizeof here;
    int in = socket(AF_INET, SOCK_DGRAM, 0);
    int out = socket(AF_INET, SOCK_DGRAM, 0);
    char buffer[8];

    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (in == -1 || out == -1 || bind(in, (struct sockaddr *)&here, size) == -1
        || getsockname(in, (struct sockaddr *)&here, &size) == -1) {
        perror("borders");
        return 1;
    }
    sendto(out, "one", 3, 0, (struct sockaddr *)&here, size);
    sendto(out, "a long message", 14, 0, (struct sockaddr *)&here, size);
    sendto(out, "two", 3, 0, (struct sockaddr *)&here, size);
    for (int i = 0; i < 3; i++) {
        ssize_t got = recv(in, buffer, sizeof buffer, 0);

        printf("%zd: %.*s\n", got, (int)got, buffer);
    }
    close(in);
    close(out);
    return 0;
}
```

```output for=borders.c
3: one
8: a long m
3: two
```

The first and the third message are complete. The second one was too long for the buffer. With TCP, the rest would come with the next `read`. With UDP, **the rest is thrown away**, and nothing reports it. So the buffer must be large enough for the largest permitted message.

How large may a message be? The length is stored in 16 bits, and after subtracting the headers, at most 65,507 bytes remain. But a network packet normally only holds 1500 bytes, including the headers of all layers. A larger message is torn into several packets, and if one of them is lost, the whole message is lost. So stay below about 1200 bytes. This leaves some room for additional headers on the way.

## A message that everybody understands [Core]

A sensor is to report its temperature every second. What is in the message? It is tempting to simply send a structure:

```c
struct reading { uint8_t kind; uint32_t number; int16_t room; };
sendto(fd, &r, sizeof r, 0, ...);       /* do not do this */
```

You already know the two reasons against it from [Saving data that travels](09-19-saving-data-that-travels.md): the gaps between the members, and the order of the bytes. The other computer can have different ones. So one lays down each byte, and converts by hand:

```layers alt="The message has 8 bytes. Byte 0 is the version, byte 1 the kind, bytes 2 to 5 the running number, bytes 6 and 7 the temperature in tenths of a degree, all with the large end first."
**byte** | 0 | 1 | 2 to 5 | 6 to 7
**meaning** | version | sensor | running number | tenths of a degree
**example** | 1 | 7 | 0 0 1 44 | 0 197
```

```c file=reading.h
#ifndef READING_H
#define READING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { READING_SIZE = 8, READING_VERSION = 1 };

struct reading {
    uint8_t sensor;
    uint32_t number;            /* counts up with each message */
    int16_t room;               /* tenths of a degree */
};

void reading_pack(const struct reading *r, uint8_t bytes[READING_SIZE]);

/* false if the message has the wrong size or version. */
bool reading_unpack(struct reading *r, const uint8_t *bytes, size_t size);

#endif
```

```c file=reading.c std=gnu17 part
#include "reading.h"

void reading_pack(const struct reading *r, uint8_t bytes[READING_SIZE])
{
    uint16_t room = (uint16_t)r->room;

    bytes[0] = READING_VERSION;
    bytes[1] = r->sensor;
    bytes[2] = (uint8_t)(r->number >> 24);      /* the large end first */
    bytes[3] = (uint8_t)(r->number >> 16);
    bytes[4] = (uint8_t)(r->number >> 8);
    bytes[5] = (uint8_t)r->number;
    bytes[6] = (uint8_t)(room >> 8);
    bytes[7] = (uint8_t)room;
}

bool reading_unpack(struct reading *r, const uint8_t *bytes, size_t size)
{
    if (size != READING_SIZE || bytes[0] != READING_VERSION) {
        return false;
    }
    r->sensor = bytes[1];
    r->number = (uint32_t)bytes[2] << 24 | (uint32_t)bytes[3] << 16
                | (uint32_t)bytes[4] << 8 | bytes[5];
    r->room = (int16_t)(uint16_t)(bytes[6] << 8 | bytes[7]);
    return true;
}
```

These lines work on every computer in the same way, without `htons` and without asking which end comes first there. (Negative temperatures go through `uint16_t` in both directions, because shifting is only clean with unsigned numbers. The bits remain the same.) And `reading_unpack` checks first: everybody can send something to this port.

### The running number

With the number, the receiver notices what TCP would have repaired silently. Here is a receiver with three messages that arrive badly:

```c file=gaps.c std=gnu17 with="reading.c"
#include <stdio.h>
#include "reading.h"

int main(void)
{
    /* what arrives: 3 is missing, 5 came before 4, and 6 came twice */
    const uint32_t numbers[] = {1, 2, 5, 4, 6, 6, 7};
    uint32_t newest = 0;

    for (int i = 0; i < 7; i++) {
        uint8_t bytes[READING_SIZE];
        struct reading r = {.sensor = 7, .number = numbers[i], .room = 197};

        reading_pack(&r, bytes);                /* on the way through the network */
        if (!reading_unpack(&r, bytes, sizeof bytes)) {
            continue;
        }
        if (r.number <= newest) {
            printf("%u: old, ignored\n", (unsigned)r.number);
            continue;
        }
        if (r.number > newest + 1) {
            printf("%u: %u missing before it\n", (unsigned)r.number,
                   (unsigned)(r.number - newest - 1));
        } else {
            printf("%u: ok\n", (unsigned)r.number);
        }
        newest = r.number;
    }
    return 0;
}
```

```output for=gaps.c
1: ok
2: ok
5: 2 missing before it
4: old, ignored
6: ok
6: old, ignored
7: ok
```

For a temperature, this simple rule is enough: only the newest value counts. Message 4 comes late, and is thrown away, because 5 is already known. A lost value is not asked for again. In a second, there will be a better one.

(One small thing is missing: if the sensor is restarted, its number begins again at 1. A real protocol contains an additional number that changes with each start.)

## Asking again [Core]

With questions, it is different. If you ask a server for the time and no answer comes, there are three possibilities: the question was lost, or the answer was lost, or the server is off. You cannot tell which. The only help: wait for a while, and ask again. For this, `recv` needs a time limit. With `SO_RCVTIMEO`, it returns -1 when the time is over. (`tv_usec` in the structure means microseconds.)

```c file=again.c std=gnu17
#include <arpa/inet.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

enum { ATTEMPTS = 5 };

/* A bad server: it ignores the first two questions. */
static void bad_server(int fd)
{
    for (int i = 1; i <= 3; i++) {
        char question[20];
        struct sockaddr_in from;
        socklen_t size = sizeof from;

        if (recvfrom(fd, question, sizeof question, 0, (struct sockaddr *)&from, &size) >= 0
            && i == 3) {
            sendto(fd, "12:30", 5, 0, (struct sockaddr *)&from, size);
        }
    }
}

/* Asks up to ATTEMPTS times, and waits twice as long each time. */
static bool ask(int fd, const struct sockaddr_in *server, char answer[20])
{
    int wait_ms = 50;

    for (int i = 1; i <= ATTEMPTS; i++) {
        struct timeval limit = {.tv_sec = wait_ms / 1000,
                                .tv_usec = wait_ms % 1000 * 1000};

        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
        sendto(fd, "time?", 5, 0, (const struct sockaddr *)server, sizeof *server);

        ssize_t got = recv(fd, answer, 19, 0);

        if (got >= 0) {
            answer[got] = '\0';
            return true;
        }
        printf("no answer after %d ms\n", wait_ms);
        wait_ms *= 2;
    }
    return false;
}

int main(void)
{
    struct sockaddr_in here = {.sin_family = AF_INET};
    socklen_t size = sizeof here;
    int server = socket(AF_INET, SOCK_DGRAM, 0);
    char answer[20] = "";

    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (server == -1 || bind(server, (struct sockaddr *)&here, size) == -1
        || getsockname(server, (struct sockaddr *)&here, &size) == -1) {
        perror("again");
        return 1;
    }
    fflush(stdout);
    if (fork() == 0) {
        bad_server(server);
        _exit(0);
    }
    close(server);

    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    printf("%s\n", fd != -1 && ask(fd, &here, answer) ? answer : "given up");
    close(fd);
    wait(NULL);
    return 0;
}
```

```output for=again.c
no answer after 50 ms
no answer after 100 ms
12:30
```

Three rules are hidden in `ask`, and all of them are important:

- **A time limit.** Without it, `recv` waits for ever after a single lost message.
- **An end.** After five attempts, it gives up, and tells the caller.
- **Longer and longer pauses.** That is why the time limit is set anew in each round here. The next story shows the reason.

::: bug-story Half a million routers ask for the time
On the morning of 14 May 2003, the network of the University of Wisconsin in the United States became slow. Hundreds of thousands of small packets per second were arriving. All of them went to one computer, the university's public time server. The administrators thought of an attack, and blocked the packets. They expected it to be over after some hours. But a month later, there were even more.

What was behind it was not an attacker. The packets came from ordinary homes: from cheap routers of the maker Netgear. Such a router has no clock of its own, so it asks a time server over UDP. In its software, there were two mistakes.

First, the address of the university's server was fixed in the program, without asking the university. Second, if no answer came, the router asked again after *one second*. And again, and again, without ever giving up or waiting longer.

As long as the server answered, nobody noticed anything. But when the administrators blocked the packets, no router got an answer any more. So now each of them asked every second. The protection had made the flood larger. The maker had built more than 700,000 of these devices, and nobody could simply switch them off, because they stood in living rooms.

Double the pause after each failure, up to one hour or one day, and add a random part, so that not all devices ask at the same moment:

```c
if (wait_ms < 3600000) {
    wait_ms *= 2;                       /* up to about one hour */
}
pause_ms = wait_ms + rand() % (wait_ms / 2 + 1);
```

(Each device needs a different start value for `srand`, for example its serial number.)
:::

```quiz
Q: A client sends "press the light switch" over UDP, gets no answer, and sends it again. What can happen?
- [ ] nothing, the second message is recognised as a repetition :: UDP does not recognise anything.
- [x] The light goes on, and off again at once :: Yes. Perhaps only the *answer* was lost, and both questions arrived.
- [ ] The server reports an error :: To it, these are two normal questions.
why: Build questions so that repeating does no harm: "light on", and not "press the switch". Or give each question a number.
```

## Which one do I take? [Core]

| Take TCP | Take UDP |
|---|---|
| nothing may be missing: files, web pages, orders | only the newest value counts: sensors, positions, voice |
| large amounts of data | short question, short answer: names, time |
| you are not sure | one message to many receivers at once |

The third line on the left is meant seriously. If you notice that you are building numbers, confirmations, repetitions and order into your UDP program, then you are building TCP again, and TCP can do it better.

::: mistake It works on my computer
**What you see:** your UDP program runs perfectly for days on your computer. At the customer's, values are missing, or the program hangs.

**Why:** on one computer, hardly any message is lost, and none overtakes another one. In a wireless network, 1 of 100 is quite normal.

**How to avoid it:** build a bad network for your tests. On Linux, one command is enough: `sudo tc qdisc add dev lo root netem loss 10% delay 50ms`. From then on, about one of ten packets on your own computer is lost by chance, and the others arrive later. (`lo` is the name for the connection of the computer with itself.) With TCP, this happens as well, but TCP repairs it. `sudo tc qdisc del dev lo root` removes it again. Or your test program throws away some messages itself, as `bad_server` does.
:::

::: tip Watch what is really being sent
The program *Wireshark* shows each packet in the network, with all its bytes, and explains many protocols. In the terminal, `sudo tcpdump -i lo -X udp port 47101` does the same. For your own protocols, this is as useful as a debugger.
:::

::: in-firmware Small devices love UDP
A TCP connection needs a state machine, timers and buffers on both sides. For UDP, an address and a buffer are enough. That is why devices with little memory often use it: for finding each other in the network, for measured values, or with the protocol CoAP, a kind of small web for sensors. A boot loader that fetches its program from the network usually does so with TFTP, over UDP: number, 512 bytes of data, confirmation, next number. You could write that now.
:::

::: wondering Why is it called "connectionless" if I get an answer?
Because neither the network nor the kernel remembers that the two have anything to do with each other. The answer is simply another postcard, in the opposite direction. The server has read the address of the sender from the card.
:::

## To all at once, and connect without a connection [Deeper]

**Broadcast.** A device that is new in the network does not know anybody. So it sends to an address that means "everybody here", and waits to see who answers. So that nobody does this by mistake, one has to switch on the option `SO_BROADCAST` first. The program tries it once without and once with it. It uses `127.255.255.255`, which means "all addresses beginning with 127", so all of them are your own computer:

```c file=everybody.c std=gnu17
#include <arpa/inet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    struct sockaddr_in here = {.sin_family = AF_INET};
    socklen_t size = sizeof here;
    int in = socket(AF_INET, SOCK_DGRAM, 0);
    int out = socket(AF_INET, SOCK_DGRAM, 0);
    int yes = 1;
    char text[50];

    here.sin_addr.s_addr = htonl(INADDR_ANY);
    if (in == -1 || out == -1 || bind(in, (struct sockaddr *)&here, size) == -1
        || getsockname(in, (struct sockaddr *)&here, &size) == -1) {
        perror("everybody");
        return 1;
    }
    inet_pton(AF_INET, "127.255.255.255", &here.sin_addr);  /* all in 127.x.x.x */
    if (sendto(out, "x", 1, 0, (struct sockaddr *)&here, size) == -1) {
        perror("without permission");
    }
    setsockopt(out, SOL_SOCKET, SO_BROADCAST, &yes, sizeof yes);
    sendto(out, "who is here?", 12, 0, (struct sockaddr *)&here, size);

    ssize_t got = recv(in, text, sizeof text, 0);

    printf("received: %.*s\n", (int)got, text);
    close(in);
    close(out);
    return 0;
}
```

```output for=everybody.c
without permission: Permission denied
received: who is here?
```

In a real network, one uses `255.255.255.255`. This reaches all devices that are connected to the same router, and goes no further. With **multicast**, only those devices get the message that have asked for it beforehand, by joining a group (with `setsockopt` and `IP_ADD_MEMBERSHIP`). Printers and loudspeakers in your home are found like this.

**`connect` with UDP** sends nothing. It only tells the kernel: "this descriptor always means this address". Afterwards, `send` and `recv` are enough, and messages from strangers are filtered out. In addition, one learns a little more. If nobody is waiting on a port, the kernel of the other computer usually sends back a short error message, on a way of its own beside UDP. Without `connect`, as in the program at the beginning, your kernel does not know for whom it is meant, and does not tell you. With `connect`, the *next* call reports `Connection refused`.

## In the depths of the network [Expert]

- **The receive buffer is limited.** If messages come faster than you fetch them, the kernel silently throws the new ones away. `SO_RCVBUF` makes the buffer larger, and `recvmmsg` fetches many messages with one system call. `nstat -az UdpRcvbufErrors` shows how many were lost.
- **The sender address can be forged.** UDP does not check it. So attackers send small questions with the address of their victim, and the servers send large answers to the victim. For this reason, a public server must never give a long answer to a short question of a stranger.
- **`MSG_TRUNC`** as an option for `recv` returns the real length of the message, even if it was cut off. So you can notice it.
- **Checksum:** each datagram has a simple checksum with 16 bits. It finds most transmission errors, but not all of them. Important data needs one of its own.
- **Encryption** exists for UDP, too: DTLS. And the newest version of the web protocol, HTTP/3, runs over UDP. It builds its own improved form of TCP there (QUIC), which was not possible in the kernel of all computers in the world.
- **An empty datagram** with 0 bytes is permitted. So `recv` returning 0 does *not* mean the end here.

## Exercises [Core]

::: exercise 1 What arrives?
Three messages, and a buffer that is sometimes too small. What does the program print?

```c file=ex1.c std=gnu17
#include <arpa/inet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    struct sockaddr_in here = {.sin_family = AF_INET};
    socklen_t size = sizeof here;
    int in = socket(AF_INET, SOCK_DGRAM, 0);
    int out = socket(AF_INET, SOCK_DGRAM, 0);
    char buffer[10];

    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (in == -1 || out == -1 || bind(in, (struct sockaddr *)&here, size) == -1
        || getsockname(in, (struct sockaddr *)&here, &size) == -1) {
        return 1;
    }
    sendto(out, "abcdef", 6, 0, (struct sockaddr *)&here, size);
    sendto(out, "", 0, 0, (struct sockaddr *)&here, size);
    sendto(out, "xyz", 3, 0, (struct sockaddr *)&here, size);

    printf("%zd\n", recv(in, buffer, 4, 0));
    printf("%zd\n", recv(in, buffer, 4, 0));
    printf("%zd\n", recv(in, buffer, 10, 0));
    printf("%.3s\n", buffer);
    close(in);
    close(out);
    return 0;
}
```

What would be printed if this were a TCP connection, or a pipe?

::: hint
Each `recv` takes exactly one message, no matter how much of it fits.
:::

::: solution
```output for=ex1.c
4
0
3
xyz
```

`ef` is lost for ever. The empty message is a real message, and `recv` returns 0. The third `recv` gets `xyz`.

With a pipe: 4 (`abcd`), 4 (`efxy`), 1 (`z`). There are no borders, nothing is lost, and the empty message does not exist.
:::
:::

::: exercise 2 Pack and unpack
A device sends its state in 5 bytes: byte 0 is the number of the device, bytes 1 and 2 the voltage in millivolts, bytes 3 and 4 the current in milliamperes. In both cases, the large end comes first. The current can be negative (the battery is being charged). Complete both functions.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct state {
    uint8_t device;
    uint16_t voltage;
    int16_t current;
};

static void pack(const struct state *s, uint8_t bytes[5])
{
    /* TODO */
    (void)s;
    for (int i = 0; i < 5; i++) {
        bytes[i] = 0;
    }
}

static bool unpack(struct state *s, const uint8_t *bytes, size_t size)
{
    /* TODO */
    (void)s;
    (void)bytes;
    return size == 5;
}

int main(void)
{
    struct state s = {.device = 3, .voltage = 3700, .current = -250};
    struct state copy = {0};
    uint8_t bytes[5];

    pack(&s, bytes);
    for (int i = 0; i < 5; i++) {
        printf("%02x ", bytes[i]);
    }
    printf("\n");
    if (unpack(&copy, bytes, sizeof bytes)) {
        printf("%d %u %d\n", copy.device, copy.voltage, copy.current);
    }
    printf("%s\n", unpack(&copy, bytes, 4) ? "accepted" : "refused");
    return 0;
}
```

::: hint
For the negative number: first convert to `uint16_t`, and then shift.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct state {
    uint8_t device;
    uint16_t voltage;
    int16_t current;
};

static void pack(const struct state *s, uint8_t bytes[5])
{
    uint16_t current = (uint16_t)s->current;

    bytes[0] = s->device;
    bytes[1] = (uint8_t)(s->voltage >> 8);
    bytes[2] = (uint8_t)s->voltage;
    bytes[3] = (uint8_t)(current >> 8);
    bytes[4] = (uint8_t)current;
}

static bool unpack(struct state *s, const uint8_t *bytes, size_t size)
{
    if (size != 5) {
        return false;
    }
    s->device = bytes[0];
    s->voltage = (uint16_t)(bytes[1] << 8 | bytes[2]);
    s->current = (int16_t)(uint16_t)(bytes[3] << 8 | bytes[4]);
    return true;
}

int main(void)
{
    struct state s = {.device = 3, .voltage = 3700, .current = -250};
    struct state copy = {0};
    uint8_t bytes[5];

    pack(&s, bytes);
    for (int i = 0; i < 5; i++) {
        printf("%02x ", bytes[i]);
    }
    printf("\n");
    if (unpack(&copy, bytes, sizeof bytes)) {
        printf("%d %u %d\n", copy.device, copy.voltage, copy.current);
    }
    printf("%s\n", unpack(&copy, bytes, 4) ? "accepted" : "refused");
    return 0;
}
```

```output for=ex2.c
03 0e 74 ff 06
3 3700 -250
refused
```

3700 is 0x0e74, and -250 as 16 bits is 0xff06.
:::
:::

::: exercise 3 It waits and waits
This client asks a server which happens to lose the first question. The client hangs. Repair it: it should wait at most 100 milliseconds for each answer, and ask at most 3 times. The output is then `attempt 2: 21 degrees`.

```c file=ex3-start.c std=gnu17 starter
#include <arpa/inet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

static void server(int fd)
{
    char question[10];
    struct sockaddr_in from;
    socklen_t size = sizeof from;

    recvfrom(fd, question, sizeof question, 0, NULL, NULL);     /* lost */
    recvfrom(fd, question, sizeof question, 0, (struct sockaddr *)&from, &size);
    sendto(fd, "21 degrees", 10, 0, (struct sockaddr *)&from, size);
}

int main(void)
{
    struct sockaddr_in here = {.sin_family = AF_INET};
    socklen_t size = sizeof here;
    int door = socket(AF_INET, SOCK_DGRAM, 0);
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    char answer[50];

    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (door == -1 || fd == -1 || bind(door, (struct sockaddr *)&here, size) == -1
        || getsockname(door, (struct sockaddr *)&here, &size) == -1) {
        return 1;
    }
    if (fork() == 0) {
        server(door);
        _exit(0);
    }

    sendto(fd, "?", 1, 0, (struct sockaddr *)&here, size);

    ssize_t got = recv(fd, answer, sizeof answer, 0);

    printf("attempt 1: %.*s\n", (int)got, answer);
    wait(NULL);
    return 0;
}
```

::: hint
`SO_RCVTIMEO` needs to be set only once. Both `sendto` and `recv` belong into the loop.
:::

::: solution
```c file=ex3.c std=gnu17
#include <arpa/inet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

static void server(int fd)
{
    char question[10];
    struct sockaddr_in from;
    socklen_t size = sizeof from;

    recvfrom(fd, question, sizeof question, 0, NULL, NULL);     /* lost */
    recvfrom(fd, question, sizeof question, 0, (struct sockaddr *)&from, &size);
    sendto(fd, "21 degrees", 10, 0, (struct sockaddr *)&from, size);
}

int main(void)
{
    struct sockaddr_in here = {.sin_family = AF_INET};
    struct timeval limit = {.tv_usec = 100000};
    socklen_t size = sizeof here;
    int door = socket(AF_INET, SOCK_DGRAM, 0);
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    char answer[50];

    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (door == -1 || fd == -1 || bind(door, (struct sockaddr *)&here, size) == -1
        || getsockname(door, (struct sockaddr *)&here, &size) == -1) {
        return 1;
    }
    if (fork() == 0) {
        server(door);
        _exit(0);
    }
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);

    ssize_t got = -1;

    for (int i = 1; i <= 3 && got == -1; i++) {
        sendto(fd, "?", 1, 0, (struct sockaddr *)&here, size);
        got = recv(fd, answer, sizeof answer, 0);
        if (got != -1) {
            printf("attempt %d: %.*s\n", i, (int)got, answer);
        }
    }
    if (got == -1) {
        printf("no answer\n");
    }
    wait(NULL);
    return 0;
}
```

```output for=ex3.c
attempt 2: 21 degrees
```
:::
:::

::: exercise 4 The quality of a connection
Write `ex4.c`. It reads the running numbers of received messages from standard input, in the order of their arrival, as whole numbers from 1 to 1,000,000. The sender has begun with 1. At the end, it prints four lines: `received N` (all of them, also double ones), `lost N` (numbers between 1 and the largest received one that never came), `double N` (repetitions), and `late N` (numbers that came for the first time, but after a larger one). At the first input that is not such a number (`scanf` does not return 1, or the number is outside of this range), reading ends.

For `1 2 5 4 6 6 8`, it is: received 7, lost 2 (3 and 7), double 1, late 1 (the 4).

::: hint
One bit or one `bool` for each number says whether it has already come.
:::

::: solution
```c file=ex4.c std=gnu17 input="1 2 5 4 6 6 8\n"
#include <stdbool.h>
#include <stdio.h>

enum { LARGEST = 1000000 };

int main(void)
{
    static bool seen[LARGEST + 1];
    int received = 0;
    int twice = 0;
    int late = 0;
    int newest = 0;
    int number = 0;

    while (scanf("%d", &number) == 1 && number >= 1 && number <= LARGEST) {
        received++;
        if (seen[number]) {
            twice++;
            continue;
        }
        seen[number] = true;
        if (number < newest) {
            late++;
        } else {
            newest = number;
        }
    }
    printf("received %d\n", received);
    printf("lost %d\n", newest - (received - twice));
    printf("double %d\n", twice);
    printf("late %d\n", late);
    return 0;
}
```

```output for=ex4.c
1 2 5 4 6 6 8
received 7
lost 2
double 1
late 1
```

```output for=ex4.c input="3 2 1 1\n"
3 2 1 1
received 4
lost 0
double 1
late 2
```

```output for=ex4.c input="\n"

received 0
lost 0
double 0
late 0
```

No loop is needed for the lost ones: of the numbers from 1 to `newest`, exactly `received - twice` different ones have come.

One case remains invisible: if the *last* messages are lost, the receiver cannot know it.
:::
:::

::: challenge 5 Safe in spite of everything
Write `ex5.c`. It transfers a text safely over a bad UDP connection. The text comes as an argument, at most 1000 characters. The parent sends it to a child in pieces of 4 characters. The connection loses every third message, in *both* directions: count the messages in a function of your own for sending, and simply do not send every third one. Each process counts for itself. (So that both know each other, create and connect two sockets *before* `fork`. The parent uses one of them, the child the other one.)

The method is called *stop and wait*: each piece has a number (one byte, 0 to 255, and then 0 again). The receiver confirms each number that it gets. The sender sends the next piece only when the present one has been confirmed. After 20 milliseconds without a confirmation, it sends the piece again. An empty piece, with nothing but its number, means the end.

At the end, the child prints `received: TEXT`, and the parent `N messages for M pieces`. N is the number of attempts to send, M the number of pieces including the empty one. Without exactly one argument, or with too long a text: `Usage: ex5 TEXT` on stderr and 2.

::: hint
If a confirmation is lost, a piece arrives twice. The receiver recognises it by its number. It must *not* add it to the text a second time, but it *must* confirm it again.
:::

::: hint
At the end, the last confirmation can be lost. Then the parent sends the empty piece again, but the child must still be there to answer. So after the end, the child stays for a while, for example 200 milliseconds, and answers everything that still comes.
:::

::: solution
```c file=ex5.c std=gnu17 args="'Hello over a bad line'"
#include <arpa/inet.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

enum { PIECE = 4, MOST = 1000, LOSE = 3 };

/* Like send, but every third message is lost. */
static void bad_send(int fd, const void *data, size_t size)
{
    static int count = 0;

    count++;
    if (count % LOSE != 0) {
        send(fd, data, size, 0);
    }
}

static void set_limit(int fd, int ms)
{
    struct timeval limit = {.tv_sec = ms / 1000, .tv_usec = ms % 1000 * 1000};

    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
}

/* Two sockets that are connected with each other. */
static bool make_pair(int fds[2])
{
    struct sockaddr_in a[2];
    socklen_t size = sizeof a[0];

    for (int i = 0; i < 2; i++) {
        a[i] = (struct sockaddr_in){.sin_family = AF_INET};
        a[i].sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        fds[i] = socket(AF_INET, SOCK_DGRAM, 0);
        if (fds[i] == -1 || bind(fds[i], (struct sockaddr *)&a[i], size) == -1
            || getsockname(fds[i], (struct sockaddr *)&a[i], &size) == -1) {
            return false;
        }
    }
    return connect(fds[0], (struct sockaddr *)&a[1], size) == 0
           && connect(fds[1], (struct sockaddr *)&a[0], size) == 0;
}

static void receive_text(int fd)
{
    char text[MOST + 1] = "";
    size_t length = 0;
    uint8_t expected = 0;
    bool finished = false;
    uint8_t m[1 + PIECE];
    ssize_t got = 0;

    set_limit(fd, 5000);
    while ((got = recv(fd, m, sizeof m, 0)) >= 1) {
        bad_send(fd, m, 1);                     /* confirm, also a second time */
        if (finished || m[0] != expected) {
            continue;                           /* we already have this one */
        }
        expected++;
        if (got == 1) {
            finished = true;
            set_limit(fd, 200);                 /* stay for a while */
        } else if (length + (size_t)got - 1 <= MOST) {
            memcpy(text + length, m + 1, (size_t)got - 1);
            length += (size_t)got - 1;
        }
    }
    printf("received: %.*s\n", (int)length, text);
    fflush(stdout);
}

/* Sends until it is confirmed. Returns the number of attempts. */
static int send_piece(int fd, uint8_t number, const char *data, size_t size)
{
    uint8_t m[1 + PIECE] = {number};
    int attempts = 0;

    memcpy(m + 1, data, size);
    for (;;) {
        uint8_t answer = 0;

        bad_send(fd, m, 1 + size);
        attempts++;
        while (recv(fd, &answer, 1, 0) == 1) {
            if (answer == number) {
                return attempts;
            }
        }
    }
}

int main(int argc, char *argv[])
{
    int fds[2];

    if (argc != 2 || strlen(argv[1]) > MOST) {
        fprintf(stderr, "Usage: ex5 TEXT\n");
        return 2;
    }
    if (!make_pair(fds)) {
        perror("ex5");
        return 1;
    }

    pid_t child = fork();

    if (child == -1) {
        perror("ex5");
        return 1;
    }
    if (child == 0) {
        close(fds[0]);
        receive_text(fds[1]);
        _exit(0);
    }
    close(fds[1]);
    set_limit(fds[0], 20);

    const char *text = argv[1];
    size_t left = strlen(text);
    int messages = 0;
    int pieces = 0;
    uint8_t number = 0;
    size_t size = 0;

    do {
        size = left < PIECE ? left : PIECE;
        messages += send_piece(fds[0], number, text, size);
        number++;
        pieces++;
        text += size;
        left -= size;
    } while (size > 0);
    waitpid(child, NULL, 0);
    printf("%d messages for %d pieces\n", messages, pieces);
    close(fds[0]);
    return 0;
}
```

```output for=ex5.c
received: Hello over a bad line
14 messages for 7 pieces
```

```output for=ex5.c args="''"
received:
1 messages for 1 pieces
```

```output for=ex5.c args="" exit=2
Usage: ex5 TEXT
```

That is the core of TCP. The real one sends many pieces before the first confirmation comes, otherwise it would be very slow: over a line with 50 milliseconds there and back, stop and wait manages only 20 pieces per second.

One weakness remains: if the child dies, `send_piece` repeats for ever. A real program would give up after a certain number of attempts.
:::
:::

## Quiz [Core]

```quiz
Q: `sendto` returns 100. What do you know?
- [ ] The receiver has got 100 bytes :: Perhaps there is no receiver at all.
- [ ] The other computer is switched on :: UDP does not check this.
- [x] The kernel has accepted a message with 100 bytes :: Yes, and nothing more.
why: Whoever needs certainty must have an answer sent.

Q: A message with 300 bytes arrives, and your buffer has 100. What happens?
- [x] You get 100 bytes, and the rest is lost :: Yes. The next `recv` delivers the next message.
- [ ] The rest comes with the next `recv` :: This would be so with TCP.
- [ ] `recv` returns -1 :: It returns 100, as if everything were fine.
why: One `recv` is one message, whole or cut off.

Q: Your device gets no answer from its server. What is the best way to go on?
- [ ] ask again at once, as fast as possible :: Then 700,000 devices do the same.
- [x] ask again with longer and longer, slightly random pauses :: Yes. And at some time give up or report it.
- [ ] never ask again :: A single lost message would be enough to stop the device.
why: A server that is overloaded does not recover if everybody asks more often.

Q: Why does each message of the sensor contain a running number?
- [ ] UDP needs it for the order :: UDP does not look at it.
- [ ] so that the message is longer :: Shorter is better.
- [x] so that the receiver notices gaps, repetitions and old values :: Yes. Otherwise, all messages look the same.
why: What TCP does silently, you do yourself here, as far as you need it.

Q: You are to transfer a file of 5 MB, completely. What do you take?
- [ ] UDP with a large buffer :: A message has at most 65,507 bytes, and may be lost.
- [ ] UDP with running numbers :: You would notice that something is missing, but not get it.
- [x] TCP :: Yes. Order, completeness and speed control are already there.
why: Do not build TCP again.
```

::: summary
- UDP sends single messages without a connection. Each one arrives as a whole, or not at all, or late, or twice.
- One `sendto` is one `recvfrom`. If the buffer is too small, the rest is lost.
- Lay down each byte of a message, with a version and a running number. Never send a structure directly.
- Asking needs a time limit, an end, and pauses that get longer.
- If nothing may be missing, take TCP.

| Task | Code |
|---|---|
| create a UDP socket | `socket(AF_INET, SOCK_DGRAM, 0)` |
| receive on a port | `bind`, then `recvfrom` |
| send | `sendto(fd, data, size, 0, (struct sockaddr *)&to, sizeof to)` |
| time limit | `setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit)` |
| always the same partner | `connect`, then `send` and `recv` |
| to all in the network | `SO_BROADCAST`, `255.255.255.255` |
| largest useful message | about 1200 bytes |
:::

In this chapter, a program could only wait for one thing at a time: for a message, *or* for an input, *or* for a certain moment. But what if a server is to listen to a hundred visitors, the keyboard and the clock at the same time, without a hundred threads? One single system call can do that: [Waiting for many things](15-11-waiting-for-many-things.md).
