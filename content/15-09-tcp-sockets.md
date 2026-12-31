# TCP sockets

In 1991, about fifteen people were doing research on computer networks at the University of Cambridge in England. They had one coffee machine between them. It stood in a corridor, just outside a laboratory called the Trojan Room.

Some of them worked on other floors. When they wanted coffee, they had to climb several flights of stairs. Often, they stood before an empty pot, because the people from the Trojan Room had been faster.

So two of them built something. They pointed a camera at the coffee machine, and connected it to a computer that was not being used. Paul Jardetzky wrote a program for this computer, which took a picture every few seconds. Quentin Stafford-Fraser wrote a second program that everybody could start at their own desk. It connected to the first one over the network, fetched the picture, and showed it in a corner of the screen, very small, in grey. From now on, everybody could see whether it was worth walking there.

Two years later, the picture was connected to the still young World Wide Web, and people from all over the world looked at a coffee pot. It is regarded as the first webcam.

Two programs: one that has something, and waits for questions. And one that asks. The first is called a **server**, the second a **client**. Nearly everything on the internet still works like this today, and in this chapter, you will write both. About coffee, of course.

::: goals
- Say what an address and a port are
- Write a client: `socket`, `connect`
- Write a server: `socket`, `bind`, `listen`, `accept`
- Convert numbers into network byte order, and say why
- Agree on messages, and survive visitors who do not keep to the rules
:::

## Address and port [Core]

To talk to a program on another computer, you need two things:

- the **IP address** of the computer, for example `192.168.1.20`. These are 4 bytes, written as four numbers from 0 to 255.
- the **port**: a number from 1 to 65535. (0 has a special meaning: "choose a free one for me".) Many programs are running on one computer, and the port says which of them is meant.

It is like a large house: the address leads to the house, and the port is the number of the flat.

| Port | Usual for |
|---|---|
| 22 | logging in from a distance (SSH) |
| 80, 443 | web pages, without and with encryption |
| all from 1 to 1023 | reserved for known services: on Linux, normally only the administrator may offer something here |
| from 1024 on | free for your programs |

One address is special: `127.0.0.1`, also called `localhost`. It always means "this computer itself". So one can try out client and server without any network.

How do the bytes get there? A network only transports small packets. Packets can get lost, arrive twice, or overtake each other. **TCP** repairs all that: it numbers the bytes, sends lost ones again, and puts them in order. At the end, a connection is there that behaves like two pipes, one for each direction. You already know everything that follows from this: **a stream without borders**.

## The client [Core]

A connection end is called a **socket**. In your program, it is a file descriptor. So after connecting, you use `read`, `write` and `close`, as always.

The client needs only two new functions:

```c
int fd = socket(AF_INET, SOCK_STREAM, 0);               /* a TCP socket */
connect(fd, (struct sockaddr *)&address, sizeof address);
```

`AF_INET` stands for addresses with 4 bytes, and `SOCK_STREAM` for a stream. The 0 means "the usual protocol for this", and this is TCP. The address stands in a structure, and `inet_pton` converts it from text into its 4 bytes. It returns 1 if this has worked:

```c
struct sockaddr_in address = {.sin_family = AF_INET};

address.sin_port = htons(5000);                         /* see below */
inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);     /* text to 4 bytes */
```

The cast to `struct sockaddr *` is necessary, because there are several kinds of addresses, and `connect` accepts all of them. The first member always says which kind it is. (Today, one would take a `void *` for this. But these functions are older than `void *`.)

### Why htons?

The port 5000 consists of two bytes: 0x13 and 0x88. Which one is sent first? On your computer, the *small* end, the byte with the lowest value, stands first in memory: 0x88 ([Bytes behind the values](13-03-bytes-behind-the-values.md)). The internet has decided otherwise: the *large* end first, so 0x13. This is called **network byte order**. `htons` means "host to network, short", so from your computer to the network, for a number with 16 bits.

```c file=order.c std=gnu17
#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void show(const char *name, uint16_t port)
{
    unsigned char bytes[2];

    memcpy(bytes, &port, sizeof bytes);
    printf("%-12s %02x %02x\n", name, bytes[0], bytes[1]);
}

int main(void)
{
    show("5000", 5000);
    show("htons(5000)", htons(5000));
    printf("without htons, 5000 becomes port %u\n", (unsigned)ntohs(5000));
    return 0;
}
```

```output for=order.c
5000         88 13
htons(5000)  13 88
without htons, 5000 becomes port 34835
```

If you forget `htons`, there is no error message. The server simply waits on port 34835, and nobody finds it. There are four of these functions: `htons` and `ntohs` for 16 bits, `htonl` and `ntohl` for 32 bits. On a computer with the large end first, they do nothing. So always write them, and your program is right everywhere.

## The server [Core]

A server has more to do. It needs *two* kinds of sockets: one on which it waits for visitors, and one for each conversation.

```flow alt="Server: socket, bind to a port, listen, accept waits for a visitor and returns a new descriptor, read and write, close, back to accept. The client connects to it."
`socket` -> `bind`: take the port -> `listen`: open the door -> `accept`: wait for a visitor -> `read` and `write` with the visitor -> `close` the visitor -> `accept`: wait for a visitor
```

- **`bind`** connects the socket with a port. If another program already has it, there is an error.
- **`listen`** says: from now on, visitors may come. The second argument says how many may wait in the queue.
- **`accept`** waits until somebody comes, and then returns a *new* descriptor. It belongs to this one conversation. (The two other arguments can receive the address of the visitor. `NULL` means that we are not interested.) The old one remains open for the next visitor.

::: mental-model The telephone at the reception
`socket` buys a telephone. `bind` gives it a number, `listen` switches the bell on. `accept` picks up as soon as it rings, and passes the call on to a *second* telephone at which the conversation takes place. So the first one is free again for the next caller.

The client buys a telephone, too, but it does not need a fixed number. It just calls: `connect`.

**Where this breaks down:** on the telephone, you hear whether the other person is still there. With TCP, silence says nothing. If somebody pulls the cable out of the other computer, your `read` may wait for hours.
:::

We put these steps into a small module, so that they do not have to be written again each time:

```c file=net.h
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

```c file=net.c std=gnu17 part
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

Some lines in it need an explanation:

- **`send` with `MSG_NOSIGNAL`** is `write` with an option. Without it, `SIGPIPE` would end your whole server as soon as a visitor hangs up too early. ([Pipes](15-05-pipes.md)) Now there is only an error, and the server goes on.
- **`setsockopt`** switches on an option of a socket. The arguments: the socket, the group of options (`SOL_SOCKET` for the general ones), the option, and the address and size of the wanted value. Here, the value is an `int` with 1, for "on". **`SO_REUSEADDR`** permits the port to be taken again at once after a restart. More about this under the mistakes.
- **`getsockname`** is the opposite of `bind`: it writes the address of a socket into the structure. `socklen_t` is an integer type for the size of addresses. One passes it by address, because the function also reports how much it has written.
- **`read_line`** returns `false` if a line is too long. Then the server ends the conversation. It would be wrong to deliver the first 99 characters, and the rest as if it were a second line.
- **`INADDR_LOOPBACK`** means: only programs on this computer can connect. `INADDR_ANY` opens the door to everybody in the network. Begin with the first one, and open the door only if you really want to.

## The coffee server [Core]

Client and server have to agree on what they say. Such an agreement is called a **protocol**. Ours fits into three lines:

- Each message is a line, and ends with `\n`.
- The client sends `level?`, and the server answers with `N cups`. Or the client sends `take`, and the server answers `enjoy` or `empty`.
- To everything else, the server answers `what?`. When the client closes the connection, the conversation is over.

```c file=coffee.c std=gnu17 build-only with="net.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

enum { LINE = 100 };

static int cups = 2;

/* One conversation, until the visitor hangs up. */
static void serve(int visitor)
{
    char line[LINE];
    char answer[LINE];

    while (read_line(visitor, line, sizeof line)) {
        if (strcmp(line, "level?") == 0) {
            snprintf(answer, sizeof answer, "%d cups\n", cups);
        } else if (strcmp(line, "take") == 0 && cups > 0) {
            cups--;
            snprintf(answer, sizeof answer, "enjoy\n");
        } else if (strcmp(line, "take") == 0) {
            snprintf(answer, sizeof answer, "empty\n");
        } else {
            snprintf(answer, sizeof answer, "what?\n");
        }
        if (!send_all(visitor, answer, strlen(answer))) {
            return;
        }
    }
}

int main(int argc, char *argv[])
{
    int port = argc == 2 ? atoi(argv[1]) : 0;
    int door = port >= 1 && port <= 65535 ? tcp_listen((uint16_t)port, false) : -1;

    if (door == -1) {
        perror("coffee");
        return 1;
    }
    for (;;) {
        int visitor = accept(door, NULL, NULL);

        if (visitor == -1) {
            continue;                   /* somebody hung up while waiting */
        }
        serve(visitor);
        close(visitor);
    }
}
```

The client sends each of its arguments as a line, and prints the answer:

```c file=ask.c std=gnu17 build-only with="net.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "net.h"

int main(int argc, char *argv[])
{
    char answer[100];

    if (argc < 4) {
        fprintf(stderr, "Usage: ask ADDRESS PORT TEXT...\n");
        return 2;
    }

    int fd = tcp_connect(argv[1], (uint16_t)atoi(argv[2]));

    if (fd == -1) {
        perror("ask");
        return 1;
    }
    for (int i = 3; i < argc; i++) {
        if (!send_all(fd, argv[i], strlen(argv[i])) || !send_all(fd, "\n", 1)
            || !read_line(fd, answer, sizeof answer)) {
            printf("the server is gone\n");
            break;
        }
        printf("%s\n", answer);
    }
    close(fd);
    return 0;
}
```

```console setup="gcc -std=gnu17 coffee.c net.c -o coffee; gcc -std=gnu17 ask.c net.c -o ask"
$ ./coffee 47101 & sleep 0.3
$ ./ask 127.0.0.1 47101 "level?" take "level?"
2 cups
enjoy
1 cups
$ ./ask 127.0.0.1 47101 take take tea
enjoy
empty
what?
$ kill %1; sleep 0.2
$ ./ask 127.0.0.1 47101 "level?"
ask: Connection refused
```

(Your terminal will also report the program in the background.) The number of cups remains between the visitors, because the server goes on running. And at the end, there is `Connection refused`: the computer is reachable, but nobody is waiting on this port. This message is good news when searching for a mistake, because the way there is all right.

If client and server run on two computers, nothing changes in the program, only the address. (And the server must be opened with `true`.)

```quiz
Q: The client sends `level?\ntake\n` with a single `write`. What does the server get with one `read(fd, buffer, 100)`?
- [ ] always exactly one line :: TCP does not know any lines.
- [ ] always both lines :: This is frequent, but nothing guarantees it.
- [x] any number of bytes, from 1 to all 12 :: Yes. That is why `read_line` collects until the `\n`.
why: TCP guarantees the order and completeness, but no borders.
```

## Several visitors at once [Core]

Our server talks to one visitor after the other. If the first one connects and then says nothing, all others have to wait. This is easy to repair with what you know: one process for each visitor.

```c
if (fork() == 0) {                      /* the child has the conversation */
    close(door);
    serve(visitor);
    _exit(0);
}
close(visitor);                         /* the parent only opens the door */
```

But there are two things to think of. The children must be collected (`SIGCHLD`), otherwise there will be zombies. And each child has its *own* variable `cups`! If one of them takes a cup, nobody else notices it. For this server, threads with a mutex are the better choice, or shared memory.

For very many visitors at once, there is a third way, without any processes or threads. It comes in [Waiting for many things](15-11-waiting-for-many-things.md).

## Mistakes everyone makes [Core]

::: mistake Address already in use
**What you see:** you end your server, start it again, and `bind` fails: "Address already in use". After a minute, it works.

**Why:** after a connection has been closed, the kernel still keeps it in mind for a while (the state is called `TIME_WAIT`, on Linux 60 seconds). A late packet could still arrive, and must not get into a new connection.

**How to avoid it:** set `SO_REUSEADDR` *before* `bind`, as in `tcp_listen`. If the message still comes, another program really has the port. `ss -ltnp` lists all ports on which somebody is waiting, with the name of the program at the end of each line.
:::

::: mistake Trusting the visitor
**What you see:** your server works for weeks. Then it crashes, or hangs, and you find very strange input.

**Why:** in the network, not only your own client talks to you. Within minutes, programs that search for holes also knock at every open port. They send too long lines, no line end, zeros, or nothing at all.

**How to avoid it:** check each length: `read_line` refuses lines that are too long. Check each number. Set a time limit, for example with `SO_RCVTIMEO` for `setsockopt`: then `read` returns -1 after some seconds, with `errno` set to `EAGAIN`. And only open the door to the network if it is necessary.
:::

::: tip Talk to servers by hand
`nc 127.0.0.1 47101` connects your keyboard to a server. You type lines, and see the answers. So you can test a server before the client exists, and the other way round: `nc -l 47101` is a server that shows everything that a client sends.
:::

::: in-firmware Sockets on small devices
Even a chip with a few hundred kilobytes of RAM can speak TCP. The usual library for it is called *lwIP*, and it offers the same functions: `socket`, `connect`, `send`, and `recv`, which is `read` with options. What is different is the space. Each connection needs buffers of several kilobytes, so there are perhaps 5 to 10 connections, and not thousands. A forgotten `close` therefore already shows itself after minutes. And the network disappears more often: the device must be able to connect again by itself at any time, with a pause that gets longer after each failure.
:::

::: wondering Is what I send encrypted?
No. TCP sends everything in plain text, and everybody on the way can read and change it. For secrets, one puts another layer on top: TLS. This is the difference between `http` and `https`. Never write such a thing yourself, but take a library, for example OpenSSL or mbedTLS.
:::

## A name in place of numbers, and a web server [Deeper]

People do not use addresses, but names such as `example.com`. **`getaddrinfo`** asks for the addresses belonging to a name. There can be several, also longer ones with 16 bytes (IPv6). So one tries them one after the other:

```c file=names.c std=gnu17 timeout=20
#include <netdb.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

/* Connects to a name or an address, IPv4 or IPv6. -1 for an error. */
static int connect_to(const char *name, const char *port)
{
    struct addrinfo wish = {.ai_family = AF_UNSPEC, .ai_socktype = SOCK_STREAM};
    struct addrinfo *list = NULL;
    int fd = -1;
    int error = getaddrinfo(name, port, &wish, &list);

    if (error != 0) {
        printf("%s: cannot be found\n", name);
        return -1;
    }
    for (struct addrinfo *a = list; a != NULL; a = a->ai_next) {
        fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (fd == -1) {
            continue;
        }
        if (connect(fd, a->ai_addr, a->ai_addrlen) == 0) {
            break;                      /* it has worked */
        }
        close(fd);
        fd = -1;
    }
    freeaddrinfo(list);
    return fd;
}

int main(void)
{
    int fd = connect_to("name.invalid", "80");

    if (fd != -1) {
        close(fd);
    }
    printf("descriptor %d\n", fd);
    return 0;
}
```

```output for=names.c
name.invalid: cannot be found
descriptor -1
```

(Names ending in `.invalid` are guaranteed never to exist.) `getaddrinfo` has error numbers of its own. `gai_strerror(error)` turns them into text.

With the same means, you can also talk to a browser. The protocol of the web, HTTP, consists of lines of text in its simplest form. The browser sends `GET / HTTP/1.1`, a few more lines, and an empty line. Each line ends with `\r\n`, so an empty line is `\r` alone for our `read_line`. Then this answer is enough:

```c file=web.c std=gnu17 build-only with="net.c"
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

int main(void)
{
    const char *page = "<h1>2 cups left</h1>\n";
    char line[1000];
    char head[200];
    int door = tcp_listen(47180, false);

    if (door == -1) {
        perror("web");
        return 1;
    }
    for (;;) {
        int visitor = accept(door, NULL, NULL);

        if (visitor == -1) {
            continue;
        }
        /* read up to the empty line: "\r" alone */
        while (read_line(visitor, line, sizeof line) && strcmp(line, "\r") != 0) {
            /* not interesting for us */
        }
        snprintf(head, sizeof head,
                 "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n"
                 "Content-Length: %zu\r\nConnection: close\r\n\r\n", strlen(page));
        send_all(visitor, head, strlen(head));
        send_all(visitor, page, strlen(page));
        close(visitor);
    }
}
```

```console needs="curl" setup="gcc -std=gnu17 web.c net.c -o web"
$ ./web & sleep 0.3
$ curl -s http://127.0.0.1:47180/
<h1>2 cups left</h1>
$ kill %1
```

Start it, and open `http://127.0.0.1:47180/` in your browser. `Content-Length` says beforehand how long the page is, so that the browser knows where the message ends. (`curl` fetches a page in the terminal. This server is only an example: it has no time limit, and a silent visitor would stop it.)

## What the kernel does behind it [Expert]

- **Closing in halves:** `shutdown(fd, SHUT_WR)` says "I will send nothing more, but I am still listening". The other side then reads 0, and can still answer.
- **`close` and lost data:** if there are still unread bytes in your buffer at `close`, the kernel does not end the connection politely, but with a reset (RST). The other side then gets `ECONNRESET`, and may lose your last answer. So first read everything, or use `shutdown`.
- **`send` returning does not mean that the data has arrived.** It only lies in the buffer of your kernel. If you need certainty, the other *program* must answer.
- **Nagle's algorithm** collects small pieces, in order to send fewer packets. Together with delayed confirmations on the other side, pauses of 40 milliseconds can arise. For quick questions and answers, one switches it off with `TCP_NODELAY`, or sends each message with one single call.
- **Dead connections:** without any traffic, TCP notices nothing of a pulled cable. `SO_KEEPALIVE` asks after two hours by default. It is better if the protocol itself contains a sign of life ("ping").
- **`accept4(door, NULL, NULL, SOCK_CLOEXEC)`** creates the new descriptor so that it is not inherited by `exec`.
- **If `accept` fails with `EMFILE`** (too many open files), the visitor stays in the queue, and `accept` fails again at once. A loop such as ours then keeps the processor completely busy. Real servers pause for a moment in this case.

## Exercises [Core]

For the tests, client and server run in the same program here: a child is the server, and the parent is the client. Port 0 lets the kernel choose a free port, and `tcp_port` tells you which one. All exercises use `net.h` and `net.c` from this chapter.

::: exercise 1 Bytes on the way
What does this program print? The first two lines show two bytes each.

```c file=ex1.c std=gnu17
#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    unsigned char bytes[4];
    uint16_t small = htons(258);
    uint32_t large = htonl(1);

    memcpy(bytes, &small, sizeof small);
    printf("%d %d\n", bytes[0], bytes[1]);
    small = htons(80);
    memcpy(bytes, &small, sizeof small);
    printf("%d %d\n", bytes[0], bytes[1]);
    memcpy(bytes, &large, sizeof large);
    printf("%d %d %d %d\n", bytes[0], bytes[1], bytes[2], bytes[3]);
    printf("%u\n", (unsigned)ntohl(large));
    return 0;
}
```

::: hint
258 is 1 · 256 + 2. In the network, the large end comes first.
:::

::: solution
```output for=ex1.c
1 2
0 80
0 0 0 1
1
```

The result is the same on every computer, and that is just the purpose. Without `htons`, the first line would be `2 1` on a usual computer.
:::
:::

::: exercise 2 Ask the server
The server is finished: it returns each line in capital letters. Complete `ask`: connect, send the text and a line end, read the answer, close. If anything fails, it returns `false`.

```c file=ex2-start.c std=gnu17 starter with="net.c"
#include <ctype.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "net.h"

static void serve_one(int door)
{
    char line[100];
    int visitor = accept(door, NULL, NULL);

    while (visitor != -1 && read_line(visitor, line, sizeof line)) {
        for (char *p = line; *p != '\0'; p++) {
            *p = (char)toupper((unsigned char)*p);
        }
        send_all(visitor, line, strlen(line));
        send_all(visitor, "\n", 1);
    }
    close(visitor);
}

static bool ask(uint16_t port, const char *text, char *answer, size_t size)
{
    /* TODO */
    (void)port;
    (void)text;
    (void)answer;
    (void)size;
    return false;
}

int main(void)
{
    char answer[100] = "";
    int door = tcp_listen(0, false);
    uint16_t port = tcp_port(door);
    pid_t server = fork();

    if (server == 0) {
        serve_one(door);
        _exit(0);
    }
    close(door);
    if (ask(port, "hello server", answer, sizeof answer)) {
        printf("%s\n", answer);
    } else {
        printf("no answer\n");
        kill(server, SIGKILL);
    }
    waitpid(server, NULL, 0);
    return 0;
}
```

::: hint
The three functions are in `net.h`. Do not forget `close` in the case of an error.
:::

::: solution
```c file=ex2.c std=gnu17 with="net.c"
#include <ctype.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "net.h"

static void serve_one(int door)
{
    char line[100];
    int visitor = accept(door, NULL, NULL);

    while (visitor != -1 && read_line(visitor, line, sizeof line)) {
        for (char *p = line; *p != '\0'; p++) {
            *p = (char)toupper((unsigned char)*p);
        }
        send_all(visitor, line, strlen(line));
        send_all(visitor, "\n", 1);
    }
    close(visitor);
}

static bool ask(uint16_t port, const char *text, char *answer, size_t size)
{
    int fd = tcp_connect("127.0.0.1", port);

    if (fd == -1) {
        return false;
    }

    bool ok = send_all(fd, text, strlen(text)) && send_all(fd, "\n", 1)
              && read_line(fd, answer, size);

    close(fd);
    return ok;
}

int main(void)
{
    char answer[100] = "";
    int door = tcp_listen(0, false);
    uint16_t port = tcp_port(door);
    pid_t server = fork();

    if (server == 0) {
        serve_one(door);
        _exit(0);
    }
    close(door);
    if (ask(port, "hello server", answer, sizeof answer)) {
        printf("%s\n", answer);
    } else {
        printf("no answer\n");
        kill(server, SIGKILL);
    }
    waitpid(server, NULL, 0);
    return 0;
}
```

```output for=ex2.c
HELLO SERVER
```

The client may already call `connect` before the server has reached `accept`. The visitor then waits in the queue that `listen` has opened.
:::
:::

::: exercise 3 Half an answer
The client should print `the pot is full`. Often, only `the pot` appears. The server is all right: it sends its answer in two pieces, because it has to think for a moment. Repair the client. You may use everything in `net.h`.

```c file=ex3-start.c std=gnu17 starter with="net.c"
#include <stdio.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "net.h"

static void serve_one(int door)
{
    int visitor = accept(door, NULL, NULL);

    send_all(visitor, "the pot", 7);
    usleep(200000);
    send_all(visitor, " is full\n", 9);
    close(visitor);
}

int main(void)
{
    char answer[100] = "";
    int door = tcp_listen(0, false);
    uint16_t port = tcp_port(door);
    pid_t server = fork();

    if (server == 0) {
        serve_one(door);
        _exit(0);
    }
    close(door);

    int fd = tcp_connect("127.0.0.1", port);

    if (fd == -1 || read(fd, answer, sizeof answer - 1) == -1) {
        perror("client");
        return 1;
    }
    printf("%s\n", answer);
    close(fd);
    waitpid(server, NULL, 0);
    return 0;
}
```

::: hint
How does the client know that the message is complete? Look at the end of the second piece.
:::

::: solution
```c file=ex3.c std=gnu17 with="net.c"
#include <stdio.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "net.h"

static void serve_one(int door)
{
    int visitor = accept(door, NULL, NULL);

    send_all(visitor, "the pot", 7);
    usleep(200000);
    send_all(visitor, " is full\n", 9);
    close(visitor);
}

int main(void)
{
    char answer[100] = "";
    int door = tcp_listen(0, false);
    uint16_t port = tcp_port(door);
    pid_t server = fork();

    if (server == 0) {
        serve_one(door);
        _exit(0);
    }
    close(door);

    int fd = tcp_connect("127.0.0.1", port);

    if (fd == -1 || !read_line(fd, answer, sizeof answer)) {
        printf("no whole answer\n");
        return 1;
    }
    printf("%s\n", answer);
    close(fd);
    waitpid(server, NULL, 0);
    return 0;
}
```

```output for=ex3.c
the pot is full
```

On your own computer, this mistake would perhaps never have shown itself without the pause. Over a real network, the pieces arrive as they like.
:::
:::

::: exercise 4 How long is it?
Write `ex4.c`. The server (a child) receives lines and answers each one with the number of its characters, as text and a line end. The client (the parent) sends all arguments of the program one after the other over *one* connection, and prints `TEXT: NUMBER` for each. `./ex4 tea coffee` prints `tea: 3` and `coffee: 6`. Without arguments, `Usage: ex4 TEXT...` on stderr and 2. At the end, no zombie may remain. A text with more than 200 characters counts as wrong use.

::: hint
How does the server notice that it can end? `read_line` returns `false` when the client closes the connection.
:::

::: solution
```c file=ex4.c std=gnu17 with="net.c" args="tea coffee 'hot chocolate'"
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "net.h"

enum { LINE = 202 };

static void serve_one(int door)
{
    char line[LINE];
    char answer[30];
    int visitor = accept(door, NULL, NULL);

    while (visitor != -1 && read_line(visitor, line, sizeof line)) {
        snprintf(answer, sizeof answer, "%zu\n", strlen(line));
        if (!send_all(visitor, answer, strlen(answer))) {
            break;
        }
    }
    close(visitor);
}

static bool ask_all(int fd, char *texts[])
{
    char answer[30];

    for (int i = 0; texts[i] != NULL; i++) {
        if (!send_all(fd, texts[i], strlen(texts[i])) || !send_all(fd, "\n", 1)
            || !read_line(fd, answer, sizeof answer)) {
            return false;
        }
        printf("%s: %s\n", texts[i], answer);
    }
    return true;
}

int main(int argc, char *argv[])
{
    bool right = argc >= 2;

    for (int i = 1; i < argc; i++) {
        right = right && strlen(argv[i]) <= LINE - 2;
    }
    if (!right) {
        fprintf(stderr, "Usage: ex4 TEXT...\n");
        return 2;
    }

    int door = tcp_listen(0, false);

    if (door == -1) {
        perror("ex4");
        return 1;
    }

    uint16_t port = tcp_port(door);
    pid_t server = fork();

    if (server == -1) {
        perror("ex4");
        return 1;
    }
    if (server == 0) {
        serve_one(door);
        _exit(0);
    }
    close(door);

    int fd = tcp_connect("127.0.0.1", port);
    bool ok = fd != -1 && ask_all(fd, argv + 1);

    if (!ok) {
        fprintf(stderr, "ex4: no connection\n");
    }
    if (fd != -1) {
        close(fd);
    }
    waitpid(server, NULL, 0);
    return ok ? 0 : 1;
}
```

```output for=ex4.c
tea: 3
coffee: 6
hot chocolate: 13
```

```output for=ex4.c args="" exit=2
Usage: ex4 TEXT...
```
:::
:::

::: challenge 5 The coffee server for everybody
Write `ex5.c`, a coffee server for several visitors at the same time. `./ex5 PORT CUPS` waits on this port, with so many cups at the beginning (0 to 1000). The protocol is that of `coffee.c`, and in addition `fill N` (1 to 100), which adds cups, and answers `N cups` with the new number. More than 1000 cups are not possible: then the answer is `full`, and nothing changes. A wrong number is answered with `what?`. Each visitor gets a thread. A visitor who says nothing must not hold up any other. A silent visitor is thrown out after 10 seconds.

Wrong use: `Usage: ex5 PORT CUPS` on stderr and 2. Port 1 to 65535.

::: hint
`pthread_detach` fits here: nobody waits for the individual threads. Hand over the descriptor with `malloc`, or hidden in the pointer, as in exercise 1 of [pthreads](15-07-pthreads.md).
:::

::: hint
For the 10 seconds: `struct timeval limit = {.tv_sec = 10};` and `setsockopt(visitor, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit)`. Then `read` returns -1, and `read_line` returns `false`.
:::

::: solution
```c file=ex5.c std=gnu17 with="net.c" args="0 5" exit=2
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include "net.h"

enum { LINE = 100, MOST_CUPS = 1000, MOST_FILL = 100, PATIENCE = 10 };

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int cups = 0;                            /* protected by lock */

/* A whole number from 0 to largest, or -1. */
static int parse(const char *text, int largest)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= 0 && n <= largest ? (int)n : -1;
}

/* Must be called with the lock. */
static void answer_to(const char *line, char *answer, size_t size)
{
    int more = strncmp(line, "fill ", 5) == 0 ? parse(line + 5, MOST_FILL) : -1;

    if (strcmp(line, "level?") == 0) {
        snprintf(answer, size, "%d cups\n", cups);
    } else if (strcmp(line, "take") == 0) {
        snprintf(answer, size, "%s\n", cups > 0 ? "enjoy" : "empty");
        cups -= cups > 0;
    } else if (more >= 1 && cups + more > MOST_CUPS) {
        snprintf(answer, size, "full\n");
    } else if (more >= 1) {
        cups += more;
        snprintf(answer, size, "%d cups\n", cups);
    } else {
        snprintf(answer, size, "what?\n");
    }
}

static void *serve(void *argument)
{
    int visitor = (int)(intptr_t)argument;
    char line[LINE];
    char answer[LINE];

    while (read_line(visitor, line, sizeof line)) {
        pthread_mutex_lock(&lock);
        answer_to(line, answer, sizeof answer);
        pthread_mutex_unlock(&lock);
        if (!send_all(visitor, answer, strlen(answer))) {       /* without the lock */
            break;
        }
    }
    close(visitor);
    return NULL;
}

int main(int argc, char *argv[])
{
    int port = argc == 3 ? parse(argv[1], 65535) : -1;

    cups = argc == 3 ? parse(argv[2], MOST_CUPS) : -1;
    if (port < 1 || cups < 0) {
        fprintf(stderr, "Usage: ex5 PORT CUPS\n");
        return 2;
    }

    int door = tcp_listen((uint16_t)port, false);

    if (door == -1) {
        perror("ex5");
        return 1;
    }
    for (;;) {
        struct timeval limit = {.tv_sec = PATIENCE};
        int visitor = accept(door, NULL, NULL);
        pthread_t helper;

        if (visitor == -1) {
            usleep(10000);              /* for example too many open files */
            continue;
        }
        setsockopt(visitor, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
        if (pthread_create(&helper, NULL, serve, (void *)(intptr_t)visitor) != 0) {
            close(visitor);
            continue;
        }
        pthread_detach(helper);
    }
}
```

```output for=ex5.c
Usage: ex5 PORT CUPS
```

```output for=ex5.c args="47102 many" exit=2
Usage: ex5 PORT CUPS
```

In the terminal, with the client `ask` from this chapter. The first visitor connects and is silent, and the others are served nevertheless:

```console setup="gcc -std=gnu17 -pthread ex5.c net.c -o ex5; gcc -std=gnu17 ask.c net.c -o ask"
$ ./ex5 47103 1 & sleep 0.3
$ sleep 5 | nc 127.0.0.1 47103 & sleep 0.2
$ ./ask 127.0.0.1 47103 take take "fill 3" "fill 101" "level?"
enjoy
empty
3 cups
what?
3 cups
$ ./ask 127.0.0.1 47103 take "level?"
enjoy
2 cups
$ kill %1 %2
```

The mutex is only held while `answer_to` is working, and never while sending. Otherwise, a visitor with a slow connection could stop everybody.
:::
:::

## Quiz [Core]

```quiz
Q: What does `accept` return?
- [ ] 0 for success :: It returns a descriptor.
- [x] a new descriptor for the conversation with this visitor :: Yes. The door remains open for the next one.
- [ ] the descriptor of the door :: You already have it.
why: One socket for the door, one for each conversation.

Q: A client reports `Connection refused`. What does this mean?
- [ ] The cable is broken :: Then there would be no answer at all, and after a while `timed out`.
- [ ] The password is wrong :: TCP does not know any passwords.
- [x] The computer answers, but nobody waits on this port :: Yes. Is the server running? Is the port right? Is `htons` missing?
why: A refusal is an answer, too.

Q: Why does `send_all` use `MSG_NOSIGNAL`?
- [x] so that a visitor who hangs up early does not end the whole server :: Yes. Without it, `SIGPIPE` would come.
- [ ] so that it is faster :: The speed is the same.
- [ ] so that no other process can listen :: This has nothing to do with it.
why: With the option, there is only the error `EPIPE`.

Q: `send` returns 100. What do you know?
- [ ] The other program has received 100 bytes :: Perhaps it has not even called `read` yet.
- [ ] 100 bytes have arrived at the other computer :: They may still be in your own kernel.
- [x] The kernel has taken over 100 bytes in order to send them :: Yes, no more than that.
why: Only an answer of the other program gives you certainty.

Q: Your server listens with `INADDR_LOOPBACK`. Who can connect?
- [ ] everybody in the same house :: They would need `INADDR_ANY`.
- [x] only programs on the same computer :: Yes. A good beginning for testing.
- [ ] nobody :: Your own programs can do so.
why: Only open what has to be open.
```

::: summary
- An address leads to the computer, a port to the program. TCP delivers a complete stream in the right order, without borders.
- Client: `socket`, `connect`. Server: `socket`, `bind`, `listen`, and `accept` for each visitor. After that: `read`, `send`, `close`.
- Numbers in the network have the large end first: `htons`, `htonl`, and back with `ntohs`, `ntohl`.
- The two sides need a protocol which says where a message ends.
- Never trust what comes in. Check lengths and numbers, and set time limits.

| Task | Code |
|---|---|
| create a TCP socket | `socket(AF_INET, SOCK_STREAM, 0)` |
| enter the port | `address.sin_port = htons(port)` |
| address from text | `inet_pton(AF_INET, "127.0.0.1", &address.sin_addr)` |
| start again at once | `SO_REUSEADDR` before `bind` |
| no `SIGPIPE` | `send(fd, data, size, MSG_NOSIGNAL)` |
| time limit for reading | `setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, ...)` |
| test by hand | `nc 127.0.0.1 PORT`, `ss -ltnp` |
:::

TCP takes a lot of work off your hands: as long as the connection exists, nothing is missing, and everything is in order. But this has a price. Sometimes, an old value is worthless, and one would rather have the newest one at once: in a game, in a phone call, with a sensor that reports every second. For this, there is a second, much simpler way: [UDP sockets](15-10-udp-sockets.md).
