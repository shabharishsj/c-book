# Static analysis

How many mistakes can you find in this file? Take two minutes. It reads a text file into memory, and calculates how many characters a line has on average.

```c file=notes.c part
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct note {
    char *text;
    int lines;
};

struct note *note_load(const char *name)
{
    FILE *file = fopen(name, "r");
    char line[100] = "";

    if (file == NULL) {
        return NULL;
    }

    struct note *n = malloc(sizeof *n);

    n->lines = 0;
    n->text = malloc(1000);
    if (n->text == NULL) {
        free(n);
        return NULL;
    }
    n->text[0] = '\0';
    while (fgets(line, sizeof line, file) != NULL) {
        strncat(n->text, line, 999 - strlen(n->text));
        n->lines++;
    }
    fclose(file);
    return n;
}

int note_average(struct note *n)
{
    if (n->lines = 0) {
        return 0;
    }
    return (int)strlen(n->text) / n->lines;
}
```

The tools of this chapter find three real mistakes in it. A test with a normal file finds only one of them. The other two show themselves only when the memory is full, and that hardly ever happens in a test.

For this, nobody has to run the program. One can *read* the mistakes. And a program can read, too. It never gets tired, and it follows every way through a function, also the seventeenth. This is called **static analysis**: examining the source text without carrying it out.

::: goals
- Let `gcc -fanalyzer`, `cppcheck` and `clang-tidy` read your code
- Read a message with several steps
- Tell a real mistake from a false alarm, and deal with both
- Put the tools into your build, without drowning in messages
:::

## Four readers, one file [Core]

You already know the first reader: the warnings of the compiler. They are static analysis as well, only a quick one. Let us ask four tools about the same file. Each command shows only the short form of the messages:

```console
$ gcc -std=c17 -Wall -Wextra -c notes.c 2>&1 | grep 'warning:'
notes.c:38:9: warning: suggest parentheses around assignment used as truth value [-Wparentheses]
$ gcc -std=c17 -fanalyzer -c notes.c 2>&1 | grep 'warning:'
notes.c:21:14: warning: dereference of possibly-NULL ‘n’ [CWE-690] [-Wanalyzer-possible-null-dereference]
$ cppcheck --quiet --enable=warning notes.c 2>&1 | grep -E 'error:|warning:'
notes.c:25:9: error: Resource leak: file [resourceLeak]
notes.c:21:5: warning: If memory allocation fails, then there is a possible null pointer dereference: n [nullPointerOutOfMemory]
notes.c:22:5: warning: If memory allocation fails, then there is a possible null pointer dereference: n [nullPointerOutOfMemory]
notes.c:23:9: warning: If memory allocation fails, then there is a possible null pointer dereference: n [nullPointerOutOfMemory]
notes.c:27:5: warning: If memory allocation fails, then there is a possible null pointer dereference: n [nullPointerOutOfMemory]
notes.c:41:33: warning: Either the condition 'n->lines=0' is redundant or there is division by zero at line 41. [zerodivcond]
$ clang-tidy notes.c -checks='-*,clang-analyzer-*' -- -std=c17 2> /dev/null | grep -o 'notes.c:.*warning: .*' | cut -c 1-90
notes.c:24:9: warning: Opened stream never closed. Potential resource leak [clang-analyzer
notes.c:29:9: warning: Call to function 'strncat' is insecure as it does not provide secur
notes.c:41:33: warning: Division by zero [clang-analyzer-core.DivideZero]
```

`cppcheck` stays quiet about everything that is in order (`--quiet`), and also prints warnings, not only certain errors (`--enable=warning`). For clang-tidy, `-checks='-*,clang-analyzer-*'` means: first switch off all rules (`-*`), then switch on those that begin with `clang-analyzer-`. Behind the lonely `--` come the options for the compiler. (`cut -c 1-90` only shortens long lines for this page.)

(On Ubuntu, `cppcheck` and `clang-tidy` are packages of the same name: `sudo apt install cppcheck clang-tidy`.)

The number behind the name of the file is the line. Not one of them has found everything:

| Mistake | Line | Found by |
|---|---|---|
| `=` in place of `==`. So `lines` becomes 0, and then the program divides by it. | 38, 41 | `-Wall`, cppcheck, clang-tidy |
| `malloc` in line 19 can hand back `NULL`, and nobody checks it. | 21 | `-fanalyzer`, cppcheck |
| If the second `malloc` fails, the function returns without closing the file. | 25 (clang-tidy names line 24) | cppcheck, clang-tidy |

That is the first lesson: **the tools differ.** Each one has other rules, and follows the ways through the program to another depth. Two together find clearly more than one.

And clang-tidy also complains about `strncat`, which "is insecure". Is that a fourth mistake? No. We come to that below.

::: mental-model The proof-readers of a publishing house
A manuscript goes through several hands. One person looks for spelling mistakes. They are fast, and read everything. Another one checks whether the story fits together: the uncle who dies in chapter 3 must not come to visit in chapter 9. For this, one has to remember a lot, and that takes longer. A third one knows the habits of the house.

- The spelling check is `-Wall`. It costs nothing, so use it always.
- The one who remembers the uncle is `-fanalyzer`, or the analyser in clang-tidy. It follows values over many lines.
- The habits of the house are the style rules of clang-tidy.

**Where this breaks down:** a good reader asks: "Did you really want to say that?" These tools do not know what your program is for. A calculation with the wrong formula is perfect for them.
:::

## Reading a message with steps [Core]

The interesting tools do not only say *that* something is wrong, but on which *way* it happens. Here is the full message of `-fanalyzer`:

```console
$ gcc -std=c17 -fanalyzer -c notes.c 2>&1 | head -n 40 | cut -c 1-100
notes.c: In function ‘note_load’:
notes.c:21:14: warning: dereference of possibly-NULL ‘n’ [CWE-690] [-Wanalyzer-possible-null-der
   21 |     n->lines = 0;
      |     ~~~~~~~~~^~~
  ‘note_load’: events 1-4
   15 |     if (file == NULL) {
      |        ^
      |        |
      |        (1) following ‘false’ branch (when ‘file’ is non-NULL)... ─>─┐
      |                                                                     │
......
      |                                                                     │
      |┌──────────────────────────────
   19 |│    struct note *n = malloc(sizeof *n);
      |│                     ~~~~~~~~~~~~~~~~~
      |│                     |
      |└────────────────────>(2) ...to here
      |                      (3) this call could return NULL
   20 | 
   21 |     n->lines = 0;
      |     ~~~~~~~~~~~~
      |              |
      |              (4) ⚠️  ‘n’ could be NULL: unchecked value from (3)
```

Read it like a story. The numbers in brackets are the *events*, in the order in which they happen:

- **(1) and (2)** say which way the program takes. The condition `file == NULL` is false, so the body of the `if` is skipped, and the program arrives at line 19.
- **(3)** says where the bad value comes from: "this call could return NULL".
- **(4)** says where it does harm: "'n' could be NULL: unchecked value from (3)".

**First look at the last event, because it is the mistake. Then go through the others and ask at each one: can this really happen?** If all of them can, you have a real mistake, together with a description of how to bring it about. That is worth gold, because `malloc` fails so rarely that you would never see it by yourself.

`[CWE-690]` is a number in a public catalogue of typical mistakes, the *Common Weakness Enumeration*. If you search for it, you find explanations and examples.

```quiz
Q: `-fanalyzer` reports a possible `NULL` in a branch that is carried out only if `malloc` fails. In all your tests, `malloc` has always worked. What do you do?
- [ ] Ignore it, it never happens :: It will happen at a customer's whose memory is full.
- [x] Repair it :: Yes. The way is possible, even if it is rare. Exactly for such ways, one needs these tools.
- [ ] Write a test with a very large file :: This hardly helps. `malloc` still would not fail at this place.
why: Tests see the ways that are taken. Static analysis sees those that could be taken.
```

### The repaired file

```c file=notes-fixed.c flags="-Wshadow -Wconversion" with="notes-main.c"
#include "notes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { TEXT_SIZE = 1000 };

struct note *note_load(const char *name)
{
    char line[100] = "";
    size_t used = 0;
    FILE *file = fopen(name, "r");
    struct note *n = malloc(sizeof *n);
    char *text = malloc(TEXT_SIZE);

    if (file == NULL || n == NULL || text == NULL) {
        goto failed;
    }
    text[0] = '\0';
    n->lines = 0;
    while (fgets(line, sizeof line, file) != NULL) {
        size_t length = strlen(line);

        if (length >= TEXT_SIZE - used) {
            goto failed;                /* too large, and not cut off */
        }
        if (used == 0 || text[used - 1] == '\n') {
            n->lines++;                 /* a new line begins here */
        }
        memcpy(text + used, line, length + 1);
        used += length;
    }
    n->text = text;
    fclose(file);
    return n;

failed:
    free(text);
    free(n);
    if (file != NULL) {
        fclose(file);
    }
    return NULL;
}

int note_average(const struct note *n)
{
    if (n->lines == 0) {
        return 0;
    }
    return (int)strlen(n->text) / n->lines;
}

void note_free(struct note *n)
{
    if (n != NULL) {
        free(n->text);
        free(n);
    }
}
```

```c file=notes.h
#ifndef NOTES_H
#define NOTES_H

struct note {
    char *text;
    int lines;
};

/* NULL if the file is missing or too large, or if there is no memory. */
struct note *note_load(const char *name);
int note_average(const struct note *n);
void note_free(struct note *n);

#endif
```

```c file=notes-main.c part
#include <stdio.h>

#include "notes.h"

int main(void)
{
    struct note *n = note_load("poem.txt");

    if (n == NULL) {
        printf("cannot read the file\n");
        return 1;
    }
    printf("%d lines, %d characters on average\n", n->lines, note_average(n));
    note_free(n);
    return 0;
}
```

```text file=poem.txt
the rain
has stopped
```

```output for=notes-fixed.c
2 lines, 10 characters on average
```

```console
$ gcc -std=c17 -Wall -Wextra -fanalyzer -c notes-fixed.c && echo "gcc: nothing"
gcc: nothing
$ cppcheck --quiet --enable=warning notes-fixed.c && echo "cppcheck: nothing"
cppcheck: nothing
```

Two of the changes prevent a whole kind of mistake. All ways out after a failure now lead through *one* place, the label `failed`, as you know it from [Ownership and memory bugs](07-04-ownership-and-memory-bugs.md). So nobody can forget the `fclose` on one of them. And the parameter of `note_average` is now `const`. With that, the typo `n->lines = 0` would not have been a warning, but an error. If the compiler can forbid a mistake, nobody has to look for it.

There is a third change, and none of the four tools asked for it. A line with more than 99 characters comes from `fgets` in several pieces. The first version counted every piece as a line. Now, a line is counted only where one begins: at the start of the text, or behind a `\n`. The tools could not know what `lines` should mean. (The average is 10 and not 9, because the `\n` at the end of each line is counted as well.)

## False alarms [Core]

No tool can always be right. There can be no tool that answers the question "does it ever do something forbidden?" correctly for *every* program. (This is not a matter of effort: it has been proved, see the [Expert] section.) So each tool has to guess at some places, and there are two ways to be wrong:

- a **false alarm**: it reports something that can never happen
- an **overlooked mistake**: it is silent, and something is wrong

If one reduces the one, one gets more of the other. That is why the tools are set so differently.

The message about `strncat` was such a case. clang-tidy recommends functions such as `strncat_s`. The standard describes them in its Annex K, but only as an offer, and the library of Linux, glibc, does not have them. And our call was correct: `strncat` appends at most `999 - strlen(n->text)` characters and then the end mark, and this fits into 1000 bytes. So what do you do with a false alarm? In this order:

1. **Make sure that it is one.** Write down in one sentence why the reported way is impossible. If you cannot, it is perhaps not a false alarm.
2. **Make the code clearer.** Often, the tool stumbles over the same thing as a human. An `assert(count > 0)` tells both of them, the tool and the human, what you know.
3. **Silence it at this place**, with a reason:

```c file=quiet.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char text[20] = "rain";

    /* glibc has no strncat_s, and the length is right.
       NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.*) */
    strncat(text, " and sun", sizeof text - strlen(text) - 1);
    printf("%s\n", text);
    return 0;
}
```

```output for=quiet.c
rain and sun
```

```console
$ clang-tidy quiet.c -checks='-*,clang-analyzer-*' -- -std=c17 2> /dev/null | grep -c warning:
0
```

The rule stands in the brackets at the end of the message. For `strncat`, it is `clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling`. The `*` stands for any ending.

4. **Switch off a rule for the whole project** if it does not suit you at all.

| Tool | At one place | For the project |
|---|---|---|
| GCC | `#pragma GCC diagnostic ignored "-W..."` (from here to the end of the file, or to a `pop`) | `-Wno-...` |
| clang-tidy | `// NOLINTNEXTLINE(rule)` | the file `.clang-tidy` |
| cppcheck | `// cppcheck-suppress ruleName` (with `--inline-suppr`) | `--suppress=ruleName` |

::: fun-fact Fluff from the dryer
The first tool of this kind for C is nearly as old as the language itself. In 1978, Stephen Johnson, whom you know from the story about `make`, wrote it at Bell Labs. It looked for variables that nobody uses, for values that were never set, for code that cannot be reached, and for calls whose arguments do not fit.

He called it **lint**. This is the word for the small fibres that clothes lose. In a tumble dryer, a sieve catches them, and leaves the clothes as they are. In the same way, the program should catch the fluff in the source text.

Why was it not built into the compiler? Johnson thought that two programs with different tasks were better: one translates quickly, and the other one looks closely. Today, compilers do much of what lint did. But such tools are still called *linters*, for every language.
:::

## In everyday work [Core]

If you let these tools loose on an old project for the first time, you get thousands of messages. Many people then switch them off again, for ever. This works better:

```flow alt="Use -Wall and -Wextra always. Choose one analyser with few, certain rules. Repair or silence everything until it says nothing. Let the build call it, so that it stays that way. Is it still quiet after some weeks? Yes: switch on one more group of rules. No: the last group was too strict, take it out again."
`-Wall -Wextra`, always -> One analyser, with few and certain rules -> Repair or silence, until it says *nothing* -> Let the build call it, so that it stays like this -> Is it still quiet after some weeks? -yes-> Switch on one more group of rules [good]
Is it still quiet after some weeks? -no-> Too strict: take the last group out again
```

The state "no message at all" is what counts. Then every new one attracts attention.

With CMake, one setting is enough, and each file is examined while it is being translated. Here it is for our *first*, faulty `notes.c`:

```cmake file=CMakeLists.txt
cmake_minimum_required(VERSION 3.21)
project(notes LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(NOTES_ANALYZE "Examine each file while building" OFF)
if(NOTES_ANALYZE)
    set(CMAKE_C_CPPCHECK cppcheck --quiet --enable=warning)
    add_compile_options(-fanalyzer)
endif()

add_library(notes notes.c)
```

```console setup="export CLICOLOR=0"
$ cmake -S . -B build -DNOTES_ANALYZE=ON > /dev/null
$ cmake --build build 2>&1 | grep -oE 'notes.c:.*(Resource leak|possibly-NULL).*'
notes.c:25:9: error: Resource leak: file [resourceLeak]
notes.c:21:14: warning: dereference of possibly-NULL ‘n’ [CWE-690] [-Wanalyzer-possible-null-dereference]
```

The messages do not stop the build, although one of them is called `error`. (For clang-tidy, the variable is `CMAKE_C_CLANG_TIDY`.) Why an option, and not always? The analysis takes much longer than translating. So one leaves it to a preset, or to a server that builds the project after each change.

clang-tidy reads its rules from a file `.clang-tidy` in the main folder. A good beginning for C:

```
Checks: '-*,clang-analyzer-*,bugprone-*,-bugprone-easily-swappable-parameters'
WarningsAsErrors: '*'
```

A minus in front switches a rule off. So `-*` first switches off everything, then come the groups that you want, and at the end one rule is taken out again that gives many false alarms. `WarningsAsErrors` lets clang-tidy end with a failure if it has found something. `clang-analyzer` follows the ways through the program, and `bugprone` knows typical slips. clang-tidy finds the include folders and the version of C in `compile_commands.json`, which our `CMakeLists.txt` creates in the build folder. So call it with `clang-tidy -p build notes.c`.

::: tip Let the tool explain itself
Behind each message stands the name of the rule in brackets, such as `bugprone-assignment-in-if-condition`. If you search for it, you find a page with a wrong and a right example. Reading these pages is one of the best ways to learn the traps of C.
:::

::: in-firmware Rules for cars and medical devices
In cars, aircraft and medical devices, static analysis is often compulsory. The best-known set of rules is **MISRA C**. It forbids or restricts many things in C that are allowed but dangerous: recursion, `goto` backwards, memory from the heap after the start, conversions without a cast. Commercial tools check it, and every exception must be justified in writing.

Firmware profits especially, because so much cannot be tested there: the broken sensor, the full buffer in the middle of an interrupt. The tool looks at these ways as well. More about MISRA comes in Part 19.
:::

## Mistakes everyone makes [Core]

::: mistake "The tool says nothing, so it is right"
```c file=silent.c broken
#include <stdio.h>

/* Celsius to Fahrenheit. */
static double convert(double celsius)
{
    return celsius * 5 / 9 + 32;
}

int main(void)
{
    printf("%.1f\n", convert(100.0));
    return 0;
}
```

```output for=silent.c
87.6
```

```console
$ gcc -std=c17 -Wall -Wextra -fanalyzer -c silent.c && cppcheck --quiet --enable=warning silent.c && echo "no messages"
no messages
```

**What you see:** no tool complains. But water boils at 212 degrees Fahrenheit, and not at 87.6.

**Why:** the formula should be `* 9 / 5`. For the tools, one formula is as good as the other.

**How to avoid it:** a test with a value that you know. Static analysis finds what is wrong in *every* program, and tests find what is wrong in *yours*.
:::

::: mistake Changing code until the message disappears
The tool says that `n` could be `NULL` in line 21. Somebody writes `if (n != NULL) { n->lines = 0; }`.

**What you see:** the message for line 21 is gone, and now there is one for line 22.

**Why:** the missing check was only hidden. The question "what should the function do without memory?" still has no answer.

**Fixed:** directly behind the `malloc`: tidy up, and hand back `NULL`.

**How to avoid it:** a message is a question to you. Answer it at the place where the problem *arises*, and not where the tool happened to notice it.
:::

Some shorter ones:

- **`cppcheck` without `--enable=warning`.** It then reports only what is certainly an error. That is quiet, but it is often too little.
- **`clang-tidy file.c` without `--` or `-p`.** It does not know your options, and stumbles over the first `#include`.
- **Being surprised by an update.** A new version of the tool finds more, also in code that nobody has touched. That is normal. Plan some time for it.
- **Silencing without a reason.** In a year, nobody dares to touch the line.

::: wondering
**Which one should I take if I want only one?** `gcc -Wall -Wextra`, because you have it already. As a second one, `cppcheck`: it is easy to call, and gives few false alarms.

**Is `-fanalyzer` good enough for daily use?** For C, it has become useful since about GCC 12, and it is still being developed. It is slow with large files, and not meant for C++.

**Do these tools also find mistakes over several files?** Only partly. Most of them look at one file at a time. What a function in another file does, they have to guess. cppcheck can take several files at once, and then also finds, for example, functions that nobody uses.
:::

## What the tools do inside [Deeper]

A simple check is a search for a **pattern** in the syntax tree of [How a compiler works](09-01-how-a-compiler-works.md): "an assignment directly in the condition of an `if`". Such rules are fast, and one can write one's own.

The analysers do more. They carry out the function *in their mind*, with unknown values in place of numbers. This is called **symbolic execution**. At each `if`, the way divides, and the tool notes for each way what must be true there: "`n` is `NULL`, and `file` is open". If a way reaches the end of the function, and the file is still open, it reports a leak. The number of ways doubles with each `if`, so it must stop somewhere. That is one of the reasons for overlooked mistakes.

You can tell GCC what your own functions do, so that it can think further:

```c file=attributes.c
#include <stdio.h>
#include <stdlib.h>

/* The result must be handed back with give_back, and must not be ignored. */
void give_back(int *p);

__attribute__((malloc(give_back, 1), warn_unused_result))
static int *borrow(void)
{
    return malloc(sizeof(int));
}

/* p must never be NULL. */
__attribute__((nonnull(1)))
void give_back(int *p)
{
    free(p);
}

int main(void)
{
    int *p = borrow();

    if (p == NULL) {
        return EXIT_FAILURE;
    }
    *p = 7;
    printf("%d\n", *p);
    give_back(p);
    return EXIT_SUCCESS;
}
```

```output for=attributes.c
7
```

`malloc(give_back, 1)` says: this function hands out something new, as `malloc` does, and it must be given back with `give_back`, as its parameter number 1. `nonnull(1)` says that parameter number 1 must not be `NULL`. If you delete the line `give_back(p);`, `-fanalyzer` now reports "leak of 'p'", as with `malloc` and `free`. The attributes are at the same time a kind of documentation that is checked.

## The exact rules [Expert]

- Alan Turing proved in 1936 that no program can say for *every* program whether it ever stops. Henry Rice extended this in 1953 to nearly every question about what a program does, such as "does it ever follow a `NULL` pointer?". A tool can therefore never be complete and free of false alarms at the same time.
- Tools that promise to overlook *nothing* of a certain kind are called *sound*. They give many false alarms, or accept only a part of the language. For C, there are Frama-C and Astrée, for example. They are used for the control of aircraft.
- The messages of `-fanalyzer` can differ between `-O0` and `-O2`, because the optimiser may change the program before the analyser sees it.
- The numbers behind `CWE-` belong to a catalogue of the organisation MITRE. 476 is following a `NULL` pointer, 690 is not checking a result that can be `NULL`, 787 is writing out of bounds, and 416 is using memory after `free`.

## Exercises [Core]

Save your answers in `my-work/12-07/`, and check them from there with
`python3 ../../tools/try.py 12-07 1`.

::: exercise 1 Predict, then change
Read this program like an analyser: go through *both* ways of each `if`. What does it print?

```c file=ex1-start.c
#include <stdio.h>

static int discount(int total)
{
    int percent = 0;

    if (total > 100) {
        percent = 10;
    }
    if (total > 500) {
        percent = 20;
    } else {
        percent = 5;
    }
    return percent;
}

int main(void)
{
    printf("%d %d %d\n", discount(50), discount(200), discount(600));
    return 0;
}
```

```output for=ex1-start.c predict
5 5 20
```

The assignment `percent = 10` never has any effect. Save the program as `ex1.c`, and repair it: above 500, 20 percent, above 100, 10 percent, and otherwise 5. It should print `5 10 20`.

::: hint
What happens to the 10 in the second `if`?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static int discount(int total)
{
    if (total > 500) {
        return 20;
    }
    if (total > 100) {
        return 10;
    }
    return 5;
}

int main(void)
{
    printf("%d %d %d\n", discount(50), discount(200), discount(600));
    return 0;
}
```

```output for=ex1.c
5 10 20
```

This is called a *dead store*: a value is written, and overwritten before anybody reads it. `clang-tidy` finds it with the rule `clang-analyzer-deadcode.DeadStores`. It is nearly always the trace of a mistake in thinking.
:::
:::

::: exercise 2 Complete the small linter
This program looks for two typical slips in lines of C code. Complete the two functions. `is_assignment_in_if` is true if the line contains `if (`, and somewhere behind it a `=` that does not belong to `==`, `<=`, `>=` or `!=`. `is_empty_body` is true if the line contains `if (`, `for (` or `while (`, and ends with `);`. These are rough rules, and that is enough here. Save the program as `ex2.c`.

```c file=ex2-starter.c starter input="if (x = 5) {\nif (x == 5) {\nif (a <= b || a != c) {\nfor (i = 0; i < 3; i++);\nx = 5;\nwhile (next());\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool is_assignment_in_if(const char *line)
{
    /* your code here */
    return false;
}

static bool is_empty_body(const char *line)
{
    /* your code here */
    return false;
}

int main(void)
{
    char line[300] = "";
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        number++;
        line[strcspn(line, "\n")] = '\0';
        if (is_assignment_in_if(line)) {
            printf("%d: assignment in a condition\n", number);
        }
        if (is_empty_body(line)) {
            printf("%d: empty body\n", number);
        }
    }
    return 0;
}
```

For the lines

```
if (x = 5) {
if (x == 5) {
if (a <= b || a != c) {
for (i = 0; i < 3; i++);
x = 5;
while (next());
```

it should report line 1 as `assignment in a condition`, and lines 4 and 6 as `empty body`.

::: hint
Go through the characters behind `if (`. At a `=`, look at the one before and the one behind it.
:::

::: hint
For the second function: is the length at least 2, and are the last two characters `);`?
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion" input="if (x = 5) {\nif (x == 5) {\nif (a <= b || a != c) {\nfor (i = 0; i < 3; i++);\nx = 5;\nwhile (next());\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool is_assignment_in_if(const char *line)
{
    const char *start = strstr(line, "if (");

    if (start == NULL) {
        return false;
    }
    for (const char *p = start + 4; *p != '\0'; p++) {
        if (*p != '=') {
            continue;
        }
        if (p[1] == '=') {
            p++;                        /* skip the second one of == */
        } else if (strchr("<>!", p[-1]) == NULL) {
            return true;
        }
    }
    return false;
}

static bool is_empty_body(const char *line)
{
    size_t length = strlen(line);
    bool has_keyword = strstr(line, "if (") != NULL
        || strstr(line, "for (") != NULL || strstr(line, "while (") != NULL;

    return has_keyword && length >= 2 && strcmp(line + length - 2, ");") == 0;
}

int main(void)
{
    char line[300] = "";
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        number++;
        line[strcspn(line, "\n")] = '\0';
        if (is_assignment_in_if(line)) {
            printf("%d: assignment in a condition\n", number);
        }
        if (is_empty_body(line)) {
            printf("%d: empty body\n", number);
        }
    }
    return 0;
}
```

```output for=ex2.c
if (x = 5) {
1: assignment in a condition
if (x == 5) {
if (a <= b || a != c) {
for (i = 0; i < 3; i++);
4: empty body
x = 5;
while (next());
6: empty body
```

Our linter has false alarms: `if (ready) start();` and the end of a `do` loop, `} while (x);`, are quite right, and so is a `=` in a text. The real tools read the syntax tree, and not the characters.
:::
:::

::: exercise 3 Four readers, one repair
Let `gcc -Wall -Wextra -fanalyzer` and `cppcheck --enable=warning` read this program, and repair everything that they rightly report. The program contains five mistakes, and the tools find only three of them. Look for the other two yourself. Save the program as `ex3.c`. It should print `Ada, Ben, Cleo`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Joins the names with ", ". The caller frees the result. */
static char *join(const char *const names[], int count)
{
    size_t size = 0;
    char *result;

    for (int i = 0; i < count; i++) {
        size += strlen(names[i]) + 2;
    }
    result = malloc(size);
    for (int i = 0; i <= count - 1; i++) {
        strcat(result, names[i]);
        strcat(result, " ,");
    }
    return result;
}

int main(void)
{
    const char *const names[] = {"Ada", "Ben", "Cleo"};

    printf("%s\n", join(names, 3));
    return 0;
}
```

::: hint
What does `strcat` need in `result` before the first call? And what if `malloc` fails?
:::

::: hint
Who frees the memory? And how many commas belong between three names? How many characters does the finished text have, with the end mark?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Joins the names with ", ". The caller frees the result.
   NULL if there is no memory. */
static char *join(const char *const names[], int count)
{
    size_t size = 1;                    /* for the end mark */

    for (int i = 0; i < count; i++) {
        size += strlen(names[i]) + 2;
    }

    char *result = malloc(size);

    if (result == NULL) {
        return NULL;
    }
    result[0] = '\0';
    for (int i = 0; i < count; i++) {
        if (i > 0) {
            strcat(result, ", ");
        }
        strcat(result, names[i]);
    }
    return result;
}

int main(void)
{
    const char *const names[] = {"Ada", "Ben", "Cleo"};
    char *text = join(names, 3);

    if (text == NULL) {
        fprintf(stderr, "no memory\n");
        return EXIT_FAILURE;
    }
    printf("%s\n", text);
    free(text);
    return EXIT_SUCCESS;
}
```

```output for=ex3.c
Ada, Ben, Cleo
```

The tools find three: no check of `malloc`, no start value for `strcat`, and no `free`. They do not find these two:

- The size was one too small. Each name got two more characters, and nobody counted the end mark. AddressSanitizer would have found this while the program is running.
- The commas are in the wrong place, and there is one too many. This is a mistake of *meaning*. For that, one needs a test, or a human.
:::
:::

::: exercise 4 From an empty file
A tool prints hundreds of messages. You want to begin with the most common kind. Write `ex4.c`. It reads messages from the standard input that end with the name of a rule in square brackets, for example `notes.c:25: error: Resource leak: file [resourceLeak]`. It prints how often each rule occurs, the most common first. With equal numbers, the one that came first stands in front:

```
2 nullPointer
1 resourceLeak
```

- The name of the rule is what stands in the *last* pair of square brackets, and the line must end with `]`. All other lines are ignored.
- At most 100 rules, with names of at most 59 characters.
- If not a single line has the name of a rule, print `clean`, and hand back 0. Otherwise, hand back 1.

::: hint
`strrchr(line, '[')` finds the last opening bracket.
:::

::: hint
`qsort` does not keep the order of equal elements. So also store when a rule came for the first time, and compare that second.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" exit=1 input="notes.c:25: error: Resource leak: file [resourceLeak]\nnotes.c:21: warning: possible null pointer: n [nullPointer]\nnote: see list[3] for more\nnotes.c:22: warning: possible null pointer: n [nullPointer]\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_RULES = 100, NAME_SIZE = 60 };

struct rule {
    char name[NAME_SIZE];
    int count;
    int first;                  /* its place in the order of appearance */
};

static int compare(const void *a, const void *b)
{
    const struct rule *x = a;
    const struct rule *y = b;

    if (x->count != y->count) {
        return (x->count < y->count) - (x->count > y->count);
    }
    return (x->first > y->first) - (x->first < y->first);
}

/* Copies the name between the last brackets. false if there is none. */
static bool find_name(const char *line, char name[NAME_SIZE])
{
    const char *open = strrchr(line, '[');
    size_t length = strlen(line);

    if (open == NULL || line[length - 1] != ']') {
        return false;
    }

    int written = snprintf(name, NAME_SIZE, "%.*s",
                           (int)(line + length - open) - 2, open + 1);

    return written > 0 && written < NAME_SIZE;
}

static int count_rule(struct rule *rules, int used, const char *name)
{
    for (int i = 0; i < used; i++) {
        if (strcmp(rules[i].name, name) == 0) {
            rules[i].count++;
            return used;
        }
    }
    if (used < MAX_RULES) {
        strcpy(rules[used].name, name);
        rules[used].count = 1;
        rules[used].first = used;
        used++;
    }
    return used;
}

int main(void)
{
    static struct rule rules[MAX_RULES];
    char line[1000] = "";
    int used = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[NAME_SIZE] = "";

        line[strcspn(line, "\n")] = '\0';
        if (find_name(line, name)) {
            used = count_rule(rules, used, name);
        }
    }
    if (used == 0) {
        printf("clean\n");
        return 0;
    }
    qsort(rules, (size_t)used, sizeof rules[0], compare);
    for (int i = 0; i < used; i++) {
        printf("%d %s\n", rules[i].count, rules[i].name);
    }
    return 1;
}
```

```output for=ex4.c
notes.c:25: error: Resource leak: file [resourceLeak]
notes.c:21: warning: possible null pointer: n [nullPointer]
note: see list[3] for more
notes.c:22: warning: possible null pointer: n [nullPointer]
2 nullPointer
1 resourceLeak
```

```output for=ex4.c input="all quiet\n" exit=0
all quiet
clean
```

Begin with the rule at the top, and with *one* example of it. Often, a single change repairs twenty messages.
:::
:::

::: challenge 5 Following two ways
Write a tiny analyser. It checks for one function whether everything that is opened is closed again, on *every* way. The input is one line with these characters:

- `o` opens a file, `c` closes it.
- `(` and `)` enclose the body of an `if`. It is carried out, or it is not.
- `r` is a `return`: this way ends here.
- The end of the line is also the end of the function.

There is only one file. For each way through the function, there are three possible mistakes: `leak` (the way ends, and the file is open), `closed twice` (a `c` without an open file), and `opened twice`. Write `ex5.c`, which prints each kind that is possible on at least one way, one per line and in this order, or `fine`:

```
o(r)c
```

gives `leak`: if the `if` is carried out, the function returns without closing.

`o(cr)c` gives `fine`, and `o(c)c` gives `closed twice`. After a mistake, the way goes on as if nothing had happened: after a second `c`, the file is closed, and after a second `o`, it is open. The brackets may be nested, and are always right. A line has at most 199 characters.

::: hint
Do not follow the single ways. Keep a set of *states* in which the program can be at this place: "file closed", "file open". At most both are possible at the same time.
:::

::: hint
At `(`, remember the states from before. In the body, a `return` makes the set empty. At `)`, both come together: those from the end of the body, and those that have skipped it. A function that calls itself fits well for the brackets.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="o(r)c\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* In which states can the program be here? Both are possible at once. */
struct states {
    bool closed;
    bool open;
};

struct findings {
    bool leak;
    bool closed_twice;
    bool opened_twice;
};

static void end_of_way(struct states s, struct findings *f)
{
    f->leak = f->leak || s.open;
}

/* Goes on to the closing bracket or to the end, and moves *text there. */
static struct states follow(const char **text, struct states s,
                            struct findings *f)
{
    while (**text != '\0' && **text != ')') {
        char c = **text;

        (*text)++;
        if (c == 'o') {
            f->opened_twice = f->opened_twice || s.open;
            s.open = s.open || s.closed;
            s.closed = false;
        } else if (c == 'c') {
            f->closed_twice = f->closed_twice || s.closed;
            s.closed = s.open || s.closed;
            s.open = false;
        } else if (c == 'r') {
            end_of_way(s, f);
            s = (struct states){false, false};
        } else if (c == '(') {
            struct states inside = follow(text, s, f);

            s.closed = s.closed || inside.closed;
            s.open = s.open || inside.open;
            if (**text == ')') {
                (*text)++;
            }
        }
    }
    return s;
}

int main(void)
{
    char line[200] = "";
    const char *text = line;
    struct findings f = {false, false, false};

    if (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
    }
    end_of_way(follow(&text, (struct states){.closed = true}, &f), &f);
    if (f.leak) {
        printf("leak\n");
    }
    if (f.closed_twice) {
        printf("closed twice\n");
    }
    if (f.opened_twice) {
        printf("opened twice\n");
    }
    if (!f.leak && !f.closed_twice && !f.opened_twice) {
        printf("fine\n");
    }
    return 0;
}
```

```output for=ex5.c
o(r)c
leak
```

```output for=ex5.c input="o(cr)c\n"
o(cr)c
fine
```

```output for=ex5.c input="o(c)c\n"
o(c)c
closed twice
```

```output for=ex5.c input="(o(r)(o))c\n"
(o(r)(o))c
leak
closed twice
opened twice
```

With 20 `if`s, there are a million ways. But there are never more than two states at the same time. Real analysers use this trick as well: they bring ways together again. The price is a loss of knowledge. For `if (x) open(); ... if (x) close();`, our analyser reports a leak and a double close, because it no longer knows that both conditions are the same. This is a false alarm, and now you know how it comes about.
:::
:::

## Quiz [Core]

```quiz
Q: What can static analysis do that no test can?
- [ ] Check whether the result is right :: For that, it would have to know what the program is for.
- [x] Look at ways that are practically never taken :: Yes, such as "the second `malloc` fails".
- [ ] Prove that a program has no mistakes :: For ordinary C programs, no usual tool does this.
why: It reads, and does not wait until something happens.

Q: A tool reports a leak. You are sure that this way is impossible. What do you do first?
- [ ] Silence the message :: Only after you have made sure.
- [x] Write down in one sentence why the way is impossible :: Yes. If you succeed, make it visible in the code, or silence it with exactly this sentence.
- [ ] Switch off the rule :: Then the next real leak also stays unnoticed.
why: Many "false alarms" turn out to be real while one is explaining them.

Q: Why does one use several tools?
- [ ] To be able to choose the nicest message :: This is not the point.
- [x] Each one has other rules, and overlooks other things :: Yes. In our file, no single one found all three mistakes.
- [ ] Because each one works only on certain days :: Hardly.
why: Two different readers see more than one who reads twice.

Q: `note_average(struct note *n)` was changed to `const struct note *n`. What was the advantage?
- [x] The typo `n->lines = 0` becomes an error of the compiler :: Yes. What is forbidden need not be searched for.
- [ ] The function becomes faster :: This does not change the speed.
- [ ] The analysis is no longer necessary :: It still finds other things.
why: Tell the compiler as much as you know.

Q: You use such a tool for the first time in an old project. It prints 4000 messages. What is a good beginning?
- [ ] Repair all of them this week :: You would give up, or repair carelessly.
- [ ] Switch the tool off again :: Then there will be 4100 next year.
- [x] Switch on only a few certain rules, bring them to zero, and keep them there :: Yes. Then add the next group.
why: Only a quiet tool is heard when it says something.
```

## Summary [Core]

::: summary
- Static analysis reads the program without running it, and also sees the rare ways.
- `-Wall -Wextra` always. In addition `-fanalyzer`, `cppcheck` or `clang-tidy`: each one finds other things.
- Read messages with steps from the end: is this way possible?
- Repair the cause, and not the message. Silence false alarms at one place, with a reason.
- "No message" is the state that is worth keeping.
- The tools do not know what your program is for. That is what tests are for.

| To do this | Write this |
|---|---|
| analyser of GCC | `gcc -std=c17 -fanalyzer -c file.c` |
| cppcheck | `cppcheck --quiet --enable=warning file.c` |
| clang-tidy | `clang-tidy file.c -checks='-*,clang-analyzer-*,bugprone-*' -- -std=c17` |
| ... with CMake | `clang-tidy -p build file.c` |
| while building | `CMAKE_C_CPPCHECK`, `CMAKE_C_CLANG_TIDY` |
| silence one line | `/* NOLINTNEXTLINE(rule) reason */` |
| the result must not be ignored | `__attribute__((warn_unused_result))` |
:::

These tools read. The sanitizers and Valgrind watch the program while it runs. You have used them for a long time. In the next chapter, you look at their reports more closely, and at the question that comes up each time: which tool finds which mistake?
