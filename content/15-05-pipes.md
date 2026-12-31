# Pipes

You know this from the terminal: `ls | wc -l` counts the files in a folder. The program `ls` knows nothing about `wc`, and `wc` knows nothing about `ls`. Each of them only does what it always does.

In this chapter, you will build the line between them by yourself. It is only a few lines of C. But they contain a trap into which nearly everybody falls. Look at this program. A child sends the word `hello` to its parent. The parent reads until the end, and prints how many bytes there were:

```c file=hangs.c std=gnu17 build-only
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    char buffer[100];
    ssize_t got = 0;
    long total = 0;

    if (pipe(ends) == -1) {
        return 1;
    }
    if (fork() == 0) {
        _exit(write(ends[1], "hello", 5) == 5 ? 0 : 1);
    }
    while ((got = read(ends[0], buffer, sizeof buffer)) > 0) {
        total += got;
        printf("%ld bytes so far\n", total);
        fflush(stdout);
    }
    printf("finished\n");
    wait(NULL);
    return 0;
}
```

We start it with `timeout 1`. This ends it after one second, if it has not finished by then. In this case, `timeout` returns 124 for "the time was up":

```console setup="gcc -std=gnu17 hangs.c -o hangs"
$ timeout 1 ./hangs; echo "result $?"
5 bytes so far
result 124
```

The word has arrived. The child has ended long ago. But `finished` never appears. The parent is waiting for more, and nobody is there who could send anything.

Who is still holding the pipe open? The answer is in the third section, and one single line repairs the program.

::: goals
- Connect two processes with a pipe
- Close the right ends, and say why this is necessary
- Send the output of a program into a file or into a pipe, with `dup2`
- Build `a | b` by yourself
- Say what happens if a pipe is full, or if nobody reads any more
:::

## A tube in the kernel [Core]

`pipe(ends)` creates a pipe, and gives you two file descriptors: `ends[0]` for reading, `ends[1]` for writing. (As a help for remembering: 0 is standard input, 1 is standard output.) What is written at one end can be read at the other one, in the same order.

First without a second process:

```c file=tube.c std=gnu17
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    char buffer[100];

    if (pipe(ends) == -1) {
        perror("pipe");
        return 1;
    }
    printf("reading end %d, writing end %d\n", ends[0], ends[1]);
    if (write(ends[1], "one", 3) != 3 || write(ends[1], "two", 3) != 3) {
        perror("write");
        return 1;
    }

    ssize_t got = read(ends[0], buffer, sizeof buffer);

    printf("%zd bytes: %.*s\n", got, (int)got, buffer);
    close(ends[1]);
    got = read(ends[0], buffer, sizeof buffer);
    printf("after closing the writing end: %zd\n", got);
    close(ends[0]);
    return 0;
}
```

```output for=tube.c
reading end 3, writing end 4
6 bytes: onetwo
after closing the writing end: 0
```

You already know nearly everything that you see here:

- The two `write` calls arrive as *one* piece. A pipe is a stream, without borders. ([When reads come up short](15-02-when-reads-come-up-short.md))
- The bytes are waiting in the kernel in the meantime. It keeps a buffer for each pipe, a queue with a fixed size. On Linux, it is normally 65,536 bytes.
- `read` returns 0 as soon as the writing end is closed *and* everything has been read.

A pipe has no name, and is not on the disk. How does another process get to it? By inheriting it: after `fork`, the child has the same open descriptors.

## Between two processes [Core]

First create the pipe, then `fork`. Now both processes have both ends. One of them writes, the other one reads. And **each closes the end that it does not need**:

```c file=letter.c std=gnu17
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int ends[2];

    if (pipe(ends) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {                           /* the child writes */
        const char *text = "hello from the child";
        ssize_t size = (ssize_t)strlen(text);

        close(ends[0]);
        _exit(write(ends[1], text, strlen(text)) == size ? 0 : 1);
    }

    char buffer[100];                           /* the parent reads */
    ssize_t got = 0;
    long total = 0;

    close(ends[1]);                             /* important! */
    while ((got = read(ends[0], buffer, sizeof buffer)) > 0) {
        total += got;
    }
    printf("%ld bytes, finished\n", total);
    close(ends[0]);
    waitpid(child, NULL, 0);
    return 0;
}
```

```output for=letter.c
20 bytes, finished
```

```layers alt="Descriptors after closing. The child has only the writing end, the parent has only the reading end, and the kernel holds the bytes between them."
Child | `ends[0]` closed | `ends[1]` writes into the pipe
Kernel | the bytes that are on their way | up to 65,536 bytes
Parent | `ends[0]` reads from the pipe | `ends[1]` closed
```

## Why closing is so important [Core]

When does `read` return 0? When *no* writing end is open any more, in the whole system. The kernel counts them.

After `fork`, there are two writing ends: one in the child, and one in the parent. In the program from the beginning, the child ended, and so its writing end was closed. But the second one was still open, in the *parent itself*. So the kernel said to the parent: "Somebody could still write something. Wait." And the only one who could have written was the parent, who was waiting.

```memory-diagram title="Who holds the writing end?"
# Directly after fork: two writing ends are open
[parent]
ends[0] | - | reads -> kernel.pipe
ends[1] | - | writes -> kernel.pipe
[child]
ends[0] | - | reads -> kernel.pipe
ends[1] | - | writes -> kernel.pipe
[kernel]
pipe | - | writing ends: 2
# The child has ended. The parent has closed nothing: read waits for ever
[parent]
ends[0] | - | reads -> kernel.pipe
ends[1] | - | writes -> kernel.pipe
[kernel]
pipe | - | writing ends: 1
# With close(ends[1]) in the parent: read returns 0
[parent]
ends[0] | - | reads -> kernel.pipe
ends[1] | - | closed
[kernel]
pipe | - | writing ends: 0
```

The missing line is `close(ends[1]);` in the parent, before reading.

And the *reading* ends? They are the other side of the same rule. If a reader has ended, the writer should notice that nobody is listening any more. But as long as a reading end is open somewhere, perhaps in the writer itself, the kernel believes that somebody could still read. Then the pipe fills up, and the writer waits for ever. More about this follows in the section "Full, or without a reader".

::: mental-model The speaking tube
On old ships, a tube led from the bridge down to the engine room. Whoever spoke in at the top could be heard at the bottom. At the end of the shift, the man below listens until he hears all lids at the top being closed. Then he knows: nothing more will come.

Now somebody has built a second opening, beside the listener himself. He has forgotten it, and its lid is open. So he goes on listening for ever.

**Where this breaks down:** a real tube does not store anything. In a pipe, the words remain until somebody fetches them. And each word is only heard once: if two processes read from the same pipe, each byte goes to only one of them.
:::

```quiz
Q: A parent starts three children, which all inherit the same writing end. When does the parent see the end of the pipe?
- [ ] when the first child ends :: The other two could still write.
- [ ] when all three children have ended, whatever the parent does :: Only if the parent has closed its own writing end, too.
- [x] when all three have ended, and the parent has closed its own writing end :: Yes. The last one counts.
why: The kernel counts all open writing ends. Only at 0 does the pipe end.
```

## Another place for the output: dup2 [Core]

How does the shell manage `ls > list.txt`? `ls` knows nothing about the file. It writes to descriptor 1, as always. So the shell must make sure that the number 1 leads somewhere else, *before* `ls` starts.

This is what **`dup2(old, new)`** is for. Afterwards, the number `new` leads to the same place as `old`. If `new` was open, it is closed first.

And when? In the gap between `fork` and `exec`:

```c file=redirect.c std=gnu17
#include <fcntl.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {
        int fd = open("list.tmp", O_WRONLY | O_CREAT | O_TRUNC, 0666);

        if (fd == -1 || dup2(fd, STDOUT_FILENO) == -1) {
            perror("list.tmp");
            _exit(1);
        }
        close(fd);                              /* descriptor 1 is enough */
        execlp("echo", "echo", "written by echo", (char *)NULL);
        perror("echo");
        _exit(127);
    }
    waitpid(child, NULL, 0);
    printf("echo has ended\n");

    char text[100] = "";
    FILE *file = fopen("list.tmp", "r");

    if (file != NULL && fgets(text, sizeof text, file) != NULL) {
        printf("in the file: %s", text);
    }
    if (file != NULL) {
        fclose(file);
    }
    unlink("list.tmp");
    return 0;
}
```

```output for=redirect.c
echo has ended
in the file: written by echo
```

The table of open files in the child, step by step:

| After | 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| `fork` | keyboard | screen | screen | |
| `open` | keyboard | screen | screen | **list.tmp** |
| `dup2(fd, 1)` | keyboard | **list.tmp** | screen | list.tmp |
| `close(fd)` | keyboard | list.tmp | screen | |
| `exec` | keyboard | list.tmp | screen | |

`exec` exchanges the program, but not the table. So `echo` finds the file under number 1, and writes into it without knowing. The parent has its own table, and is not affected.

(`execlp` is a relative of `execvp`. It takes the arguments one by one, and at the end a `NULL` pointer. The cast is necessary, as with all variadic functions.)

## Your own `a | b` [Core]

Now everything comes together: one pipe, two children. The first one gets the writing end as its number 1, the second one the reading end as its number 0. This is `echo "one two three" | wc -w`:

```c file=pipeline.c std=gnu17
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

/* Starts a program. Its descriptor `target` (0 or 1) will lead to
   ends[mine], so to one of the two ends of the pipe. */
static pid_t start(char *const argv[], int ends[2], int mine, int target)
{
    pid_t child = fork();

    if (child != 0) {
        return child;                           /* the parent, or an error */
    }
    if (dup2(ends[mine], target) == -1) {
        perror("dup2");
        _exit(1);
    }
    close(ends[0]);
    close(ends[1]);
    execvp(argv[0], argv);
    perror(argv[0]);
    _exit(127);
}

int main(void)
{
    char *first[] = {"echo", "one two three", NULL};
    char *second[] = {"wc", "-w", NULL};
    int ends[2];

    if (pipe(ends) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t a = start(first, ends, 1, STDOUT_FILENO);
    pid_t b = start(second, ends, 0, STDIN_FILENO);

    close(ends[0]);
    close(ends[1]);                             /* the parent needs neither */
    if (a > 0) {
        waitpid(a, NULL, 0);
    }
    if (b > 0) {
        waitpid(b, NULL, 0);
    }
    return a > 0 && b > 0 ? 0 : 1;
}
```

```output for=pipeline.c
3
```

Count the `close` calls. After `dup2`, both ends are closed in each child, because the numbers 0 and 1 are enough. And in the parent, both ends are closed as well. If a *writing* end remains open in the parent or in `wc`, `wc` waits for ever. A forgotten reading end does not harm this small example. But it does if the reader ends early, as described above. So make it a habit to close all of them.

Notice also that both children are started *before* the parent waits. They run at the same time. This is necessary, as you will see at once.

::: fun-fact One feverish night
Douglas McIlroy at Bell Labs had wanted to connect programs like garden hoses for years. He described his idea at the blackboard, and nobody built it. Around 1972, he had finally convinced the others. Ken Thompson added `pipe` to the system "in one feverish night", as McIlroy later wrote, and at once changed many commands so that they could be connected. The next day, everybody in the office was trying out lines with several programs one behind the other.
:::

## Full, or without a reader [Core]

Two cases remain. What happens if the writer is faster than the reader?

**The pipe is full.** Then `write` waits until there is room again. The faster one is slowed down automatically. That is why `cat huge-file | slow-program` needs hardly any memory: never more than 64 KiB are on the way. This is the ring buffer from [Part 14](14-06-ring-buffer.md), with a kernel that puts both sides to sleep and wakes them up.

But one can also block oneself with it:

::: mistake Waiting first, and reading afterwards
```c
pid_t child = fork();
/* ... the child writes 100,000 bytes into the pipe ... */
waitpid(child, NULL, 0);                /* first wait until it has ended */
got = read(ends[0], buffer, size);      /* and then read */
```

**What you see:** with small amounts of data, everything works. With larger ones, the program hangs.

**Why:** after 65,536 bytes, the pipe is full. The child waits until somebody reads. The parent waits until the child ends. Both wait for ever: a deadlock, just as with two mutexes.

**How to avoid it:** first read until the end, then `waitpid`.
:::

**Nobody reads any more.** `yes` prints `y` for ever, and `head -n 2` only reads two lines and then ends. Why does `yes` stop?

```console
$ yes | head -n 2; echo "yes: ${PIPESTATUS[0]}"
y
y
yes: 141
```

(`PIPESTATUS[0]` is the exit status of the first program in the pipe.) 141 is 128 + 13, and signal 13 is `SIGPIPE`. If a program writes into a pipe without any reading end, the kernel sends it this signal, and it ends. This is useful: the whole line of programs ends as soon as the last one has seen enough.

For a server, however, it is dangerous. The same rule holds for network connections: if a visitor hangs up too early, and the server still writes something, the signal ends the whole server. Such programs switch the signal off with `signal(SIGPIPE, SIG_IGN)`. Then `write` returns -1 with the error `EPIPE`, "Broken pipe", and the program can deal with it.

::: tip The comfortable version
If you only want to read the output of another program, `popen` is enough:

```c
FILE *p = popen("ls -l", "r");          /* then fgets(line, size, p) */
int status = pclose(p);                 /* and not fclose */
```

It does `pipe`, `fork`, `dup2` and `exec`, and gives you a normal stream. But a shell reads the command. So the same is true as for `system`: never put in any text from outside.
:::

::: in-firmware Pipes between tasks
FreeRTOS has *queues* and *stream buffers* for the same purpose. One task puts something in, the other one takes it out, and whoever finds nothing or has no room sleeps. There, too, you have to answer the question of the full pipe: wait, or refuse? A task may wait. An interrupt must never wait, so it may only try, and count what is lost.
:::

::: wondering Could I use one pipe for both directions?
Technically, both processes have both ends. But then a process could read back its own words, because nobody can say for whom a byte is meant. So one takes two pipes, one for each direction. And be careful: if both sides first write a lot and only then read, both pipes can be full, and everything stands still.
:::

## Pipes with a name, and how large they are [Deeper]

A pipe from `pipe` can only be used by relatives, because it has to be inherited. For strangers, there are pipes with a name in a folder, **FIFOs**:

```console
$ mkfifo mailbox
$ (echo "Good morning" > mailbox) &
$ cat mailbox
Good morning
$ stat -c "%A %F" mailbox | cut -c 1,11-
p fifo
```

(In the last line, `cut` keeps only the first letter of the permissions, a `p` for pipe, and the kind.) The first command runs in the background, because of the `&`. This is necessary, because `open` waits here until the other side has opened it as well. After that, it behaves like a normal pipe. The bytes never go to the disk. Only the name is there.

And is it true that 65,536 bytes fit into a pipe? One can try it out. With `O_NONBLOCK`, `write` does not wait when the pipe is full, but returns -1 with `EAGAIN`:

```c file=size.c std=gnu17
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    long count = 0;

    if (pipe(ends) == -1 || fcntl(ends[1], F_SETFL, O_NONBLOCK) == -1) {
        perror("pipe");
        return 1;
    }
    while (write(ends[1], "x", 1) == 1) {
        count++;
    }
    printf("%ld bytes, then: %s\n", count, errno == EAGAIN ? "full" : "an error");
    close(ends[0]);
    close(ends[1]);
    return 0;
}
```

```output for=size.c
65536 bytes, then: full
```

`fcntl` changes the properties of an open descriptor. On another system, a pipe can be larger or smaller. So never rely on these 65,536 bytes.

## Without leaks, and without copying [Expert]

- **`pipe2(ends, O_CLOEXEC)`** creates both ends so that they are closed automatically at `exec`. In programs with several threads, this is the only safe way: otherwise, another thread could call `fork` and `exec` between `pipe` and `close`, and its program would hold your writing end open. `dup2` removes this flag from the new number, so exactly the wanted ones survive.
- **A special case with `dup2`:** if `old` and `new` are the same number, `dup2` does nothing, and the `close(old)` after it closes the only one. This happens if descriptor 1 was already closed when your program started: then `open` gives you the lowest free number, and this is just 1. So careful programs call `dup2` and `close` only `if (fd != STDOUT_FILENO)`.
- **`splice` and `tee`** move data between a pipe and a file, or between two pipes, without copying it into your program. For large amounts, this saves two copies per byte.
- **`socketpair`** delivers two connected ends which can both read and write. This is what one takes for a conversation. In addition, one can pass open file descriptors through it to another process.
- **`set -o pipefail`** in shell scripts: normally, the result of `a | b` is only that of `b`. If `a` fails, nobody notices it. With this option, the failure counts.

## Exercises [Core]

::: exercise 1 What does the reader see?
Which three lines does this program print? Think about each `read`: is something there, is it the end, or would it wait?

```c file=ex1.c std=gnu17
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    char buffer[4];

    if (pipe(ends) == -1 || write(ends[1], "abcdef", 6) != 6) {
        return 1;
    }

    int second = dup(ends[1]);

    printf("%zd\n", read(ends[0], buffer, sizeof buffer));
    close(ends[1]);
    printf("%zd\n", read(ends[0], buffer, sizeof buffer));
    close(second);
    printf("%zd\n", read(ends[0], buffer, sizeof buffer));
    close(ends[0]);
    return 0;
}
```

What would happen if the line `close(second);` were missing?

::: hint
Six bytes are in the pipe, and the buffer has four places.
:::

::: solution
```output for=ex1.c
4
2
0
```

First 4 bytes, then the remaining 2. After that, the pipe is empty. Both writing ends are closed, so `read` returns 0.

Without `close(second)`, one writing end would still be open. The third `read` would wait for ever, although there is only one process, and this one is waiting.
:::
:::

::: exercise 2 The child calculates
Complete the program. The child calculates the sum of 1 to `n`, and sends the result as a `long` through the pipe. The parent receives it, and prints it. (With the exit status, this would not work: only 8 bits arrive there.)

```c file=ex2-start.c std=gnu17 starter
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static long sum_to(long n)
{
    long sum = 0;

    for (long i = 1; i <= n; i++) {
        sum += i;
    }
    return sum;
}

int main(void)
{
    long result = 0;

    /* TODO: pipe, fork. The child calculates sum_to(100000) and sends it. */
    (void)sum_to;
    printf("sum %ld\n", result);
    return 0;
}
```

::: hint
Both are the same program on the same computer. So you may send the bytes of the `long` as they are: `write(ends[1], &sum, sizeof sum)`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static long sum_to(long n)
{
    long sum = 0;

    for (long i = 1; i <= n; i++) {
        sum += i;
    }
    return sum;
}

int main(void)
{
    int ends[2];
    long result = 0;

    if (pipe(ends) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {
        long sum = sum_to(100000);

        close(ends[0]);
        _exit(write(ends[1], &sum, sizeof sum) == sizeof sum ? 0 : 1);
    }
    close(ends[1]);
    if (read(ends[0], &result, sizeof result) != sizeof result) {
        fprintf(stderr, "no result\n");
        return 1;
    }
    close(ends[0]);
    waitpid(child, NULL, 0);
    printf("sum %ld\n", result);
    return 0;
}
```

```output for=ex2.c
sum 5000050000
```

Why is one `read` enough here? A `write` of at most 4096 bytes goes into the pipe in one piece, and nobody else writes. In general, `read_all` from [the chapter before last](15-02-when-reads-come-up-short.md) is the safe choice.
:::
:::

::: exercise 3 It waits for ever
This program should send the text `pipe` through the program `tr`, which turns small letters into capital ones. The output should be `PIPE`. It prints nothing, and hangs. (`tr` collects its output in a buffer, and only prints it at the end.) Two `close` calls are missing. Find the two places, and say for each of them who is waiting because of it.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int ends[2];

    if (pipe(ends) == -1) {
        return 1;
    }

    pid_t child = fork();

    if (child == 0) {
        dup2(ends[0], STDIN_FILENO);
        close(ends[0]);
        execlp("tr", "tr", "a-z", "A-Z", (char *)NULL);
        _exit(127);
    }
    close(ends[0]);
    if (write(ends[1], "pipe\n", 5) != 5) {
        return 1;
    }
    waitpid(child, NULL, 0);
    return 0;
}
```

::: hint
`tr` reads until the end. Who has a writing end after `fork`? There are two.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int ends[2];

    if (pipe(ends) == -1) {
        return 1;
    }

    pid_t child = fork();

    if (child == 0) {
        dup2(ends[0], STDIN_FILENO);
        close(ends[0]);
        close(ends[1]);                 /* 1: the child itself has one, too */
        execlp("tr", "tr", "a-z", "A-Z", (char *)NULL);
        _exit(127);
    }
    close(ends[0]);
    if (write(ends[1], "pipe\n", 5) != 5) {
        return 1;
    }
    close(ends[1]);                     /* 2: nothing more will come */
    waitpid(child, NULL, 0);
    return 0;
}
```

```output for=ex3.c
PIPE
```

In both cases, `tr` is waiting for the end of its input. Without the first `close`, `tr` itself holds a writing end open, without knowing it. Without the second one, the parent holds it, and in addition waits for `tr` with `waitpid`.

Try it out: if you add only one of them, it still hangs.
:::
:::

::: exercise 4 Output into a file
Write `ex4.c`. `./ex4 FILE PROGRAM ARGUMENTS...` starts the program, and its output goes into the file, as with `PROGRAM > FILE`. Error messages of the program still go to the screen. Afterwards, `ex4` prints `exit status S, N bytes in FILE`, with the exit status of the program and the size of the file. If the file cannot be opened, `ex4: FILE: REASON` on stderr and 1, without starting the program. Wrong use: `Usage: ex4 FILE PROGRAM...` on stderr and 2.

::: hint
If you open the file already in the parent, you can deal with the error there. The child inherits the descriptor.
:::

::: hint
`fstat(fd, &info)` from [Files and folders on Linux](15-03-files-and-folders-on-linux.md) gives the size in `info.st_size`, as long as the parent still has the file open.
:::

::: solution
```c file=ex4.c std=gnu17 args="ex4.tmp echo four words are here"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int run_into(int fd, char *argv[])
{
    int status = 0;
    pid_t child = fork();

    if (child == -1) {
        return -1;
    }
    if (child == 0) {
        if (dup2(fd, STDOUT_FILENO) == -1) {
            _exit(1);
        }
        close(fd);
        execvp(argv[0], argv);
        fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            return -1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

int main(int argc, char *argv[])
{
    if (argc < 3) {
        fprintf(stderr, "Usage: ex4 FILE PROGRAM...\n");
        return 2;
    }

    int fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0666);
    struct stat info;

    if (fd == -1) {
        fprintf(stderr, "ex4: %s: %s\n", argv[1], strerror(errno));
        return 1;
    }

    int result = run_into(fd, argv + 2);

    if (result == -1 || fstat(fd, &info) == -1) {
        perror("ex4");
        return 1;
    }
    close(fd);
    printf("exit status %d, %lld bytes in %s\n", result, (long long)info.st_size, argv[1]);
    return 0;
}
```

```output for=ex4.c
exit status 0, 20 bytes in ex4.tmp
```

```output for=ex4.c args="ex4.tmp no-such-program"
no-such-program: No such file or directory
exit status 127, 0 bytes in ex4.tmp
```

```output for=ex4.c args="no-folder/x echo hi" exit=1
ex4: no-folder/x: No such file or directory
```
:::
:::

::: challenge 5 As many programs as you like
Write `ex5.c`. It connects any number of programs, separated by a colon: `./ex5 echo hello : tr a-z A-Z : rev` does the same as `echo hello | tr a-z A-Z | rev`. (`rev` reverses each line. With `|`, your shell would build the pipe itself.) At the end, `ex5` returns the exit status of the last program. If a program is missing (a colon at the beginning or at the end, or two in a row, or no arguments at all), `Usage: ex5 PROGRAM... : PROGRAM...` on stderr and 2.

::: hint
Replace each `":"` in `argv` by `NULL`. Then every part is a finished `argv` of its own.
:::

::: hint
In the loop, you need only one number from the previous turn: the reading end of the last pipe. The first program has none, and the last one creates no new pipe.
:::

::: solution
```c file=ex5.c std=gnu17 args="echo hello : tr a-z A-Z : rev"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

/* In the child: number `target` leads to where fd leads. */
static void move_to(int fd, int target)
{
    if (fd == target) {
        return;
    }
    if (dup2(fd, target) == -1) {
        perror("ex5");
        _exit(1);
    }
    close(fd);
}

/* Starts one part. in and out become its input and output.
   spare is an end that only the child has to close, or -1. */
static pid_t start(char *argv[], int in, int out, int spare)
{
    pid_t child = fork();

    if (child != 0) {
        return child;
    }
    if (spare != -1) {
        close(spare);
    }
    move_to(in, STDIN_FILENO);
    move_to(out, STDOUT_FILENO);
    execvp(argv[0], argv);
    fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
    _exit(127);
}

/* Every colon becomes NULL. false if a part is empty. */
static bool split(int argc, char *argv[])
{
    bool empty = true;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], ":") != 0) {
            empty = false;
        } else if (empty) {
            return false;
        } else {
            argv[i] = NULL;
            empty = true;
        }
    }
    return !empty;
}

int main(int argc, char *argv[])
{
    int in = STDIN_FILENO;
    pid_t last = -1;

    if (!split(argc, argv)) {
        fprintf(stderr, "Usage: ex5 PROGRAM... : PROGRAM...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        char **part = &argv[i];
        int ends[2] = {-1, STDOUT_FILENO};      /* for the last part */

        while (argv[i] != NULL) {               /* argv[argc] is NULL, too */
            i++;
        }
        if (i < argc && pipe(ends) == -1) {
            perror("ex5");
            return 1;
        }
        last = start(part, in, ends[1], ends[0]);
        if (last == -1) {
            perror("ex5");
            return 1;
        }
        if (in != STDIN_FILENO) {
            close(in);
        }
        if (ends[1] != STDOUT_FILENO) {
            close(ends[1]);
        }
        in = ends[0];
    }

    int status = 0;
    int result = 1;
    pid_t ended = 0;

    while ((ended = wait(&status)) != -1 || errno == EINTR) {
        if (ended == last) {
            result = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
        }
    }
    return result;
}
```

```output for=ex5.c
OLLEH
```

```output for=ex5.c args="echo alone"
alone
```

```output for=ex5.c args="echo x : sh -c 'cat; exit 3'" exit=3
x
```

```output for=ex5.c args="echo x :" exit=2
Usage: ex5 PROGRAM... : PROGRAM...
```

In each turn, the parent keeps only one end open: the reading end for the next program. Everything else is closed immediately. If one forgets it, the later children inherit the writing ends of the earlier pipes, and somebody waits for ever.

With this, you can complete the shell from the last chapter: `>` with `dup2`, and `|` with this loop.
:::
:::

## Quiz [Core]

```quiz
Q: Which end is `ends[1]`?
- [x] the one for writing :: Yes, like standard output, which also has the number 1.
- [ ] the one for reading :: This is `ends[0]`, like standard input.
- [ ] It depends on who calls `fork` :: The two ends have fixed roles.
why: Out of 0 comes something, into 1 goes something.

Q: `read` from a pipe never returns, although the writer has ended. What is the most likely reason?
- [ ] The pipe is full :: Then the writer would wait, and not the reader.
- [ ] The writer has not sent a 0 at the end :: A pipe does not know any end mark.
- [x] Somebody still has a writing end open, often the reader itself :: Yes.
why: Only when the last writing end is closed does `read` return 0.

Q: What does `dup2(fd, 1)` do?
- [ ] It copies the content of the file to the screen :: No byte is moved.
- [x] From now on, number 1 leads to where `fd` leads :: Yes. Whoever writes to 1 afterwards writes there.
- [ ] It exchanges the two numbers :: `fd` stays as it was.
why: Two numbers for one opening. The old 1 is closed first.

Q: Where must the redirection for another program take place?
- [ ] in the parent, before `fork` :: Then the output of the parent would be redirected, too.
- [ ] in the new program :: It knows nothing about it, and that is the point.
- [x] in the child, between `fork` and `exec` :: Yes. There, your own code is still running, but already in the new process.
why: `exec` keeps the table of open files.

Q: A program writes 1 MB into a pipe, and its parent first calls `waitpid` and then reads. What happens?
- [ ] It works, but slowly :: It does not work at all.
- [x] Both wait for each other for ever :: Yes. The pipe is full after 64 KiB.
- [ ] The kernel throws away what does not fit :: A pipe never loses anything.
why: First read until the end, then wait.
```

::: summary
- `pipe(ends)` creates a pipe: `ends[0]` for reading, `ends[1]` for writing. After `fork`, both processes have both ends.
- Each process closes the ends that it does not need. `read` returns 0 only when *all* writing ends are closed.
- `dup2(fd, 1)` turns descriptor 1 into another way out. Between `fork` and `exec`, this redirects any program.
- A full pipe makes the writer wait. So first read, then `waitpid`.
- Without any reader, the writer gets `SIGPIPE`, or the error `EPIPE`.

| Task | What to do |
|---|---|
| child sends to parent | `pipe`, `fork`, child closes `[0]`, parent closes `[1]` |
| `program > file` | in the child: `open`, `dup2(fd, 1)`, `close(fd)`, `execvp` |
| `a \| b` | one pipe, two children, the parent closes both ends, then waits twice |
| only read the output of a program | `popen` and `pclose` |
| both directions | two pipes, or `socketpair` |
| connect strangers | `mkfifo` |
:::

In this chapter, a signal has ended a program: `SIGPIPE`. There is another one that tells a parent when a child has ended. In [Signals](13-09-signals.md), you learned the few things that standard C permits. On Linux, one can do much more, and also make many more mistakes: [Handling signals properly](15-06-handling-signals-properly.md).
