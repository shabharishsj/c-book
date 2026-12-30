# System calls and file descriptors

This program prints two lines. For the first one, it uses `printf`, and for the second one, a function that you do not know yet, `write`:

```c file=order.c std=gnu17
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    printf("first\n");
    if (write(1, "second\n", 7) != 7) {
        return 1;
    }
    return 0;
}
```

```output for=order.c
first
second
```

As expected. Now the same program, unchanged, but its output goes through a pipe into another program (`./order | cat`):

```output for=order.c stream=stdout
second
first
```

The lines have changed places. Yet the program still executes the first line first.

You know a part of the explanation from [Buffering](09-17-buffering.md): `printf` collects its characters in a buffer. In a terminal, the buffer is emptied after each line. With a pipe, it is only emptied when it is full, or when the program ends. But `write` does not wait. It has overtaken `printf`, because it goes to the operating system directly, without a buffer in between.

This chapter is about this direct way. Here, your program speaks directly with the operating system.

::: goals
- Explain what a system call is, and what it costs
- Read and write files with `open`, `read`, `write` and `close`
- Say what a file descriptor is, and which number the next one gets
- Check for errors with -1 and `errno`
- Choose between `fopen` and `open`
:::

## A program can do very little by itself [Core]

A program can calculate, and change its own memory. That is all. It cannot reach the disk, the screen or the network. The processor does not allow it: while your program is running, the processor is in a restricted mode, and refuses every instruction that would touch a device.

Only one program runs without these restrictions: the **kernel**, the core of the operating system. It manages all devices, and also decides who may do what. If your program wants something from the outside world, it has to ask the kernel. Such a request is a **system call**. You have already watched some with `strace`, in [After the crash](12-03-after-the-crash.md).

```flow alt="The program calls write. The processor changes into the mode of the kernel. The kernel checks whether the request is allowed. If so, it does the work and returns a number. If not, it returns an error. Then the program goes on."
The program calls `write` -> The processor switches to the kernel -> Is this allowed?
Is this allowed? -yes-> The kernel does the work -> The program goes on with the result [good]
Is this allowed? -no-> The answer is an error [bad]
```

::: mental-model The counter in the archive
You are in a large archive. The shelves are behind a counter, and visitors are not allowed to go there. You fill in a slip: "Please bring me 100 pages of file number 3." You hand it over, and wait. The clerk is the kernel. The clerk checks whether you may see this file, goes to the shelf, and puts the pages onto your desk. Or the clerk says: "no permission", "does not exist".

You never see the shelves, and you need not know how they are arranged.

**Where this breaks down:** in the archive, the clerk is another person, and you could do something else in the meantime. With a system call, nobody comes. It is the same processor that changes its role for a moment, and your program stands still until the work is done.
:::

From C, a system call looks like a normal function. The functions for it are in the header `<unistd.h>` and in some others. They do not belong to the C standard, but to **POSIX**, a standard for operating systems. Linux and macOS follow it, and Windows does not. So in this part, we compile with `-std=gnu17`. With `-std=c17`, the headers would hide some of these functions, as you have seen in [Conditional compilation](09-12-conditional-compilation.md).

## Every open file has a number [Core]

With `fopen`, you get a `FILE *`. The kernel only gives you an `int`. This number is called a **file descriptor**. When your program starts, three are already open:

| Number | Name in C | Stream | Normally |
|---|---|---|---|
| 0 | `STDIN_FILENO` | `stdin` | the keyboard |
| 1 | `STDOUT_FILENO` | `stdout` | the screen |
| 2 | `STDERR_FILENO` | `stderr` | the screen |

So `write(1, "second\n", 7)` meant: write 7 bytes to number 1. There is no format, no buffer, and the 0 at the end of a text means nothing. You say how many bytes, and exactly these are written.

These four functions are enough for nearly everything. In the table, `fd` is a file descriptor, and `buffer` and `data` are addresses in your memory:

| Function | What it does | Returns |
|---|---|---|
| `open(name, flags)` | opens a file. `flags` says for what | the descriptor, or -1 |
| `read(fd, buffer, size)` | reads at most `size` bytes | how many it were, 0 at the end, or -1 |
| `write(fd, data, size)` | writes at most `size` bytes | how many it were, or -1 |
| `close(fd)` | closes | 0 or -1 |

Here is a program that uses all of them. It writes a note into a file, and reads it again:

```c file=note.c std=gnu17
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    const char *text = "Buy milk\n";
    char buffer[100];

    int fd = open("note.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
        perror("note.txt");
        return 1;
    }
    ssize_t written = write(fd, text, strlen(text));

    printf("descriptor %d, %zd bytes written\n", fd, written);
    close(fd);

    fd = open("note.txt", O_RDONLY);
    if (fd == -1) {
        perror("note.txt");
        return 1;
    }

    ssize_t got = read(fd, buffer, sizeof buffer);

    while (got > 0) {
        printf("%zd bytes: %.*s", got, (int)got, buffer);
        got = read(fd, buffer, sizeof buffer);
    }
    printf("the last read returned %zd\n", got);
    close(fd);
    return 0;
}
```

```output for=note.c
descriptor 3, 9 bytes written
9 bytes: Buy milk
the last read returned 0
```

Go through it from top to bottom:

- **The flags** say what you want to do. They are bits, and are combined with `|`, as in [Enums and flags](08-04-enums-and-flags.md). They are listed in the table below. Exactly one of the first three must be there.
- **0644** is only needed with `O_CREAT`. It says who may read and write the new file. (An octal number, because of the 0 at the front.) What it means exactly comes in [the chapter after next](15-03-files-and-folders-on-linux.md).
- **`ssize_t`** is a `size_t` with a sign, from the same header as `read`. It has to be, because -1 must be possible. It is printed with `%zd`.
- **`read` returns how many bytes it has really delivered.** We asked for 100, and got 9. Only these 9 are valid. There is *no 0 at the end*. That is why `printf` gets the length, with `%.*s`: the `*` takes the largest number of characters from the arguments.
- **0 means: the end.** Not an error, simply nothing more to come. With a keyboard, `read` waits until somebody has typed a line. There, Ctrl+D at the beginning of a line means the end.

| Flag | Meaning |
|---|---|
| `O_RDONLY` | only read |
| `O_WRONLY` | only write |
| `O_RDWR` | both |
| `O_CREAT` | create the file if it does not exist |
| `O_TRUNC` | delete the old content |
| `O_APPEND` | always write at the end |
| `O_EXCL` | together with `O_CREAT`: fail if the file already exists |

So `fopen(name, "w")` is the same as `O_WRONLY | O_CREAT | O_TRUNC`. And now you see that the `w` contains three decisions.

```quiz
Q: `read(fd, buffer, 100)` returns 40. What do you know?
- [ ] There was an error :: An error would be -1.
- [ ] The file is at its end :: Not necessarily. The end is only certain when `read` returns 0.
- [x] The first 40 bytes in the buffer are valid :: Yes, and nothing else.
why: Always work with the number that comes back, and never with the size of the buffer.
```

## If something goes wrong: -1 and errno [Core]

System calls do not stop the program. They return -1, and put the reason into `errno`. You know it from [Errno and reporting errors](09-15-errno-and-reporting-errors.md). Now you know where these reasons come from: they are the answers of the kernel.

```c file=reasons.c std=gnu17
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void try_open(const char *name, int flags)
{
    int fd = open(name, flags);

    if (fd == -1) {
        int reason = errno;             /* save it at once */

        printf("%-12s %d: %s\n", name, reason, strerror(reason));
        return;
    }
    printf("%-12s ok\n", name);
    close(fd);
}

int main(void)
{
    char c = 0;

    try_open("no-file.txt", O_RDONLY);
    try_open("/", O_WRONLY);
    try_open("/dev/null", O_WRONLY);
    if (read(-1, &c, 1) == -1) {
        perror("read");
    }
    return 0;
}
```

```output for=reasons.c
no-file.txt  2: No such file or directory
/            21: Is a directory
/dev/null    ok
read: Bad file descriptor
```

The rule has three parts:

1. **First look at the return value.** `errno` says something only if the function has returned -1.
2. **Then read `errno` at once.** The next function, even `printf`, may change it.
3. **The manual lists the possible reasons.** `man 2 open` shows the page for `open`. Section 2 contains the system calls, and section 3 the functions of the library. (So `man 3 printf`.) Look for the heading ERRORS. The key `q` leaves the page.

::: mistake A bracket in the wrong place
```c file=bracket.c std=gnu17 broken drop="-Wextra"
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int fd;

    if ((fd = open("no-file.txt", O_RDONLY) == -1)) {
        printf("could not open it, fd = %d\n", fd);
    }
    if ((fd = open("bracket.c", O_RDONLY) == -1)) {
        printf("could not open it\n");
    }
    printf("opened, fd = %d\n", fd);
    return 0;
}
```

```output for=bracket.c
could not open it, fd = 1
opened, fd = 0
```

**What you see:** the file was opened, and its number is said to be 0. But 0 is the keyboard. A `read(fd, ...)` would now wait for somebody to type.

**Why:** `==` is calculated before `=`. So `fd` gets the result of the comparison, 0 or 1, and not the descriptor.

**How to avoid it:** two lines in place of one. First `fd = open(...);`, and then `if (fd == -1)`.
:::

## The table behind the numbers [Core]

Why numbers, and which ones? For each running program, the kernel keeps a table of its open files. The descriptor is the *index* in this table. A new file always gets the **lowest free number**:

```c file=numbers.c std=gnu17
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int a = open("/dev/null", O_RDONLY);
    int b = open("/dev/null", O_RDONLY);

    printf("a = %d, b = %d\n", a, b);
    close(a);

    int c = open("/dev/null", O_RDONLY);

    printf("after closing a: c = %d\n", c);
    close(b);
    close(c);
    return 0;
}
```

```output for=numbers.c
a = 3, b = 4
after closing a: c = 3
```

0, 1 and 2 are taken, so `a` gets the 3. After it has been closed, the 3 is free again, and the next one gets it.

(`/dev/null` is a special file that is always there. Reading gives nothing, and everything that is written there disappears.)

Two things follow from this:

- **After `close`, the number is dangerous.** `a` still contains 3, but the 3 now belongs to `c`. Whoever writes to `a` by mistake writes into a completely different file, and there is no error message. It is the same mistake as with a pointer after `free`.
- **The table has an end.** Whoever forgets `close` uses up one place each time.

This program forgets it on purpose:

```c file=forget.c std=gnu17 build-only
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int opened = 0;

    while (open("/dev/null", O_RDONLY) != -1) {
        opened++;
    }
    perror("open");
    printf("it worked %d times\n", opened);
    return 0;
}
```

Normally, there are 1024 places. The command `ulimit -n 20` lowers this to 20 for all programs that are started afterwards. The round brackets around both commands make sure that this is only valid inside of them, and not for the rest of your terminal:

```console setup="gcc -std=gnu17 forget.c -o forget"
$ (ulimit -n 20; ./forget)
open: Too many open files
it worked 17 times
```

20 places, and three were already taken. In a program that runs for minutes, nobody notices a forgotten `close`, because the kernel closes everything when the program ends. But a server that forgets one file per visitor stops working after about a thousand visitors, perhaps after three weeks. Then the message `Too many open files` appears in a place that has nothing to do with the mistake. Valgrind finds the culprit: `valgrind --track-fds=yes`.

::: tip Look into the table of a running program
Each running program has a number, its PID. `ps` lists them. In the folder `/proc/PID/fd`, Linux shows all open files of this program, for example with `ls -l /proc/4711/fd`. If the list becomes longer and longer, a `close` is missing.
:::

## What does a system call cost? [Core]

The change into the kernel and back takes time: usually some hundred nanoseconds, and a normal function call takes one or two. This does not matter if there is much to do each time. But what if somebody reads a file byte by byte?

```c file=bytes.c std=gnu17 args="1000 bytes.c" quiet
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

enum { MOST = 65536 };

int main(int argc, char *argv[])
{
    static char buffer[MOST];
    int size = argc == 3 ? atoi(argv[1]) : 0;

    if (size < 1 || size > MOST) {
        printf("Usage: bytes SIZE FILE\n");
        return 2;
    }

    int fd = open(argv[2], O_RDONLY);
    long total = 0;
    ssize_t got = 0;

    if (fd == -1) {
        perror(argv[2]);
        return 1;
    }
    while ((got = read(fd, buffer, (size_t)size)) > 0) {
        total += got;
    }
    close(fd);
    printf("%ld bytes\n", total);
    return 0;
}
```

The file has 100,000 bytes. `strace` prints one line for each `read`, and `grep -c` counts these lines. (`2>&1` is needed because `strace` prints to stderr.)

```console setup="gcc -std=gnu17 -O2 bytes.c -o bytes; head -c 100000 /dev/zero > big.dat"
$ strace -e trace=read ./bytes 1 big.dat 2>&1 | grep -c read
100002
$ strace -e trace=read ./bytes 4096 big.dat 2>&1 | grep -c read
27
```

In both cases, one of them comes from loading the program, and the last one returns 0, the end. So 100,000 calls are left for the first one, and 25 for the second one. The result is the same, but the first program has gone to the counter 100,000 times, to fetch a single byte each time.

That is exactly why `fopen`, `getc` and `printf` exist. They stand on *your* side, fetch 4096 bytes at once, and hand them out one by one. So here is the whole way of a character:

```layers alt="From top to bottom: your program calls printf. The C library collects in a buffer. The system call write goes into the kernel. The kernel gives it to the driver of the device."
Your program | `printf("Hello\n")`
C library | formats, and collects in a buffer
**System call** | `write(1, "Hello\n", 6)`
Kernel | checks, and finds the right driver
Device | screen, disk, network
```

Now you can also explain the two lines at the beginning of this chapter: `first` was still waiting in the second layer, while `second` began in the third one.

### Which one do I take?

| Take `fopen` and `printf` for | Take `open` and `read` for |
|---|---|
| text, lines, numbers, normal files | devices, pipes and network connections |
| programs that should also run on Windows | deciding yourself *when* something is sent |
| many small pieces | special wishes, such as "only create it if it does not exist" |

Do not mix them for the same file. If you have to: `fflush(stdout)` before `write`. And there are two bridges: `fileno(file)` tells you the descriptor of a stream, and `fdopen(fd, "r")` makes a stream out of a descriptor.

::: fun-fact A missing letter
In early Unix, one created files with a function of its own: `creat`, without the last e. It still exists today. Ken Thompson, one of the two inventors of Unix, was once asked what he would do differently if he could begin again. His answer: "I'd spell creat with an e."
:::

::: in-firmware And on a chip without an operating system?
There is no kernel and no counter there. Your program may do everything, and writes directly into the registers of the devices. But `printf` still wants to call `write` at the end. That is why the usual C library for small chips, *newlib*, leaves a gap: you write a function `_write(int fd, char *data, int size)` yourself, and send the bytes over the serial interface. After that, `printf` works. So the layers are the same as above. Only the lowest ones are built by you.
:::

::: wondering Why does `read` not simply return a complete line?
Because the kernel does not know what a line is. For it, every file is just one byte after the other. What they mean is decided by the programs: text, picture or music. This simplicity is the reason why the same four functions work with files, keyboards, pipes and network connections. In the following chapters, you will meet all of them.
:::

## Two descriptors, one file [Deeper]

How does the kernel know where to go on reading? For each *opening*, it keeps a position. Each `read` moves it forward. `lseek(fd, 0, SEEK_SET)` sets it to the beginning. It works like `fseek` for a stream.

But what if there are two descriptors for the same file? It depends on how the second one was made:

```c file=shared.c std=gnu17
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

static void show(const char *who, int fd)
{
    char text[4] = "";

    if (read(fd, text, 3) == 3) {
        printf("%s reads %s\n", who, text);
    }
}

int main(void)
{
    int fd = open("letters.txt", O_RDWR | O_CREAT | O_TRUNC, 0644);

    if (fd == -1 || write(fd, "abcdefghi", 9) != 9) {
        perror("letters.txt");
        return 1;
    }
    lseek(fd, 0, SEEK_SET);             /* back to the beginning */

    int other = open("letters.txt", O_RDONLY);      /* opened once more */
    int copy = dup(fd);                             /* a second number for fd */

    show("fd   ", fd);
    show("other", other);
    show("copy ", copy);
    show("other", other);
    close(copy);
    close(other);
    close(fd);
    unlink("letters.txt");              /* deletes the file */
    return 0;
}
```

```output for=shared.c
fd    reads abc
other reads abc
copy  reads def
other reads def
```

`other` has been opened on its own, so it has a position of its own, and begins at `abc`. But `copy` was made with `dup`, short for *duplicate*. This is only a second number for the *same* opening. So both share the position, and `copy` goes on where `fd` has stopped.

So there are two tables: the numbers of the program, and behind them the openings with their positions. Several numbers can point to one opening, like two pointers to one structure. It is only closed when the last number is closed. In [Pipes](15-05-pipes.md), `dup` becomes the most important tool.

**`O_APPEND`** is more than "go to the end once". With this flag, the kernel goes to the current end before *every* `write`, and does both in one step. This matters if two programs write into the same log at the same time. With `lseek` and `write` as two steps, this could happen: A goes to the end. B goes to the end, to the same place. A writes. B writes, and overwrites the line of A. With `O_APPEND`, there is no gap between the two steps.

## Without the library [Expert]

`write` in the C library is a function of a few lines. It puts a number and the arguments into registers, and then executes a special instruction. You can do this yourself, with [inline assembly](13-16-inline-assembly.md). Each system call has a number. Which register it belongs in, and which ones the arguments, is laid down for each kind of processor. In the program, `"a"`, `"D"`, `"S"` and `"d"` are the registers rax, rdi, rsi and rdx of x86-64. On ARM, one names the registers directly, with `__asm__("x8")` behind the variable:

```c file=raw.c std=gnu17
#include <stdio.h>
#include <string.h>

/* The system call write, without the C library. */
static long raw_write(long fd, const void *data, unsigned long size)
{
#if defined __x86_64__
    long result = 1;                            /* 1 is the number of write */

    __asm__ volatile ("syscall"
                      : "+a" (result)
                      : "D" (fd), "S" (data), "d" (size)
                      : "rcx", "r11", "memory");
    return result;
#elif defined __aarch64__
    register long number __asm__("x8") = 64;    /* on ARM, it is 64 */
    register long result __asm__("x0") = fd;
    register const void *from __asm__("x1") = data;
    register unsigned long count __asm__("x2") = size;

    __asm__ volatile ("svc 0"
                      : "+r" (result)
                      : "r" (number), "r" (from), "r" (count)
                      : "memory");
    return result;
#else
#error "only for x86-64 and ARM64"
#endif
}

int main(void)
{
    const char *text = "straight to the kernel\n";

    printf("result: %ld\n", raw_write(1, text, strlen(text)));
    printf("result: %ld\n", raw_write(99, text, strlen(text)));
    return 0;
}
```

```output for=raw.c
straight to the kernel
result: 23
result: -9
```

The second call shows something interesting. Number 99 is not open. The kernel does not return -1, but -9, and 9 is `EBADF`, "bad file descriptor". So the kernel knows no `errno`. It returns the negative number of the error. Only the function in the library turns it into -1, and puts the 9 into `errno`.

- **The numbers of the system calls never change** on Linux. A program from twenty years ago still runs. For rare calls without a function in the library, there is `syscall(number, ...)` in `<unistd.h>`.
- **Some questions need no change into the kernel.** The time is asked for so often that Linux puts a small piece of code of its own into the memory of every program, the *vDSO*. It reads the clock without changing into the kernel. That is why `strace` does not show it when a program asks for the time.
- **Several requests at once:** with *io_uring*, a program puts its requests into a ring buffer which it shares with the kernel. The kernel puts the results into a second one. So thousands of requests need only a few system calls. These are the rings that you know from [Ring buffer](14-06-ring-buffer.md).

## Exercises [Core]

::: exercise 1 Which numbers?
Which four lines does this program print? Think first, then run it.

```c file=ex1.c std=gnu17
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int a = open("/dev/null", O_RDONLY);
    int b = open("/dev/null", O_RDONLY);
    int c = open("/dev/null", O_RDONLY);

    printf("%d %d %d\n", a, b, c);
    close(b);
    close(a);

    int d = open("/dev/null", O_RDONLY);
    int e = open("/dev/null", O_RDONLY);
    int f = open("/dev/null", O_RDONLY);

    printf("%d %d %d\n", d, e, f);
    close(c);
    printf("%d\n", close(c));
    close(d);
    close(e);
    close(f);
    printf("%d\n", open("no-such-file", O_RDONLY));
    return 0;
}
```

Then change it: swap the lines `close(b);` and `close(a);`. Does anything change in the second line?

::: hint
The lowest free number is taken, and not the one that became free last.
:::

::: solution
```output for=ex1.c
3 4 5
3 4 6
-1
-1
```

After closing, 3 and 4 are free. `d` gets the lower one, the 3, and `e` the 4. `f` finds nothing free below 6. If you swap the two lines, nothing changes, because only the lowest free number counts.

The second `close(c)` fails, because number 5 is already closed. Here, this is harmless. In a larger program, somebody else could have got the 5 in the meantime, and you would close *their* file.
:::
:::

::: exercise 2 Count the lines
Complete the program. It counts the lines of its standard input, using only `read`. A line ends with `\n`.

```c file=ex2-start.c std=gnu17 starter
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[4096];
    ssize_t got = 0;
    long lines = 0;

    /* TODO: read until the end, and count each '\n' */

    if (got == -1) {
        perror("read");
        return 1;
    }
    printf("%ld lines\n", lines);
    return 0;
}
```

For the input of the three lines `one`, `two` and `three`, it prints `3 lines`. Without any input, `0 lines`.

::: hint
Two loops: the outer one as long as `read` delivers more than 0. The inner one over the `got` bytes that have really arrived.
:::

::: solution
```c file=ex2.c std=gnu17 input="one\ntwo\nthree\n"
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[4096];
    ssize_t got = 0;
    long lines = 0;

    while ((got = read(STDIN_FILENO, buffer, sizeof buffer)) > 0) {
        for (ssize_t i = 0; i < got; i++) {
            if (buffer[i] == '\n') {
                lines++;
            }
        }
    }
    if (got == -1) {
        perror("read");
        return 1;
    }
    printf("%ld lines\n", lines);
    return 0;
}
```

```output for=ex2.c
one
two
three
3 lines
```

```output for=ex2.c input=""
0 lines
```

Here, the brackets around the assignment are in the right place: first the whole assignment, then the comparison with 0.
:::
:::

::: exercise 3 The copy has too much
This program copies its input to its output. But for `echo Hello | ./ex3`, much more comes out. Find the mistake, and repair it. While you are there: is the result of `write` checked correctly?

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[16] = "................";

    while (read(STDIN_FILENO, buffer, sizeof buffer) > 0) {
        if (write(STDOUT_FILENO, buffer, sizeof buffer) == 0) {
            return 1;
        }
    }
    return 0;
}
```

If `write` does not write everything, the repaired program prints `could not write everything` to stderr, and ends with 1. (Why not with `perror`? If `write` has written *less* than asked for, this is not -1, and `errno` says nothing.)

::: hint
How many bytes of the buffer are valid after a `read`?
:::

::: solution
```c file=ex3.c std=gnu17 input="Hello\n"
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[16];
    ssize_t got = 0;

    while ((got = read(STDIN_FILENO, buffer, sizeof buffer)) > 0) {
        if (write(STDOUT_FILENO, buffer, (size_t)got) != got) {
            fprintf(stderr, "could not write everything\n");
            return 1;
        }
    }
    if (got == -1) {
        perror("read");
        return 1;
    }
    return 0;
}
```

```output for=ex3.c
Hello
Hello
```

```output for=ex3.c input="A line that is longer than the buffer\n"
A line that is longer than the buffer
A line that is longer than the buffer
```

The program had forgotten the return value of `read`, and always wrote 16 bytes. And an error of `write` is -1, not 0, so it would never have been noticed.
:::
:::

::: exercise 4 Your own cat
Write `ex4.c`. It gets file names as arguments, and writes the contents of all files one after the other to standard output, as `cat` does. Use only `open`, `read`, `write` and `close` for the files. The name `-` stands for standard input. If a file cannot be read, print `ex4: NAME: REASON` to stderr, go on with the next one, and return 1 at the end. Without arguments, it copies standard input.

Two tests: `echo Hello | ./ex4 -` prints `Hello`. And `echo Hello | ./ex4 missing.txt -` first prints `ex4: missing.txt: No such file or directory`, and then `Hello`.

::: hint
Write a function `bool copy(int fd)`. Then `main` only decides which descriptor it gets.
:::

::: hint
Do not close standard input. Only close what you have opened yourself.
:::

::: solution
```c file=ex4.c std=gnu17 args="-" input="Hello\n"
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* Everything from fd to standard output. false with errno set if not. */
static bool copy(int fd)
{
    char buffer[4096];
    ssize_t got = 0;

    while ((got = read(fd, buffer, sizeof buffer)) > 0) {
        ssize_t written = write(STDOUT_FILENO, buffer, (size_t)got);

        if (written != got) {
            if (written != -1) {
                errno = EIO;            /* only a part: errno is not set then */
            }
            return false;
        }
    }
    return got == 0;
}

static bool copy_file(const char *name)
{
    if (strcmp(name, "-") == 0) {
        return copy(STDIN_FILENO);
    }

    int fd = open(name, O_RDONLY);

    if (fd == -1) {
        return false;
    }

    bool ok = copy(fd);
    int reason = errno;

    close(fd);
    errno = reason;                     /* close may have changed it */
    return ok;
}

int main(int argc, char *argv[])
{
    int result = 0;

    if (argc == 1 && !copy_file("-")) {
        perror("ex4");
        return 1;
    }
    for (int i = 1; i < argc; i++) {
        if (!copy_file(argv[i])) {
            fprintf(stderr, "ex4: %s: %s\n", argv[i], strerror(errno));
            result = 1;
        }
    }
    return result;
}
```

```output for=ex4.c
Hello
Hello
```

```output for=ex4.c args="missing.txt -" input="Hello\n" exit=1
ex4: missing.txt: No such file or directory
Hello
Hello
```

```output for=ex4.c args="/ missing.txt" input="" exit=1
ex4: /: Is a directory
ex4: missing.txt: No such file or directory
```

A folder can be opened, but not read. So with `/`, the error only comes from `read`.
:::
:::

::: challenge 5 Your own tee
Write `ex5.c`. `./ex5 FILE` copies standard input to standard output *and* into the file at the same time. With `./ex5 -a FILE`, it appends to the file. An existing file is otherwise replaced. Wrong use prints `Usage: ex5 [-a] FILE` to stderr and returns 2. If the file cannot be opened, `ex5: NAME: REASON` and 1. If something goes wrong while copying, `ex5: not everything was copied` and 1.

Every input must appear on the screen at once, and not only at the end. Why is this easier with `read` and `write` than with `getchar` and `putchar`?

::: hint
Only one flag is different between the two cases: `O_TRUNC` or `O_APPEND`.
:::

::: solution
```c file=ex5.c std=gnu17 args="/dev/null" input="one\ntwo\n"
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    bool append = argc == 3 && strcmp(argv[1], "-a") == 0;

    if (argc != 2 && !append) {
        fprintf(stderr, "Usage: ex5 [-a] FILE\n");
        return 2;
    }

    const char *name = argv[argc - 1];
    int fd = open(name, O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC), 0644);

    if (fd == -1) {
        fprintf(stderr, "ex5: %s: %s\n", name, strerror(errno));
        return 1;
    }

    char buffer[4096];
    ssize_t got = 0;
    bool ok = true;

    while (ok && (got = read(STDIN_FILENO, buffer, sizeof buffer)) > 0) {
        ok = write(STDOUT_FILENO, buffer, (size_t)got) == got
             && write(fd, buffer, (size_t)got) == got;
    }
    if (!ok || got == -1) {
        fprintf(stderr, "ex5: not everything was copied\n");
        ok = false;
    }
    if (close(fd) == -1) {
        perror(name);
        ok = false;
    }
    return ok ? 0 : 1;
}
```

```output for=ex5.c
one
one
two
two
```

```output for=ex5.c args="" input="" exit=2
Usage: ex5 [-a] FILE
```

```output for=ex5.c args="no-folder/x" input="" exit=1
ex5: no-folder/x: No such file or directory
```

In the terminal, with a file:

```console setup="gcc -std=gnu17 ex5.c -o ex5"
$ echo "Monday" | ./ex5 days.txt
Monday
$ echo "Tuesday" | ./ex5 -a days.txt
Tuesday
$ cat days.txt
Monday
Tuesday
```

`write` has no buffer on your side. What `read` has delivered is passed on immediately. With `putchar`, you would have to think of `fflush`.
:::
:::

## Quiz [Core]

```quiz
Q: What is a system call?
- [ ] a function that is especially fast :: On the contrary, it is slower than a normal function.
- [x] a request to the kernel, which does something for the program :: Yes. Without it, a program cannot reach anything outside of its own memory.
- [ ] a call from one program to another :: For this, one needs the kernel as well.
why: The processor itself makes sure that no program goes past the kernel.

Q: 0, 1, 2, 3, 4 and 5 are open. You close 4, and then 3. Which number does the next file get?
- [x] 3 :: Yes. The lowest free one.
- [ ] 4 :: This one became free first, but it does not matter.
- [ ] 6 :: Free places are used again.
why: The kernel looks through the table from the front.

Q: `read` returns 0. What does it mean?
- [ ] an error :: That would be -1.
- [ ] Right now, nothing is there, try again :: For this, there is an error of its own, `EAGAIN`.
- [x] the end of the file :: Yes. Nothing more will come.
why: More than 0: so many bytes. 0: the end. -1: look at `errno`.

Q: A program writes with `printf` and `write` to the screen. If the output goes into a file, the order is wrong. What helps?
- [ ] a pause after `printf` :: The buffer does not care about time.
- [x] `fflush(stdout)` before each `write` :: Yes. Then the buffer is empty before the other one overtakes it.
- [ ] closing descriptor 1 :: Then nothing is written any more.
why: `printf` collects, and `write` goes to the kernel at once.

Q: Why is `errno` saved in a variable before `printf` is called?
- [ ] `errno` can only be read once :: It can be read as often as you like.
- [ ] `printf` cannot print `errno` directly :: It is a normal `int`.
- [x] `printf` may change it itself :: Yes. It uses system calls, too.
why: Every function of the library is allowed to change `errno`, even if it succeeds.
```

::: summary
- A program reaches devices only through the kernel, with system calls. In C, they look like normal functions.
- `open` returns a file descriptor, a small number. 0, 1 and 2 are open from the start. A new file gets the lowest free one.
- `read` and `write` say how many bytes it were. Only these count. 0 from `read` means the end.
- With -1, the reason is in `errno`. Read it at once.
- Each system call costs time. `fopen` and `printf` collect in a buffer, and need fewer of them.

| Task | Code |
|---|---|
| open for reading | `int fd = open(name, O_RDONLY);` |
| create or replace | `open(name, O_WRONLY \| O_CREAT \| O_TRUNC, 0644)` |
| append | `O_APPEND` in place of `O_TRUNC` |
| read until the end | `while ((got = read(fd, buffer, sizeof buffer)) > 0)` |
| write | `write(fd, buffer, (size_t)got)` |
| close | `close(fd);` |
| the manual | `man 2 open` |
:::

In every program of this chapter, `write` was only used once for each piece, and we hoped that it writes everything. With files, this nearly always works. With pipes and networks, it does not: there, `read` brings half a message, and `write` stops in the middle. The [next chapter](15-02-when-reads-come-up-short.md) is about this.
