# How memory behaves

Here are two programs. They differ in a single character. Both create an array of ten million numbers and print the last one:

```c file=zeros.c
#include <stdio.h>

int table[10000000] = {0};

int main(void)
{
    printf("%d\n", table[9999999]);
    return 0;
}
```

```c file=ones.c
#include <stdio.h>

int table[10000000] = {1};

int main(void)
{
    printf("%d\n", table[9999999]);
    return 0;
}
```

```output for=zeros.c
0
```

```output for=ones.c
0
```

Both print 0, because only the first element of the second one is a 1. But now look at how large the two finished programs are. `wc -c` counts the bytes of a file:

```console
$ gcc -std=c17 zeros.c -o zeros
$ gcc -std=c17 ones.c -o ones
$ wc -c zeros ones
   15984 zeros
40016000 ones
40031984 total
```

One has 16 kilobytes, and the other one 40 *megabytes*. A single character makes the file more than two thousand times as large.

To understand this, you have to know that memory is not one big box in which everything lies mixed up. The memory of a running program is divided into areas, and each has its own rules. Until now, you could write good programs without knowing them. From this part on, you ask for memory yourself. So now it is time for the map.

::: goals
- Name the areas of memory, and say what lies in each
- Say for each variable where it lives, and for how long
- Explain what the stack and the heap are, and what each of them is good for
- Understand why the program with the 1 became so large
:::

## The map [Core]

When Linux starts a program, it gives it a memory of its own, and sets up these areas in it:

```memory-map key alt="The areas of memory from high to low addresses. At the top the stack, which grows down, with x and p. Then a large free space. Then the heap, which grows up, with the bytes from malloc. Then BSS with count, data with limit, read-only data with the text Hello, and at the bottom the code with main."
stack grows | Stack | local variables and parameters | x = 5; p | int x = 5; / int *p;
free | free space | very large
heap grows | Heap | memory that you ask for | | malloc(100)
static | BSS | variables for the whole program that begin with 0 | | static int count;
static | Data | the same with another start value | | static int limit = 50;
static | Read-only data | texts in quotes, constant tables | | "Hello"
static | Code | the machine instructions | | main
```

The lower four areas are there for the whole time that the program runs. All variables outside of functions belong there, with or without the word `static`, and those inside a function if `static` stands in front of them.

High addresses are at the top of this picture, and low ones at the bottom. (The order is that of Linux on a PC. The C standard says nothing about areas. It knows only [storage durations](04-15-storage-durations.md). But nearly all systems work in this way.)

| Area | What lies there | How long | Can be changed |
|---|---|---|---|
| **code** | the functions | the whole program | no |
| **read-only data** | `"Hello"`, `static const int days[]` | the whole program | no |
| **data** | `int limit = 5;` outside of functions, `static int n = 1;` | the whole program | yes |
| **BSS** | the same, if the start value is 0 or if there is none (then it is 0, too) | the whole program | yes |
| **heap** | what you ask for with `malloc` | until you give it back | yes |
| **stack** | local variables, parameters | until the block or the function ends | yes |

You can see it. This program prints the address of something from each area:

```c file=map.c varying-output
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int in_data = 5;
int in_bss;
const int in_read_only = 7;

int main(void)
{
    int on_stack = 1;
    int *on_heap = malloc(sizeof *on_heap);

    if (on_heap == NULL) {
        return 1;
    }
    printf("code           %p\n", (void *)(uintptr_t)main);
    printf("read-only data %p\n", (const void *)&in_read_only);
    printf("data           %p\n", (void *)&in_data);
    printf("BSS            %p\n", (void *)&in_bss);
    printf("heap           %p\n", (void *)on_heap);
    printf("stack          %p\n", (void *)&on_stack);
    free(on_heap);
    return 0;
}
```

```output for=map.c
code           0x5e64ea11a1a9
read-only data 0x5e64ea11b004
data           0x5e64ea11d010
BSS            0x5e64ea11d018
heap           0x5e64f8984010
stack          0x7ffe04161d6c
```

Compare the beginnings of the numbers. The first four lie close together. They are set up when the program is loaded. (The name of a function is already an address, so `main` needs no `&`. `%p` wants a `void *`, and there is no direct way from a function pointer to it in standard C. So the program goes through the number type `uintptr_t`, with two casts.) The heap follows somewhat higher. The stack is at a completely different place, very far up. (`malloc` and `free` come in [the next chapter](07-02-dynamic-memory.md). Here, it is only about the place.)

::: mental-model A workshop
- The **code** is the book with the instructions. Nobody writes in it.
- The **read-only data** are the tables printed on the wall.
- **Data** and **BSS** are the tools with a fixed place. They hang there from the morning until the evening.
- The **stack** is the workbench. For each task, you put down what you need. When you have finished, the place may be used for the next task.
- The **heap** is the store room at the back. You ask for a shelf of a certain size, and it is yours until you give it back.

**Where this breaks down:** in a real workshop, a tool that you have left on the bench is still there tomorrow. In C, what was on the workbench may be overwritten at the very next moment. And nobody gives back the shelves in the store room for you, as somebody might do in a real one.
:::

## Why one file is so large [Core]

Now you can solve the riddle. The start values of variables in **data** have to be stored somewhere, and that is the program file. An array always lies in *one* area as a whole. So for `table` with a 1 at the beginning, all ten million values are written into the file, the many zeros as well: 40 million bytes.

For the **BSS**, that is not necessary. The file contains only one note: "at the start, make 40 million bytes available, all zero." The system does this when it starts the program.

```layers alt="zeros.c: in the file there is only a note, 40 million bytes of zeros. In memory, the program has 40 million bytes. ones.c: in the file there are 40 million bytes, a 1 and then zeros. In memory, also 40 million bytes."
| in the file | in memory, when it runs
`zeros.c` (BSS) | a note: "40 million bytes, all 0" | 40 million bytes
`ones.c` (data) | 40 million bytes: a 1, and then only zeros | 40 million bytes
```

While they run, both programs need the same amount of memory. Only the files are different.

The tool `size` shows how large the areas in a program are:

```console continue
$ size zeros ones
   text	   data	    bss	    dec	    hex	filename
   1388	    600	40000032	40002020	26261e4	zeros
   1388	40000616	      8	40002012	26261dc	ones
```

Here, `text` is the code together with the read-only data, followed by `data` and `bss`. (`dec` and `hex` are the sum of the three, in decimal and in hex. The small remaining numbers come from things that the compiler and the linker add to every program. The file is larger than text and data together, because it also contains tables for the linker and for GDB.) The 40 million have moved from one column to the other.

So in the *file*, a large static array with `= {0}` costs nothing, and with `= {1}`, it costs its full size. On a PC, that hardly matters. But on a small chip, the memory for the program often has only 64 KB. There, a table of 40 KB with `= {1}` would fill more than half of it.

```quiz
Q: Where does `static int count = 0;` in a function live?
- [x] In the BSS :: Yes. It lives for the whole program, and it begins with 0.
- [ ] On the stack, because it was declared in a function :: The place of the declaration decides about the scope. `static` decides about the lifetime, and so about the area.
- [ ] On the heap :: Only what you ask for with `malloc` and similar functions lies there.
why: Static storage duration means data or BSS, no matter where the declaration stands.
```

## The stack [Core]

Each time a function is called, it gets a piece of the stack for its parameters and its local variables. When it ends, the piece is free again. The function that was called last always ends first. So nobody has to search for a free place or write down which places are used. The processor only has to remember one address: how far is the stack used at the moment?

That has three consequences:

- The stack is **extremely fast**. Making room for ten variables means changing one number, this address.
- **Nothing is cleaned up.** The old values remain lying there, until the next call overwrites them. That is why a local variable without a start value contains "anything".
- **It has a limit**, normally 8 megabytes on Linux. If it is used up, the program crashes. (On a chip, it is often one or two kilobytes.)

Watch how the addresses go down with each call:

```c file=stack.c varying-output
#include <stdio.h>

void dive(int depth)
{
    int local = depth;

    printf("depth %d: %p\n", depth, (void *)&local);
    if (depth < 3) {
        dive(depth + 1);
    }
}

int main(void)
{
    dive(1);
    dive(1);
    return 0;
}
```

```output for=stack.c
depth 1: 0x7fff5fd7bd14
depth 2: 0x7fff5fd7bce4
depth 3: 0x7fff5fd7bcb4
depth 1: 0x7fff5fd7bd14
depth 2: 0x7fff5fd7bce4
depth 3: 0x7fff5fd7bcb4
```

Each new call lies *lower* than the one before: the stack grows downwards. (Here, it is 48 bytes from one call to the next, although `local` needs only 4. The piece also contains the parameter and some notes of the processor, for example where to go on after the function.) And the second `dive(1)` gets exactly the same places as the first one. The old pieces are used again.

[The stack up close](07-05-the-stack-up-close.md) shows the details.

## The heap [Core]

The stack has two limits that you cannot get around: what lies there dies with its function, and it must not be large. For everything else, there is the **heap**. You say how many bytes you need, and you get an address. The memory belongs to you, also after the function has ended, until you say that you no longer need it.

| | Stack | Heap |
|---|---|---|
| who takes care of it? | the compiler, automatically | you |
| lives until | the function ends | you give it back |
| size | small, a few MB in total | large, up to the memory of the computer |
| size known | when compiling | while the program is running |
| speed | very fast | slower, because free space has to be found |
| typical mistakes | using too much of it, keeping the address of a variable that no longer exists | never given back, given back twice, used afterwards |

So which one should you choose? As a rule of thumb:

```flow alt="Where should a thing live? Is it needed for the whole program? Then static. If not: is it small, of known size, and needed only until the function ends? Then a local variable. Otherwise the heap."
Is it needed for the whole time the program runs? -yes-> A static variable
Is it needed for the whole time the program runs? -no-> Is it small, is its size known when compiling, and may it disappear when the function ends? -yes-> A local variable, on the stack
Is it small, is its size known when compiling, and may it disappear when the function ends? -no-> Memory from the heap
```

Begin with local variables. The heap is the answer to a problem, and not a sign of good style.

## Growth [Core]

The heap begins low and grows *upwards*, and the stack begins high and grows *downwards*. Between them lies a huge free space. In this way, both can grow without having to agree in advance how much each of them will get.

On a PC with 64 bits, they will never meet. On a small chip, with perhaps 20 KB for everything together, they can. Then the stack writes over the heap or over your static variables. Suddenly, a variable has a wrong value, although no line in the program has changed it.

::: in-firmware The same map, with two kinds of memory
A chip has two separate memories. In the **flash**, everything stays, also without power: the code and the read-only data lie there. In the **RAM** lie data, BSS, heap and stack.

But where do the start values of `int limit = 5;` come from, when the power is switched on? They lie in the flash as well, as a copy. A small piece of code that runs before `main`, the *startup code*, copies them into the RAM, and then it fills the BSS with zeros. So a variable in *data* costs memory twice, once in each. You will write this startup code yourself, in [Part 16](16-08-startup-code.md).
:::

## Mistakes everyone makes [Core]

::: mistake A large array in a function
```c file=big-local.c broken exit=SIGSEGV
#include <stdio.h>

int main(void)
{
    int samples[5000000];

    samples[0] = 1;
    printf("%d\n", samples[0]);
    return 0;
}
```

```output for=big-local.c tool=sanitizer match="stack-overflow" lines=2-3
[...]
=================================================================
==147839==ERROR: AddressSanitizer: stack-overflow on address 0x7fff9ca92728 (pc 0x5d712c687201 bp 0x7fff9d291730 sp 0x7fff9ca92728 T0)
[...]
```

**What you see:** the program crashes before it has printed anything. In the source code, there is no mistake to be seen.

**Why:** 5 million `int`s are 20 MB. The stack has 8.

**Fixed:** ask for the memory from the heap, or write `static` in front of it if one such array is enough for the whole program.

**How to avoid it:** nothing above a few kilobytes belongs on the stack.
:::

::: mistake Handing out the address of something on the stack
```c file=dangling.c broken
#include <stdio.h>

const char *make_label(int number)
{
    char label[16] = "";

    snprintf(label, sizeof label, "room %d", number);
    return label;
}

int main(void)
{
    const char *text = make_label(7);

    printf("%s\n", text != NULL ? "an address" : "nothing");
    return 0;
}
```

```output for=dangling.c
nothing
```

```output for=dangling.c tool=compiler
dangling.c: In function ‘make_label’:
dangling.c:8:12: warning: function returns address of local variable [-Wreturn-local-addr]
    8 |     return label;
      |            ^~~~~
```

**What you see:** a warning. This GCC notices the mistake, and hands back `NULL` in place of the address, so that it shows as early as possible. (It may do that, because using the address would be undefined behaviour in any case.) You cannot rely on it: with another compiler, or in a more complicated function, you get the dangling address.

**Why:** `label` dies when the function ends.

**Fixed:** the caller brings the array: `void make_label(char *to, size_t size, int number)`. Or the function takes memory from the heap, and the caller has to give it back.

**How to avoid it:** before each `return` of an address, ask: in which area does it lie?
:::

Some shorter ones:

- **Relying on zeros.** Static variables begin with 0. Local variables and memory from `malloc` do not.
- **"A pointer lives on the heap."** The pointer itself is mostly a local variable, on the stack. Only what it points to lies on the heap.
- **Changing texts in quotes.** They lie in the read-only area. That is why a program crashes when it writes to them.
- **Everything `static`, because "it is safer".** Then the memory is occupied from start to finish. And there is only *one* copy: if you call a function twice, the second call overwrites the result of the first one.

::: wondering
**What does BSS mean?** "Block Started by Symbol". It was the name of a command in a programming tool of the 1950s, and the name has remained.

**Does the heap have anything to do with the data structure called "heap"?** No. In [Part 14](14-09-balanced-trees-and-heaps.md), you will meet a kind of tree with the same name. It is a coincidence.

**Is a local variable really always on the stack?** Often not. With `-O2`, many exist only in a register of the processor, or not at all. As soon as you take their address, they need a place in memory.
:::

::: tip Three questions for every pointer
In which area does its target lie? Who created it? Who will end its life, and when? If you can answer all three, you have understood the program. If not, look there first, because that is probably where the next mistake is.
:::

::: fun-fact A program made of wire
The computer that brought astronauts to the moon in 1969 also had two kinds of memory. For values that change, it had room for 2048 numbers. The program and all the constants lay in a second one, eighteen times as large, which could only be read. It was made of small magnetic rings and copper wire. Where the wire ran *through* a ring, the computer read a 1, and where it ran past, a 0.

This memory was woven by hand. In a factory near Boston, mostly women passed a needle with wire back and forth through the rings, and a machine showed them the next place. It was slow work. If a mistake in the program was found too late, a part had to be woven again.

The advantage: such a program cannot be overwritten by accident, and it needs no power to be kept. Your `const` tables in the flash of a chip have exactly these two properties.
:::

## A look at the real map [Deeper]

A running program is called a *process*. Linux shows you the memory map of every process, in a text that you can read like a file. `cat` prints it, and `grep` picks out only the lines that contain one of the given words:

```console continue varying-output match="\[stack\]"
$ cat /proc/self/maps | grep -E 'bin/|heap|stack'
586119725000-586119817000 r--p 00000000 08:30 1548                       /usr/lib/cargo/bin/coreutils/cat
586119817000-586119ccf000 r-xp 000f2000 08:30 1548                       /usr/lib/cargo/bin/coreutils/cat
586119ccf000-58611a08e000 r--p 005aa000 08:30 1548                       /usr/lib/cargo/bin/coreutils/cat
58611a08e000-58611a1f3000 r--p 00968000 08:30 1548                       /usr/lib/cargo/bin/coreutils/cat
58611a1f3000-58611a1f9000 rw-p 00acd000 08:30 1548                       /usr/lib/cargo/bin/coreutils/cat
58611ebb3000-58611ebf5000 rw-p 00000000 00:00 0                          [heap]
7ffca61ff000-7ffca6220000 rw-p 00000000 00:00 0                          [stack]
```

(Here, the program `cat` prints its own map. `self` means "the process that is asking". On this Ubuntu, `cat` is a part of a larger program with the name `coreutils`.) Each line is an area with its first and last address. Behind it are the rights: `r` for reading, `w` for writing, `x` for executing. (The `p` stands for "private", so for this process only.) Compare them with the table from above: the code is `r-x`, the read-only data `r--`, and data, heap and stack are `rw-`. So of the five lines of the program itself, the second one is the code, and the last one is the data.

No area is `w` and `x` at the same time. That is on purpose. If somebody manages to put bytes of their own into the memory of a program, they should not be able to run them.

## Details [Expert]

- `const int x = 5;` outside of functions lies in the read-only data. A *local* `const int x = 5;` lies on the stack. Or it has no place in memory at all, if the compiler simply writes the 5 into the instructions.
- Constant tables with *addresses*, such as `static const char *const names[]`, are a special case. The addresses are known only when the program is loaded. So the system first writes them into the table, and only then makes this area read-only. In the program file, the area is called `.data.rel.ro`.
- The order and the names of the areas are determined by the *linker*, the last tool in the build, which puts the program file together. On a PC, it uses a built-in plan. For chips, you write a plan of your own, the linker script, in [Part 16](16-09-linker-scripts.md).
- With `ulimit -s`, you see the limit of the stack in KB. A program that does several things at once (with *threads*) has several stacks.
- Large requests with `malloc` (at first, from about 128 KB on) do not come from the area `[heap]` with the C library of Linux. Each one gets an area of its own from the system. For you, there is no difference, and one calls it "heap" all the same.
- Since the addresses are chosen anew with each start, an attacker cannot know them in advance. This is called ASLR, "address space layout randomisation". For GDB, this is switched off, so that you see the same addresses each time.

## Exercises [Core]

Save your answers in `my-work/07-01/`, and check them from there with
`python3 ../../tools/try.py 07-01 1`.

::: exercise 1 Predict, then change
Which of these variables begin with 0, and which keep their value? What is printed?

```c file=ex1-start.c
#include <stdio.h>

int a;
int b = 3;

void step(void)
{
    static int c;
    int d = 0;

    a++;
    b++;
    c++;
    d++;
    printf("%d %d %d %d\n", a, b, c, d);
}

int main(void)
{
    step();
    step();
    return 0;
}
```

```output for=ex1-start.c predict
1 4 1 1
2 5 2 1
```

Save it as `ex1.c`, and change only the declaration of `d`, so that the last column is `1` and `2` as well.

::: hint
Which of the four is created anew with each call?
:::

::: hint
In which area does a variable have to lie, so that it keeps its value?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int a;
int b = 3;

void step(void)
{
    static int c;
    static int d = 0;

    a++;
    b++;
    c++;
    d++;
    printf("%d %d %d %d\n", a, b, c, d);
}

int main(void)
{
    step();
    step();
    return 0;
}
```

```output for=ex1.c
1 4 1 1
2 5 2 2
```
:::
:::

::: exercise 2 Complete the map
For each question in the comments, write the right area into the array: `"stack"`, `"heap"`, `"data"`, `"BSS"`, `"read-only"` or `"code"`. The program checks your answers with a checksum and does not tell you which one is wrong. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

int hits = 10;                      /* 0: where is hits? */
static double sums[100];            /* 1: where is sums? */

int twice(int x)                    /* 2: where is x? */
{                                   /* 3: where is twice itself? */
    static int calls = 1;           /* 4: where is calls? */

    calls++;
    return 2 * x;
}

/* char *text = malloc(20);         in a function:
                                       5: where is text?
                                       6: where are the 20 bytes?
   const char *s = "hello";            7: where are the letters? */

int main(void)
{
    const char *answers[8] = {"", "", "", "", "", "", "", ""};
    unsigned int sum = 0;

    for (unsigned int i = 0; i < 8; i++) {
        for (const char *p = answers[i]; *p != '\0'; p++) {
            sum = sum * 31 + (unsigned char)*p + i;
        }
    }
    printf("%s\n", sum == 0 ? "write your answers first" : "checksum:");
    printf("%u\n", sum);
    return twice(0) + (int)sums[0] + hits - 10;
}
```

When you have filled in everything, let `try.py` check it: it compares your checksum with the right one.

::: hint
Question 5 and question 6 have different answers. The pointer is a normal local variable.
:::

::: hint
Three questions decide: does it live for the whole program? If yes, can it be changed? And if yes, does it begin with 0?
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int hits = 10;                      /* 0: where is hits? */
static double sums[100];            /* 1: where is sums? */

int twice(int x)                    /* 2: where is x? */
{                                   /* 3: where is twice itself? */
    static int calls = 1;           /* 4: where is calls? */

    calls++;
    return 2 * x;
}

/* char *text = malloc(20);         in a function:
                                       5: where is text?
                                       6: where are the 20 bytes?
   const char *s = "hello";            7: where are the letters? */

int main(void)
{
    const char *answers[8] = {"data", "BSS", "stack", "code", "data", "stack", "heap", "read-only"};
    unsigned int sum = 0;

    for (unsigned int i = 0; i < 8; i++) {
        for (const char *p = answers[i]; *p != '\0'; p++) {
            sum = sum * 31 + (unsigned char)*p + i;
        }
    }
    printf("%s\n", sum == 0 ? "write your answers first" : "checksum:");
    printf("%u\n", sum);
    return twice(0) + (int)sums[0] + hits - 10;
}
```

```output for=ex2.c
checksum:
2616871257
```
:::
:::

::: exercise 3 Repair the names
`full_name` should put two names together. The program should print `Ada Lovelace` and then `Alan Turing`. At the moment, it prints something wrong, and GCC warns. Repair it so that the memory belongs to the *caller*. No heap, and no `static`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

const char *full_name(const char *first, const char *last)
{
    char name[40];

    snprintf(name, sizeof name, "%s %s", first, last);
    return name;
}

int main(void)
{
    const char *a = full_name("Ada", "Lovelace");
    const char *b = full_name("Alan", "Turing");

    printf("%s\n%s\n", a == NULL ? "?" : a, b == NULL ? "?" : b);
    return 0;
}
```

::: hint
The caller makes the array, and the function fills it. So you may change the parameters. Which two does the function need in addition?
:::

::: hint
In `main`, you need *two* arrays, because both names are needed at the same time. (That is also the reason why `static` would not help.)
:::

::: solution
```c file=ex3.c
#include <stdio.h>

void full_name(char *to, size_t size, const char *first, const char *last)
{
    snprintf(to, size, "%s %s", first, last);
}

int main(void)
{
    char a[40] = "";
    char b[40] = "";

    full_name(a, sizeof a, "Ada", "Lovelace");
    full_name(b, sizeof b, "Alan", "Turing");

    printf("%s\n%s\n", a, b);
    return 0;
}
```

```output for=ex3.c
Ada Lovelace
Alan Turing
```

With a `static char name[40]` in the function, the program would print `Alan Turing` twice: there would be only one array for both.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that proves three sentences of this chapter with `assert`, without printing any address:

1. An array in the BSS consists of zeros, although nobody has written a start value.
2. A `static` variable in a function is at the same place in every call, also if the function calls itself.
3. If a function calls itself, the local variables of the two calls are at *different* places.

For the second and the third one, turn the addresses into numbers, `(uintptr_t)&variable`, so that you can hand them from one call to the next as parameters and compare them. At the end, print `All three are true.`

::: hint
For the first one: `static int numbers[1000];`, and a loop that looks at each element.
:::

::: hint
For the others: `void check(int depth, uintptr_t old_static, uintptr_t old_local)`. At depth 0, it calls itself and hands over its own two numbers. At depth 1, it makes the assertions.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

enum { COUNT = 1000 };

static int numbers[COUNT];

void check(int depth, uintptr_t old_static, uintptr_t old_local)
{
    static int fixed = 0;
    int local = 0;

    if (depth == 0) {
        check(1, (uintptr_t)&fixed, (uintptr_t)&local);
    } else {
        assert((uintptr_t)&fixed == old_static);
        assert((uintptr_t)&local != old_local);
    }
}

int main(void)
{
    for (int i = 0; i < COUNT; i++) {
        assert(numbers[i] == 0);
    }
    check(0, 0, 0);
    printf("All three are true.\n");
    return 0;
}
```

```output for=ex4.c
All three are true.
```

What you must *not* assert: that two calls one after the other get the same place. You saw it in the output further up, but it is not promised anywhere. With `-O2`, it can already be different.
:::
:::

::: challenge 5 How much stack does a call need?
Write a program that measures how many bytes of the stack one call of a recursive function takes. The function has a parameter `depth`, an array of 100 `char`, and calls itself. The first call has the depth 0, and the last one the depth 10. In each call, the array has another address. From its address in the first and in the last call, and the number of calls between them, you can calculate the size of one.

The exact number depends on the compiler, so do not print it. Print only whether it lies in a plausible range: at least 100 and at most 1000 bytes:

```
plausible
```

Then add a line that prints the exact number, only for yourself. Compile the program once with `-O0` (no optimising, as normal) and once with `-O2`, and compare. How deep could this function go with a stack of 8 MB?

::: hint
Hand the address of the first call as a `uintptr_t` through all calls. At depth 10, subtract the address of this call from the first one, which is higher, and divide by 10.
:::

::: hint
The array has to be really used, or the compiler removes it. Write something into it, and hand back a value from it.
:::

::: solution
```c file=ex5.c sanitize-off="the sanitizers use much more stack"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { LAST = 10 };

uintptr_t measure(int depth, uintptr_t first)
{
    char room[100];
    uintptr_t here = (uintptr_t)room;
    uintptr_t result = 0;

    memset(room, depth, sizeof room);
    if (depth == 0) {
        result = measure(1, here);
    } else if (depth < LAST) {
        result = measure(depth + 1, first);
    } else {
        result = (first - here) / LAST;    /* the stack grows downwards */
    }
    /* use the array after the call, so that it must exist until then */
    return room[depth] == depth ? result : 0;
}

int main(void)
{
    uintptr_t bytes = measure(0, 0);

    printf("%s\n", bytes >= 100 && bytes <= 1000 ? "plausible" : "strange");
    return 0;
}
```

```output for=ex5.c
plausible
```

With 150 bytes per call, it would be about 55,000 calls. For a function without a large array, it is more. This is the reason why [recursion](04-05-recursion.md) without an end always finishes with a crash.
:::
:::

## Quiz [Core]

```quiz
Q: `char *p = malloc(10);` stands in a function. Where does `p` live?
- [ ] On the heap :: The 10 *bytes* lie there, but not `p`.
- [ ] In the BSS :: This would be so for a static variable.
- [x] On the stack :: Yes. `p` is a normal local variable that contains an address.
why: Keep the pointer and its target apart.

Q: Why is a program with `static int t[1000000] = {0};` not 4 MB larger?
- [ ] Because the compiler removes the array :: It exists, if it is used.
- [ ] Because zeros take no room in memory :: In the memory, they take as much as other numbers.
- [x] Because the BSS stands in the file only as a size, and is filled with zeros at the start :: Yes.
why: Only start values other than 0 have to be in the file.

Q: What happens to the values of local variables when a function ends?
- [x] They stay in memory for the moment, but you must not use them any more :: Yes. The next call may overwrite them.
- [ ] They are set to 0 :: Nobody does this work.
- [ ] They move to the heap :: Nothing is moved.
why: Not cleaned up does not mean still valid.

Q: Which is a good reason for the heap?
- [ ] It is faster than the stack :: It is the other way round.
- [ ] Then one need not think about the lifetime :: On the contrary: you alone are responsible for it.
- [x] The size is known only while the program is running, and may be large :: Yes.
why: The heap is for things that are large, or that have to survive the function.
```

## Summary [Core]

::: summary
- A program has areas: code, read-only data, data, BSS, heap and stack.
- Variables outside of functions, and `static` ones, live in data or BSS, for the whole program. In the BSS, all begin with 0. (If they are `const`, they are in the read-only data.)
- Local variables live on the stack, until the function ends. The stack is fast and small.
- On the heap lies what you ask for. It is large, and it lives until you give it back.
- For each pointer: where does its target lie, who created it, and who ends it?

| This | Lives here |
|---|---|
| `int x = 5;` outside of functions | data |
| `static int x;` | BSS |
| `"text"` | read-only data |
| `int x;` in a function, parameters | stack |
| `malloc(100)` | heap |
| show the sizes | `size program` |
:::

You know the map. One area on it is still empty, because you have never used it: the store room at the back. In the next chapter, you get the key to it.
