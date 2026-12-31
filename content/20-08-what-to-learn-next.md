# What to learn next

Do you remember this program? It was your first one:

```c file=first.c
#include <stdio.h>

int main(void)
{
    printf("Hello, world!\n");
    return 0;
}
```

```output for=first.c
Hello, world!
```

At that time, each line of it was a riddle. Now ask yourself what you could say about it today. What does the preprocessor do with the first line? Where is `printf`, and how does the linker find it? Why does the text not appear at once if the output goes into a file? What happens *before* `main`, and who receives the 0? What would have to change so that it runs on a chip without an operating system?

You have met the answers to all of these questions in this book: in [How a compiler works](09-01-how-a-compiler-works.md), [Symbols and linking](09-04-symbols-and-linking.md), [Buffering](09-17-buffering.md), [Loading a program](09-05-loading-a-program.md) and [Startup code](16-08-startup-code.md). Many people who write programs every day cannot answer them.

So this chapter does not end with "now you know C". It asks: what do you want to do with it?

::: goals
- See honestly what you can do already, and what is still missing
- Choose one of four directions, and know its first steps
- Practise in such a way that you get better, and do not only get older
- Know where to look things up, and which books are worth it
- Finish a project that you can show to others
:::

## Where you stand [Core]

A book can give you three things: words, pictures in your head, and a first success with each topic. It cannot give you *experience*. This is the feeling that something is wrong before you know what. It comes from many hours, and from mistakes of your own.

So test yourself. Not with "have I read this?", but with "can I do this, from an empty file, without looking?" Here are ten small tasks. Try each one with a clock. 30 minutes are allowed for each. (7 and 8 work in the emulator, or on the PC with a variable that plays the register.)

| | Task | If it does not work, go back to |
|---|---|---|
| 1 | read numbers until the end, and print the average and the largest | [Safe input](06-13-safe-input.md) |
| 2 | turn a text round, without the library | [Strings by hand](05-06-strings-by-hand.md) |
| 3 | an array that grows, with `realloc`, without a leak | [Growing memory safely](07-03-growing-memory-safely.md) |
| 4 | a linked list: insert, delete, free everything | [Linked list](14-03-linked-list.md) |
| 5 | sort an array of structures by two members, with `qsort` | [Sorting with the library](10-06-sorting-and-searching-with-the-library.md) |
| 6 | a module with a header, tests and a `CMakeLists.txt` | [Designing modules](09-13-designing-modules.md) |
| 7 | set, clear and read bits 4 to 6 of a register | [Registers and bit masks](16-03-registers-and-bit-masks.md) |
| 8 | a ring buffer between an interrupt and `main` | [Sharing data with interrupts](18-03-sharing-data-with-interrupts.md) |
| 9 | a state machine for a traffic light with a button | [State machines](18-06-state-machines.md) |
| 10 | take the broken programs of the chapter on the right, and find the crash with GDB, without reading the text | [GDB in depth](12-02-gdb-in-depth.md) |

If about seven of them work, you are ready for a real project. The others are your plan for the next weeks. If it is only three or four, this is no reason to be sad: now you know exactly which chapters to repeat, with the exercises. This is worth much more than reading the whole book a second time.

::: mental-model The driving licence
After the test, you may drive. You know the signs, you can park, and you have driven on the motorway once. But nobody would call you an experienced driver. That comes with rain, with ice, with the first wrong turning in a strange city, and with ten thousand kilometres.

This book was the driving school. It has shown you the dangerous places with somebody beside you.

**Where this breaks down:** a driver practises automatically, just by driving to work. A programmer who writes the same kind of program for ten years does *not* get better automatically. You have to look for new roads on purpose.
:::

## Four directions [Core]

C is not a goal. It is a tool that opens several doors. You do not have to go through all of them.

```flow tree alt="After C, four directions: real boards and firmware; operating systems and networks; other languages; and theory, how computers and algorithms work."
You know C -> Firmware: a real board, sensors, an RTOS
You know C -> Systems: Linux, networks, drivers, databases
You know C -> Languages: C++, Rust, Python
You know C -> Theory: algorithms, computer architecture, compilers
```

### 1. Firmware: buy a board

Everything in Parts 16 to 19 ran in an emulator. It is time for real wires. A board with a chip does not cost much, often less than a book. Three families that are good for beginners, because there are many of them and much is written about them:

- **STM32 Nucleo** (Arm Cortex-M). It is closest to this book, and the debug probe is already on the board. Take a type with a Cortex-M3 or M4, for example the NUCLEO-F103RB or the NUCLEO-F446RE.
- **Raspberry Pi Pico** (Arm Cortex-M0+, in the second version Cortex-M33). Cheap, with an excellent manual for its chip.
- **ESP32** (its own processors, or RISC-V). With Wi-Fi and Bluetooth, and FreeRTOS is already inside.

And to go with it: a breadboard (a board with holes, in which one puts parts together without soldering), wires for it, some LEDs, **resistors of 330 ohms** (never connect an LED without one: too much current can destroy it, or the pin), buttons, and a temperature sensor with I2C. As soon as you can, also a cheap logic analyser. You know what it is good for from [Hardware debugging](19-12-hardware-debugging.md).

Then go through the topics of Parts 16 and 17 once more, this time on the real chip, and *without* the library of the chip maker: first an LED that blinks through the registers. Then a timer, the UART, an interrupt, I2C. You need three things: the *reference manual* of the chip from the maker's website, the compiler `arm-none-eabi-gcc` that you have already, and OpenOCD to load the program ([Images and flashing](16-12-images-and-flashing.md)). The addresses are different from those of our emulated board. Everything else, you know. After that, use the library, and you will understand what it does.

### 2. Systems: below your programs

Linux is written in C, and is open. Good next steps: write a small shell. Write a web server that can serve ten people at the same time. Read a driver, and write one for a device that does not exist. This is also the way to databases, game engines and programming languages.

### 3. A second language

A second language shows you what about your first one was only habit. A good first step in each of them: write one of your C programs again, for example the word counter, and compare. Which language?

- **C++**, if you want to go to games, large desktop programs or large firmware projects. You know the first differences from [C and C++ together](13-17-c-and-cpp-together.md). But learn it as a language of its own, and not as "C with extras".
- **Rust**, if you like the idea that the compiler proves who owns which memory. After [Ownership](07-04-ownership-and-memory-bugs.md), you will understand quickly what it is all about.
- **Python**, for everything around it: test benches, evaluation, small tools. Every firmware programmer needs a language like this. You will be productive after a weekend.

### 4. Theory: why does it work?

If you were most interested in the chapters about caches, trees and the optimiser: there is much more. How is a processor built? How does one write a compiler? Which problems can no computer solve quickly? This knowledge does not get old. The tools of today will be forgotten in ten years, but a hash table will still be a hash table. A good first step: read the first three chapters of *Computer Systems* or of *Crafting Interpreters* (both in the table below), and do the exercises.

```quiz
Q: You want to work with firmware, but have only used the emulator. What helps you most?
- [ ] Reading three more books about it :: They are good beside a project, but not in its place.
- [x] A cheap board, and the examples of this book once more on real hardware :: Yes. Loose contacts, noise and wrong voltages are in no emulator.
- [ ] Learning C++ first :: It is useful, but not necessary for beginning.
why: What is missing is experience with the real thing.
```

## How to get better [Core]

### Projects, and finished ones

You learn most from a program that you really want to have. It does not need to be new. "A program that watches my plants" is a better project than "an operating system", because you will finish it.

**Finishing** is the difficult part. The first 80 percent are fun. In the last 20 percent are the strange cases, the error messages, the README and the tests, and there you learn what this book could only describe. A small, finished program teaches more than five large ones that were begun.

A plan that works:

1. Write down in *one* sentence what it does.
2. Everything else that comes to your mind goes onto a second sheet with the title "version 2". Do not touch it until version 1 is finished.
3. Build the smallest version that does anything at all, in one evening.
4. From then on, never stop for the day with a program that does not work. Each evening, it can do a little more.

Some ideas, from small to large:

| Size | Project | What is new in it |
|---|---|---|
| a weekend | a pocket calculator with parentheses | a parser, recursion |
| a weekend | your own `grep` or `wc`, compared with the real one | exact behaviour |
| two weeks | a text editor for the terminal | keys, screen, memory |
| two weeks | a weather station: sensor, display, SD card | a real board, power, noise |
| a month | an emulator for CHIP-8, a very simple game computer | instructions, bits, timing |
| a month | a small shell with pipes and jobs | processes, signals |
| three months | a small RTOS of your own, with mutexes and a timer | everything from Part 19 |
| three months | a small programming language | theory and practice at once |

### Practise what is nearly too difficult

Whoever repeats for years what they can do already does not get better. Practise what you can *nearly* do. Three habits that cost little:

- **Without help first.** Think for 20 minutes before you search, ask or let a tool answer. The searching in your own head is the training.
- **Ask why it worked.** Not only after a mistake. "Why did I need this cast?"
- **Write down what fooled you.** A file with the title "traps": one line per mistake. After a year, it is the best C book for you personally.

### With an AI beside you

Today, a program can write C for you, often quite well. What is your knowledge still good for? You need it to notice when the answer is wrong. It writes a buffer that is one byte too small, with a friendly comment and perfect layout. Whoever cannot read C will never know. So let it help you, but keep three rules: you read *every* line. You could explain every line. And the sanitizers and tests decide, not the friendly tone. While you are learning, write it yourself first, and let it criticise you afterwards. If it does the exercise for you, *it* has practised, and not you.

### With other people

Show your code to somebody. This is unpleasant, and nothing helps more. And take part in an *open source* project: a program whose source everybody may read and improve. Most of them are on GitHub or GitLab. You do not have to begin with a large change:

1. Take a program that you really use.
2. Build it yourself, and run its tests. You know [how to read it](20-07-reading-other-peoples-code.md).
3. Correct something small: a wrong sentence in the documentation, a compiler warning, a missing test.
4. Read the rules of the project (`CONTRIBUTING.md`), and send your change in the way that is described there, mostly as a [pull request](20-05-automatic-testing.md). Then be patient, and accept criticism of the *code*. It is not about you.

::: fun-fact How much is a dollar today?
In 1996, Daniel Stenberg from Sweden was writing a program that took part in a chat, and answered questions there. One of them should be: how much is a dollar worth in another currency today? For this, his program had to fetch the prices from a website every day.

He looked for a small tool that could do this, and found one by Rafael Sagula: `httpget`, one C file with a few hundred lines. It nearly did what he needed. So he improved it, sent his changes to Sagula, and soon he was the one who looked after it.

He never stopped. The program learned one kind of transfer after the other, and later got the name *curl*. Its main part also became a library that other programs can use, *libcurl*. Today, it is in telephones, cars, televisions and game consoles, and is one of the most widely used pieces of C code of all.

Three things in this story can be copied: he began with a small problem of his own. He took something that already existed, and improved it. And he went on for a very long time.
:::

## Where to look things up [Core]

For daily work:

| Question | Place |
|---|---|
| what does this function do, exactly? | `man 3 printf`, `cppreference.com` |
| what does Linux do? | `man 2 read`, `man7.org` |
| what does the standard say? | the last drafts before a new edition are free PDF files. Search the internet for their numbers: N1570 (nearly the same as C11), N3220 (nearly C23) |
| what does the compiler make of it? | `godbolt.org` |
| which option? | the GCC manual at `gcc.gnu.org/onlinedocs` |
| what does this register do? | the manual of the chip. Nothing else |

The appendices of this book have short tables for the most frequent things. (You will find them after the final project.)

A few books that are worth their price. You do not need all of them. Choose the one for your direction:

| Book | What for |
|---|---|
| Kernighan and Ritchie, *The C Programming Language*, 2nd edition, 1988 | the classic, short and clear. The language has moved on since then. Read it for its style and its exercises |
| Jens Gustedt, *Modern C* | C as it is written today, now with C23, by a member of the C committee. He also offers the text for free |
| Peter van der Linden, *Expert C Programming*, 1994 | old, funny, and full of stories about traps |
| Bryant and O'Hallaron, *Computer Systems: A Programmer's Perspective* | what happens below your program. The best next step for the direction "systems" or "theory" |
| Elecia White, *Making Embedded Systems* | how one thinks when designing firmware |
| Joseph Yiu, *The Definitive Guide to Arm Cortex-M3 and Cortex-M4 Processors* | everything about the core, if your chip has one of these two |
| Michael Kerrisk, *The Linux Programming Interface*, 2010 | the thick reference for Part 15 |
| Robert Nystrom, *Crafting Interpreters* | writing your own programming language. The second half is in C, and it is free on the internet |

::: tip Read the standard once
Open the draft N1570, and look up something that you know well, for example `malloc` or the `for` loop. The description of `malloc` has only a few lines. The language is dry, but you will notice that you can read it. From then on, you are no longer dependent on what people on the internet claim.
:::

::: in-firmware What a company wants to see
If you want to work with firmware, bring *one* finished project with a real board. A good README, a photo, clean commits, some tests on the PC. In the conversation, they will ask you about things that you know well: what is `volatile` for? What do you do in an interrupt, and what not? How do you find a stack overflow? What happened when your project did not work, and how did you find the reason? The last question is the most important one. An honest story about a mistake says more than any certificate.
:::

## Mistakes everyone makes [Core]

::: mistake Always beginning again
**What you see:** after three weeks, a project gets difficult. Then one finds a better language, a better tool or a better idea, and begins again. After a year, there are twelve folders, and nothing in them works.

**Why:** beginning feels like progress. But sooner or later, the difficult part comes in *every* project: the strange cases, the errors, the last 20 percent.

**Fixed:** do not begin a new project. Make the old one smaller. What can you leave out, so that it is finished on Sunday?

**How to avoid it:** a new project may begin only when the old one has a README and a version 1.0. It may be a very small 1.0.
:::

::: mistake Only watching
**What you see:** somebody has seen forty hours of videos about C, and could follow everything. In front of an empty file, nothing comes.

**Why:** recognising and doing are two different skills. A good explanation *feels* like knowledge.

**Fixed:** after every ten minutes of reading or watching, close it, and write what you have just seen from memory.

**How to avoid it:** count the lines that you have written yourself, and not the pages that you have read.
:::

Some shorter ones:

- **Comparing yourself with others.** On the internet, you see their best day after ten years. Compare yourself with your own first program.
- **Wanting to know everything first.** Nobody knows all of C. The people who write the standard look things up in it as well.
- **Changing the tools all the time.** Three evenings for the perfect editor are three evenings without a program.
- **No breaks.** The solution often comes under the shower. If you are stuck for an hour, stand up.

::: wondering
**How long does it take until I am good?** For small tools and exercises, you are good enough today. Until you can work alone on a normal project in a company, most people need one to two years of real work. And then it never stops. This is the nice thing about it.

**Will C still be needed in ten years?** In the kernels, databases, compilers, and in billions of small devices, there is so much C that it will be looked after for decades. New projects choose other languages more often than before, and that is sensible. But whoever understands C understands what is *below* all of them.

**Do I have to be good at mathematics?** For most programs, the four basic operations are enough, and clear thinking. For signals, control, graphics and encryption, you need more. Then you can learn it, with a reason.
:::

## Three more doors [Deeper]

Fields in which C is the main language, and which this book has only touched:

- **Digital signal processing.** Sound, radio, vibration: filters and the Fourier transform. The library CMSIS-DSP shows how one does this quickly on a small chip.
- **Control.** Our thermostat switches on and off. A drone or a motor needs a finer method, for example a PID controller. This is twenty lines of C, and a whole world of its own.
- **Formal methods.** There are tools that do not test a C function, but *prove* that it never reads outside of an array, for all possible inputs. The library coreJSON from the last chapter was checked with such a tool, CBMC. It is free, and the proofs are in its folder `test/cbmc`.

## Exercises [Core]

This time, the exercises do not belong to a certain topic. Look at the clock, and use no help for the first 20 minutes. Save your answers in `my-work/20-08/`, and check them from there with
`python3 ../../tools/try.py 20-08 1`.

::: exercise 1 Warm-up without a compiler
Everything in here comes from the first half of the book. What does it print? Think of the traps.

```c file=ex1-start.c
#include <stdio.h>
#include <string.h>

static void change(int n, int *p, int a[])
{
    n = 100;
    *p += n;
    a[1] = 7 / 2;
}

int main(void)
{
    int n = 1;
    int m = 2;
    int a[] = {5, 6, 7};
    char text[10] = "abc";

    change(n, &m, a);
    text[1] = '\0';
    printf("%d %d %d\n", n, m, a[1]);
    printf("%zu %zu %s\n", strlen(text), sizeof text, text + 2);
    return 0;
}
```

```output for=ex1-start.c predict
1 102 3
1 10 c
```

Then save it as `ex1.c`, and change exactly one line in `main`, so that the last line prints `3 10 c`. (The first line stays as it is.)

::: hint
What does `strlen` see? And why does `text + 2` still show something?
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <string.h>

static void change(int n, int *p, int a[])
{
    n = 100;
    *p += n;
    a[1] = 7 / 2;
}

int main(void)
{
    int n = 1;
    int m = 2;
    int a[] = {5, 6, 7};
    char text[10] = "abc";

    change(n, &m, a);
    text[1] = 'x';
    printf("%d %d %d\n", n, m, a[1]);
    printf("%zu %zu %s\n", strlen(text), sizeof text, text + 2);
    return 0;
}
```

```output for=ex1.c
1 102 3
3 10 c
```

If you had the right answer for all six values, look back for a moment. In this small program, there are copies of parameters, pointers, arrays as parameters, whole-number division, `'\0'`, `sizeof` and pointer arithmetic.
:::
:::

::: exercise 2 A plan that is honest
"With one hour a day, I need ten days for the project." But there are weekends, and on some days, nothing works. Complete `days_needed`. It simulates day by day. On normal days (day 1 is a Monday), one works `per_day` minutes. On Saturdays and Sundays, one works twice as long. And every seventh day is lost, so day 7, 14, 21 and so on: on these days, nothing gets done, whatever day of the week it is. The function returns the number of the day on which `total` minutes are reached. Save the program as `ex2.c`. It should print:

```
600 minutes, 60 a day: day 10
2000 minutes, 45 a day: day 45
```

```c file=ex2-starter.c starter
#include <stdio.h>

static int days_needed(int total, int per_day)
{
    /* your code here */
    return total / per_day;
}

int main(void)
{
    printf("600 minutes, 60 a day: day %d\n", days_needed(600, 60));
    printf("2000 minutes, 45 a day: day %d\n", days_needed(2000, 45));
    return 0;
}
```

::: hint
Day 6 is a Saturday, and day 7 a Sunday, which is lost. With `day % 7`, you know the day of the week.
:::

::: solution
```c file=ex2.c flags="-Wconversion -Wshadow"
#include <stdio.h>

static int days_needed(int total, int per_day)
{
    int done = 0;
    int day = 0;

    while (done < total) {
        day++;
        if (day % 7 == 0) {
            continue;                   /* a Sunday, and also a lost day */
        }
        done += day % 7 == 6 ? 2 * per_day : per_day;
    }
    return day;
}

int main(void)
{
    printf("600 minutes, 60 a day: day %d\n", days_needed(600, 60));
    printf("2000 minutes, 45 a day: day %d\n", days_needed(2000, 45));
    return 0;
}
```

```output for=ex2.c
600 minutes, 60 a day: day 10
2000 minutes, 45 a day: day 45
```

Both lost days and Sundays fall on the days that can be divided by 7. So nothing happens on any Sunday, and the double Saturday makes up for it. That is a nice surprise. One sees such things only when one plays a rule through.
:::
:::

::: exercise 3 Six traps in thirty lines
This program should turn names round and print them. It contains six mistakes from the first ten parts, and one check is missing. Find them with your eyes first, and then with the compiler and the sanitizers. Save the repaired program as `ex3.c`. It should print:

```
adA
ecarG
3 names, the longest has 5 letters
```

(The third name is empty, and gives an empty line at the third place, before the last line.)

```c file=ex3-starter.c starter drop="-Wall -Wextra"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *reversed(const char *text)
{
    size_t length = strlen(text);
    char *result = malloc(length);

    for (size_t i = length - 1; i >= 0 && i < length; i--) {
        result[length - i] = text[i];
    }
    return result;
}

int main(void)
{
    const char *names[] = {"Ada", "Grace", ""};
    size_t longest;

    for (int i = 0; i <= 3; i++) {
        char *r = reversed(names[i]);

        printf("%s\n", r);
        if (strlen(names[i]) > longest) {
            longest = strlen(names[i]);
        }
    }
    printf("3 names, the longest has %zu letters\n", longest);
    return 0;
}
```

::: hint
Three are in `reversed` (size, place, end of the text), and three in `main`. One of these concerns the memory: who frees `r`? The missing check is about `malloc`.
:::

::: hint
A simple loop: `for (size_t i = 0; i < length; i++) result[i] = text[length - 1 - i];`
:::

::: solution
```c file=ex3.c flags="-Wconversion -Wshadow"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The caller frees the result. NULL if there is not enough memory. */
static char *reversed(const char *text)
{
    size_t length = strlen(text);
    char *result = malloc(length + 1);

    if (result == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < length; i++) {
        result[i] = text[length - 1 - i];
    }
    result[length] = '\0';
    return result;
}

int main(void)
{
    const char *names[] = {"Ada", "Grace", ""};
    size_t longest = 0;

    for (int i = 0; i < 3; i++) {
        char *r = reversed(names[i]);

        if (r == NULL) {
            return 1;
        }
        printf("%s\n", r);
        free(r);
        if (strlen(names[i]) > longest) {
            longest = strlen(names[i]);
        }
    }
    printf("3 names, the longest has %zu letters\n", longest);
    return 0;
}
```

```output for=ex3.c
adA
ecarG

3 names, the longest has 5 letters
```

No room for the `'\0'`, and none was written. The index was one too high. `longest` had no value at the start. `i <= 3` went over the end. Nobody called `free`. And the missing check: nobody looked at the result of `malloc`.
:::
:::

::: exercise 4 From an empty file: a picture from numbers
A customer sends you the following order, with an example. Before you write any code, compare the example with the text, line by line. If they do not agree, what would you ask? (The second hint contains the answer of the customer.)

"Write `ex4.c`. It reads whole numbers from the standard input, at most 100 of them, and draws them as columns that stand next to each other. The highest column is exactly 5 lines high, and the others in proportion, rounded down. But a number above 0 is always at least 1 high. Negative numbers count as 0. Each column is one `#` wide, with a space between two columns. There are no spaces at the end of a line. Then come as many `-` as the picture is wide. Without any number, or if none is above 0, it prints only `nothing to draw`. For `3 10 0 7 1`:"

```
  #
  #   #
  #   #
# #   #
# #   # #
---------
```

::: hint
First calculate all heights: `value * 5 / largest`. 3 × 5 / 10 = 1, and 7 × 5 / 10 = 3. Look at the picture: something in this example does not fit. Read the next hint only when you have found it.
:::

::: hint
In the picture, the 3 is 2 high, and the 7 is 4. So the heights are rounded *up*. You have asked, and the customer answers: "The picture is right, and my text was wrong." Then the rule with "at least 1" is no longer needed either. With whole numbers, one rounds up like this: `(value * 5 + largest - 1) / largest`.
:::

::: hint
For the spaces: find the last column that has a `#` in this line, and stop there.
:::

::: solution
```c file=ex4.c input="3 10 0 7 1\n" flags="-Wconversion -Wshadow"
#include <stdio.h>

#define MAX_NUMBERS 100
#define HEIGHT        5

int main(void)
{
    int numbers[MAX_NUMBERS];
    int count = 0;
    int largest = 0;

    while (count < MAX_NUMBERS && scanf("%6d", &numbers[count]) == 1) {
        if (numbers[count] > largest) {
            largest = numbers[count];
        }
        count++;
    }
    if (largest == 0) {
        printf("nothing to draw\n");
        return 0;
    }
    for (int line = HEIGHT; line >= 1; line--) {
        int spaces = 0;         /* not printed yet */

        for (int i = 0; i < count; i++) {
            int value = numbers[i] > 0 ? numbers[i] : 0;
            int height = (value * HEIGHT + largest - 1) / largest;      /* rounded up */

            if (height >= line) {
                printf("%*s#", spaces, "");
                spaces = 1;
            } else {
                spaces += 2;
            }
        }
        printf("\n");
    }
    for (int i = 0; i < 2 * count - 1; i++) {
        printf("-");
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c stream=stdout
  #
  #   #
  #   #
# #   #
# #   # #
---------
```

```output for=ex4.c stream=stdout input="0 -3\n"
nothing to draw
```

This was the most realistic exercise in the whole book. The description and the example contradicted each other. This happens in nearly every real project. Whoever notices it before writing, and *asks*, saves everybody a week.
:::
:::

::: challenge 5 One program for everything
Write `ex5.c`, a small calculator for a whole line, for example `2 + 3 * (4 - 1)`. It understands whole numbers, `+`, `-`, `*`, `/` and parentheses, and it knows that `*` and `/` come first. Spaces do not matter. Each argument is one calculation. For each, it prints the result or `error`: for wrong input, for a division by 0, and if a result does not fit into an `int`.

```
$ ./ex5 '2 + 3 * (4 - 1)' '10 / 4 - 7' '-(2 - 5) * 2' '2 +' '1 / (3 - 3)' '99999 * 99999'
11
-5
6
error
error
error
```

::: hint
Three functions that call each other. An *expression* is made of terms with `+` and `-` between them. A *term* is made of factors with `*` and `/` between them. A *factor* is a number, or a minus and a factor, or an expression in parentheses.
:::

::: hint
All three get the same structure: a pointer to the present character, and a `bool failed`. Calculate in `long long`, and check after every step whether the result still fits into an `int`.
:::

::: solution
```c file=ex5.c args="'2 + 3 * (4 - 1)' '10 / 4 - 7' '-(2 - 5) * 2' '2 +' '1 / (3 - 3)' '99999 * 99999'" flags="-Wconversion -Wshadow"
#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

struct reader {
    const char *p;
    bool failed;
    int depth;                  /* open parentheses and signs */
};

static long long expression(struct reader *r);

static char peek(struct reader *r)
{
    while (*r->p == ' ') {
        r->p++;
    }
    return *r->p;
}

/* Everything that does not fit into an int is an error. */
static long long checked(struct reader *r, long long value)
{
    if (value < INT_MIN || value > INT_MAX) {
        r->failed = true;
        return 0;
    }
    return value;
}

static long long factor(struct reader *r)
{
    char c = peek(r);
    long long value = 0;

    if (r->failed || r->depth > 100) {
        r->failed = true;
        return 0;
    }
    r->depth++;
    if (c == '-') {
        r->p++;
        value = checked(r, -factor(r));
    } else if (c == '(') {
        r->p++;
        value = expression(r);
        if (peek(r) == ')') {
            r->p++;
        } else {
            r->failed = true;
        }
    } else if (isdigit((unsigned char)c)) {
        while (isdigit((unsigned char)*r->p)) {
            value = checked(r, value * 10 + (*r->p - '0'));
            r->p++;
        }
    } else {
        r->failed = true;
    }
    r->depth--;
    return value;
}

static long long term(struct reader *r)
{
    long long value = factor(r);

    while (!r->failed && (peek(r) == '*' || peek(r) == '/')) {
        char sign = *r->p;

        r->p++;

        long long right = factor(r);

        if (sign == '*') {
            value = checked(r, value * right);
        } else if (right == 0) {
            r->failed = true;
        } else {
            value = checked(r, value / right);
        }
    }
    return value;
}

static long long expression(struct reader *r)
{
    long long value = term(r);

    while (!r->failed && (peek(r) == '+' || peek(r) == '-')) {
        char sign = *r->p;

        r->p++;

        long long right = term(r);

        value = checked(r, sign == '+' ? value + right : value - right);
    }
    return value;
}

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        struct reader r = {.p = argv[i]};
        long long value = expression(&r);

        if (r.failed || peek(&r) != '\0') {
            printf("error\n");
        } else {
            printf("%lld\n", value);
        }
    }
    return 0;
}
```

```output for=ex5.c
11
-5
6
error
error
error
```

```output for=ex5.c args="'1 2' ')' '((7))' '2147483647 + 1' '-2147483647 - 1' '8 / 2 / 2'"
error
error
7
error
-2147483648
2
```

This is a real parser, and the beginning of a programming language. The form is called *recursive descent*: each rule of the grammar is a function. With variables, `if` and `while`, you would be there. *Crafting Interpreters* goes exactly this way.
:::
:::

## Quiz [Core]

```quiz
Q: What tells you best whether you know a topic?
- [ ] You could follow the explanation :: This is recognising. It feels like knowing.
- [x] You can write it from an empty file, without looking :: Yes.
- [ ] You have a certificate for it :: It says that you once knew it.
why: Recognising and doing are two different skills.

Q: A project gets difficult after three weeks. What is mostly the best way?
- [ ] Begin again with a better language :: The difficult part comes there, too.
- [x] Make it smaller, and finish it :: Yes. Version 2 may do the rest.
- [ ] Wait until you know more :: Most of what is missing, you learn by going on.
why: In the last 20 percent, you learn what no book can show you.

Q: Somebody on the internet claims: "C guarantees that an `int` has 32 bits." Where do you check it?
- [ ] By counting how many people agree :: Many people repeat the same mistake.
- [ ] With `sizeof(int)` on your computer :: This shows only your computer.
- [x] In the C standard, for example in the draft N1570 :: Yes. It demands only that an `int` can hold -32767 to 32767.
why: One experiment shows what happens here. The standard says what holds everywhere.

Q: What is the best use of an AI that writes C, while you are learning?
- [ ] It writes, and you copy it :: Then it gets the practice, and not you.
- [ ] None at all :: As a reviewer, it can be very useful.
- [x] You write first, then it criticises, and the sanitizers and tests decide :: Yes.
why: You must be able to explain every line.
```

## Summary [Core]

::: summary
- You know the language and its traps. What is missing is experience, and it comes only from your own projects.
- Test yourself with an empty file and a clock.
- Four directions: firmware on a real board, systems, a second language, theory. One at a time.
- A small, finished project is worth more than a large one that was never finished.
- Think for 20 minutes before you look for help. Write down what fooled you.
- Look things up in the original place: manual, standard, data sheet.
- Take part in something: use it, build it, read it, correct one small thing.

| Next step | This week |
|---|---|
| know where you stand | the ten tasks |
| firmware | order a board, let an LED blink through registers |
| systems | write your own `wc`, compare it with the real one |
| a project | one sentence, one evening, version 0.1 |
| the traps | begin the file with your own mistakes |
:::

There are two things left in this book: the wrap-up of this part, in which the thermostat gets its last checks, and the final project, in which you put together the finished device.
