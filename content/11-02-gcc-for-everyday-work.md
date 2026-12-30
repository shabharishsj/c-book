# GCC for everyday work

Ada and Ben have the same program on two equal computers. It adds up a list of 4096 numbers, and does this a hundred thousand times. Ada's program needs about a third of a second for it. Ben's needs less than a tenth of that. The source text is the same, letter by letter, and so is the version of GCC. What has Ben done?

He typed three more characters: `-O2`.

The options of GCC decide how fast your program is, whether a debugger understands it, where headers and libraries are found, and whether the program watches over its own mistakes. You have met many of these options one at a time, always just when you needed them. In this chapter, you see them side by side, and you get to know the traps between them.

::: goals
- Choose an `-O` level, and check whether it helps
- Say what `-g` adds, and what it does not change
- Help GCC find headers and libraries with `-I`, `-L` and `-l`
- Change settings of a program from the command line with `-D`
- Build a program that reports its own memory mistakes, and know which sanitizers go together
:::

## Four families [Core]

There are more than a thousand options, but the ones for daily work answer only four questions:

| Question | Options |
|---|---|
| How much should GCC improve the program? | `-O0`, `-Og`, `-O2`, `-O3`, `-Os` |
| What should be built in to help me with finding mistakes? | `-g`, `-fsanitize=...` |
| Where are the things that my program needs? | `-I`, `-L`, `-l` |
| Which settings should the source text see? | `-D`, `-U` |

::: mental-model Ordering a bicycle
You order a bicycle, and the drawing is always the same: this is your source text. On the order form, you can tick:

- the tuning: comfortable to repair, fast, or light (`-O`)
- built-in measuring instruments for the workshop (`-g`, `-fsanitize`)
- in which store rooms the parts are to be looked for (`-I`, `-L`)
- small choices that the drawing leaves open, such as the colour (`-D`)

You can build a slow bicycle with instruments today, and a fast one without them tomorrow, from the same drawing.

**Where this breaks down:** a badly drawn bicycle is bad with every tuning. A C program with undefined behaviour can seem to work with one tick, and fail with another. The tick did not cause the mistake. It only made it visible.
:::

## The -O levels [Core]

`-O` is a capital letter O, and stands for "optimise". You know from [What the optimiser may do](09-02-what-the-optimiser-may-do.md) *what* happens there. Now we measure. This is the program of Ada and Ben:

```c file=speed.c quiet args="10"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { SIZE = 4096 };

int main(int argc, char *argv[])
{
    static unsigned list[SIZE];
    long rounds = argc == 2 ? strtol(argv[1], NULL, 10) : 1000;
    unsigned long total = 0;

    for (unsigned i = 0; i < SIZE; i++) {
        list[i] = i % 100;
    }

    clock_t start = clock();

    for (long r = 0; r < rounds; r++) {
        for (int i = 0; i < SIZE; i++) {
            total += list[i];
        }
        list[r % SIZE]++;
    }

    double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;

    printf("total %lu, %.2f seconds\n", total, seconds);
    return 0;
}
```

Two details are only there for honest measuring. The total is printed, so that the compiler cannot leave out the work. And the list changes a little in each round. Otherwise, a clever compiler could add it up once, and multiply.

```console varying-output timeout=60
$ for level in -O0 -Og -O1 -O2 -O3 -Os; do gcc -std=c17 $level speed.c -o speed; echo "$level: $(./speed 100000)"; done
-O0: total 25255950000, 0.35 seconds
-Og: total 25255950000, 0.12 seconds
-O1: total 25255950000, 0.10 seconds
-O2: total 25255950000, 0.03 seconds
-O3: total 25255950000, 0.03 seconds
-Os: total 25255950000, 0.11 seconds
```

(This is a loop of the shell, as in [Ending a program](10-08-ending-a-program.md): it translates and starts the program once for each level. `$(./speed 100000)` puts the output of the program into the line. Your times will be different.)

The total is always the same. That is the promise of the optimiser: the result does not change. But look at the times:

- **From `-O0` to `-O1`**, the program becomes several times faster. With `-O0`, each variable is fetched from memory and stored back for each single step. With `-O1`, the variables stay in the processor.
- **`-Og`** is meant for debugging. It leaves out everything that would confuse the debugger, and is still much faster than `-O0`.
- **From `-O1` to `-O2`**, there is another jump. Here, GCC uses special instructions of the processor that add several numbers at once.
- **`-O3`** brings nothing here. It tries harder, and makes some programs faster, others only larger, and a few even slower.
- **`-Os`** gives up speed for size. ("s" stands for size.)

This is *one* program. In another one, the numbers can look quite different. A program that mostly waits for the disk or the user gets no faster at all. So the rule is: **take `-O2` for the finished program. If you think that another level is better, measure.**

One more thing, so that you do not look for it: there is no level above `-O3`. `-O9` is accepted, but means the same as `-O3`.

```quiz
Q: A program gives the right result with `-O0`, and a wrong one with `-O2`. What is most likely?
- [ ] `-O2` calculates less exactly :: No level from `-O0` to `-O3` may change the result of a correct program.
- [x] The program contains undefined behaviour :: Yes. For example an uninitialised variable, or a step beyond the end of an array. The sanitizers help you find it.
- [ ] The optimiser of GCC has a bug :: This exists, but it is very rare. Look in your own code first.
why: The optimiser keeps its promise only for programs that keep the rules of C.
```

## -g: a map for the debugger [Core]

Machine code knows neither lines nor names. `-g` puts a table into the file: this instruction comes from this line, and this variable is kept at that place. The debugger, Valgrind and the sanitizers read this table, and can then say `speed.c:21` in place of `0x11a7`.

People often believe that `-g` makes a program slower. Let us check:

```console
$ gcc -std=c17 -O2 speed.c -o plain
$ gcc -std=c17 -O2 -g speed.c -o mapped
$ size plain mapped
   text	   data	    bss	    dec	    hex	filename
   2061	    616	  16416	  19093	   4a95	plain
   2061	    616	  16416	  19093	   4a95	mapped
$ wc -c plain mapped
16080 plain
19392 mapped
35472 total
```

You know `size` from [How memory behaves](07-01-how-memory-behaves.md). It shows the parts that are loaded into memory: `text` is the machine code and the constants, `data` the variables with start values, and `bss` the variables that begin with 0. Both programs have exactly the same numbers. Only the *file* is larger, as `wc -c` shows, which counts the bytes. The table lies in the file, and the system does not even load it when the program starts. So **`-g` costs space on the disk, and no speed.** Many projects build their finished programs with `-g` as well, and keep the table for themselves, so that they can understand crash reports from their users.

`strip mapped` removes the table, and also the names of the functions, from a finished file.

### -g and -O together

You may combine the two. But an optimised program does not follow your lines any more, and the debugger can only show what is really there. Here is a small function:

```c file=area.c args="x" quiet
#include <stdio.h>

static int area(int width, int height)
{
    int result = width * height;

    return result;
}

int main(int argc, char *argv[])
{
    (void)argv;

    int size = area(argc + 2, 4);

    printf("%d\n", size);
    return 0;
}
```

We let GDB stop in `area`, and ask for `width`. First without optimising, then with `-O2`:

```console
$ gcc -std=c17 -g -O0 area.c -o area
$ gdb -q -batch -ex 'break area' -ex run -ex 'print width' ./area 2>&1 | tail -n 1
$1 = 3
$ gcc -std=c17 -g -O2 area.c -o area
$ gdb -q -batch -ex 'break area' -ex run -ex 'print width' ./area 2>&1 | tail -n 1
$1 = <optimized out>
```

(`-batch` and `-ex` give GDB its commands on the command line. Normally, you type them one after the other.)

`<optimized out>` means: this variable does not exist any more at this place. GCC has put `area` directly into `main`, and keeps only what is still needed. It is not a mistake of the debugger. So while you look for a mistake, use `-g -O0`. If the program is too slow for that, `-g -Og` is the compromise: "optimise, but do not disturb the debugger".

## Where things are: -I, -L, -l [Core]

As soon as a program has more than one folder, GCC needs directions. Here is a small project. The header lies in a folder `include`, and the finished library `libshapes.a` in a folder `lib`. (How a library is made, you know from [Making libraries](09-14-making-libraries.md).)


```c file=shapes.h
#ifndef SHAPES_H
#define SHAPES_H

int square_area(int side);

#endif
```

```c file=shapes.c part
#include "shapes.h"

int square_area(int side)
{
    return side * side;
}
```

```c file=garden.c with="shapes.c"
#include <stdio.h>

#include "shapes.h"

int main(void)
{
    printf("the garden has %d square metres\n", square_area(12));
    return 0;
}
```

```output for=garden.c
the garden has 144 square metres
```

This is what we want to see in the end. On the way there, GCC will complain three times, and each complaint is worth a look. To follow along, put `shapes.h`, `shapes.c` and `garden.c` into a new folder, and build the library with these commands:

```console
$ mkdir include lib
$ mv shapes.h include
$ gcc -std=c17 -I include -c shapes.c
$ ar rcs lib/libshapes.a shapes.o
$ ls include lib
include:
shapes.h

lib:
libshapes.a
```

Now to the program itself. If you try the plain command, the preprocessor gives up:

```console continue
$ gcc -std=c17 garden.c -o garden
garden.c:3:10: fatal error: shapes.h: No such file or directory
    3 | #include "shapes.h"
      |          ^~~~~~~~~~
compilation terminated.
```

The header is there, but nobody has told GCC where. `-I` (a capital i, for "include") adds a folder to the search:

```console continue
$ gcc -std=c17 -I include garden.c -o garden
/usr/bin/x86_64-linux-gnu-ld.bfd: /tmp/cc8YruwA.o: in function `main':
garden.c:(.text+0xe): undefined reference to `square_area'
collect2: error: ld returned 1 exit status
```

One step further. Now it is the *linker* that complains (`ld`, which GCC calls through a helper with the name `collect2`): there is a prototype, but not the machine code. The library `libshapes.a` is needed. Its name on the command line is `-lshapes`: `-l`, and then the name without `lib` and without the ending.

```console continue
$ gcc -std=c17 -I include garden.c -o garden -lshapes
/usr/bin/x86_64-linux-gnu-ld.bfd: cannot find -lshapes: No such file or directory
collect2: error: ld returned 1 exit status
```

A third message, and again a step further. The linker now knows *what* to look for, but not *where*. This is what `-L` is for:

```console continue
$ gcc -std=c17 -I include garden.c -o garden -L lib -lshapes
$ ./garden
the garden has 144 square metres
```

So there are three options for two different questions, at two different stages:

| Option | Read by | Meaning | Message if it is missing |
|---|---|---|---|
| `-I include` | preprocessor | look for **headers** in this folder, too | `shapes.h: No such file or directory` |
| `-lshapes` | linker | use **the library** `libshapes` | `undefined reference to` |
| `-L lib` | linker | look for **libraries** in this folder, too | `cannot find -lshapes` |

It does not matter whether there is a space after `-I` or `-L`. With `-l`, leave it out. And remember the order from [Making libraries](09-14-making-libraries.md): **`-l` comes after the files that need it.**

### In which order GCC looks

What if there are two headers with the same name? The first one that is found wins:

```flow alt="#include with quotes. Is the file in the folder of the including file? Yes: take it. No: is it in one of the -I folders, in their order? Yes: take it. No: is it in one of the system folders? Yes: take it. No: fatal error."
`#include "shapes.h"` -> In the folder of the file with this line? -no-> In one of the `-I` folders, from left to right? -no-> In one of the system folders? -no-> `No such file or directory` [bad]
In the folder of the file with this line? -yes-> Take this one [good]
In one of the `-I` folders, from left to right? -yes-> Take the first one found [good]
In one of the system folders? -yes-> Take the header of the system [good]
```

With `<shapes.h>`, the first question is left out. If you have a suspicion that GCC takes the wrong file, ask it. `-H` prints the path of each header that is read. (`-fsyntax-only` means: only check, and write no file. The dot at the beginning of the line says that `garden.c` includes this header directly. Two dots would mean: a header that was included by a header.)

```console continue
$ gcc -std=c17 -I include -H -fsyntax-only garden.c 2>&1 | grep shapes
. include/shapes.h
```

```quiz
Q: You get `cannot find -lpng`. What does it tell you?
- [ ] `png.h` is missing :: Then the preprocessor would speak, with `No such file or directory` and the name of the header.
- [ ] A function in the library is misspelt :: Then you would read `undefined reference`.
- [x] The linker finds no file `libpng.a` or `libpng.so` in its folders :: Yes. The library is not installed, or `-L` is missing.
why: Each of the three options has its own message.
```

## Settings from outside: -D [Core]

A thermostat program should be built in several versions: for a living room with a limit of 20 degrees, and for a greenhouse with 28. You do not want to change the source text each time. With `-D`, you set a macro on the command line:

```c file=limit.c
#include <stdio.h>

#ifndef LIMIT
#define LIMIT 20
#endif

#ifndef PLACE
#define PLACE "living room"
#endif

int main(void)
{
    printf("%s: at most %d degrees\n", PLACE, LIMIT);
    return 0;
}
```

```output for=limit.c
living room: at most 20 degrees
```

```console
$ gcc -std=c17 -DLIMIT=28 '-DPLACE="greenhouse"' limit.c -o limit && ./limit
greenhouse: at most 28 degrees
```

`-DLIMIT=28` works like a line `#define LIMIT 28` at the very top of the file. The `#ifndef` around the definitions means "only if nobody has chosen a value yet". So the file has sensible values of its own, and the command can replace them. So `-D` and `#ifndef` belong together. Without `#ifndef`, GCC would warn that `LIMIT` is redefined, and the value of the file would win.

Texts need two kinds of quotes. The inner `"` belong to C: `PLACE` must be replaced by `"greenhouse"`, *with* the quotes. The outer `'` are for the shell, which would otherwise remove the inner ones. If you forget them, `greenhouse` arrives in your C code as a bare name:

```console
$ gcc -std=c17 -DPLACE="greenhouse" limit.c 2>&1 | head -n 2
limit.c: In function ‘main’:
<command-line>: error: ‘greenhouse’ undeclared (first use in this function)
```

The message speaks of `<command-line>` in place of a file. This is how you recognise a mistake in a `-D`.

- `-DDEBUG` without a value means `#define DEBUG 1`.
- `-UDEBUG` ("undefine") makes a name unknown again.
- `-DNDEBUG` is the best-known one: it switches off all `assert` lines.

::: tip Show how a program was built
Many programs print a line about themselves if they are called with `--version`. Let yours print its settings there as well, with a `printf` such as the one above. If somebody reports a mistake, you know at once with which limit their program was built. That saves many questions.
:::

## The program watches itself: sanitizers [Core]

You have used the sanitizers since Part 2, and all programs of this book are tested with them. Now you learn their rules. The three most important ones are:

| Option | Finds | Costs about |
|---|---|---|
| `-fsanitize=address` | reading and writing outside of arrays and heap blocks, use after `free`, double `free`, leaks | twice the time, much memory |
| `-fsanitize=undefined` | integer overflow, division by zero, shifts that are too long, using a `NULL` pointer, addresses with a wrong [alignment](07-07-alignment.md) | a little time |
| `-fsanitize=thread` | mistakes in programs that do several things at the same time, with *threads* ([13-11](13-11-threads.md)) | 5 to 15 times the time |

The compiler adds a small check before each dangerous operation. Here is a program with two mistakes:

```c file=steps.c part
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *steps = malloc(4 * sizeof *steps);
    int walked = 2147483000;

    if (steps == NULL) {
        return EXIT_FAILURE;
    }
    for (int i = 0; i < 4; i++) {
        steps[i] = 300 * (i + 1);
        walked += steps[i];
    }
    printf("today: %d\n", walked);
    printf("tomorrow: %d\n", steps[4]);
    free(steps);
    return EXIT_SUCCESS;
}
```

GCC gives no warning. Now with both sanitizers. (The report is long, so only its first lines are shown.)

```console match="runtime error: signed integer overflow[\s\S]*heap-buffer-overflow[\s\S]*steps\.c:17"
$ gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined steps.c -o steps
$ ./steps 2>&1 | grep -E 'runtime error|ERROR|#0.*main'
steps.c:14:16: runtime error: signed integer overflow: 2147483300 + 600 cannot be represented in type 'int'
==1186==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x74292f9e0020 at pc 0x637091c6259b bp 0x7ffddf7a5810 sp 0x7ffddf7a5800
    #0 0x637091c6259a in main ~/11-02-gcc-for-everyday-work/steps.c:17
```

Look at the difference between the two. After the overflow in line 14, the program *went on*. UBSan only reports, and lets the program continue. At the wrong access in line 17, AddressSanitizer stopped the program.

If a program goes on after an overflow, its exit status can still be 0. A script that only looks at the exit status then believes that everything is fine. For tests, you therefore want every report to stop the program:

```console match="runtime error: signed integer overflow[\s\S]*exit status 1"
$ gcc -std=c17 -g -fsanitize=address,undefined -fno-sanitize-recover=all steps.c -o steps
$ ./steps; echo "exit status $?"
steps.c:14:16: runtime error: signed integer overflow: 2147483300 + 600 cannot be represented in type 'int'
exit status 1
```

`-fno-sanitize-recover=all` means: do not carry on after any report.

### Rules for combining them

- **`address` and `undefined` go together.** This is the normal pair.
- **`address` and `thread` do not.** Both want to organise the memory in their own way. GCC refuses. So build two programs, one with each option, and run your tests with both.
- **Sanitizers and Valgrind do not go together either.** Use the one or the other.
- **The option is needed twice: when translating *and* when linking.** If you build in several steps, write it into each `gcc` command. The linker needs it in order to add the library with the checks.
- **Always add `-g`.** Otherwise, the report shows addresses in place of lines.
- **Not for finished programs.** They become slow and large. And the library with the checks is a tool for testing. Nobody has made sure that it does not give attackers new ways in.

What the sanitizers do *not* find: uninitialised variables. For that, use Valgrind, or the warnings with `-O2`. And above all, they see only what really happens. A mistake in a function that your test never calls stays undiscovered.

::: bug-story The library that changed everybody's arithmetic
In September 2022, the programmer Brendan Dolan-Gavitt worked with a Python program, and saw a strange warning. A library for calculations complained that the smallest numbers near zero did not exist any more. On this computer, `1e-310` was simply 0. The library had not been changed. So who had done this?

A Python program loads many shared libraries, written in C or C++. In this case, there were 158 of them. Dolan-Gavitt loaded one after the other, and checked the arithmetic each time. Then the culprit was found: a library called `gevent`. It has nothing to do with calculations. It helps programs to talk to many network partners at once.

This is what had happened:

1. The authors of `gevent` translated it with the option `-Ofast`. It sounds like a better `-O3`.
2. But `-Ofast` also switches on `-ffast-math`. This means: "calculate fast, even if it is not quite right".
3. With this option, GCC added a small piece of start code to the library. It sets a switch in the processor: treat extremely small numbers as 0.
4. This start code runs when the library is loaded. And the switch does not belong to the library. It holds for the whole program.
5. So all other libraries, too, suddenly calculated with a different arithmetic, without knowing it.

How common was this? He then examined the public collection from which Python programmers download ready-made libraries. 49 of the projects there had such a file in at least one version. Together, these projects were downloaded more than nine million times a month.

Two lessons: an option can do more than its name says. And "faster" options that change the *results* are something different from `-O2`. The makers of GCC have learned from it, too. Since GCC 13, a shared library no longer gets this start code from `-Ofast`. A *program* that you translate with `-Ofast` still gets it.
:::

::: in-firmware Two builds, from the first day
In firmware, one usually has two sets of options: a debug build with `-Og -g`, and a release build with `-Os -g`. The `-g` stays in both. It costs nothing on the chip, because only the machine code and the data are copied into it. The table stays in the file on your computer, where the debugger reads it.

Sanitizers need a lot of memory, more than most chips have. So firmware teams build the parts of the program that do not touch any hardware for the PC as well, and test them there with sanitizers. That is another reason for separating calculation from hardware, as in your thermostat.
:::

## Mistakes everyone makes [Core]

::: mistake Mixing sanitized and normal steps
```console
$ gcc -std=c17 -g -fsanitize=address -c steps.c
$ gcc steps.o -o steps 2>&1 | grep -m 2 'undefined reference'
~/11-02-gcc-for-everyday-work/steps.c:13:(.text+0x92): undefined reference to `__asan_report_store4'
/usr/bin/x86_64-linux-gnu-ld.bfd: ~/11-02-gcc-for-everyday-work/steps.c:14:(.text+0xe0): undefined reference to `__asan_report_load4'
```

**What you see:** a whole list of `undefined reference` messages with names that you have never written: `__asan_...`. (Here, `grep -m 2` shows only the first two.)

**Why:** in the first step, the compiler has built in calls to the checking library. In the second step, the linker does not know that it should add this library.

**Fixed:** `gcc -fsanitize=address steps.o -o steps`

**How to avoid it:** collect the options in one place, and use them for every step. From [11-05](11-05-make-basics.md) on, `make` does this for you.
:::

::: mistake A setting that never arrives
Somebody wants to try the program with a limit of 25, and mistypes the name:

```console
$ gcc -std=c17 -Wall -Wextra -DLIMTI=25 limit.c -o limit && ./limit
living room: at most 20 degrees
```

**What you see:** no error, no warning, and the old limit.

**Why:** for GCC, `LIMTI` is a new macro that nobody uses. This is allowed. And `LIMIT` was not set, so the file takes its own value.

**Fixed:** `-DLIMIT=25`

**How to avoid it:** let the program print its settings, as in the tip above. If a setting *must* come from outside, do not write a default value between `#ifndef LIMIT` and `#endif`, but `#error "please set LIMIT"`.
:::

Some shorter ones:

- **`-o` and `-O`.** The small one names the result, the capital one optimises. `-O` alone is allowed, and means `-O1`. So `gcc -O speed speed.c` takes `speed` for a second input file, not for the name of the result.
- **Mixing up `-l` and `-I`.** In many fonts, the small L (library) and the capital i (include) look alike.
- **Writing `-L lib/libshapes.a`.** `-L` wants a *folder*, not a file. For one certain library file, you can write its path without any option: `gcc garden.c lib/libshapes.a`.
- **Testing only the debug build.** What you deliver should also be what you have tested.
- **`-Ofast` as "even better than `-O3`".** It gives up the exact rules for floating-point numbers.

::: wondering
**Can I use `-O2` all the time, also while I am learning?** You can. But when you look for a mistake with GDB, change to `-O0`. The change costs you only one more call of GCC.

**If I give both `-O0` and `-O2`, what holds?** The last one. This is practical if a script already contains an `-O`: you add your own at the end.

**Why does `#include <stdio.h>` work without any `-I`?** GCC has a built-in list of system folders. On Ubuntu, `/usr/include` is the most important one. Libraries that you install with `apt` put their headers there. That is why they mostly work without `-I`.
:::

## For this processor only, and other extras [Deeper]

**`-march=native`** means: "use everything that the processor of *this* computer can do". By default, GCC only uses instructions that every processor of the same family has, even one that is twenty years old. With this option, a program that calculates a lot can become faster, or not. For our little program, measure it yourself. The price: on another computer, the program may stop with `Illegal instruction`. So it is only for programs that stay on your own computer.

**`-g3`** also stores the macros. Then you can type `print LIMIT` in GDB. With the normal `-g`, GDB does not know this name, because the preprocessor has removed it.

**`-fno-omit-frame-pointer`** lets every function keep a register that points to its stack frame. It costs very little, and the lists of calls in reports become more reliable. People who search for mistakes in optimised programs often write `-O1 -g -fsanitize=address -fno-omit-frame-pointer`.

**Settings for the sanitizers** can be given at the start, in environment variables. This program asks for much more memory than any computer has. (`PTRDIFF_MAX` is the largest value of the type `ptrdiff_t`, more than nine million million million here.) A correct program can handle this, because `malloc` then hands back `NULL`:

```c file=huge.c quiet sanitize-off="asks for too much memory on purpose; the console shows it with the sanitizer"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    volatile size_t wanted = PTRDIFF_MAX / 2;
    char *volatile all = malloc(wanted);

    printf("%s\n", all == NULL ? "no memory, going on" : "got it");
    free(all);
    return 0;
}
```

```console setup="unset ASAN_OPTIONS" match="exceeds maximum[\s\S]*no memory, going on"
$ gcc -std=c17 -g -fsanitize=address huge.c -o huge
$ ./huge 2>&1 | grep -o 'exceeds maximum supported size'
exceeds maximum supported size
$ ASAN_OPTIONS=allocator_may_return_null=1 ./huge 2> /dev/null
no memory, going on
```

AddressSanitizer treats such a request as a mistake, and stops. (The two `volatile` in the program are needed because the optimiser is allowed to leave out a `malloc` whose memory nobody uses, and then this test would test nothing.) With `allocator_may_return_null=1`, `malloc` hands back `NULL`, as it does without the sanitizer. A variable in front of a command holds only for this one start, and `2> /dev/null` throws the messages away. Use this setting for tests of the case "no memory left".

## The exact rules [Expert]

- The C standard knows no optimisation levels. It only describes which behaviour must stay the same. (See "as if" in [09-02](09-02-what-the-optimiser-may-do.md).)
- `-O2` is not only the sum of its single options. Some decisions depend on the level itself. So you cannot build `-O2` yourself by listing options after `-O0`: with `-O0`, most steps of the optimiser are not run at all, whatever else you name.
- Even with `-Og`, a variable can now and then be `<optimized out>`.
- `-g` stores the table in a format called DWARF. `-g` never changes the machine code. GCC treats a difference as a bug.
- `-D` and `-U` are carried out in the order of the command line, before the first line of the file.
- `-I` folders are searched before the system folders. If you name a header of your own `string.h`, you may replace the header of the system without wanting to. Choose other names.
- `-l` accepts a complete file name with a colon: `-l:libshapes.a` takes exactly this file.

## Exercises [Core]

Save your answers in `my-work/11-02/`, and check them from there with
`python3 ../../tools/try.py 11-02 1`.

::: exercise 1 Predict, then change
What does this program print if it is translated without any `-D`? And what with `-DSPEED=5`? Write down both answers.

```c file=ex1-start.c
#include <stdio.h>

#ifndef SPEED
#define SPEED 3
#endif

#define DISTANCE (SPEED * 4)

int main(void)
{
    printf("%d metres\n", DISTANCE);
    return 0;
}
```

```output for=ex1-start.c predict
12 metres
```

Save it as `ex1.c`. Change it so that the time, now 4, can be set from outside as well. Its name is `SECONDS`, and without `-D`, it is 10. If `SPEED` is smaller than 1, the translation should stop with a message. The program should then print:

```
3 metres per second for 10 seconds: 30 metres
```

Try it with `-DSPEED=5 -DSECONDS=2`, and with `-DSPEED=0`.

::: hint
For the second setting, copy the pattern with `#ifndef`.
:::

::: hint
`#if SPEED < 1`, then a line with `#error "..."`, then `#endif`.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

#ifndef SPEED
#define SPEED 3
#endif

#ifndef SECONDS
#define SECONDS 10
#endif

#if SPEED < 1
#error "SPEED must be at least 1"
#endif

#define DISTANCE (SPEED * SECONDS)

int main(void)
{
    printf("%d metres per second for %d seconds: %d metres\n",
           SPEED, SECONDS, DISTANCE);
    return 0;
}
```

```output for=ex1.c
3 metres per second for 10 seconds: 30 metres
```

```console
$ gcc -std=c17 -DSPEED=5 -DSECONDS=2 ex1.c -o ex1 && ./ex1
5 metres per second for 2 seconds: 10 metres
$ gcc -std=c17 -DSPEED=0 ex1.c 2>&1 | grep error
ex1.c:12:2: error: #error "SPEED must be at least 1"
   12 | #error "SPEED must be at least 1"
```

The first program prints 12 metres without `-D`, and 20 metres with `-DSPEED=5`. `DISTANCE` is only replaced where it is used, and at that time `SPEED` already has its value from outside.
:::
:::

::: exercise 2 Complete the search
This program shows where the linker would look for a library. For each folder, it tries two file names: first the shared library, `FOLDER/libNAME.so`, then the static one, `FOLDER/libNAME.a`. Complete the function `make_path`. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>

/* Writes FOLDER/libNAME.ENDING into out. false if there is no room. */
static bool make_path(char *out, size_t size, const char *folder,
                      const char *name, const char *ending)
{
    /* your code here */
    return false;
}

int main(void)
{
    const char *folders[] = {"lib", "/usr/lib", "/home/ada/projects/garden/lib"};
    const char *endings[] = {"so", "a"};
    char path[32] = "";

    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 2; k++) {
            if (make_path(path, sizeof path, folders[i], "shapes", endings[k])) {
                printf("%s\n", path);
            } else {
                printf("too long\n");
            }
        }
    }
    return 0;
}
```

It should print:

```
lib/libshapes.so
lib/libshapes.a
/usr/lib/libshapes.so
/usr/lib/libshapes.a
too long
too long
```

::: hint
`snprintf` hands back how long the *complete* text would be, without the end mark, even if it did not fit.
:::

::: hint
The text fits if the result is not negative, and smaller than `size`.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

/* Writes FOLDER/libNAME.ENDING into out. false if there is no room. */
static bool make_path(char *out, size_t size, const char *folder,
                      const char *name, const char *ending)
{
    int length = snprintf(out, size, "%s/lib%s.%s", folder, name, ending);

    return length >= 0 && (size_t)length < size;
}

int main(void)
{
    const char *folders[] = {"lib", "/usr/lib", "/home/ada/projects/garden/lib"};
    const char *endings[] = {"so", "a"};
    char path[32] = "";

    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 2; k++) {
            if (make_path(path, sizeof path, folders[i], "shapes", endings[k])) {
                printf("%s\n", path);
            } else {
                printf("too long\n");
            }
        }
    }
    return 0;
}
```

```output for=ex2.c
lib/libshapes.so
lib/libshapes.a
/usr/lib/libshapes.so
/usr/lib/libshapes.a
too long
too long
```

The cast to `size_t` is allowed here: the first half of the condition has already made sure that `length` is not negative. The real linker has a longer list of folders, but it works like this.
:::
:::

::: exercise 3 Let the program find its mistakes
A web server notes for each day how many bytes it has sent. (Here, the function `load` invents five values.) The program should add them up, and find the busiest day:

```
total 4500000000 bytes
busiest day: 5
```

It prints something else. Translate it with `-g -fsanitize=address,undefined`, repair what the first report names, and repeat this until there is no report. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <stdlib.h>

static int *load(int count)
{
    int *bytes = malloc(count);

    if (bytes == NULL) {
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < count; i++) {
        bytes[i] = 800000000 + i * 50000000;
    }
    return bytes;
}

int main(void)
{
    const int days = 5;
    int *bytes = load(days);
    int total = 0;
    int busiest = 0;

    for (int i = 0; i < days; i++) {
        total += bytes[i];
    }
    for (int i = 1; i <= days; i++) {
        if (bytes[i] > bytes[busiest]) {
            busiest = i;
        }
    }
    free(bytes);
    printf("total %d bytes\n", total);
    printf("busiest day: %d\n", busiest + 1);
    return 0;
}
```

::: hint
The first report is about writing behind a block "of size 5". How many bytes do five values of type `int` need?
:::

::: hint
For the overflow, you need a larger type for the total, and the right letters in `printf`.
:::

::: hint
The last one is in the head of the second loop.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <stdlib.h>

static int *load(int count)
{
    int *bytes = malloc((size_t)count * sizeof *bytes);

    if (bytes == NULL) {
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < count; i++) {
        bytes[i] = 800000000 + i * 50000000;
    }
    return bytes;
}

int main(void)
{
    const int days = 5;
    int *bytes = load(days);
    long long total = 0;
    int busiest = 0;

    for (int i = 0; i < days; i++) {
        total += bytes[i];
    }
    for (int i = 1; i < days; i++) {
        if (bytes[i] > bytes[busiest]) {
            busiest = i;
        }
    }
    free(bytes);
    printf("total %lld bytes\n", total);
    printf("busiest day: %d\n", busiest + 1);
    return 0;
}
```

```output for=ex3.c
total 4500000000 bytes
busiest day: 5
```

Three mistakes: room for 5 *bytes* in place of 5 numbers, an overflow in the total, and `<=` in the second loop. The day would even have been right most of the time, by chance. Only the sanitizer shows that the program reads a value that does not belong to it.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, a program that explains options. It gets them as arguments, and prints one line for each:

```
./ex4 -Iinclude -DLIMIT=28 -DNDEBUG -O2 -Llib -lm garden.c
-Iinclude: look for headers in include
-DLIMIT=28: set LIMIT to 28
-DNDEBUG: set NDEBUG to 1
-O2: optimise, level 2
-Llib: look for libraries in lib
-lm: link with libm
garden.c: a file
```

- An argument that does not begin with `-` is a file. An option that is not in this list gives `-x: unknown`, with the option itself in place of `-x`.
- `-O2: optimise, level 2` works in the same way for every text behind `-O`, so `-Os` gives `level s`.
- `-I`, `-D`, `-O`, `-L` and `-l` always have their text directly behind them, without a space. If the text is missing, the option also counts as unknown.
- Without any arguments, print `Usage: ex4 OPTION...` on `stderr`, and hand back 2.

::: hint
`argument[1]` is the letter, and `argument + 2` is the text behind it. A `switch` fits well.
:::

::: hint
For `-D`, look for the `=` with `strchr`. `%.*s` prints only the first characters of a text.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" args="-Iinclude -DLIMIT=28 -DNDEBUG -O2 -Llib -lm garden.c"
#include <stdio.h>
#include <string.h>

static void explain_define(const char *text)
{
    const char *equals = strchr(text, '=');

    if (equals == NULL) {
        printf("set %s to 1\n", text);
    } else {
        printf("set %.*s to %s\n", (int)(equals - text), text, equals + 1);
    }
}

static void explain(const char *argument)
{
    printf("%s: ", argument);
    if (argument[0] != '-') {
        printf("a file\n");
        return;
    }
    if (argument[1] == '\0' || argument[2] == '\0') {
        printf("unknown\n");
        return;
    }

    const char *text = argument + 2;

    switch (argument[1]) {
    case 'I':
        printf("look for headers in %s\n", text);
        break;
    case 'L':
        printf("look for libraries in %s\n", text);
        break;
    case 'l':
        printf("link with lib%s\n", text);
        break;
    case 'O':
        printf("optimise, level %s\n", text);
        break;
    case 'D':
        explain_define(text);
        break;
    default:
        printf("unknown\n");
        break;
    }
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: ex4 OPTION...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        explain(argv[i]);
    }
    return 0;
}
```

```output for=ex4.c
-Iinclude: look for headers in include
-DLIMIT=28: set LIMIT to 28
-DNDEBUG: set NDEBUG to 1
-O2: optimise, level 2
-Llib: look for libraries in lib
-lm: link with libm
garden.c: a file
```

```output for=ex4.c args="-g -I - -DA= -xyz"
-g: unknown
-I: unknown
-: unknown
-DA=: set A to
-xyz: unknown
```

```output for=ex4.c args="" exit=2
Usage: ex4 OPTION...
```

`argument[2]` is only looked at if `argument[1]` is not the end mark, because `||` stops at the first true condition. `-DA=` sets `A` to an empty text, and so nothing stands after `to`.
:::
:::

::: challenge 5 A checker for commands
Write `ex5.c`. It gets a complete command for GCC as its arguments, and looks for four typical mistakes. It prints them in this order:

1. `no -std`: no argument begins with `-std=`.
2. `LIB stands before FILE`: a library (`-l...`) comes before a file that ends in `.c` or `.o`. Report each such library in a line of its own, in the order of the command. `FILE` is always the *last* such file of the command.
3. `the result would overwrite FILE`: the argument after `-o` ends in `.c` or `.h`.
4. `address and thread do not go together`: some `-fsanitize=` option contains `address`, and some `-fsanitize=` option contains `thread`. It can also be the same one.

If there is nothing to complain about, print `fine`. Hand back 0 for `fine`, and otherwise 1.

```
./ex5 gcc -lm -g main.c -o main.c
no -std
-lm stands before main.c
the result would overwrite main.c
```

The file after `-o` is the result. For the second rule, it does not count as a file of the command.

::: hint
Write small functions: `starts_with`, `ends_with`, and `is_source(argc, argv, i)`, which is false if `argv[i - 1]` is `-o`.
:::

::: hint
For the second rule, first find the index of the last source file. Then every `-l` in front of it is a mistake.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" args="gcc -lm -g main.c -o main.c" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool starts_with(const char *text, const char *start)
{
    return strncmp(text, start, strlen(start)) == 0;
}

static bool ends_with(const char *text, const char *end)
{
    size_t length = strlen(text);
    size_t end_length = strlen(end);

    return length >= end_length
        && strcmp(text + length - end_length, end) == 0;
}

static bool is_result(char *argv[], int i)
{
    return strcmp(argv[i - 1], "-o") == 0;
}

static int check_std(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        if (starts_with(argv[i], "-std=")) {
            return 0;
        }
    }
    printf("no -std\n");
    return 1;
}

static int check_order(int argc, char *argv[])
{
    int last = 0;
    int problems = 0;

    for (int i = 1; i < argc; i++) {
        if (!is_result(argv, i)
            && (ends_with(argv[i], ".c") || ends_with(argv[i], ".o"))) {
            last = i;
        }
    }
    for (int i = 1; i < last; i++) {
        if (starts_with(argv[i], "-l")) {
            printf("%s stands before %s\n", argv[i], argv[last]);
            problems++;
        }
    }
    return problems;
}

static int check_result(int argc, char *argv[])
{
    int problems = 0;

    for (int i = 1; i < argc; i++) {
        if (is_result(argv, i)
            && (ends_with(argv[i], ".c") || ends_with(argv[i], ".h"))) {
            printf("the result would overwrite %s\n", argv[i]);
            problems++;
        }
    }
    return problems;
}

static int check_sanitizers(int argc, char *argv[])
{
    bool address = false;
    bool thread = false;

    for (int i = 1; i < argc; i++) {
        if (starts_with(argv[i], "-fsanitize=")) {
            address = address || strstr(argv[i], "address") != NULL;
            thread = thread || strstr(argv[i], "thread") != NULL;
        }
    }
    if (address && thread) {
        printf("address and thread do not go together\n");
        return 1;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    int problems = check_std(argc, argv);

    problems += check_order(argc, argv);
    problems += check_result(argc, argv);
    problems += check_sanitizers(argc, argv);
    if (problems == 0) {
        printf("fine\n");
        return 0;
    }
    return 1;
}
```

```output for=ex5.c
no -std
-lm stands before main.c
the result would overwrite main.c
```

```output for=ex5.c args="gcc -std=c17 main.c -o main -lm" exit=0
fine
```

```output for=ex5.c args="gcc -std=c17 -lm -lpng a.c b.o -fsanitize=address -fsanitize=undefined,thread -o x" exit=1
-lm stands before b.o
-lpng stands before b.o
address and thread do not go together
```

`is_result` looks at `argv[i - 1]`. That is always allowed, because all loops begin with 1, and `argv[0]` is the name of the program.
:::
:::

## Quiz [Core]

```quiz
Q: What does `-g` change?
- [ ] The program becomes slower, because it is being watched :: The sanitizers watch. `-g` only adds a table to the file.
- [x] The file becomes larger, and tools can name lines and variables :: Yes. The machine code stays the same.
- [ ] The optimiser is switched off :: This is what `-O0` does. The two options are independent of each other.
why: `size` shows the same numbers with and without `-g`.

Q: The message is `fatal error: motor.h: No such file or directory`. The file lies in the folder `drivers`. What helps?
- [ ] `-L drivers` :: The linker uses this one, for libraries.
- [ ] `-lmotor` :: This names a library.
- [x] `-I drivers` :: Yes. It adds a folder to the search for headers.
why: Headers are read by the preprocessor, and `-I` speaks to it.

Q: `limit.c` contains `#define LIMIT 20` without `#ifndef`. You translate with `-DLIMIT=28`. Which value holds?
- [x] 20, and GCC warns about a redefinition :: Yes. The `-D` counts as the very first line, and the later line in the file wins.
- [ ] 28, because the command line is more important :: Only if the file asks first, with `#ifndef`.
- [ ] Neither, it is an error that stops the build :: It is only a warning.
why: Default values in a file need the pattern `#ifndef`, `#define`, `#endif`.

Q: Your test script builds with `-fsanitize=undefined`, runs the program, and checks the exit status. A report about an overflow appears, and the script still says "passed". What is missing?
- [ ] `-O2` :: The overflow was found. The problem is what happens afterwards.
- [ ] `-g` :: This would add the line number, but not change the exit status.
- [x] `-fno-sanitize-recover=all` :: Yes. Then the program stops at the first report, with an exit status other than 0.
why: Without it, UBSan reports, and lets the program continue.

Q: Which level is right for a program that you give to its users?
- [ ] `-O0`, because it is the safest :: It is the slowest one, and it does not protect against mistakes either.
- [x] `-O2`, tested in just this form :: Yes. Another level is worth it only if you have measured it.
- [ ] `-Ofast`, because it is the fastest :: It allows wrong results for floating-point numbers.
why: `-O2` is the usual choice. For very small devices, it is `-Os`.
```

## Summary [Core]

::: summary
- `-O0` for searching, `-Og` as a compromise, `-O2` for users, `-Os` for small devices. Measure before you choose anything else.
- `-g` costs disk space, and no speed.
- `-I`: folders for headers. `-L`: folders for libraries. `-l`: a library, after the files that need it.
- `-DNAME=value` sets a macro from outside. The file offers a default with `#ifndef`.
- `-fsanitize=address,undefined` for tests, in *every* step of the build, and with `-g`.
- `address` and `thread` do not go together, and none of them goes with Valgrind.

| To do this | Write this |
|---|---|
| look for a mistake | `-g -O0 -fsanitize=address,undefined` |
| let tests stop at the first report | `-fno-sanitize-recover=all` |
| finished program | `-O2 -g`. Keep this file for yourself, and give away a copy after `strip`. |
| headers in `include` | `-I include` |
| library `lib/libshapes.a` | `-L lib -lshapes` |
| set a text | `'-DPLACE="greenhouse"'` |
| which header is taken? | `-H` |
:::

The `main` of `speed.c` becomes a few hundred bytes of machine code. But the file of the program has 16,000 bytes. What is in the rest? Who decides what the linker keeps, and what it throws away? On a chip with 32 kilobytes, this is not a question for curious people any more. It decides whether the program fits.
