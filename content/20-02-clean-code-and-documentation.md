# Clean code and documentation

This function has worked for years without a single mistake. What does it calculate?

```c file=old.c part flags="-Wconversion -Wshadow"
int calc(int t, int d, int f);

int calc(int t, int d, int f)
{
    int x = 0;
    if (f == 0) {
        if (t > 15) {
            if (d == 6 || d == 7) {
                x = 500;
            } else {
                x = (t - 15 + 29) / 30 * 80;
                if (x > 1200)
                    x = 1200;
            }
        }
    }
    return x;
}
```

You can follow every line. And still, you probably do not know what it is for. Now a colleague comes with a small wish: "From now on, Sundays are free. Can you change that? It should take five minutes."

Which number is Sunday, 6 or 7? Or does the week begin with 0? What is 500? What happens if `f` is not 0? You will spend an hour finding out, and then be afraid to touch it.

The function calculates the price of a car park, in cents. `t` is the time in minutes, `d` the day of the week, and `f` says whether somebody lives in the street and parks for free. With this one sentence, everything becomes easy. It just is not written anywhere.

::: goals
- Recognise what makes code hard to change, and give it better names and shapes
- Change working code in small steps, and prove that it still does the same
- Let `clang-format` do the layout
- Document a header, so that nobody has to read the source
- Know which text belongs where: name, comment, header, README
:::

## Clean means: easy to change [Core]

A program is written once, but read many times. Before every change, somebody has to understand it. So **clean code** is not beautiful code. It is code that the next person can change *safely and without fear*.

Here is the same calculation again:

```c file=parking.h
#ifndef PARKING_H
#define PARKING_H

#include <stdbool.h>

enum weekday { MONDAY = 1, TUESDAY, WEDNESDAY, THURSDAY, FRIDAY, SATURDAY, SUNDAY };

/* The price in cents for parking on one day. */
int parking_price_cents(int minutes, enum weekday day, bool is_resident);

#endif
```

```c file=parking.c part flags="-Wconversion -Wshadow"
#include "parking.h"

#define FREE_MINUTES          15    /* enough to bring a child to school */
#define HALF_HOUR_CENTS       80
#define DAY_MAXIMUM_CENTS   1200
#define WEEKEND_CENTS        500    /* the whole day, however long */

static bool is_weekend(enum weekday day)
{
    return day == SATURDAY || day == SUNDAY;
}

/* A half hour that has begun counts in full. */
static int started_half_hours(int minutes)
{
    return (minutes + 29) / 30;
}

int parking_price_cents(int minutes, enum weekday day, bool is_resident)
{
    if (is_resident || minutes <= FREE_MINUTES) {
        return 0;
    }
    if (is_weekend(day)) {
        return WEEKEND_CENTS;
    }

    int price = started_half_hours(minutes - FREE_MINUTES) * HALF_HOUR_CENTS;

    return price < DAY_MAXIMUM_CENTS ? price : DAY_MAXIMUM_CENTS;
}
```

This version is longer. But now try the wish of the colleague: "Sundays are free." It is one more special case, so it belongs to the others at the top, before the weekend: `if (day == SUNDAY) return 0;`. (We will add it later. There is a reason for this.) What has changed?

| Before | After | Why |
|---|---|---|
| `calc` | `parking_price_cents` | the name says *what* comes back, and in which unit |
| `t`, `d`, `f` | `minutes`, `day`, `is_resident` | whoever reads the prototype knows what to pass |
| `6`, `7` | `SATURDAY`, `SUNDAY` | nobody has to guess how the week is counted |
| `500`, `1200`, `80` | names at the top | next year's prices are changed in *one* place |
| three `if` inside each other | special cases first, each with a `return` | after them, only the normal case is left to think about |
| `(t - 15 + 29) / 30` | a function with a name and one comment | nobody has to decode the formula |

(Why 29? A division of whole numbers cuts off the rest. 31 minutes would give 31 / 30 = 1 half hour. With 29 added, 60 / 30 = 2. And exactly 30 minutes stay at 59 / 30 = 1.)

The special cases at the beginning have a name: **guard clauses**. Like a guard at the door, they send away everybody who does not belong inside. What comes after them does not need an `else`, and is not indented.

::: mental-model A shared kitchen
In your own kitchen, you find everything in the dark, even if the salt is in a tin labelled "coffee". You know that. In a kitchen used by ten people, each tin needs the right label, each pan has its place, and things that nobody uses are thrown away. This is not for beauty. It is so that a stranger can cook there today, without asking and without putting salt into the coffee.

You are a stranger yourself, in code that you wrote a year ago.

**Where this breaks down:** a wrong label on a tin is noticed at the first sip. A wrong comment in a program can stay there for years, because the compiler never tastes it.
:::

### Names that carry the unit

The most expensive missing word is often the unit. In [How to think through a problem](01-07-how-to-think-through-a-problem.md), a space probe was lost because one side calculated in pounds and the other in newtons. So write it into the name: `timeout_ms`, `length_bytes`, `price_cents`, `voltage_mv`. Then a line such as `wait_ms(timeout_s)` looks wrong as soon as you read it.

And three simple rules for the rest:

- **A function that does something has a verb:** `log_close`, `valve_open`. A function that answers yes or no reads like a question: `is_weekend`, `has_space`.
- **The further away a name is used, the more it must say.** `i` is perfect in a loop of three lines, because you see everything at once. A name that is used in ten files must explain itself.
- **One word for one thing.** If it is `remove` here, `delete` there and `erase` in the third file, the reader looks for a difference that does not exist.

## Change without breaking [Core]

How do you get from the old function to the new one without a new mistake? Changing the inside of a program while its behaviour stays the same is called **refactoring**. It has one iron rule: *first a test, then small steps.*

Often there are no tests for old code, and nobody knows exactly what it should do. But there is a simple way out. You do not need to know what is *right*. You only need to know what it does *today*. So keep the old function for a while, change a *copy* of it, and compare the two after every small step. A small step is, for example: rename one parameter. Give one number a name. Move one special case to the top. Here is the comparison:

```c file=compare.c with="old.c parking.c" flags="-Wconversion -Wshadow"
#include <stdio.h>

#include "parking.h"

int calc(int t, int d, int f);          /* the old one, only for this test */

int main(void)
{
    int compared = 0;
    int different = 0;

    for (int minutes = 0; minutes <= 24 * 60; minutes++) {
        for (int day = 1; day <= 7; day++) {
            for (int resident = 0; resident <= 1; resident++) {
                int before = calc(minutes, day, resident);
                int after = parking_price_cents(minutes, (enum weekday)day, resident == 1);

                compared++;
                if (before != after) {
                    different++;
                    printf("%d min, day %d, resident %d: %d, now %d\n",
                           minutes, day, resident, before, after);
                }
            }
        }
    }
    printf("%d compared, %d different\n", compared, different);
    return different == 0 ? 0 : 1;
}
```

```output for=compare.c
20174 compared, 0 different
```

There are only 1441 minutes, 7 days and 2 kinds of people. So the test can try *all* of them. Now you know, and do not only hope, that both do the same. (With larger ranges, one takes the borders and many random values, as in [Unit testing](12-05-unit-testing.md).)

After that, delete the old function, and with it this comparison. But do not stay without a test: write down a few of the results as normal unit tests, for example `CHECK_INT(80, parking_price_cents(30, MONDAY, false))`. And only *then* fulfil the wish with the Sundays, as a separate step, with a test of its own. If something goes wrong, you know which of the two it was.

```flow alt="Refactoring: write a test that shows today's behaviour, change one small thing, run the test. If it still passes, commit and take the next step. If not, go back."
Test for today's behaviour -> Change one small thing -> Test still passes?
Test still passes? -yes-> Commit, next small thing [good]
Test still passes? -no-> Undo it, smaller step [bad]
```

```quiz
Q: You are correcting a mistake in a file, and notice that its names are terrible. What do you do?
- [ ] Correct the mistake and all names in one commit :: Then nobody can find the one important line among 300 changed ones.
- [x] Two commits: one that only renames, and one that only corrects :: Yes. Each can be checked, and undone, by itself.
- [ ] Leave the names, they work :: Possible if you are in a hurry. But the next person will stumble over them again.
why: Never mix a change of the behaviour with a change of the form.
```

## Let a tool do the layout [Core]

Tabs or spaces? The brace on its own line or not? People can argue about this for years, and it does not matter. What matters is that it is the same *everywhere*. This is work for a machine. The tool for it is **clang-format**. (On Ubuntu: `sudo apt install clang-format`.) Here is a file that several people have worked on in a hurry:

```c file=messy.c build-only
#include <stdio.h>
static int area(int w,int h) {
  int a=w*h;
      return a ; }

int main( void )
{
	int w=3,h=4;
	if(w<h) printf("%d x %d is %d, and this line is really much longer than it should be\n",w,h,area(w,h));
	return 0;
}
```

The rules stand in a file with the name `.clang-format`, in the topmost folder of the project:

```yaml file=.clang-format
BasedOnStyle: LLVM
IndentWidth: 4
ColumnLimit: 90
BreakBeforeBraces: Linux
AllowShortFunctionsOnASingleLine: None
AlignConsecutiveMacros: Consecutive
```

One starts from a finished style (here that of the LLVM project), and changes only what one wants to be different. `BreakBeforeBraces: Linux` means: the brace of a function on its own line, all others at the end of the line. The other lines mean: indent by 4 spaces, at most 90 characters in a line, no function on a single line, and the values of `#define`s that follow each other stand below each other. This is nearly the style of this book.

```console needs="clang-format"
$ clang-format messy.c
#include <stdio.h>
static int area(int w, int h)
{
    int a = w * h;
    return a;
}

int main(void)
{
    int w = 3, h = 4;
    if (w < h)
        printf("%d x %d is %d, and this line is really much longer than it should be\n",
               w, h, area(w, h));
    return 0;
}
```

Without an option, the tool only prints the result. It changes nothing in the file. `-i` ("in place") writes it back:

```console needs="clang-format" continue
$ clang-format -i messy.c
$ clang-format --dry-run -Werror messy.c && echo "the layout is right"
the layout is right
$ sed -i 's/return a;/return  a ;/' messy.c
$ clang-format --dry-run -Werror messy.c
messy.c:5:11: error: code should be clang-formatted [-Wclang-format-violations]
    return  a ;
          ^
messy.c:5:14: error: code should be clang-formatted [-Wclang-format-violations]
    return  a ;
             ^
```

The first message is about the two spaces behind `return`, and the second about the one in front of the `;`. `--dry-run -Werror` is the form for an automatic check: it changes nothing, but reports every place, and fails. Your editor can do it each time you save. In VS Code, the setting is called "Format On Save".

What does clang-format *not* do? It does not change names, and it does not divide functions. A bad program is afterwards a bad program with a neat layout.

::: tip Tables that you have aligned by hand
Sometimes, you have ordered a table so that one sees something in it. Then switch the tool off for these lines:

```c
/* clang-format off */
static const int turn[4][2] = {
    { 0, -1},       /* up    */
    { 1,  0},       /* right */
    { 0,  1},       /* down  */
    {-1,  0},       /* left  */
};
/* clang-format on */
```
:::

::: mistake Everything in a new layout, in the middle of the work
**What you see:** somebody switches on clang-format in an old project, together with a small correction. The commit has 9,000 changed lines. Nobody can check it any more. And `git blame`, which shows who wrote a line and why, now shows the same name for every line.

**Why:** the layout and the work were mixed.

**How to avoid it:** one commit that changes *only* the layout, on a day when nobody has open work. Write the hash of this commit into a file, usually called `.git-blame-ignore-revs` ("revisions to ignore"), and commit this file, too. With `git blame --ignore-revs-file .git-blame-ignore-revs`, Git then skips the layout commit, and shows who wrote the line before it. Or format only the lines that you touch anyway: after `git add`, the command `git clang-format` does this.
:::

## Which text belongs where? [Core]

"This code needs more comments" is often the wrong conclusion. There are five places for an explanation, and each has its own task:

| Place | Answers | Example |
|---|---|---|
| **name** | what is this? | `timeout_ms` |
| **comment in the code** | *why* is it like this? | `/* the sensor needs 20 ms after power-on (data sheet, 4.2) */` |
| **header file** | how do I use this, without reading the source? | "Returns -1 if the queue is full." |
| **README** | what is this project, and how do I start it? | three commands from download to the first run |
| **commit message** | why was it *changed*? | "Wait 20 ms: the first value was wrong in the cold" |

If you want to write a comment, first ask whether a better name would make it unnecessary. Then take the name. A name is repeated at every use, and it cannot be forgotten when the code changes.

In a comment, do not repeat the code. Say what the code *cannot* say:

```c
count++;                /* add 1 to count */                  /* useless */
count++;                /* the header line also counts */     /* good */
```

The most valuable comments are those that stop somebody from "improving" something: "Do not sort this list: the order is the order of the pins on the connector."

::: mistake The comment that lies
```c file=lies.c broken
/* BROKEN - do not copy */
#include <stdio.h>

/* Returns the average temperature, or -1 if there are no values. */
static int average(const int *values, int count)
{
    if (count == 0) {
        return 0;
    }

    int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += values[i];
    }
    return sum / count;
}

int main(void)
{
    int nothing[1] = {0};
    int result = average(nothing, 0);

    if (result == -1) {
        printf("no values yet\n");
    } else {
        printf("average %d degrees, heating on\n", result);
    }
    return 0;
}
```

```output for=lies.c
average 0 degrees, heating on
```

**What you see:** the heating is switched on, although there is no value at all.

**Why:** at some time, the function was changed from -1 to 0. The comment stayed. The caller has relied on the comment, and nobody can blame them. No tool warns, because the compiler does not read comments. (By the way, -1 was a bad choice, too: it is a possible temperature.)

**Fixed:** the answer "there is no value" gets a place of its own.

```c
/* Returns false if there are no values. Then *result is unchanged. */
static bool average(const int *values, int count, int *result);

    if (!average(nothing, 0, &result)) {
        printf("no values yet\n");
    }
```

Now even the *type* says that there may be no result. A type cannot become out of date, because the compiler reads it.

**How to avoid it:** whoever changes a function also reads the comment above it. Keep comments next to the code that they describe. And what can be expressed in a name, a type or an `assert`, does not belong in a comment.
:::

## Documenting a header with Doxygen [Core]

The header is the contract between the one who writes a module and those who use it. For each function, it should answer the questions that the prototype leaves open:

- What does it do, in one sentence?
- Which **values** are allowed, and in which **unit**?
- What comes back if something goes **wrong**?
- Who **owns** the memory behind a pointer? May it be `NULL`?
- May it be called from an **interrupt**, or from several threads?

If one writes these answers in a fixed form, a tool can make a website out of them. The best known one for C is **Doxygen**. The form is a comment that begins with two stars, and some words with `@`:

```c file=queue.h
#ifndef QUEUE_H
#define QUEUE_H

/**
 * @file
 * @brief A small queue for measured values, without malloc.
 */

#include <stdbool.h>

#define QUEUE_SIZE 8

/** One queue. Set it to {0} before the first use. */
struct queue {
    int values[QUEUE_SIZE]; /**< tenths of a degree */
    int first;              /**< index of the oldest value */
    int count;              /**< how many are stored, 0 to QUEUE_SIZE */
};

/**
 * @brief Puts a value at the end.
 *
 * Never waits. Not safe if an interrupt uses the same queue: switch interrupts
 * off around the call.
 *
 * @param q      the queue, not NULL
 * @param value  temperature in tenths of a degree
 * @return true if there was room. If false, the value is lost and the queue unchanged.
 */
bool queue_put(struct queue *q, int value);

/**
 * @brief Takes the oldest value.
 *
 * @param      q      the queue, not NULL
 * @param[out] value  the value. Unchanged if the queue is empty.
 * @return true if there was a value
 * @see queue_put
 */
bool queue_take(struct queue *q, int *value);

#endif
```

| Word | Meaning |
|---|---|
| `/** ... */` | a comment for Doxygen. It stands *in front of* the thing |
| `/**< ... */` | the same, but it stands *behind* it on the same line |
| `@brief` | one sentence for the overview |
| `@param name`, `@param[out] name` | a parameter. `[out]`: the function writes there |
| `@return` | what comes back, above all in case of failure |
| `@see`, `@note`, `@warning` | a link, a note, a warning |
| `@file` | this comment is about the whole file |

(`\brief` in place of `@brief` is the same.) Look at what the comments do *not* say: how the queue works inside. Whoever only wants to use it does not need this, and it may change tomorrow.

The website is made like this. (On Ubuntu: `sudo apt install doxygen`.)

```console not-tested="Doxygen is not installed on the computer on which this book was tested"
$ doxygen -g                    # writes a file Doxyfile with all settings
$ doxygen                       # reads it, and writes html/index.html
```

In the `Doxyfile`, four settings are enough at the beginning: `PROJECT_NAME`, `INPUT = include README.md` (what it should read: here the folder `include` and one file), `OPTIMIZE_OUTPUT_FOR_C = YES` and `WARN_NO_PARAMDOC = YES`. The last one reports parameters without a description.

A description can also be *checked*. Clang, another compiler for C, has a warning for this, `-Wdocumentation`. clang-tidy contains this compiler, and so it knows the warning, too. Behind the `--` stand the options for the compiler, and `-xc` says that the header is C and not C++. Here, somebody has renamed a parameter, and forgotten the comment:

```console needs="clang-tidy" match="parameter 'value' not found"
$ sed 's/bool queue_put(struct queue \*q, int value)/bool queue_put(struct queue *q, int tenths)/' queue.h > renamed.h
$ clang-tidy --quiet renamed.h -- -xc -std=c17 -Wdocumentation 2>/dev/null
~/20-02-clean-code-and-documentation/renamed.h:26:11: warning: parameter 'value' not found in the function declaration [clang-diagnostic-documentation]
   26 |  * @param value  temperature in tenths of a degree
      |           ^~~~~
~/20-02-clean-code-and-documentation/renamed.h:26:11: note: did you mean 'tenths'?
   26 |  * @param value  temperature in tenths of a degree
      |           ^~~~~
      |           tenths
```

So at least the names cannot lie any more. Whether the sentence behind them is true, no tool can tell.

::: in-firmware What only you know
In firmware, there is knowledge that stands in no code: why the wait is exactly 20 ms, on which page of the manual the register is described, which mistake of the chip is avoided here. Write the source next to it: "reference manual, 9.2.1" or "errata sheet, 2.14" (the maker's list of known mistakes of the chip). In three years, there will be a new version of the chip. Then somebody has to decide whether the strange line is still needed. Without your comment, nobody will dare to delete it.
:::

## The first five minutes: README [Core]

Whoever opens your project for the first time reads one file: `README.md`. It decides whether they stay. It needs only a few parts:

```text file=README.md
# parking

Calculates parking fees. A library in C17 without dependencies, and a small program.

## Start

    cmake -B build
    cmake --build build
    ./build/parking 90 monday       # prints: 240 cents

## Where is what?

- `src/parking.c`: the rules and prices. Changes every year.
- `src/main.c`: only reads the arguments.
- `test/`: run `ctest --test-dir build`.

## Good to know

- All prices are in cents, never in `double`.
- One day at most. Longer parking is divided by the caller.
```

The best test for it: give it to somebody who does not know the project, and say nothing. Every question that they ask is a missing sentence.

There is one more kind of text that is rarely written, and later badly missed: *why did we decide it like this?* A short file with a date is enough: "3 March: prices in cents and not in `double`, because 0.1 cannot be stored exactly. We also considered a fixed-point type, but nobody needed it." Without it, the same discussion starts again every year.

::: fun-fact Unreadable on purpose
In 1984, Landon Curt Noll and Larry Bassel were correcting mistakes in programs that others had written. One of these programs was the shell of Unix, the program that reads your commands in the terminal. Its author had used macros to make C look like another language. They were so upset by what they saw that they started a contest: who writes the *worst* C program that still works? The International Obfuscated C Code Contest still exists.

The winner of the first year, by Sjoerd Mullender and Robbert van Renesse, hardly contained any C. Its `main` was not a function, but an array of numbers. The numbers were machine code: a program starts by jumping to the address with the name `main`, and nobody checks whether a function or an array is there. (Today, this would crash, because data may not be carried out.) They fitted two different kinds of computers of that time, and let a smiley, `:-)`, walk across the screen.

The programs of this contest are full of brilliant ideas, and worth looking at. They show what C allows. Whoever has tried to understand one of them for an evening never again asks why a program should have good names.
:::

## More mistakes [Core]

- **Old code that nobody needs.** Thirty lines behind `//`, "maybe we need this again". Git keeps everything, so delete them. Old functions that are still *compiled*, but never called, are worse. One day, somebody calls them by accident. In [CMake options](11-09-cmake-options-tests-presets.md), you read how such a function woke up after years, and cost a company more than 400 million dollars.
- **A `bool` whose meaning nobody sees:** `start(true, false, true)`. Better an enum, or a structure with names: `start(&(struct options){.verbose = true})`.
- **Functions that do two things:** `check_and_save`. Then nobody can check without saving.
- **Being too clever.** `x ^= y ^= x ^= y;` should exchange two values without a third variable. It is not faster than the normal way, everybody has to stop and think, and it is even undefined, because `x` is changed twice in one expression.
- **Rules for the sake of rules.** "No function longer than 20 lines" can cut a simple sequence of steps into ten pieces that one has to look for. The question is always: can it be understood more easily now?

::: wondering
**How long may a function be?** There is no number. A good sign is whether you can describe it in one sentence *without* the word "and". If you want to write a comment such as "now comes the second part", this second part probably wants to be a function.

**Do many small functions make the program slow?** Hardly. GCC puts small `static` functions directly into the caller (you know this from [Inline functions](09-06-inline-functions.md)). Write for people first, and [measure](07-08-virtual-memory-and-cache.md) if it is too slow.

**Should I clean up all my old programs now?** No. Clean where you have to change something anyway. There is an old rule from the scouts: leave the camp a little cleaner than you found it.
:::

## Measuring how tangled it is [Deeper]

In 1976, Thomas McCabe proposed a number for the difficulty of a function: count the decisions (`if`, loops, `case`, `&&`, `||`), and add 1. This is the **cyclomatic complexity**. For `calc`, it is 6: four `if`, one `||`, and 1. The larger it is, the more tests you need. A newer number, the **cognitive complexity**, tries to measure how hard something is to *read*. There, an `if` inside another `if` counts more than one that stands alone. clang-tidy can calculate this second number. With a limit of 5, it reports the old function, and not the new one:

```console needs="clang-tidy" match="function 'calc' has cognitive complexity of"
$ cat > rules.txt <<'END'
> Checks: '-*,readability-function-cognitive-complexity'
> CheckOptions:
>   readability-function-cognitive-complexity.Threshold: 5
>   readability-function-cognitive-complexity.DescribeBasicIncrements: false
> END
$ clang-tidy --quiet --config-file=rules.txt old.c parking.c -- -std=c17 2>/dev/null
~/20-02-clean-code-and-documentation/old.c:3:5: warning: function 'calc' has cognitive complexity of 12 (threshold 5) [readability-function-cognitive-complexity]
    3 | int calc(int t, int d, int f)
      |     ^
```

In real projects, the limit is usually 15 to 25. Use such a number as a thermometer, and not as a target. A long `switch` with 30 simple cases has a high number, and is still easy to read.

## A layout tool can change the program [Expert]

clang-format moves spaces and line breaks. For nearly all of C, they have no meaning. There are two exceptions.

**The order of the `#include` lines.** Many styles sort them (`SortIncludes`). For good headers, the order does not matter. But if a header secretly needs another one in front of it, the program suddenly does not compile. The mistake was there before: the header should include what it needs. If you cannot change this header, for example because it comes from a manufacturer, put an empty line between the two `#include`s. clang-format sorts only lines that follow each other directly.

**Macros that make a text out of their argument** with `#`. After clang-format, `CHECK(a+b)` becomes `CHECK(a + b)`. Then the message of the macro also contains `a + b`. This hardly ever does harm, but a test that compares the exact text would fail.

## Exercises [Core]

Save your answers in `my-work/20-02/`, and check them from there with
`python3 ../../tools/try.py 20-02 1`.

::: exercise 1 Predict, then give names
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

static int f(int a, int b)
{
    int r = 0;
    if (a >= 0) {
        if (a <= 100) {
            if (a >= b) {
                r = 1;
            } else {
                r = 2;
            }
        }
    }
    return r;
}

int main(void)
{
    printf("%d %d %d\n", f(70, 50), f(30, 50), f(120, 50));
    return 0;
}
```

```output for=ex1-start.c predict
1 2 0
```

The function judges an exam: `a` is the points, from 0 to 100, and `b` is the limit for passing. Rewrite it as `ex1.c`, with good names, an `enum` in place of 0, 1 and 2, and guard clauses in place of the nested `if`. `main` should call it with the same three pairs of numbers, and print the words:

```
passed failed invalid
```

::: hint
The guard: if the points are below 0 or above 100, return at once.
:::

::: hint
A second function can turn the enum into a word.
:::

::: solution
```c file=ex1.c flags="-Wconversion -Wshadow"
#include <stdio.h>

#define MAX_POINTS 100

enum result { RESULT_INVALID, RESULT_PASSED, RESULT_FAILED };

static enum result judge_exam(int points, int pass_limit)
{
    if (points < 0 || points > MAX_POINTS) {
        return RESULT_INVALID;
    }
    return points >= pass_limit ? RESULT_PASSED : RESULT_FAILED;
}

static const char *result_text(enum result result)
{
    switch (result) {
    case RESULT_INVALID: return "invalid";
    case RESULT_PASSED:  return "passed";
    case RESULT_FAILED:  return "failed";
    }
    return "?";
}

int main(void)
{
    printf("%s %s %s\n", result_text(judge_exam(70, 50)),
           result_text(judge_exam(30, 50)), result_text(judge_exam(120, 50)));
    return 0;
}
```

```output for=ex1.c
passed failed invalid
```
:::
:::

::: exercise 2 Complete the refactoring
The old function `ship` calculates what it costs to send a parcel, in cents. It works, and it must stay as it is. Complete `shipping_cents` so that it does the same, with guard clauses and without a nested `if`. The test compares both for all weights up to 40 kg. Save the program as `ex2.c`. It should print `160004 compared, 0 different`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>

/* old: g is the weight in grams, a: abroad, e: express */
static int ship(int g, int a, int e)
{
    int c = -1;
    if (g > 0) {
        if (g <= 31500) {
            if (g <= 2000) {
                c = 450;
            } else {
                if (g <= 10000) {
                    c = 850;
                } else {
                    c = 1650;
                }
            }
            if (a) {
                c = c * 2;
            }
            if (e) {
                c = c + 1000;
            }
        }
    }
    return c;
}

#define MAX_GRAMS        31500
#define SMALL_GRAMS       2000
#define MEDIUM_GRAMS     10000
#define EXPRESS_CENTS     1000
#define NOT_POSSIBLE      (-1)

/* The price without extras. */
static int basic_cents(int grams)
{
    /* your code here */
    return 0;
}

/* NOT_POSSIBLE if the weight is not from 1 to MAX_GRAMS. */
static int shipping_cents(int grams, bool is_abroad, bool is_express)
{
    /* your code here */
    return basic_cents(grams);
}

int main(void)
{
    int compared = 0;
    int different = 0;

    for (int grams = 0; grams <= 40000; grams++) {
        for (int extras = 0; extras < 4; extras++) {
            bool is_abroad = (extras & 1) != 0;
            bool is_express = (extras & 2) != 0;

            compared++;
            if (ship(grams, is_abroad, is_express)
                != shipping_cents(grams, is_abroad, is_express)) {
                different++;
            }
        }
    }
    printf("%d compared, %d different\n", compared, different);
    return different == 0 ? 0 : 1;
}
```

::: hint
`basic_cents` needs three `return`s. After the first two, no `else` is necessary.
:::

::: hint
In `shipping_cents`: first the guard for the weight. Then the price, then double it if abroad, and only then add the express. The order matters.
:::

::: solution
```c file=ex2.c flags="-Wconversion -Wshadow"
#include <stdbool.h>
#include <stdio.h>

/* old: g is the weight in grams, a: abroad, e: express */
static int ship(int g, int a, int e)
{
    int c = -1;
    if (g > 0) {
        if (g <= 31500) {
            if (g <= 2000) {
                c = 450;
            } else {
                if (g <= 10000) {
                    c = 850;
                } else {
                    c = 1650;
                }
            }
            if (a) {
                c = c * 2;
            }
            if (e) {
                c = c + 1000;
            }
        }
    }
    return c;
}

#define MAX_GRAMS        31500
#define SMALL_GRAMS       2000
#define MEDIUM_GRAMS     10000
#define EXPRESS_CENTS     1000
#define NOT_POSSIBLE      (-1)

/* The price without extras. */
static int basic_cents(int grams)
{
    if (grams <= SMALL_GRAMS) {
        return 450;
    }
    if (grams <= MEDIUM_GRAMS) {
        return 850;
    }
    return 1650;
}

/* NOT_POSSIBLE if the weight is not from 1 to MAX_GRAMS. */
static int shipping_cents(int grams, bool is_abroad, bool is_express)
{
    if (grams <= 0 || grams > MAX_GRAMS) {
        return NOT_POSSIBLE;
    }

    int cents = basic_cents(grams);

    if (is_abroad) {
        cents *= 2;
    }
    if (is_express) {
        cents += EXPRESS_CENTS;         /* not doubled abroad */
    }
    return cents;
}

int main(void)
{
    int compared = 0;
    int different = 0;

    for (int grams = 0; grams <= 40000; grams++) {
        for (int extras = 0; extras < 4; extras++) {
            bool is_abroad = (extras & 1) != 0;
            bool is_express = (extras & 2) != 0;

            compared++;
            if (ship(grams, is_abroad, is_express)
                != shipping_cents(grams, is_abroad, is_express)) {
                different++;
            }
        }
    }
    printf("%d compared, %d different\n", compared, different);
    return different == 0 ? 0 : 1;
}
```

```output for=ex2.c
160004 compared, 0 different
```

The comment "not doubled abroad" is worth its place. Otherwise, somebody will one day "tidy up" the order of the two lines.
:::
:::

::: exercise 3 Code and comment disagree
The comment describes exactly what the function should do, and it is right. The code differs from it in three points. Repair the *code*, and save it as `ex3.c`. It should print `All tests passed.`

```c file=ex3-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Copies a name and removes the spaces at its beginning.
 *
 * @param[out] target  receives the name. Always ends with '\0'.
 *                     Unchanged if the function returns false.
 * @param size    size of target in bytes, including the '\0'
 * @param source  the name, not NULL
 * @return true if the whole name fits. An empty name is allowed.
 */
static bool name_copy(char *target, size_t size, const char *source)
{
    if (*source == ' ') {
        source++;
    }
    strncpy(target, source, size);
    return strlen(source) <= size;
}

int main(void)
{
    char name[6] = "old";

    assert(name_copy(name, sizeof name, "   Ada"));
    assert(strcmp(name, "Ada") == 0);
    assert(name_copy(name, sizeof name, "Linus"));
    assert(strcmp(name, "Linus") == 0);
    assert(!name_copy(name, sizeof name, "Dennis"));
    assert(strcmp(name, "Linus") == 0);
    assert(name_copy(name, sizeof name, "  "));
    assert(strcmp(name, "") == 0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Go through the comment sentence by sentence. "the spaces": how many? "Unchanged if": in which order must one check and copy? "including the '\0'": does a name of 6 letters fit into 6 bytes?
:::

::: solution
```c file=ex3.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Copies a name and removes the spaces at its beginning.
 *
 * @param[out] target  receives the name. Always ends with '\0'.
 *                     Unchanged if the function returns false.
 * @param size    size of target in bytes, including the '\0'
 * @param source  the name, not NULL
 * @return true if the whole name fits. An empty name is allowed.
 */
static bool name_copy(char *target, size_t size, const char *source)
{
    while (*source == ' ') {
        source++;
    }

    size_t length = strlen(source);

    if (length >= size) {
        return false;
    }
    memcpy(target, source, length + 1);
    return true;
}

int main(void)
{
    char name[6] = "old";

    assert(name_copy(name, sizeof name, "   Ada"));
    assert(strcmp(name, "Ada") == 0);
    assert(name_copy(name, sizeof name, "Linus"));
    assert(strcmp(name, "Linus") == 0);
    assert(!name_copy(name, sizeof name, "Dennis"));
    assert(strcmp(name, "Linus") == 0);
    assert(name_copy(name, sizeof name, "  "));
    assert(strcmp(name, "") == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex3.c
All tests passed.
```

A precise comment is nearly a list of tests: each sentence in it has become one `assert`. (In a test program, calls inside of `assert` are all right, because nobody builds it with `NDEBUG`.)
:::
:::

::: exercise 4 From an empty file
Write a small checker for the layout, `ex4.c`. It reads a text from the standard input, and reports three things, each with the number of the line:

- a tab character anywhere in the line: `tab`
- spaces or tabs at the end of the line: `space at the end`
- more than 80 characters, without the new line: `too long (N)` with the real number

If a line has several problems, report them in this order. At the end, print the number of problems. Return 1 if there was at least one, and otherwise 0. No line is longer than 998 characters. For these three lines, where `<tab>` and `<space>` stand for the real characters:

```
int a;
<tab>int b;
int c;<space><space>
```

it prints:

```
2: tab
3: space at the end
2 problems
```

::: hint
Read with `fgets`, and cut off the new line: `line[strcspn(line, "\n")] = '\0';`. Then use `strchr` and `strlen`.
:::

::: solution
```c file=ex4.c input="int a;\n\tint b;\nint c;  \n" exit=1 flags="-Wconversion -Wshadow"
#include <stdio.h>
#include <string.h>

#define MAX_COLUMNS 80

/* Returns how many problems this line has. */
static int check_line(const char *line, int number)
{
    size_t length = strlen(line);
    int problems = 0;

    if (strchr(line, '\t') != NULL) {
        printf("%d: tab\n", number);
        problems++;
    }
    if (length > 0 && (line[length - 1] == ' ' || line[length - 1] == '\t')) {
        printf("%d: space at the end\n", number);
        problems++;
    }
    if (length > MAX_COLUMNS) {
        printf("%d: too long (%zu)\n", number, length);
        problems++;
    }
    return problems;
}

int main(void)
{
    char line[1000];
    int problems = 0;

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        line[strcspn(line, "\n")] = '\0';
        problems += check_line(line, number);
    }
    printf("%d problems\n", problems);
    return problems == 0 ? 0 : 1;
}
```

```output for=ex4.c stream=stdout
2: tab
3: space at the end
2 problems
```

```output for=ex4.c stream=stdout input="int a;\n\n" exit=0
0 problems
```

```output for=ex4.c stream=stdout input="aaaaaaaaaabbbbbbbbbbccccccccccddddddddddeeeeeeeeeeffffffffffgggggggggghhhhhhhhhhi\t\n" exit=1
1: tab
1: space at the end
1: too long (82)
3 problems
```
:::
:::

::: challenge 5 Who has no description?
Write `ex5.c`. It reads a header file from the standard input and names every function that has no comment for Doxygen. To keep it possible, there are simple rules for the input:

- A prototype begins in the first column with a letter, contains a `(`, and stands on one line that ends with `;`. Lines that begin with `typedef` are not functions.
- The name is the word directly in front of the first `(`.
- A function has a description if the last line above it that is *not empty* ends with `*/`, and this comment began with `/**` at the start of a line. A comment can have one or several lines.

For the header

```
/** Opens it. */
int door_open(int n);

int door_close(int n);
/* only for me */
const char *door_name(void);
/**
 * Counts.
 */
int door_count(void);
```

it prints:

```
4: door_close
6: door_name
2 of 4 without a description
```

The last line is always printed, also with `0 of 4`. The program returns 1 if at least one description is missing.

::: hint
Remember one thing from line to line: does a description end directly above? Every line that is not empty changes the answer.
:::

::: hint
Two `bool`s are enough: `inside` (we are in a comment that began with `/**`) and `described` (the last line that was not empty ended such a comment).
:::

::: hint
For the name: find the first `(`, and walk back as long as the characters are letters, digits or `_`.
:::

::: solution
```c file=ex5.c input="/** Opens it. */\nint door_open(int n);\n\nint door_close(int n);\n/* only for me */\nconst char *door_name(void);\n/**\n * Counts.\n */\nint door_count(void);\n" exit=1 flags="-Wconversion -Wshadow"
#include <ctype.h>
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

    return length >= end_length && strcmp(text + length - end_length, end) == 0;
}

static bool is_prototype(const char *line)
{
    return isalpha((unsigned char)line[0]) && strchr(line, '(') != NULL
        && ends_with(line, ";") && !starts_with(line, "typedef");
}

/* Prints the word in front of the first '('. */
static void print_name(const char *line)
{
    const char *end = strchr(line, '(');
    const char *start = end;

    while (start > line && (isalnum((unsigned char)start[-1]) || start[-1] == '_')) {
        start--;
    }
    printf("%.*s", (int)(end - start), start);
}

int main(void)
{
    char line[1000];
    bool inside = false;        /* in a comment that began with two stars */
    bool described = false;     /* such a comment has just ended */
    int functions = 0;
    int missing = 0;

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }
        if (is_prototype(line)) {
            functions++;
            if (!described) {
                missing++;
                printf("%d: ", number);
                print_name(line);
                printf("\n");
            }
        }
        if (starts_with(line, "/**")) {
            inside = true;
        }
        described = inside && ends_with(line, "*/");
        if (described) {
            inside = false;
        }
    }
    printf("%d of %d without a description\n", missing, functions);
    return missing == 0 ? 0 : 1;
}
```

```output for=ex5.c stream=stdout
4: door_close
6: door_name
2 of 4 without a description
```

```output for=ex5.c stream=stdout input="typedef int (*action)(void);\n/** Runs it. */\n\nvoid run(action a);\n" exit=0
0 of 1 without a description
```

In a real project, `WARN_IF_UNDOCUMENTED` of Doxygen does this for you, with a real parser for C. But for your own special rules, such a small tool is often written in half an hour.
:::
:::

## Quiz [Core]

```quiz
Q: What is the best sign of clean code?
- [ ] It is as short as possible :: The first `calc` was short, too.
- [x] Somebody else can change it safely :: Yes. Everything else serves this.
- [ ] Every line has a comment :: Then the reader has twice as much to read.
why: Code is read far more often than it is written.

Q: You want to rewrite an old function without tests. What comes first?
- [ ] Better names, they cannot break anything :: Even this can go wrong, for example if a macro uses the name.
- [ ] A complete new version :: How would you know that it does the same?
- [x] A test that records what the function does today :: Yes. Today's behaviour is the measure, even if it looks strange.
why: First a test, then small steps.

Q: Which comment is worth its place?
- [ ] `i++; /* next element */` :: The code says that already.
- [ ] `/* changed by Tom on 3 May */` :: Git knows this, and more exactly.
- [x] `/* 20 ms: the sensor needs this after power-on (data sheet 4.2) */` :: Yes. The code can never say this.
why: The code says what. The comment says why.

Q: What does clang-format improve?
- [x] Only the layout: spaces, line breaks, braces :: Yes. It ends the discussion, not the thinking.
- [ ] Names that are too short :: It never changes a name.
- [ ] Functions that are too long :: Dividing them is your work.
why: Give to the machine what the machine can do.

Q: Where do you write that a function may return `NULL`?
- [ ] Next to the `return` in the source file :: The user of the module does not read it there.
- [ ] In the README :: This is about the project as a whole.
- [x] In the header, above the prototype :: Yes. This is the contract with the caller.
why: The header must answer everything that the prototype leaves open.
```

## Summary [Core]

::: summary
- Clean code can be changed safely by somebody else.
- Names say what, with the unit. Numbers get names. Special cases first, each with a `return`.
- Refactoring: record today's behaviour in a test, take small steps, and never mix them with other changes.
- `clang-format` does the layout, everywhere the same. Change it in a commit of its own.
- Comments say *why*. A wrong comment is worse than none.
- The header is a contract: values, units, errors, ownership, interrupts.
- README: what it is, how to start it, what one must know.

| To do this | Write this |
|---|---|
| format a file | `clang-format -i file.c` |
| only check | `clang-format --dry-run -Werror file.c` |
| leave a table alone | `/* clang-format off */` ... `/* clang-format on */` |
| describe a function | `/** @brief ... @param x ... @return ... */` |
| describe a member | `int count; /**< 0 to 8 */` |
| build the website | `doxygen -g`, then `doxygen` |
| skip a layout commit | `git blame --ignore-revs-file FILE` |
:::

Your code is now easy to read. But there are readers who look at it with quite different eyes: they search for the one place where an input was not checked. The next chapter is about them.
