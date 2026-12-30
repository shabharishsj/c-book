# When reads come up short

Around 1990, the computer scientist Richard Gabriel wrote down a story that has been told ever since. Two people meet to talk about operating systems. One comes from the university MIT, the other one works on Unix. The visitor from MIT has a question.

Imagine that a program calls `read` and waits for input. This can take long. While it is waiting, something urgent arrives for it: a signal. The program has to deal with the signal, in the middle of the `read`. And what happens to the `read` afterwards?

At MIT, they had put a lot of work into this. There, the operating system broke off the waiting `read`, dealt with the signal, and then started the same `read` again from the beginning. The program noticed nothing. But this was very difficult to build. The visitor had not found anything like it in the source code of Unix, and wanted to know how it was solved there.

It was solved in a simple way: the request ends with an error. The program has to look at the error code, and to try again.

The visitor did not like this at all. Now *every* program had to contain such a loop! Yes, was the answer, but the operating system remains simple. And adding a loop is easy.

Unix has spread everywhere, and Linux has inherited this answer. (Today, Linux can repeat some requests by itself if one asks for it. But one cannot rely on it everywhere.) So the loop is your job. This chapter shows how to write it, once and for all.

::: goals
- Say why `read` and `write` may do less than you asked for
- Repeat a call that was interrupted by a signal
- Write `read_all` and `write_all`, and use them everywhere
- Test the rare cases on purpose
- Find the end of a message in a stream of bytes
:::

## Half a message [Core]

This program reads from its standard input, and reports how many bytes come with each `read`:

```c file=pieces.c std=gnu17 build-only
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[100];
    ssize_t got = 0;

    while ((got = read(STDIN_FILENO, buffer, sizeof buffer)) > 0) {
        printf("%zd bytes\n", got);
    }
    printf("end\n");
    return 0;
}
```

There is room for 100 bytes. Now somebody sends 11 bytes through a pipe, but with a short pause in the middle:

```console setup="gcc -std=gnu17 pieces.c -o pieces"
$ (printf "Hello"; sleep 0.3; printf " World") | ./pieces
5 bytes
6 bytes
end
```

Two reads for one text. `read` does not wait until the buffer is full. It waits until *something* is there, and hands that over. It was asked for *at most* 100 bytes.

This is sensible. Otherwise, a program that waits for a key would have to wait until 100 keys have been pressed.

With files on the disk, you normally get everything at once. This hides the mistake: a program that expects complete reads works for years with files. Then somebody connects it with a pipe or with the network.

| Source | How much one `read` brings |
|---|---|
| file on the disk | as much as you ask for, except at the end |
| terminal | at most one line, as soon as Enter is pressed |
| pipe, network | whatever has arrived so far |
| serial interface | often only a few bytes |

::: mental-model The letter box
You are waiting for ten letters. You go to the letter box, and there are three. The box does not wait for all ten, and it does not know that they belong together. So you take the three, and go again later. You count on your own until you have all ten.

If you find a slip, "no more post will ever come to this address", then this is the end (`read` returns 0). And if somebody calls you while you are standing at the box, you go back afterwards. (This is `EINTR`, which comes in a moment.)

**Where this breaks down:** a letter always arrives in one piece. Bytes have no such borders. Half a number may arrive now, and the other half later.
:::

## Write can stop halfway, too [Core]

With `write`, this is rarer, but it exists: when a pipe or a network connection is nearly full, when a signal arrives in the middle, or when the disk is full. One can show it with a limit for the size of files. `ulimit -f 1` allows only files of one block, which is 1024 bytes in `bash`:

```c file=partial.c std=gnu17 build-only
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    static char data[1500];
    int fd = open("out.dat", O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
        perror("out.dat");
        return 1;
    }
    printf("asked for %zu, written %zd\n", sizeof data, write(fd, data, sizeof data));
    close(fd);
    return 0;
}
```

```console setup="gcc -std=gnu17 partial.c -o partial"
$ (ulimit -f 1; ./partial)
asked for 1500, written 1024
```

No error, and no -1. But 476 bytes are simply missing. Whoever only checks for -1 does not notice it.

So for both functions, there are three kinds of results:

| Result | `read` | `write` |
|---|---|---|
| as much as asked for | fine | fine |
| less, but more than 0 | normal. Go on if you need more | rare, but possible. Go on with the rest |
| 0 | the end | nothing written (practically never) |
| -1 | look at `errno` | look at `errno` |

## Interrupted: EINTR [Core]

Now to the question from MIT. A signal arrives while `read` is waiting. The handler runs, and then `read` returns -1, with `errno` set to `EINTR`: interrupted.

```c file=interrupted.c std=gnu17 build-only
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void on_alarm(int number)
{
    (void)number;                       /* nothing to do, only wake up */
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_alarm};
    char buffer[100];

    sigaction(SIGALRM, &action, NULL);  /* like signal(), see chapter 15-06 */
    alarm(1);                           /* asks for a signal in one second */

    ssize_t got = read(STDIN_FILENO, buffer, sizeof buffer);

    if (got == -1) {
        printf("read: %s, EINTR: %s\n", strerror(errno), errno == EINTR ? "yes" : "no");
    } else {
        printf("%zd bytes\n", got);
    }
    return 0;
}
```

`alarm(1)` tells the kernel to send the signal `SIGALRM` to this program after one second. At the other end of the pipe, we put `sleep 2`. It only waits two seconds, and never sends anything. So `read` has to wait, and the signal arrives in the meantime:

```console setup="gcc -std=gnu17 interrupted.c -o interrupted"
$ sleep 2 | ./interrupted
read: Interrupted system call, EINTR: yes
```

Nothing has gone wrong, and no byte has been lost. `EINTR` only means: "You were called away. Ask again." So the answer is always the same: ask again.

(You may have used `signal` in [Signals](13-09-signals.md), and never have seen this. On Linux, handlers that were set with `signal` have the option `SA_RESTART`: afterwards, the kernel repeats most requests by itself. With `sigaction`, you choose the options yourself, and the program above has not chosen this one. But libraries and tools may install handlers as well, and not every request can be repeated. So protect yourself.)

## Two functions for the rest of your life [Core]

All this belongs into two small functions. Write them once, and use them in all your programs:

```c file=io.h
#ifndef IO_H
#define IO_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>

/* Reads until size bytes are there, or until the end. Returns how many it
   were: fewer than size only at the end. -1 for an error, see errno. */
ssize_t read_all(int fd, void *buffer, size_t size);

/* Writes everything. false for an error, see errno. */
bool write_all(int fd, const void *data, size_t size);

#endif
```

```c file=io.c std=gnu17 part
#include <errno.h>
#include <unistd.h>
#include "io.h"

ssize_t read_all(int fd, void *buffer, size_t size)
{
    char *next = buffer;
    size_t done = 0;

    while (done < size) {
        ssize_t got = read(fd, next + done, size - done);

        if (got == 0) {
            break;                      /* the end */
        }
        if (got == -1) {
            if (errno == EINTR) {
                continue;               /* only called away: ask again */
            }
            return -1;
        }
        done += (size_t)got;
    }
    return (ssize_t)done;
}

bool write_all(int fd, const void *data, size_t size)
{
    const char *next = data;
    size_t done = 0;

    while (done < size) {
        ssize_t written = write(fd, next + done, size - done);

        if (written == -1) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        done += (size_t)written;
    }
    return true;
}
```

The heart of both is the same: `done` counts what has already been achieved. Each call begins `done` bytes further on, and asks only for the rest, `size - done`.

```memory-diagram title="read_all with size 11"
# The first read has brought 5 bytes. The next one begins at 1005, and asks for 11 - 5 = 6
[buffer]
0 to 4 | 1000 | "Hello"
5 to 10 | 1005 | (still free)
[read_all]
next | 2000 | 1000 -> buffer.0 to 4
size | 2008 | 11
done | 2016 | 5
# The second read has brought 6 bytes: done is equal to size, finished
[buffer]
0 to 4 | 1000 | "Hello"
5 to 10 | 1005 | " World"
[read_all]
next | 2000 | 1000 -> buffer.0 to 4
size | 2008 | 11
done | 2016 | 11
```

```flow alt="Decisions after a read. Is the result more than 0? If yes, count the bytes and go on. If no, is it 0? If yes, this is the end. If no, is errno EINTR? If yes, ask again. If no, report the error."
`read` returns `got` -> Is it more than 0?
Is it more than 0? -no-> Is it 0?
Is it 0? -no-> Is `errno` `EINTR`?
Is `errno` `EINTR`? -no-> report the error [bad]
Is it more than 0? -yes-> count it, and go on
Is it 0? -yes-> this is the end [good]
Is `errno` `EINTR`? -yes-> ask again
```

Now the pause in the middle no longer matters:

```c file=whole.c std=gnu17 build-only with="io.c"
#include <stdio.h>
#include <unistd.h>
#include "io.h"

int main(void)
{
    char buffer[11];
    ssize_t got = read_all(STDIN_FILENO, buffer, sizeof buffer);

    if (got == -1) {
        perror("read");
        return 1;
    }
    printf("%zd bytes: %.*s\n", got, (int)got, buffer);
    return 0;
}
```

```console setup="gcc -std=gnu17 whole.c io.c -o whole"
$ (printf "Hello"; sleep 0.3; printf " World") | ./whole
11 bytes: Hello World
$ printf "Hello" | ./whole
5 bytes: Hello
```

In the second run, the end came too early. `read_all` says honestly: only 5. Whether this is an error is something only the caller knows.

::: mistake Waiting for bytes that will never come
**What you see:** a program asks a device something, and hangs. With `read_all(fd, buffer, 100)`, it waits for 100 bytes. But the answer had only 20.

**Why:** the connection is still open, so there is no end. `read_all` waits for the remaining 80 bytes, and the device waits for the next question. Both wait for ever.

**How to avoid it:** use `read_all` only if you *know* how many bytes will come. If not, take a single `read` (again with the loop for `EINTR`), and look at what has arrived. But how does one know how many bytes will come? That is the next topic.
:::

## Where does a message end? [Core]

Pipes and network connections deliver a **stream of bytes**. They do not keep the borders between your `write` calls. If you write twice, three bytes and then four, the other side can receive 7 at once, or 1 and 6. So sender and receiver have to agree on how one sees the end of a message. There are three usual ways:

| Agreement | Example | Reading | Watch out |
|---|---|---|---|
| fixed length | each message has 16 bytes | `read_all(fd, m, 16)` | wasteful, not flexible |
| an end mark | each message ends with `\n` | collect until the mark comes | the mark must not occur in the message |
| the length comes first | 2 bytes with the length, then the content | `read_all` for the length, then `read_all` for the content | **check the length** before you use it |

The third one is the most common for binary data. Here is the receiving side, with a length of one byte:

```c file=frames.c std=gnu17 build-only with="io.c"
#include <stdio.h>
#include <unistd.h>
#include "io.h"

int main(void)
{
    unsigned char length = 0;
    char text[255];

    while (read_all(STDIN_FILENO, &length, 1) == 1) {
        if (read_all(STDIN_FILENO, text, length) != length) {
            printf("cut off in the middle\n");
            return 1;
        }
        printf("%d: %.*s\n", length, (int)length, text);
    }
    return 0;
}
```

```console setup="gcc -std=gnu17 frames.c io.c -o frames"
$ (printf "\005Hel"; sleep 0.2; printf "lo\003you") | ./frames
5: Hello
3: you
$ printf "\005Hel" | ./frames
cut off in the middle
```

(In `printf` of the shell, `\005` is the byte with the value 5.) The pause tears the first message apart, and the second one arrives together with the rest of the first. Nevertheless, both come out properly.

The length comes from outside, so it can be wrong or malicious. Here, nothing can happen: one byte is at most 255, and the array has exactly 255 places. With a length of 4 bytes, somebody could ask for 4 gigabytes. Then you need a limit, as in [Saving data that travels](09-19-saving-data-that-travels.md).

```quiz
Q: One side calls `write` twice, with 10 bytes each. What does the other side get with `read(fd, buffer, 100)` from a pipe?
- [ ] always 10 bytes :: Pipes do not keep the borders.
- [ ] always 20 bytes :: Perhaps the second half has not been sent yet.
- [x] at least 1 byte, often 10 or 20 :: Yes. Only the order is certain, and that nothing is missing.
why: A stream has an order, but no borders.
```

::: in-firmware Bytes from the serial interface
With a serial interface, short reads are not the exception, but the rule. Each byte takes its time: about 87 microseconds at the usual speed of 115,200 bits per second. (With each byte, two more bits are sent, one for the start and one for the end. So there are 10.) The interrupt puts each byte into a ring buffer, and the main program finds sometimes 3 bytes, sometimes 40. So a receiver for messages is nearly always built as a small state machine: "I am waiting for the length", "I am collecting the content", "I am waiting for the checksum". It takes byte by byte, and never waits. You will build one in the part about buses and protocols.
:::

::: tip Which programs have this mistake?
Search your own code for `read(` and `write(` whose result is not used, or only compared with -1. Each such place is a mistake that has only not shown itself yet.
:::

::: wondering Why does the C library not do this for me?
For short reads, it does. `fread(buffer, 1, 100, file)` goes on until all 100 bytes are there, or until the end. But it does *not* repeat after `EINTR` with the C library of Linux: it returns less, and `ferror` reports an error. (We have tried it with the tool from the next section.) And waiting for all 100 can also be a disadvantage. So for a conversation, in which question and answer take turns, it is not suitable.
:::

## Testing the rare cases [Deeper]

How do you test a loop for something that only happens once a month? By making it happen on purpose. `strace` cannot only watch system calls, but also *falsify* them. `inject` lets a call fail, without asking the kernel:

```console setup="gcc -std=gnu17 whole.c io.c -o whole; gcc -std=gnu17 pieces.c -o pieces"
$ printf "Hello World" | strace -e trace=read -e inject=read:error=EINTR:when=2..4 ./whole 2> /dev/null
11 bytes: Hello World
$ printf "Hello World" | strace -e trace=read -e inject=read:error=EINTR:when=2..4 ./pieces 2> /dev/null
end
```

`when=2..4` means: the second, third and fourth `read` fail. (The first one happens before `main`, when the C library is loaded.) `trace=read` must be there, because only calls that are watched can be falsified. The report of `strace` itself goes to stderr, and is thrown away here with `2> /dev/null`. The program with `read_all` notices nothing. The other one believes that there is no input at all.

In the same way, one can play a full disk with `-e trace=write -e inject=write:error=ENOSPC`. For the real thing, there is a special file: writing to `/dev/full` always fails with "No space left on device".

The second way needs no tool: replace `read` by a function of your own that behaves as badly as possible. In the exercises, it is called `slow_read`.

## close, EAGAIN and larger packages [Expert]

- **`close` and `EINTR`:** here, the rule is the other way round on Linux: *do not* repeat it. The number is already free, even if `close` reports `EINTR`. A second `close` could close a file that another thread has just opened. But look at the result of `close` when writing: some file systems, above all over a network, report only then that the data could not be stored.
- **`EAGAIN`:** with the flag `O_NONBLOCK`, `read` never waits. If nothing is there, it returns -1 with `EAGAIN`: "right now, there is nothing". In this mode, `read_all` as above would report an error in the middle, and the bytes read so far would be lost to the caller. Such programs need another structure. It comes in [Waiting for many things](15-11-waiting-for-many-things.md).
- **Pipes have a guarantee:** a `write` of at most `PIPE_BUF` bytes (4096 on Linux, at least 512 everywhere) goes into a pipe in one piece. So several programs can write short lines into the same pipe without mixing them. But the reader still sees no borders.
- **Several pieces with one call:** `writev` takes a list of memory areas, for example first the length and then the content. This saves copying or a second system call. It can stop in the middle, too, even in the middle of a piece.
- **Largest amount:** on Linux, one `read` or `write` transfers at most 2,147,479,552 bytes, so nearly 2 GiB. Whoever writes 3 GiB with one call always gets a partial write, also on the disk.

## Exercises [Core]

Exercises 2 and 3 use this header. It contains two functions which behave like `read` and `write` on a bad day: at most 3 bytes at once, and every third call is interrupted.

```c file=slow.h
#ifndef SLOW_H
#define SLOW_H

#include <errno.h>
#include <unistd.h>

enum { SLOW_MOST = 3 };

static inline int slow_is_interrupted(void)
{
    static int calls;

    calls++;
    if (calls % 3 == 0) {
        errno = EINTR;
        return 1;
    }
    return 0;
}

static inline ssize_t slow_read(int fd, void *buffer, size_t size)
{
    if (slow_is_interrupted()) {
        return -1;
    }
    return read(fd, buffer, size < SLOW_MOST ? size : SLOW_MOST);
}

static inline ssize_t slow_write(int fd, const void *data, size_t size)
{
    if (slow_is_interrupted()) {
        return -1;
    }
    return write(fd, data, size < SLOW_MOST ? size : SLOW_MOST);
}

#endif
```

::: exercise 1 How many bytes each time?
The buffer has 5 places. In a terminal, somebody types `Hello`, Enter, `you`, Enter, and then Ctrl+D, which means the end. Which numbers does the program print? Remember that Enter is a character, too, and that a terminal hands over at most one line at once.

```c file=ex1.c std=gnu17 input="Hello\nyou\n"
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[5];
    ssize_t got = 0;

    do {
        got = read(STDIN_FILENO, buffer, sizeof buffer);
        printf("%zd\n", got);
    } while (got > 0);
    return 0;
}
```

Then change the size to 100, and predict again. And what comes, with both sizes, if the same text arrives through a pipe: `printf "Hello\nyou\n" | ./ex1`?

::: hint
The first line has 6 characters. What does not fit remains lying there for the next `read`.
:::

::: solution
```output for=ex1.c
Hello
5
1
you
4
0
```

5 characters of the first line, then its last one, the `\n`, then the 4 of the second line, and 0 for the end. With 100 places: 6, 4, 0.

Through a pipe, there are no lines. With 5 places, it is `5 5 0`, because all 10 bytes are already there. With 100 places, it is 10, and then 0.
:::
:::

::: exercise 2 Write everything
Complete `write_all`, so that it also gets by with `slow_write`. The program should print the whole sentence.

```c file=ex2-start.c std=gnu17 starter
#include <errno.h>
#include <stdbool.h>
#include <string.h>
#include "slow.h"

static bool write_all(int fd, const char *data, size_t size)
{
    /* TODO: repeat until everything is written */
    return slow_write(fd, data, size) >= 0;
}

int main(void)
{
    const char *text = "Every byte arrives.\n";

    return write_all(STDOUT_FILENO, text, strlen(text)) ? 0 : 1;
}
```

::: hint
You need a counter for what has already been written. After -1, look at `errno`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <errno.h>
#include <stdbool.h>
#include <string.h>
#include "slow.h"

static bool write_all(int fd, const char *data, size_t size)
{
    size_t done = 0;

    while (done < size) {
        ssize_t written = slow_write(fd, data + done, size - done);

        if (written >= 0) {
            done += (size_t)written;
        } else if (errno != EINTR) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    const char *text = "Every byte arrives.\n";

    return write_all(STDOUT_FILENO, text, strlen(text)) ? 0 : 1;
}
```

```output for=ex2.c
Every byte arrives.
```
:::
:::

::: exercise 3 The lost readings
Each reading consists of exactly 4 characters, for example `0180`. The program reads them, and prints them with their sum. With files, it always worked. With `slow_read`, it finds none at all. Repair it. If the last reading is incomplete, it should print `cut off` in place of the sum, and return 1.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>
#include <stdlib.h>
#include "slow.h"

int main(void)
{
    char text[5] = "";
    int sum = 0;

    while (slow_read(STDIN_FILENO, text, 4) == 4) {
        printf("%s\n", text);
        sum += atoi(text);
    }
    printf("sum %d\n", sum);
    return 0;
}
```

For the input `018002000195` and Enter, it prints the three readings and `sum 575`. A single `\n` at the end is allowed. (So one character left over that is a `\n` does not count as cut off.)

::: hint
Write a function `read_all` that uses `slow_read`. What does it return if only two characters are left?
:::

::: solution
```c file=ex3.c std=gnu17 input="018002000195\n"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include "slow.h"

/* Fewer than size only at the end. -1 for an error. */
static ssize_t read_all(int fd, char *buffer, size_t size)
{
    size_t done = 0;

    while (done < size) {
        ssize_t got = slow_read(fd, buffer + done, size - done);

        if (got == 0) {
            break;
        }
        if (got > 0) {
            done += (size_t)got;
        } else if (errno != EINTR) {
            return -1;
        }
    }
    return (ssize_t)done;
}

int main(void)
{
    char text[5] = "";
    int sum = 0;
    ssize_t got = 0;

    while ((got = read_all(STDIN_FILENO, text, 4)) == 4) {
        printf("%s\n", text);
        sum += atoi(text);
    }
    if (got == -1) {
        perror("read");
        return 1;
    }
    if (got > 1 || (got == 1 && text[0] != '\n')) {
        printf("cut off\n");
        return 1;
    }
    printf("sum %d\n", sum);
    return 0;
}
```

```output for=ex3.c
018002000195
0180
0200
0195
sum 575
```

```output for=ex3.c input="01800\n" exit=1
01800
0180
cut off
```

```output for=ex3.c input="\n"

sum 0
```
:::
:::

::: exercise 4 Exactly so many
Write `ex4.c`. `./ex4 N` reads exactly N bytes (1 to 1000) from standard input, however they arrive. If all of them came, it prints `complete: N bytes`, and returns 0. If the end came earlier, it prints `only K of N bytes`, and returns 1. With a wrong argument, it prints `Usage: ex4 N` to stderr and returns 2. Use `io.h` and `io.c` from this chapter.

Test it with a pause: `(printf "abc"; sleep 1; printf "def") | ./ex4 6`.

::: hint
`strtol` with a pointer to the end shows whether the argument is really a number.
:::

::: solution
```c file=ex4.c std=gnu17 with="io.c" args="8" input="one\ntwo\n"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "io.h"

enum { MOST = 1000 };

int main(int argc, char *argv[])
{
    char buffer[MOST];
    char *end = NULL;
    long size = argc == 2 ? strtol(argv[1], &end, 10) : 0;

    if (size < 1 || size > MOST || *end != '\0') {
        fprintf(stderr, "Usage: ex4 N\n");
        return 2;
    }

    ssize_t got = read_all(STDIN_FILENO, buffer, (size_t)size);

    if (got == -1) {
        perror("ex4");
        return 1;
    }
    if (got < size) {
        printf("only %zd of %ld bytes\n", got, size);
        return 1;
    }
    printf("complete: %ld bytes\n", size);
    return 0;
}
```

```output for=ex4.c
one
two
complete: 8 bytes
```

```output for=ex4.c args="20" input="one\ntwo\n" exit=1
one
two
only 8 of 20 bytes
```

```output for=ex4.c args="5x" input="" exit=2
Usage: ex4 N
```
:::
:::

::: challenge 5 Length, colon, content, comma
In 1997, the mathematician Daniel Bernstein suggested a simple format for messages: first the length as a decimal number, then a colon, then the content, and at the end a comma. So `5:Hello,` or `0:,`. The comma is only there to notice mistakes.

Write `ex5.c`. It reads such messages from standard input until the end, and prints each one as `[Hello]` in a line of its own. The longest permitted length is 1000. Line breaks *between* messages are skipped. If something is wrong (no digit, too long, no comma, or the end in the middle), it prints `bad message`, and returns 1.

You read the length character by character. But then a system call for each character would be expensive. So build a small reader of your own: a structure with a buffer, which only calls `read` when it is empty.

::: hint
`static int next_byte(struct reader *r)` returns the next byte as 0 to 255, or -1 at the end, just as `getchar` does. All other functions use only this one.
:::

::: hint
Check the length after each digit. If you wait until the end, `99999999999999` has already overflowed your number.
:::

::: solution
```c file=ex5.c std=gnu17 input="5:Hello,0:,\n9:one,\ntwo:,\n"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

enum { LONGEST = 1000, END = -1 };

struct reader {
    int fd;
    size_t place;               /* the next byte in buffer */
    size_t count;               /* so many are valid */
    unsigned char buffer[4096];
};

/* 0 to 255, or END. An error counts as the end, too. */
static int next_byte(struct reader *r)
{
    while (r->place == r->count) {
        ssize_t got = read(r->fd, r->buffer, sizeof r->buffer);

        if (got == 0 || (got == -1 && errno != EINTR)) {
            return END;
        }
        if (got > 0) {
            r->place = 0;
            r->count = (size_t)got;
        }
    }
    return r->buffer[r->place++];
}

/* c is the first digit. -1 if it is not a permitted length and a colon. */
static int read_length(struct reader *r, int c)
{
    int length = 0;

    if (c < '0' || c > '9') {
        return -1;
    }
    while (c >= '0' && c <= '9') {
        length = length * 10 + (c - '0');
        if (length > LONGEST) {
            return -1;
        }
        c = next_byte(r);
    }
    return c == ':' ? length : -1;
}

static bool print_message(struct reader *r, int first)
{
    char text[LONGEST];
    int length = read_length(r, first);

    if (length == -1) {
        return false;
    }
    for (int i = 0; i < length; i++) {
        int c = next_byte(r);

        if (c == END) {
            return false;
        }
        text[i] = (char)c;
    }
    if (next_byte(r) != ',') {
        return false;
    }
    printf("[%.*s]\n", length, text);
    return true;
}

int main(void)
{
    static struct reader r = {.fd = STDIN_FILENO};
    int c = 0;

    while ((c = next_byte(&r)) != END) {
        if (c != '\n' && !print_message(&r, c)) {
            printf("bad message\n");
            return 1;
        }
    }
    return 0;
}
```

```output for=ex5.c
5:Hello,0:,
[Hello]
[]
9:one,
two:,
[one,
two:]
```

```output for=ex5.c input="5:Hello\n" exit=1
5:Hello
bad message
```

```output for=ex5.c input="99999999999999:x,\n" exit=1
99999999999999:x,
bad message
```

The second message in the first test contains a line break and a colon, and even something that looks like a new message. This does not matter, because the length has said beforehand how far it goes. With an end mark, this would not work.

Your `struct reader` is the inside of a `FILE`, by the way: a descriptor, a buffer, a place and a number.
:::
:::

## Quiz [Core]

```quiz
Q: `write(fd, data, 5000)` returns 3000. What do you do?
- [ ] report an error :: It is none. `errno` does not say anything either.
- [ ] write all 5000 bytes again :: Then the first 3000 would arrive twice.
- [x] write the remaining 2000, beginning at `data + 3000` :: Yes, and check again how many it were.
why: `done` counts, and the next call begins there.

Q: `read` returns -1, and `errno` is `EINTR`. What does it mean?
- [x] A signal came in between, simply call again :: Yes. Nothing has been lost.
- [ ] The connection has been cut :: For this, there are other errors, or 0.
- [ ] The buffer is too small :: Then you would only get fewer bytes.
why: `EINTR` is not a real error, but a request to repeat.

Q: A program reads 16 bytes with one `read` from the network, and only checks for -1. It has worked for two years. Is it right?
- [ ] Yes, two years are proof enough :: It was luck, or a fast network.
- [x] No, some day, only 9 bytes will come :: Yes. Then it calculates with 7 old bytes.
- [ ] Yes, because 16 is so small :: The border can be anywhere.
why: Mistakes in timing only show up when the timing changes.

Q: When is `read_all` the wrong choice?
- [ ] with files :: It works perfectly there.
- [ ] if signals can come :: It takes care of these.
- [x] if you do not know how many bytes will come :: Yes. It would wait for bytes that nobody sends.
why: First the length, then `read_all`.

Q: A message begins with its length, 4 bytes. What must you do before you use it?
- [ ] nothing, it was sent like this :: It comes from outside.
- [x] compare it with a largest permitted value :: Yes. Otherwise, somebody makes you reserve 4 gigabytes, or overflows your array.
- [ ] read it a second time :: The bytes are already gone from the stream.
why: Never trust a number from outside.
```

::: summary
- `read` returns what is there, at most as much as you asked for. `write` may stop in the middle.
- -1 with `EINTR` means: interrupted by a signal, call again.
- `read_all` and `write_all` count what is done, and ask for the rest. Put them into a module, and always use them.
- A stream has no borders. Sender and receiver agree: fixed length, an end mark, or the length first.
- Check lengths from outside before using them.

| Situation | What to do |
|---|---|
| `got > 0`, but less than needed | go on at `buffer + done` with `size - done` |
| `got == 0` | the end. Is something missing? |
| `-1` and `EINTR` | call again |
| `-1` and something else | report the error |
| test the rare case | `strace -e trace=read -e inject=read:error=EINTR:when=2` |
| full disk for testing | write to `/dev/full` |
:::

You can now read and write every file, if you are allowed to. But who decides this? What was the 0644 when creating a file? And how does a program find out how large a file is, or which files a folder contains? That is what the [next chapter](15-03-files-and-folders-on-linux.md) is about.
