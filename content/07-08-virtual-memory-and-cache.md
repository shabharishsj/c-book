# Virtual memory and cache

Here is a grid with 16 million numbers. The program adds them all up, twice. The first time, it goes along the rows, and the second time, down the columns. The same numbers, the same number of additions, the same result:

```c file=order.c varying-output timeout=30
#include <stdio.h>
#include <time.h>

enum { N = 4000 };

static int grid[N][N];

int main(void)
{
    long sum = 0;

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            grid[r][c] = 1;
        }
    }

    clock_t start = clock();

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            sum += grid[r][c];
        }
    }

    clock_t middle = clock();

    for (int c = 0; c < N; c++) {
        for (int r = 0; r < N; r++) {
            sum += grid[r][c];
        }
    }

    clock_t end = clock();

    printf("sum     %ld\n", sum);
    printf("rows    %5.1f ms\n", 1000.0 * (double)(middle - start) / CLOCKS_PER_SEC);
    printf("columns %5.1f ms\n", 1000.0 * (double)(end - middle) / CLOCKS_PER_SEC);
    return 0;
}
```

```output for=order.c
sum     32000000
rows     15.5 ms
columns  63.9 ms
```

(`clock()` from `time.h` says how much time the processor has spent on the program so far. It counts in small units, and `CLOCKS_PER_SEC` says how many of them make a second.)

The numbers on your computer will be different, but the second way is always clearly slower. In [Grids](05-04-grids.md), you were promised an explanation. It leads you to the last secret of memory: between your variable and the memory chip lie several stations, and the address that you see is not even the real one.

::: goals
- Explain what a cache is, and write loops that use it well
- Say what the difference is between a virtual and a physical address
- Understand why programs cannot disturb each other
- Compare the memory of a PC with that of a microcontroller
:::

## The long way to memory [Core]

A processor today can carry out several instructions in a *nanosecond*, a billionth of a second. The memory chips cannot keep up. Until a number arrives from there, some hundreds of instructions could have been carried out. If the processor always had to fetch everything from there, it would spend nearly all its time waiting.

So between them, there are small, very fast memories, the **caches**. What is fetched from the memory is kept there for a while, in the hope that it will soon be needed again:

| Station | Typical size | Typical waiting time |
|---|---|---|
| register | some hundred bytes | none |
| cache level 1 | 32 to 64 KB | about 1 nanosecond |
| cache level 2 | 0.5 to 2 MB | a few nanoseconds |
| cache level 3 | 8 to 100 MB | 10 to 40 nanoseconds |
| main memory (RAM) | 8 to 64 GB | about 100 nanoseconds |
| fast storage (SSD) | 1 TB | about 100,000 nanoseconds |

(These numbers only show how large the differences are. The exact values are different for each processor.)

For your programs, one property of the caches is especially important: they never fetch a single number. They always fetch a **cache line**, a piece of mostly 64 bytes that begins at an address divisible by 64. 16 `int`s fit into one line. So if you read the first `int` of a line, the next 15 arrive at the same time, without any further waiting.

```layers alt="The numbers in the order in which they are read. Along the row, the first one has to be fetched, the 2nd to the 16th have arrived with it, and the 17th has to be fetched again. Down the column, each number lies in a line of its own and has to be fetched."
Number | 1st | 2nd | 3rd | ... | 16th | 17th
Along the row | wait | is there | is there | is there | is there | wait
Down the column | wait | wait | wait | wait | wait | wait
```

That solves the riddle. Along the rows, one of 16 accesses has to wait. Down the columns, the next number is 16,000 bytes further. Every access needs a new line. And one column touches 4000 lines, together 256 KB. That is too much for the small cache of level 1. So when you come to the second column, the first lines have long been pushed out of it, and have to be fetched again from a slower station. (Still, the second way is not 16 times slower. The processor can work on several accesses at the same time, and the larger caches help.)

This is called **locality**. A program is fast if it

- soon uses the same thing again (*in time*), and
- uses next what lies next to it (*in space*).

::: mental-model The kitchen and the supermarket
You are cooking. What you need right now lies on the worktop: the registers. In the kitchen cupboard, a few steps away, are the things that you often need: the cache. The supermarket has everything, but it takes half an hour: the memory. Nobody drives there for a single egg. One buys a whole box, because the next egg will soon be needed as well.

If your recipe needs one ingredient from each of a hundred shops in turn, you spend the day in the car. This is the loop down the columns.

**Where this breaks down:** you decide yourself what goes into the cupboard. With the cache, the hardware decides. You can influence it only through the order in which you use things.
:::

```quiz
Q: Why is a loop over an array of `int` faster than one over many single pieces that each came from their own `malloc`, with the same number of elements?
- [ ] An `int` in an array is smaller :: It has the same size.
- [ ] `malloc` makes memory slower :: The memory is the same. The arrangement is different.
- [x] In an array, the next elements arrive with the same cache line, and the single pieces lie scattered :: Yes.
why: What lies next to each other is fetched together.
```

## Writing with the cache [Core]

For most programs, three habits are enough:

1. **The last index runs in the inner loop.** `grid[r][c]`: outside `r`, inside `c`.
2. **Arrays are the first choice.** They lie without gaps, and the processor even guesses that you will go on in the same direction, and fetches the next lines in advance.
3. **Keep together what is used together.** Suppose that you store the name, the address and the age of a million people. If you often need only the ages, put them into an array of their own. Then each cache line contains 16 ages, and no names in between that nobody needs at the moment.

But the order of the steps is always: first write it correctly and simply. Then *measure* whether it is too slow, and where. Only then change something. For a grid of 10 x 10, all of this does not matter, because it fits completely into the cache.

## Your addresses are not real [Core]

Start the same program twice at the same time. In GDB, both of them have a variable at the address `0x7fffffffe52c`, for example. Two programs, the same address, and yet each has its own value. How is that possible?

```layers alt="Program A and program B both use the virtual address 7fff...e52c. For A, the table leads to the physical address 1a40052c, for B to 3f91752c. There lie two different values."
| Program A | Program B
Address in the program | `0x7fffffffe52c` | `0x7fffffffe52c`
Real place in the memory chip | `0x1a40052c` | `0x3f91752c`
Value there | 5 | 99
```

(The real places are only an example.) The addresses that a program sees are **virtual**. For each access, the processor translates them into a **physical** address, that of the real memory chip.

For this, all memory is divided into **pages** of 4096 bytes. The bytes 0 to 4095 are page 0, the next 4096 bytes are page 1, and so on. For each running program (a *process*), there is a table, the **page table**. It says for each virtual page in which physical page it really lies. An address is translated in three steps:

1. Divide it by 4096. The result is the number of the page, and the remainder is the place in the page.
2. Look up the number of the page in the table. There stands the number of the physical page.
3. The place in the page stays the same.

For example, the virtual address 8200 is place 8 in page 2, because 2 * 4096 + 8 = 8200. If the table says that page 2 lies in the physical page 5, the real address is 5 * 4096 + 8 = 20488. (In the table above, you can see it as well: the last three hex digits, `52c`, are the same in both addresses. They are the place in the page.)

And this is what happens with each access:

```flow alt="A program uses a virtual address. Is there an entry in the page table of this process that allows this access? Then it is made. If not, the operating system decides. Was the area promised to the program? Then it provides a page. If not, it stops the program."
The program uses a virtual address -> Is there an entry in the page table of this process that allows this access? -yes-> The processor goes to the physical address in the memory chip [good]
Is there an entry in the page table of this process that allows this access? -no-> Was this access promised to the program, for example by `malloc`? -yes-> The system provides a page, and the program goes on
Was this access promised to the program, for example by `malloc`? -no-> Segmentation fault: the program is stopped [bad]
```

This explains many things that you have already seen:

- **Programs cannot disturb each other.** There is simply no virtual address in your program that leads to the memory of another one.
- **`NULL` crashes.** For the page around the address 0, there is never an entry.
- **Read-only data** are pages whose entry says "read only". A write to them is refused.
- **There can be huge gaps** between heap and stack. Only the pages that are used need an entry.
- **Libraries are shared.** The code of `printf` exists only once in the memory. In every process, an entry leads to it.

And there is one more effect: memory is provided *only when you use it*. `malloc` with 100 MB first gives you only the promise: the system notes down that this area belongs to you. The pages come with the first write. (You need not understand the function `resident_mb`. It reads from the system how much real memory the program occupies. In `main`, `100UL` is the number 100 with the type `unsigned long`, so that the multiplication has enough room.)

```c file=promise.c varying-output
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* How many MB of real memory does this process occupy? (Linux only) */
static long resident_mb(void)
{
    char line[200] = "";
    long total = 0;
    long resident = 0;
    FILE *f = fopen("/proc/self/statm", "r");

    if (f == NULL) {
        return -1;
    }
    if (fgets(line, sizeof line, f) == NULL
        || sscanf(line, "%ld %ld", &total, &resident) != 2) {
        resident = -256;
    }
    fclose(f);
    return resident * 4 / 1024;    /* pages of 4 KB */
}

int main(void)
{
    size_t size = 100UL * 1024 * 1024;

    printf("at the start:  %3ld MB\n", resident_mb());

    char *p = malloc(size);

    if (p == NULL) {
        return 1;
    }
    printf("after malloc:  %3ld MB\n", resident_mb());
    memset(p, 1, size);
    printf("after writing: %3ld MB\n", resident_mb());
    printf("%d\n", p[size - 1]);
    free(p);
    return 0;
}
```

```output for=promise.c
at the start:    1 MB
after malloc:    1 MB
after writing: 101 MB
1
```

(Files such as `/proc/self/statm`, with `fopen`, come in [Part 9](09-16-reading-and-writing-files.md). The system writes here how many pages a process really occupies.)

If the RAM becomes scarce, the system can even move pages that have not been used for a long time to the hard disk (*swapping*). The program does not notice anything, except that it becomes very slow at some point.

## PC and microcontroller [Core]

::: in-firmware No translation, no safety net
On a small microcontroller, most of this does not exist:

| | PC | Small microcontroller |
|---|---|---|
| memory | gigabytes | 8 to 512 KB of RAM |
| addresses | virtual, with a table for each process | real. Address 0x20000000 is a certain place on the chip. |
| protection | every process on its own | mostly none. Every pointer reaches everything. |
| access through `NULL` | crash | often reads the beginning of the memory in which the program lies, *without any error* |
| cache | several levels | mostly none, and so the time of an access is predictable |
| program | is loaded into the RAM | runs directly from the flash, the memory that keeps its content without power |

That sounds like a disadvantage, and in many ways it is. But there is also something liberating about it: you can say for every byte of memory what it is good for. And you can say for every access how long it takes. For the brakes of a car, this is worth more than speed.

Larger chips have a cache after all, and with it, new problems: if a hardware unit writes to the memory by itself, there may still be old data in the cache. ([Part 18](18-04-barriers-dma-and-cache.md))
:::

## Mistakes everyone makes [Core]

::: mistake Optimising without measuring
You have read that arrays are fast, and rewrite 300 lines of a program. Afterwards, it is exactly as fast as before, and has two new bugs.

**Why:** the time was lost in a completely different place, for example when waiting for a file.

**How to avoid it:** measure first. For a beginning, `clock()` before and after, or `time ./program` in the terminal. In [Part 20](20-06-profiling-and-optimising.md), you will meet tools that show you for each function how much time it takes.
:::

::: mistake Measuring something that the compiler has removed
```c file=nothing.c varying-output
#include <stdio.h>
#include <time.h>

int main(void)
{
    clock_t start = clock();

    for (int i = 0; i < 100000000; i++) {
        /* a hundred million times nothing */
    }
    printf("%.0f ms\n", 1000.0 * (double)(clock() - start) / CLOCKS_PER_SEC);
    return 0;
}
```

```output for=nothing.c
48 ms
```

**What you see:** without optimising, some time passes. With `-O2`, it is 0.

**Why:** the loop has no effect, and so the optimiser leaves it out.

**How to avoid it:** a test for speed must *use* its result, for example print it. And always measure with the options that the finished program will have.
:::

Some shorter ones:

- **Measuring only once.** The first run is often slower, because the caches are still empty. Measure several times.
- **"My program needs 4 GB!"** Tools such as `top` show two numbers for each program. *Virtual* is what has been promised to it. *Resident* is what it really occupies. Look at the resident one.
- **Trusting that memory after `malloc` is really there.** Linux promises more than it has. If it becomes really scarce, it ends a process.
- **Tables that are too large.** A table with ready-made results is only fast if it fits into the cache. Sometimes, calculating is faster than looking up.

::: wondering
**Can I empty or fill the cache from C?** Not with standard C. GCC has `__builtin_prefetch(p)` as a hint: "I will soon need this." Mostly, the hardware guesses it better itself.

**Why not simply build the whole memory as fast as the cache?** Because it would be extremely expensive and would get hot. And because size itself makes it slow: signals need time for their way.

**Is virtual memory the same as swapping?** No. Swapping is only one of the things that become possible with it. The translation of the addresses is always active, also with an empty hard disk.
:::

::: tip The rule of thumb with the zeros
Remember four numbers, in nanoseconds: cache 1, memory 100, and SSD 100,000. The fourth one is new: a message to a computer on the other side of the world and back takes more than 100,000,000. If a program is slow, the first question is not "how many additions?" but "how often does it go one station further out than necessary?"
:::

::: fun-fact A nanosecond in the hand
The computer pioneer Grace Hopper often had to explain to generals and managers why something took so long. "A nanosecond", a billionth of a second: nobody can imagine that. So she had telephone wire cut into pieces of 30 centimetres, and handed them out in her lectures. That is how far an electrical signal can get in one nanosecond at the most.

Hundreds of people have taken such a "nanosecond" home with them. Some of them are in a museum today. Later, when computers became faster, she handed out ground pepper: each grain a picosecond, a thousandth of it.

With the wire in your hand, you understand one reason why the first cache lies directly beside the processor, on the same chip. A signal has to go there and back, and even 15 centimetres would cost a whole nanosecond. (For the memory chips, the way is only a small part of the 100 nanoseconds. Most of the time is needed in the chips themselves.)
:::

## A more useful example [Deeper]

Often, one only has to change the order of the loops, and the calculation stays the same. This section is for readers who know the multiplication of matrices from mathematics. The others can skip it. In books, the three loops usually stand in the order `i, j, k`. In the innermost one, `b[k][j]` jumps from row to row. If one exchanges the two inner loops, all accesses run along the rows:

```c file=matrix.c
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { N = 60 };

static double a[N][N];
static double b[N][N];
static double slow[N][N];
static double fast[N][N];

int main(void)
{
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            a[i][j] = i + j;
            b[i][j] = i - j;
        }
    }
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            for (int k = 0; k < N; k++) {
                slow[i][j] += a[i][k] * b[k][j];
            }
        }
    }
    for (int i = 0; i < N; i++) {
        for (int k = 0; k < N; k++) {
            for (int j = 0; j < N; j++) {
                fast[i][j] += a[i][k] * b[k][j];
            }
        }
    }
    assert(memcmp(slow, fast, sizeof slow) == 0);
    printf("The results are equal.\n");
    return 0;
}
```

```output for=matrix.c
The results are equal.
```

Try it with `N = 1000`, and measure both parts. The difference is considerable, and not a single calculation has been saved.

## Details [Expert]

- The translation itself needs a cache as well, the **TLB**. It holds some hundred to some thousand entries. If you jump through a large area with steps of 4096 bytes, each access needs a new page, and this cache does not help any more, either. For large data, there are *huge pages* of 2 MB.
- A cache cannot put a line just anywhere. For each address, there are only a few places in the cache that are allowed, often 8. Addresses that are exactly 4096 bytes apart (or a multiple of it) mostly share the same few places. In a grid whose rows have such a length, a whole column therefore fights for 8 places. So a grid with 4096 columns can be much slower than one with 4097.
- A processor has several *cores*, each of which can run a program. If two of them write to different variables in the same cache line, the line wanders back and forth between them (*false sharing*). For this, one needs `alignas(64)`.
- If a process creates a copy of itself, both share all pages at first. Only when one of them writes is this page copied (*copy on write*).
- The size of a page is not the same everywhere. Apple's processors use 16 KB. `sysconf(_SC_PAGESIZE)` tells you.
- With `perf stat -e cache-misses ./program`, Linux counts the misses, if the hardware and the rights allow it. In a virtual machine, this is often not possible. (It was not tried out for this book.)

## Exercises [Core]

Save your answers in `my-work/07-08/`, and check them from there with
`python3 ../../tools/try.py 07-08 1`.

::: exercise 1 Predict, then change
A simple model: a cache line holds 16 `int`s, and the cache remembers only the *last* line. How many times does it have to fetch?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int fetches = 0;
    int line = -1;

    for (int i = 0; i < 64; i += 4) {
        if (i / 16 != line) {
            line = i / 16;
            fetches++;
        }
    }
    printf("%d fetches\n", fetches);
    return 0;
}
```

```output for=ex1-start.c predict
4 fetches
```

Save it as `ex1.c`, and change only the step of the loop, so that *every* access needs a fetch, with as many accesses as possible.

::: hint
Which indexes lie in the first line, and which in the second one?
:::

::: hint
From which step on does each access land in a new line?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int fetches = 0;
    int line = -1;

    for (int i = 0; i < 64; i += 16) {
        if (i / 16 != line) {
            line = i / 16;
            fetches++;
        }
    }
    printf("%d fetches\n", fetches);
    return 0;
}
```

```output for=ex1.c
4 fetches
```

In both cases, 4 fetches. But the first program read 16 numbers with them, and this one only 4.
:::
:::

::: exercise 2 Complete the translation
This program translates virtual addresses with a tiny page table. It follows the three steps from this chapter. `table[n]` contains the number of the physical page for the virtual page `n`, or -1 if there is none. Complete `translate`. It hands back the physical address or -1. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

enum { PAGE = 4096, PAGES = 4 };

static const long table[PAGES] = {-1, 7, 3, -1};

long translate(long virtual_address)
{
    return -1;
}

int main(void)
{
    assert(translate(0) == -1);
    assert(translate(4096) == 7 * 4096);
    assert(translate(4100) == 7 * 4096 + 4);
    assert(translate(3 * 4096 - 1) == 4 * 4096 - 1);
    assert(translate(3 * 4096) == -1);
    assert(translate(100000) == -1);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
An address consists of two parts: the number of the page, and the place in it. Division and remainder.
:::

::: hint
Only the number of the page is translated. The place in it stays the same. Check first whether there is such a page in the table.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

enum { PAGE = 4096, PAGES = 4 };

static const long table[PAGES] = {-1, 7, 3, -1};

long translate(long virtual_address)
{
    long page = virtual_address / PAGE;
    long place = virtual_address % PAGE;

    if (virtual_address < 0 || page >= PAGES || table[page] == -1) {
        return -1;
    }
    return table[page] * PAGE + place;
}

int main(void)
{
    assert(translate(0) == -1);
    assert(translate(4096) == 7 * 4096);
    assert(translate(4100) == 7 * 4096 + 4);
    assert(translate(3 * 4096 - 1) == 4 * 4096 - 1);
    assert(translate(3 * 4096) == -1);
    assert(translate(100000) == -1);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

Page 0 has no entry: that is the crash with `NULL`.
:::
:::

::: exercise 3 Repair the slow and wrong table
This program should find the largest value of each *row* and print the sum of them. It has two pairs of loops, one for filling and one for searching. It is slow, because both pairs go down the columns, and it is also wrong. Repair everything: the order in both places, and the comparison. It should print `sum of the largest: 5498500`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

enum { ROWS = 1000, COLS = 5000 };

static int grid[ROWS][COLS];

int main(void)
{
    long sum = 0;

    for (int c = 0; c < COLS; c++) {
        for (int r = 0; r < ROWS; r++) {
            grid[r][c] = r + c;
        }
    }
    for (int c = 0; c < COLS; c++) {
        int largest = 0;

        for (int r = 0; r < ROWS; r++) {
            if (grid[r][c] < largest) {
                largest = grid[r][c];
            }
        }
        sum += largest;
    }
    printf("sum of the largest: %ld\n", sum);
    return 0;
}
```

::: hint
"The largest of each row": which index stays fixed, and which one runs?
:::

::: hint
The largest value in row `r` is `r + 4999`. The sum over 1000 rows is 499,500 + 4,999,000.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

enum { ROWS = 1000, COLS = 5000 };

static int grid[ROWS][COLS];

int main(void)
{
    long sum = 0;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            grid[r][c] = r + c;
        }
    }
    for (int r = 0; r < ROWS; r++) {
        int largest = grid[r][0];

        for (int c = 1; c < COLS; c++) {
            if (grid[r][c] > largest) {
                largest = grid[r][c];
            }
        }
        sum += largest;
    }
    printf("sum of the largest: %ld\n", sum);
    return 0;
}
```

```output for=ex3.c
sum of the largest: 5498500
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that exchanges the rows and the columns of a large grid: the first row becomes the first column, the second row the second column, and so on. (In mathematics, one calls this *transposing*.) So `to[c][r] = from[r][c]`. One of the two is always read or written down the columns. The remedy: work in *blocks* of 16 x 16. In each grid, such a block touches 16 rows, and in each row 16 `int`s, so one cache line, or two if it does not begin at the border of a line. That is at most 32 lines for each grid. They all fit into the cache, and each of them is used completely before it is pushed out.

Write two functions, `void transpose_simple(int to[N][N])` and `void transpose_blocks(int to[N][N])`, for a grid of 1000 x 1000 `int`s. You need three `static` grids: the source `from`, and one target for each function. (1000 is not divisible by 16. Think of the edge.) Fill the source with `r * 1000 + c`. Check with `memcmp` that both results are equal, and with `assert` that `to[7][3]` is 3007. Print `Both are equal.` After that, measure both for yourself.

::: hint
Four nested loops: two over the beginnings of the blocks, in steps of 16, and two within the block.
:::

::: hint
The inner loops run from `r0` to `r0 + 16`, but at most to `N`: `r < r0 + 16 && r < N`.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { N = 1000, BLOCK = 16 };

static int from[N][N];
static int to_simple[N][N];
static int to_blocks[N][N];

void transpose_simple(int to[N][N])
{
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            to[c][r] = from[r][c];
        }
    }
}

void transpose_blocks(int to[N][N])
{
    for (int r0 = 0; r0 < N; r0 += BLOCK) {
        for (int c0 = 0; c0 < N; c0 += BLOCK) {
            for (int r = r0; r < r0 + BLOCK && r < N; r++) {
                for (int c = c0; c < c0 + BLOCK && c < N; c++) {
                    to[c][r] = from[r][c];
                }
            }
        }
    }
}

int main(void)
{
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            from[r][c] = r * N + c;
        }
    }
    transpose_simple(to_simple);
    transpose_blocks(to_blocks);
    assert(to_simple[7][3] == 3007);
    assert(memcmp(to_simple, to_blocks, sizeof to_simple) == 0);
    printf("Both are equal.\n");
    return 0;
}
```

```output for=ex4.c
Both are equal.
```
:::
:::

::: challenge 5 Building a cache
Simulate a small cache and count its hits. It has 8 places, and each holds a line of 64 bytes. The line with the number `n` (address divided by 64) can lie only at the place `n % 8`. If it is there, that is a *hit*. If not, that is a *miss*: it is fetched, and pushes out what was there before.

Write `bool cache_access(size_t address)`, which hands back whether it was a hit, and `void cache_clear(void)`. With it, compare the two orders for a grid of 32 x 32 `int`s (4 bytes each) that begins at the address 0. Print the hits for both, out of 1024:

```
rows    960 hits
columns 0 hits
```

Then try a cache with 128 places in place of 8. What changes for the columns, and why?

::: hint
The state is an array with 8 numbers of lines. At the beginning, none of the places must contain a valid line, so use a special value.
:::

::: hint
The address of `grid[r][c]` is `(r * COLS + c) * 4`. Along the rows, one of 16 accesses is a miss: 1024 - 64.
:::

::: solution
```c file=ex5.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { PLACES = 8, LINE = 64, ROWS = 32, COLS = 32 };

static size_t lines[PLACES];

void cache_clear(void)
{
    for (int i = 0; i < PLACES; i++) {
        lines[i] = SIZE_MAX;    /* no real line has this number */
    }
}

bool cache_access(size_t address)
{
    size_t line = address / LINE;
    size_t place = line % PLACES;

    if (lines[place] == line) {
        return true;
    }
    lines[place] = line;
    return false;
}

size_t address_of(size_t r, size_t c)
{
    return (r * COLS + c) * 4;
}

int main(void)
{
    int hits = 0;

    cache_clear();
    for (size_t r = 0; r < ROWS; r++) {
        for (size_t c = 0; c < COLS; c++) {
            hits += cache_access(address_of(r, c)) ? 1 : 0;
        }
    }
    printf("rows    %d hits\n", hits);

    hits = 0;
    cache_clear();
    for (size_t c = 0; c < COLS; c++) {
        for (size_t r = 0; r < ROWS; r++) {
            hits += cache_access(address_of(r, c)) ? 1 : 0;
        }
    }
    printf("columns %d hits\n", hits);
    return 0;
}
```

```output for=ex5.c
rows    960 hits
columns 0 hits
```

With 128 places, all 64 lines of the grid fit into the cache. Then the columns also reach 960 hits. That is why the order does not matter for small grids.

With 8 places, it is different. Down the columns, 32 rows compete for 8 places, and with 32 columns even for only 4 of them. Each line has been pushed out again before its next element is needed. Not a single hit, although the cache has 8 places.
:::
:::

## Quiz [Core]

```quiz
Q: What does the processor fetch if you read a single `int` that is not in the cache?
- [x] The whole cache line, mostly 64 bytes :: Yes. The neighbours come along for free.
- [ ] Only these 4 bytes :: That would be a wasted journey.
- [ ] The whole array :: The cache does not know how large your array is.
why: That is why it pays to use what lies next to it.

Q: Two processes both use the address 0x5000. What happens?
- [ ] They overwrite each other's data :: The translation prevents exactly this.
- [x] Each reaches its own memory, because each has its own page table :: Yes.
- [ ] The second one is stopped :: It may use the address, because it is its own.
why: Virtual addresses are valid only within a process.

Q: `malloc` for 1 GB succeeds. How much real memory is occupied directly afterwards?
- [ ] 1 GB :: Only when you have written to all of it.
- [ ] It depends on whether `calloc` was used before :: That plays no role.
- [x] Hardly any. The pages come only with the first write :: Yes, on Linux and similar systems.
why: First the promise, then the page.

Q: Your program is too slow. What do you do first?
- [x] Measure where the time goes :: Yes.
- [ ] Rewrite all loops so that they use the cache well :: Perhaps the time is lost in a completely different place.
- [ ] Switch off the sanitizers, and hope :: It is right to measure without sanitizers, but hoping is not a method.
why: Without a measurement, you optimise what you suspect, and not what is slow.
```

## Summary [Core]

::: summary
- Between processor and memory lie caches. They fetch lines of 64 bytes.
- Fast is what uses neighbours and soon uses the same thing again. The last index runs in the inner loop.
- Programs see virtual addresses. A table for each process translates them, in pages of 4096 bytes.
- This protects processes from each other, makes `NULL` crash, and provides memory only when it is used.
- Small microcontrollers have none of this: real addresses, no protection, but predictable times.

| To do this | Write this |
|---|---|
| go through a grid quickly | outside `r`, inside `c` |
| measure time | `clock()` before and after, divided by `CLOCKS_PER_SEC` |
| measure a whole program | `time ./program` |
| align to a cache line | `alignas(64)` |
| real memory of a process | "resident" in the task manager, `/proc/self/statm` |
:::

You now know memory from the largest to the smallest: areas, stack, heap, blocks, alignment, lines and pages. In the wrap-up, you build a tool with which you can *look at* it, byte by byte, as programmers have done since the first days.
