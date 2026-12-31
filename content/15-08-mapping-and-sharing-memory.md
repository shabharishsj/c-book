# Mapping and sharing memory

A file contains the word `programming`. The program below sorts its letters. Afterwards, the file contains `aggimmnoprr`:

```c file=sortfile.c std=gnu17 build-only
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static int compare(const void *a, const void *b)
{
    return *(const char *)a - *(const char *)b;
}

int main(int argc, char *argv[])
{
    int fd = argc == 2 ? open(argv[1], O_RDWR) : -1;
    struct stat info;

    if (fd == -1 || fstat(fd, &info) == -1) {
        perror("open");
        return 1;
    }

    size_t size = (size_t)info.st_size;
    char *text = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    if (text == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    qsort(text, size, 1, compare);
    munmap(text, size);
    close(fd);
    return 0;
}
```

```console setup="gcc -std=gnu17 sortfile.c -o sortfile"
$ printf "programming" > word.txt
$ ./sortfile word.txt
$ cat word.txt
aggimmnoprr
```

Look through the program for the place where the file is read. There is none. Nor is there any `write`. There is only `qsort`, a function that sorts an *array in memory*, and that has never heard of files.

The line with `mmap` has turned the file into an array. Whoever reads from the array reads the file, and whoever writes into it changes the file. In this chapter, you will see how this works, when it is a good idea, and how two processes can share memory in the same way.

::: goals
- Map a file into memory, and use it like an array
- Choose between `MAP_SHARED` and `MAP_PRIVATE`
- Recognise the two typical crashes
- Share memory between processes, and coordinate them
- Decide between `mmap` and `read`
:::

## How a file becomes memory [Core]

You know from [Virtual memory and cache](07-08-virtual-memory-and-cache.md) that the addresses in your program are not the real ones. The memory is divided into **pages** of 4096 bytes. For each process, the kernel keeps a table which says where each page really lies.

This table can also contain a different entry: "this page belongs to the file `word.txt`, at position 0". That is all that `mmap` does at first. It reads nothing. Only when your program touches the page for the first time does the processor stop, and ask the kernel. The kernel fetches these 4096 bytes from the file, enters their place in the table, and lets the program go on. Your program notices nothing of it.

```memory-map alt="The memory of a process with a mapped file between stack and heap. text points to the mapped area, which shows the content of the file word.txt." top="high addresses" bottom="low addresses"
stack grows | Stack | local variables | text | char *text;
static | Mapped file | word.txt, page by page | p; r; o; g; r; a; m | mmap(...)
heap grows | Heap | from malloc | |
free | Program | code and global variables | |
```

And writing? If a page was changed, the kernel notes this, and writes it back into the file at some time. This also happens if your program has already ended, or crashed. Only if the whole computer fails can the change be lost. With `msync(text, size, MS_SYNC)`, you wait until it is on the disk, as with `fsync`.

These are the arguments:

| Argument | In the example | Meaning |
|---|---|---|
| address | `NULL` | the kernel chooses the place |
| size | `size` | so many bytes |
| protection | `PROT_READ \| PROT_WRITE` | what is allowed |
| kind | `MAP_SHARED` | changes go into the file |
| descriptor | `fd` | which file |
| position | `0` | from where. It must be a multiple of the page size |

If it fails, `mmap` does *not* return `NULL`, but `MAP_FAILED`. This is the address with the value -1.

::: mental-model A window in the wall
With `read`, you go to the archive, copy a page by hand, and take the copy to your desk. With `mmap`, you have a window built into the wall of your room, and behind it lies the original. You look through and see what is there. With `MAP_SHARED`, you can reach through and change it, and everybody who has a window to the same place sees it.

With `MAP_PRIVATE`, the window is made of a special kind of glass: as soon as you write something on it, it stays on *your* pane, and the original remains as it was.

**Where this breaks down:** if somebody takes the page behind the window away while you are looking, you do not simply see an empty place. Your program crashes. More about this in a moment.
:::

### Shared or private

| Kind | Your changes |
|---|---|
| `MAP_SHARED` | go into the file, and all others who have mapped it see them |
| `MAP_PRIVATE` | are only valid for your process. A changed page is copied first |

If you only want to read, both do the job. (Only if somebody else changes the file at the same time does it matter: with `MAP_SHARED`, you see the changes. With `MAP_PRIVATE`, it is unspecified whether you see them.) Then take `O_RDONLY`, `PROT_READ` and `MAP_PRIVATE`. A mistake that writes then crashes at once, and does not damage the file.

## Reading a large file [Core]

A common use is searching in a file without having to think about buffers. This program counts the lines:

```c file=lines.c std=gnu17 build-only
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    int fd = argc == 2 ? open(argv[1], O_RDONLY) : -1;
    struct stat info;
    long lines = 0;

    if (fd == -1 || fstat(fd, &info) == -1) {
        perror("lines");
        return 1;
    }

    size_t size = (size_t)info.st_size;

    if (size > 0) {                     /* mmap refuses the size 0 */
        const char *text = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);

        if (text == MAP_FAILED) {
            perror("mmap");
            return 1;
        }

        const char *end = text + size;

        for (const char *p = text; (p = memchr(p, '\n', (size_t)(end - p))) != NULL; p++) {
            lines++;
        }
        munmap((void *)text, size);
    }
    close(fd);
    printf("%ld lines\n", lines);
    return 0;
}
```

```console setup="gcc -std=gnu17 -O2 lines.c -o lines; seq 1 1000000 > numbers.txt"
$ ./lines numbers.txt
1000000 lines
$ ./lines /dev/null
0 lines
```

Two things to remember:

- **There is no 0 at the end.** The file is not a C string. So use functions with a length: `memchr`, `memcmp`, and not `strchr` or `strlen`.
- **Size 0 is an error for `mmap`.** An empty file needs a case of its own.

The descriptor may be closed directly after `mmap`. The mapping remains until `munmap`, or until the end of the program.

### mmap or read?

| `mmap` | `read` |
|---|---|
| jumping to and fro in a large file | reading once from front to back |
| several processes use the same file | pipes, terminals, network: mapping is not possible there |
| the data has the form of an array of structures | small files |
| the program should be free of buffers | errors should come as a return value |

The last line is more important than it looks. With `read`, a broken disk gives you -1 and a reason. With `mmap`, there is no return value: `text[5000]` is an access to memory. If the kernel cannot fetch the page, your program gets a signal.

## The two typical crashes [Core]

::: mistake Beyond the end of the file
```c file=beyond.c std=gnu17 broken sanitize-off="the crash itself is the point here"
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

int main(void)
{
    int fd = open("beyond.tmp", O_RDWR | O_CREAT | O_TRUNC, 0600);

    unlink("beyond.tmp");

    int *numbers = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    if (numbers == MAP_FAILED) {
        return 1;
    }
    printf("mapped\n");
    fflush(stdout);
    numbers[0] = 42;
    printf("written\n");
    return 0;
}
```

```output for=beyond.c exit=SIGBUS
mapped
```

**What you see:** `mmap` works, but the first access ends with `Bus error`, the signal `SIGBUS`.

**Why:** the file is new, and has 0 bytes. A mapping does not make a file longer. There is nothing behind the window.

The page is what counts here. If the file ends in the *middle* of a page, the rest of this page is filled with zeros, and may be used. But what you write there never gets into the file. Only pages that lie completely behind the end lead to `SIGBUS`.

**How to avoid it:** first set the size, with `ftruncate(fd, size)`. It makes a file exactly this long. New bytes are 0.

The same crash comes if *another* program shortens the file while you have it mapped. So only map files that nobody else shortens.
:::

The second crash is `SIGSEGV`: you write into a mapping that was only created with `PROT_READ`, or you use the pointer after `munmap`. This is the same as with any other wrong pointer.

```quiz
Q: A file has 100 bytes. You map 4096 bytes of it with `MAP_SHARED`, and write at position 200. What happens?
- [ ] The file grows to 201 bytes :: A mapping never changes the size of a file.
- [x] Nothing crashes, but the byte never arrives in the file :: Yes. The page exists, and its rest is filled with zeros. Only what lies within the file is written back.
- [ ] `SIGBUS` :: This only comes for pages that lie *completely* behind the end.
why: The size must be right first, with `ftruncate`.
```

## Memory that two processes share [Core]

After `fork`, each process has its own memory. But mapped memory with `MAP_SHARED` is an exception: there, both see the same pages. One does not even need a file for it. `MAP_ANONYMOUS` means: just give me fresh memory, filled with zeros.

```c file=together.c std=gnu17
#include <stdatomic.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

enum { CHILDREN = 4, TURNS = 100000 };

struct shared {
    atomic_int safe;
    int normal;
};

int main(void)
{
    struct shared *s = mmap(NULL, sizeof *s, PROT_READ | PROT_WRITE,
                            MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if (s == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    for (int i = 0; i < CHILDREN; i++) {
        pid_t child = fork();

        if (child == -1) {
            perror("fork");
            return 1;
        }
        if (child == 0) {
            for (int k = 0; k < TURNS; k++) {
                atomic_fetch_add(&s->safe, 1);
            }
            if (i == 0) {
                s->normal = 7;          /* only one child writes here */
            }
            _exit(0);
        }
    }
    while (wait(NULL) > 0) {
        /* until all children have ended */
    }
    printf("counted %d, normal %d\n", atomic_load(&s->safe), s->normal);
    munmap(s, sizeof *s);
    return 0;
}
```

```output for=together.c
counted 400000, normal 7
```

The parent sees what the children have written, also the 7 in the normal variable. This one needs no protection, because only one child writes it, and the parent looks only after all have ended. (An anonymous mapping has no file, so the descriptor is -1 and the position 0.) Compare this with the first program in [Processes](15-04-processes.md), in which the change of the child was lost.

But with this, all problems of threads are back: two processes can write to the same place at the same time. `atomic_fetch_add` makes sure that nothing is lost here. For more than a single number, one needs a lock or a semaphore.

### A semaphore: a counter for which one can wait

A **semaphore** is a number with two operations:

- `sem_post(&s)` increases it by 1, and wakes up somebody who is waiting.
- `sem_wait(&s)` decreases it by 1. If it is 0, the caller first waits until somebody increases it.

With it, one process can tell another one: "there is something for you". It can lie in shared memory, if one says so when creating it: the second argument of `sem_init` must be 1. The third one is the number with which the semaphore begins, here 0: nothing is ready yet.

```c file=message.c std=gnu17
#include <semaphore.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

struct box {
    sem_t ready;
    char text[50];
};

int main(void)
{
    struct box *b = mmap(NULL, sizeof *b, PROT_READ | PROT_WRITE,
                         MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if (b == MAP_FAILED || sem_init(&b->ready, 1, 0) == -1) {
        perror("message");
        return 1;
    }

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {
        snprintf(b->text, sizeof b->text, "17 degrees outside");
        sem_post(&b->ready);                    /* first the text, then the sign */
        _exit(0);
    }
    while (sem_wait(&b->ready) == -1) {
        /* interrupted by a signal: again */
    }
    printf("the child says: %s\n", b->text);
    waitpid(child, NULL, 0);
    sem_destroy(&b->ready);
    munmap(b, sizeof *b);
    return 0;
}
```

```output for=message.c
the child says: 17 degrees outside
```

`sem_post` and `sem_wait` also create the right order in memory. Whoever comes out of `sem_wait` sees everything that was written before `sem_post`.

What is the advantage over a pipe? With a pipe, each byte is copied twice: into the kernel, and out again. For a short text, this does not matter, and the pipe is simpler. For a camera with 60 pictures per second, it does.

## Sharing between strangers [Core]

Two programs that were started independently of each other need a common name. `shm_open` works like `open`, but the "file" exists only in memory:

```c file=board.c std=gnu17 build-only
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

enum { SIZE = 4096 };

static const char *const name = "/c-book-board";

int main(int argc, char *argv[])
{
    if (argc == 2 && strcmp(argv[1], "remove") == 0) {
        return shm_unlink(name) == 0 ? 0 : 1;
    }

    int fd = shm_open(name, O_RDWR | O_CREAT, 0600);

    if (fd == -1 || ftruncate(fd, SIZE) == -1) {
        perror(name);
        return 1;
    }

    char *board = mmap(NULL, SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    close(fd);
    if (board == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    if (argc == 2) {
        snprintf(board, SIZE, "%s", argv[1]);
    } else {
        printf("on the board: %s\n", board);
    }
    munmap(board, SIZE);
    return 0;
}
```

```console setup="gcc -std=gnu17 board.c -o board; rm -f /dev/shm/c-book-board"
$ ./board "Meeting at 10"
$ ./board
on the board: Meeting at 10
$ ls /dev/shm | grep c-book
c-book-board
$ ./board remove
$ ./board
on the board: 
$ ./board remove
```

The name must begin with a `/`, and contain no other one. On Linux, these areas appear as files in the folder `/dev/shm`. `ftruncate` leaves the content as it is if the size is already right.

The first program has long ended when the second one reads. After `remove`, the board is empty, because `O_CREAT` creates a new one, filled with zeros. The memory stays until somebody calls `shm_unlink`, or until the computer is restarted. This is practical, but it is also a trap: a program that crashes leaves its old data behind for the next start.

::: mistake A pointer in shared memory
```c
struct list { struct node *first; };    /* in shared memory */
```

**What you see:** the process that has written the pointer can use it. In the other one, the program crashes, or reads nonsense.

**Why:** each process has its own table of addresses. The same shared page can lie at 0x7f31... in the one, and at 0x7fa2... in the other. A pointer is only valid in the process in which it was made.

**How to avoid it:** store *indexes* or distances from the beginning of the area. So an array and the number 5, and not the address of element 5. (If the memory was mapped *before* `fork`, it lies at the same address in parent and child, and pointers would even work. But as soon as a program that was started separately takes part, they no longer do.)
:::

::: tip Look at the map of your program
`cat /proc/PID/maps` lists all areas in the memory of a process, with their permissions. There, you find your mapped files, the stack, the heap, and also the C library. It is mapped as well, and all programs share the same pages of its code.
:::

::: in-firmware Registers are mapped memory
On a microcontroller, one switches on a lamp by writing a number to a certain address. There is no RAM behind this address, but a device. That is exactly the idea of `mmap`: an address does not have to mean memory.

On devices with Linux, your program has no access to these addresses at first. A driver, a part of the kernel that is responsible for a device, can offer them through a file such as `/dev/uio0`. Your program maps it, and has the registers of the device before it. The pointer must be of the type `volatile uint32_t *` then, as you have seen in [volatile](13-07-volatile.md).

Constant tables on a chip work in a similar way: they stay in the flash memory, and are read from there directly, without being copied into the RAM.
:::

::: wondering Does `malloc` have anything to do with this?
Yes. On Linux, `malloc` gets its memory from the kernel in two ways. Small pieces are cut out of a large area that it has got beforehand. For large ones, normally from 128 KiB on, it calls `mmap` with `MAP_ANONYMOUS`, and with `free`, it calls `munmap`. That is why accessing a large block after `free` usually crashes at once, while a small one often seems to go on working.
:::

## A pipeline in shared memory [Deeper]

With two semaphores, one gets a queue between two processes in which nobody waits unnecessarily: one counts the free places, the other one the full places.

```c file=belt.c std=gnu17
#include <semaphore.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

enum { PLACES = 4, LAST = 1000 };

struct belt {
    sem_t free_places;
    sem_t full_places;
    int items[PLACES];
};

static void take_one(sem_t *s)
{
    while (sem_wait(s) == -1) {
        /* EINTR: again */
    }
}

int main(void)
{
    struct belt *b = mmap(NULL, sizeof *b, PROT_READ | PROT_WRITE,
                          MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if (b == MAP_FAILED || sem_init(&b->free_places, 1, PLACES) == -1
        || sem_init(&b->full_places, 1, 0) == -1) {
        perror("belt");
        return 1;
    }

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {                           /* the producer */
        for (int i = 0; i <= LAST; i++) {
            take_one(&b->free_places);
            b->items[i % PLACES] = i < LAST ? i + 1 : 0;        /* 0: the end */
            sem_post(&b->full_places);
        }
        _exit(0);
    }

    long sum = 0;

    for (int i = 0; ; i++) {                    /* the consumer */
        take_one(&b->full_places);

        int item = b->items[i % PLACES];

        sem_post(&b->free_places);
        if (item == 0) {
            break;
        }
        sum += item;
    }
    waitpid(child, NULL, 0);
    printf("sum %ld\n", sum);
    munmap(b, sizeof *b);
    return 0;
}
```

```output for=belt.c
sum 500500
```

No mutex is needed, because there is only one producer and one consumer, and each counts for itself in its own local variable `i` which place comes next. With several producers, they would have to share an index, and protect it.

## Finer tools [Expert]

- **`mprotect(address, size, PROT_NONE)`** forbids every access to certain pages. In this way, one places *guard pages* before and after an important area: whoever goes one step too far crashes at once. The stack of each thread has such a page.
- **`madvise`** gives the kernel hints: `MADV_SEQUENTIAL` for "I read from front to back", `MADV_DONTNEED` for "I no longer need these pages".
- **The first access to each page costs time**, about a tenth of a microsecond up to several milliseconds, if the disk is needed. This is called a *page fault*. In programs with hard time limits, one maps with `MAP_POPULATE` and holds the pages with `mlock`, so that no page fault can come at a bad moment.
- **`MAP_FIXED`** puts the mapping at an address of your choice, and *replaces* what is already there without a warning. `MAP_FIXED_NOREPLACE` refuses in this case.
- **`memfd_create`** creates a file only in memory, without any name. One can pass its descriptor through a socket to another process. This is cleaner than names in `/dev/shm`.
- **Ring buffers without a seam:** if one maps the same memory twice, directly one after the other, an access behind the end arrives at the beginning again. Then a message is always in one piece, even if it goes over the border of the ring.
- **Atomics between processes** only work if they are really free of locks: `atomic_is_lock_free`. Otherwise, the library uses a hidden lock, and each process has its own copy of it. So it protects nothing between processes.

## Exercises [Core]

::: exercise 1 Who sees what?
Which line does this program print? Three variables, three kinds of memory.

```c file=ex1.c std=gnu17
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int normal = 1;
    int *shared = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
                       MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    int *private = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (shared == MAP_FAILED || private == MAP_FAILED) {
        return 1;
    }
    *shared = 1;
    *private = 1;
    if (fork() == 0) {
        normal++;
        (*shared)++;
        (*private)++;
        _exit(0);
    }
    wait(NULL);
    printf("%d %d %d\n", normal, *shared, *private);
    return 0;
}
```

Then replace `MAP_PRIVATE` by `MAP_SHARED`, and predict again.

::: hint
What does copy on write mean for a private page?
:::

::: solution
```output for=ex1.c
1 2 1
```

Only the shared memory is common to both. With the private one, the child gets a copy as soon as it writes, just as with normal variables. With `MAP_SHARED` in both places: `1 2 2`.

No atomics are needed here, because the parent waits until the child has ended.
:::
:::

::: exercise 2 Results without pipes
Complete the program. Four children each calculate the sum of their quarter of the numbers from 1 to 4000. Each writes its result into its own place of a shared array. The parent waits for all, and adds up the four results.

```c file=ex2-start.c std=gnu17 starter
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

enum { CHILDREN = 4, PART = 1000 };

int main(void)
{
    long total = 0;

    /* TODO: shared memory for CHILDREN results, fork, wait, add up */
    printf("total %ld\n", total);
    return 0;
}
```

::: hint
The memory must be mapped *before* `fork`. Child number i calculates from `i * PART + 1` to `(i + 1) * PART`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

enum { CHILDREN = 4, PART = 1000 };

int main(void)
{
    size_t size = CHILDREN * sizeof(long);
    long *results = mmap(NULL, size, PROT_READ | PROT_WRITE,
                         MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    long total = 0;

    if (results == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    for (int i = 0; i < CHILDREN; i++) {
        pid_t child = fork();

        if (child == -1) {
            perror("fork");
            return 1;
        }
        if (child == 0) {
            long sum = 0;

            for (int n = i * PART + 1; n <= (i + 1) * PART; n++) {
                sum += n;
            }
            results[i] = sum;
            _exit(0);
        }
    }
    while (wait(NULL) > 0) {
        /* until all children have ended */
    }
    for (int i = 0; i < CHILDREN; i++) {
        total += results[i];
    }
    printf("total %ld\n", total);
    munmap(results, size);
    return 0;
}
```

```output for=ex2.c
total 8002000
```
:::
:::

::: exercise 3 Bus error
This program is meant to create a file with ten square numbers, and read them again with `fopen`. It crashes. Repair it. One line is missing.

```c file=ex3-start.c std=gnu17 starter
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

enum { COUNT = 10 };

int main(void)
{
    size_t size = COUNT * sizeof(int);
    int fd = open("ex3.tmp", O_RDWR | O_CREAT | O_TRUNC, 0600);

    if (fd == -1) {
        perror("ex3.tmp");
        return 1;
    }

    int *squares = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    close(fd);
    if (squares == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    for (int i = 0; i < COUNT; i++) {
        squares[i] = i * i;
    }
    munmap(squares, size);

    FILE *file = fopen("ex3.tmp", "rb");
    int number = 0;

    while (file != NULL && fread(&number, sizeof number, 1, file) == 1) {
        printf("%d ", number);
    }
    printf("\n");
    if (file != NULL) {
        fclose(file);
    }
    unlink("ex3.tmp");
    return 0;
}
```

::: hint
How large is the file after `open` with `O_TRUNC`?
:::

::: solution
```c file=ex3.c std=gnu17
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

enum { COUNT = 10 };

int main(void)
{
    size_t size = COUNT * sizeof(int);
    int fd = open("ex3.tmp", O_RDWR | O_CREAT | O_TRUNC, 0600);

    if (fd == -1 || ftruncate(fd, (off_t)size) == -1) {
        perror("ex3.tmp");
        return 1;
    }

    int *squares = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    close(fd);
    if (squares == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    for (int i = 0; i < COUNT; i++) {
        squares[i] = i * i;
    }
    munmap(squares, size);

    FILE *file = fopen("ex3.tmp", "rb");
    int number = 0;

    while (file != NULL && fread(&number, sizeof number, 1, file) == 1) {
        printf("%d ", number);
    }
    printf("\n");
    if (file != NULL) {
        fclose(file);
    }
    unlink("ex3.tmp");
    return 0;
}
```

```output for=ex3.c
0 1 4 9 16 25 36 49 64 81
```

`ftruncate` sets the size before the mapping is used. `fopen` sees the numbers at once, without `msync`. All programs on the computer look at the same pages in the kernel, no matter in which way.
:::
:::

::: exercise 4 A memory that survives
Write `ex4.c`. It keeps a small statistic in the file `ex4.dat`: how many values there have been, and their sum. The file is mapped, and the structure in it is used directly. The arguments are commands that are executed one after the other:

- `reset`: number and sum become 0
- `add N`: adds the whole number N
- `show`: prints `C values, sum S`

`./ex4 reset add 5 add 7 show` prints `2 values, sum 12`. Afterwards, `./ex4 add 1 show` prints `3 values, sum 13`, although it is a new process. If the file does not exist yet, it begins with zeros. With everything else, also a missing or wrong number, it stops at this place, prints `Usage: ex4 [reset] [add N] [show]` to stderr, and returns 2. What was executed before remains.

::: hint
`O_RDWR | O_CREAT` *without* `O_TRUNC`, and then `ftruncate` to the size of the structure. If the file already has this size, nothing changes. If it is new, it gets zeros.
:::

::: solution
```c file=ex4.c std=gnu17 args="reset add 5 add 7 show"
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

struct statistic {
    int64_t count;
    int64_t sum;
};

static struct statistic *open_statistic(const char *name)
{
    int fd = open(name, O_RDWR | O_CREAT, 0644);

    if (fd == -1) {
        return NULL;
    }

    void *place = MAP_FAILED;

    if (ftruncate(fd, sizeof(struct statistic)) == 0) {
        place = mmap(NULL, sizeof(struct statistic), PROT_READ | PROT_WRITE,
                     MAP_SHARED, fd, 0);
    }
    close(fd);
    return place == MAP_FAILED ? NULL : place;
}

static bool parse(const char *text, long *value)
{
    char *end = NULL;

    if (text == NULL) {
        return false;
    }
    errno = 0;
    *value = strtol(text, &end, 10);
    return end != text && *end == '\0' && errno == 0;
}

static bool execute(struct statistic *s, char *argv[])
{
    for (int i = 1; argv[i] != NULL; i++) {
        long value = 0;

        if (strcmp(argv[i], "reset") == 0) {
            *s = (struct statistic){0};
        } else if (strcmp(argv[i], "show") == 0) {
            printf("%lld values, sum %lld\n", (long long)s->count, (long long)s->sum);
        } else if (strcmp(argv[i], "add") == 0 && parse(argv[i + 1], &value)) {
            s->count++;
            s->sum += value;
            i++;
        } else {
            return false;
        }
    }
    return true;
}

int main(int argc, char *argv[])
{
    (void)argc;

    struct statistic *s = open_statistic("ex4.dat");

    if (s == NULL) {
        perror("ex4.dat");
        return 1;
    }

    bool ok = execute(s, argv);

    munmap(s, sizeof *s);
    if (!ok) {
        fprintf(stderr, "Usage: ex4 [reset] [add N] [show]\n");
        return 2;
    }
    return 0;
}
```

```output for=ex4.c
2 values, sum 12
```

```output for=ex4.c args="reset show add -3 show"
0 values, sum 0
1 values, sum -3
```

```output for=ex4.c args="reset add x" exit=2
Usage: ex4 [reset] [add N] [show]
```

```console setup="gcc -std=gnu17 ex4.c -o ex4; rm -f ex4.dat"
$ ./ex4 add 5 add 7 show
2 values, sum 12
$ ./ex4 add 1 show
3 values, sum 13
```

This is comfortable, but as a file format, it has the weaknesses from [Saving data that travels](09-19-saving-data-that-travels.md): byte order, no version, no checksum. And if the computer fails between the two lines `count++` and `sum +=`, they do not fit together any more. For real data, databases do a lot of work at this point.
:::
:::

::: challenge 5 The loudest letter
Write `ex5.c`. It reads text from standard input (at most 1 MB), and determines with several processes how often each letter occurs. Capital and small letters count as the same. Then it prints the three most frequent letters, each as `LETTER COUNT`, the most frequent first, and with equal numbers in alphabetical order. Letters that do not occur are not printed. `./ex5 P` works with P processes, from 1 to 8, and the result must not depend on P. Wrong use: `Usage: ex5 P` on stderr and 2.

Put the text into shared memory, so that nothing has to be sent to the children. And give each child its own row of 26 counters.

::: hint
Map the memory first, and then read directly into it: `read_all` from [When reads come up short](15-02-when-reads-come-up-short.md) can write anywhere.
:::

::: hint
Child number i gets the bytes from `size * i / P` to `size * (i + 1) / P`. So nothing is left over, also if P does not divide the size.
:::

::: solution
```c file=ex5.c std=gnu17 args="4" input="The quick brown fox jumps over the lazy dog\nand the dog does not like it\n"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

enum { MOST_PROCESSES = 8, LETTERS = 26, SHOWN = 3, MOST_TEXT = 1000000 };

struct shared {
    size_t size;
    long counts[MOST_PROCESSES][LETTERS];
    char text[MOST_TEXT];
};

/* Everything up to the end of the input, at most size bytes. -1: error. */
static ssize_t read_all(int fd, char *buffer, size_t size)
{
    size_t done = 0;

    while (done < size) {
        ssize_t got = read(fd, buffer + done, size - done);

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

static void count(struct shared *s, size_t number, size_t processes)
{
    size_t end = s->size * (number + 1) / processes;

    for (size_t i = s->size * number / processes; i < end; i++) {
        char c = s->text[i];

        if (c >= 'a' && c <= 'z') {
            s->counts[number][c - 'a']++;
        } else if (c >= 'A' && c <= 'Z') {
            s->counts[number][c - 'A']++;
        }
    }
}

static void print_most(const struct shared *s)
{
    long total[LETTERS] = {0};

    for (int p = 0; p < MOST_PROCESSES; p++) {
        for (int i = 0; i < LETTERS; i++) {
            total[i] += s->counts[p][i];
        }
    }
    for (int k = 0; k < SHOWN; k++) {
        int best = 0;

        for (int i = 1; i < LETTERS; i++) {
            if (total[i] > total[best]) {
                best = i;
            }
        }
        if (total[best] == 0) {
            return;
        }
        printf("%c %ld\n", 'a' + best, total[best]);
        total[best] = 0;
    }
}

int main(int argc, char *argv[])
{
    int processes = argc == 2 ? atoi(argv[1]) : 0;

    if (processes < 1 || processes > MOST_PROCESSES) {
        fprintf(stderr, "Usage: ex5 P\n");
        return 2;
    }

    struct shared *s = mmap(NULL, sizeof *s, PROT_READ | PROT_WRITE,
                            MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if (s == MAP_FAILED) {
        perror("ex5");
        return 1;
    }

    ssize_t got = read_all(STDIN_FILENO, s->text, sizeof s->text);

    if (got == -1) {
        perror("ex5");
        return 1;
    }
    s->size = (size_t)got;
    for (int i = 0; i < processes; i++) {
        pid_t child = fork();

        if (child == -1) {
            perror("ex5");
            return 1;
        }
        if (child == 0) {
            count(s, (size_t)i, (size_t)processes);
            _exit(0);
        }
    }
    while (wait(NULL) > 0) {
        /* until all children have ended */
    }
    print_most(s);
    munmap(s, sizeof *s);
    return 0;
}
```

```output for=ex5.c
The quick brown fox jumps over the lazy dog
and the dog does not like it
o 7
e 6
t 5
```

```output for=ex5.c args="1" input="Hello World\n"
Hello World
l 3
o 2
d 1
```

```output for=ex5.c args="8" input="a\n"
a
a 1
```

```output for=ex5.c args="9" input="" exit=2
Usage: ex5 P
```

The program reserves 1 MB for the text, but uses only as many pages as are really touched. So `mmap` with a generous size costs hardly anything.
:::
:::

## Quiz [Core]

```quiz
Q: What does `mmap` do with a file of 1 GB, directly when it is called?
- [ ] It reads the file into memory :: This would take seconds, and need 1 GB.
- [ ] It copies the file on the disk :: Nothing is copied.
- [x] It only makes entries in a table :: Yes. The pages are fetched when they are touched for the first time.
why: So the call itself is fast, and the first access to each page is slower.

Q: How do you check whether `mmap` has failed?
- [ ] `== NULL` :: This is what `malloc` returns.
- [x] `== MAP_FAILED` :: Yes. It is the address with the value -1.
- [ ] `< 0` :: One cannot compare a pointer like this.
why: Looking for `NULL` finds nothing, and the crash comes later.

Q: You map a new, empty file, and write into it. What happens?
- [x] `SIGBUS` :: Yes. There is no page behind the mapping. `ftruncate` is missing.
- [ ] The file grows by itself :: A mapping never changes the size.
- [ ] The kernel reports an error with `errno` :: An access to memory has no return value.
why: First the size, then the mapping.

Q: Two processes increase `s->count++` in shared memory, without any protection. What can happen?
- [ ] nothing, processes are separated :: Not in this memory.
- [ ] a crash :: Both accesses are allowed.
- [x] some steps are lost :: Yes. The same race as with threads.
why: Shared memory needs atomics, locks or semaphores.

Q: Why must no pointers be stored in shared memory?
- [ ] They are too large :: 8 bytes find room everywhere.
- [x] The memory can lie at a different address in each process :: Yes. So one stores indexes.
- [ ] The kernel deletes them :: It does not look at the content.
why: An address is only valid within one process.
```

::: summary
- `mmap` makes an area of a file, or fresh memory, visible at an address. The pages are fetched when they are needed.
- `MAP_SHARED`: changes go to the file and to all others. `MAP_PRIVATE`: they stay with you.
- The file must have its size beforehand (`ftruncate`), otherwise `SIGBUS`. There is no 0 at the end.
- `MAP_SHARED | MAP_ANONYMOUS` before `fork` gives parent and children common memory. Strangers use `shm_open`.
- Common memory needs atomics or semaphores, and no pointers.

| Task | Code |
|---|---|
| read a file as an array | `mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0)` |
| change a file | `PROT_READ \| PROT_WRITE`, `MAP_SHARED`, file opened with `O_RDWR` |
| memory for relatives | `MAP_SHARED \| MAP_ANONYMOUS`, descriptor -1 |
| memory for strangers | `shm_open`, `ftruncate`, `mmap`, later `shm_unlink` |
| check | `if (p == MAP_FAILED)` |
| give a sign | `sem_init(&s, 1, 0)`, `sem_post`, `sem_wait` |
| give back | `munmap(p, size)` |
:::

Until now, all processes have been on the same computer. But the most exciting conversations go further: to the computer in the next room, or to one on the other side of the world. And you will see that you already know most of it, because a connection is a file descriptor, too: [TCP sockets](15-09-tcp-sockets.md).
