# Designing modules

A weather station. Two teams have split the same program into files. This is the first division:

- `input.c`: all functions that read something
- `calculate.c`: all functions that calculate something
- `output.c`: all functions that print something
- `globals.h`: the variables that everybody needs

And this is the second one:

- `sensor.c`: everything about the sensor
- `history.c`: everything about the stored values
- `display.c`: everything about the display

Both work. Both have about the same number of files. Now the boss comes in: "The new sensor delivers the temperature in Fahrenheit, and as text." How many files does the first team have to touch? And the second one?

The first division follows the *steps* of the program. The value of the sensor lies in a global variable, just as the sensor delivers it. So a new sensor changes how one reads (`input.c`), how one converts (`calculate.c`), and the type of the variable (`globals.h`). If `output.c` uses this variable as well, it has to change, too.

The second one follows the *things* and their secrets. Only `sensor.c` knows what the sensor delivers. It converts the value to degrees Celsius at once, and the others get a normal number. One file.

No compiler reports a bad division. You only notice it when something changes. And something always changes.

::: goals
- Judge a division into modules by two questions
- Write a header file that is easy to use and hard to misuse
- Decide who owns the memory, and say it in the interface
- Recognise when a module should be split, or two should be joined
:::

## Two questions [Core]

**How much do the parts of a module belong together?** This is called **cohesion**. A module with high cohesion can be described in one sentence without "and": "keeps the last few readings". A module `utils.c` with a random number, a date conversion and a sorting function has none.

**How much does a module have to know about others?** This is called **coupling**. Low coupling: `display.c` gets a number and shows it. High coupling: `display.c` reads the global variable of the sensor, and knows that -999 means "broken".

The goal is always the same: **high cohesion, low coupling.** What belongs together is close together. What is apart knows as little as possible about each other.

There is a simple test for it. Ask for each decision in your program that could *change*: how many files must I touch?

| What changes | How many files should it be? |
|---|---|
| a different sensor | 1: `sensor.c` |
| 8 stored values in place of 4 | 1 module: `history` |
| readings in a file in place of an array | 1 module: `history` |
| the display gets a second line | 1: `display.c` |
| something completely new, for example a warning of frost | 2: the new module, and the place that calls it |

So one does not cut along the steps of the program, but **around the secrets**. Each module has *one* decision that is nobody else's business. This is called **information hiding**, and you know the means for it already: `static`, opaque types, and a header file that says only what is necessary.

::: mental-model The kitchen appliances
A toaster has a lever and a dial. How it heats inside, you do not know, and you do not have to. If you buy a new one, the bread stays the same, and so do the table and the plug.

Now imagine an appliance in which the toaster, the coffee machine and the light share one common heating wire. As long as everything works, it is even cheaper. But if you want to have a different toaster, you must rebuild the kitchen.

The lever, the dial and the plug are the interface. The heating wire is the secret.

**Where this breaks down:** an appliance that you buy is finished. Your modules, you build yourself, and you may shift the border between them as long as nobody else uses them.
:::

```quiz
Q: A module `tools.c` contains a function for dates, one for sorting and one for the LED. What is wrong with it?
- [ ] It is too small :: The size is not the problem.
- [x] It has no cohesion: the parts have nothing to do with each other :: Yes. Everybody who needs one of them depends on all.
- [ ] It should have global variables :: They would only make it worse.
why: One sentence without "and" is not possible here.
```

## A good interface [Core]

The header file is the contract with your users (most of the time, this is you, in half a year). Here is one for the stored values:

```c file=history.h
#ifndef HISTORY_H
#define HISTORY_H

#include <stdbool.h>

/* Remembers the last HISTORY_SIZE readings.
   Create it with {0}. Do not touch the members. */

enum { HISTORY_SIZE = 4 };

struct history {
    int values[HISTORY_SIZE];
    int next;                   /* the place for the next one */
    int count;
};

/* Stores a value. If the history is full, the oldest one is forgotten. */
void history_add(struct history *h, int value);

/* How many readings are stored? From 0 to HISTORY_SIZE. */
int history_count(const struct history *h);

/* Average of the stored readings, rounded towards zero.
   Returns false, and does not touch *average, if there are none. */
bool history_average(const struct history *h, int *average);

#endif
```

```c file=history.c part
#include "history.h"

void history_add(struct history *h, int value)
{
    h->values[h->next] = value;
    h->next = (h->next + 1) % HISTORY_SIZE;
    if (h->count < HISTORY_SIZE) {
        h->count++;
    }
}

int history_count(const struct history *h)
{
    return h->count;
}

bool history_average(const struct history *h, int *average)
{
    int count = history_count(h);
    long sum = 0;

    if (count == 0) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        sum += h->values[i];
    }
    *average = (int)(sum / count);
    return true;
}
```

```c file=station.c with="history.c"
#include <stdio.h>
#include "history.h"

int main(void)
{
    struct history inside = {0};
    int average = 0;

    if (!history_average(&inside, &average)) {
        printf("no readings yet\n");
    }
    for (int t = 200; t <= 250; t += 10) {
        history_add(&inside, t);
    }
    if (history_average(&inside, &average)) {
        printf("average of %d readings: %d\n", history_count(&inside), average);
    }
    return 0;
}
```

```output for=station.c
no readings yet
average of 4 readings: 235
```

What makes it good?

1. **One prefix for all names.** `history_add`, `history_count`. One sees at once where something belongs, and nothing collides.
2. **The thing itself is the first parameter.** So there can be two histories, one for inside and one for outside.
3. **It says what happens in the special case.** Empty? Full? This is in the comment, and not only in the code.
4. **A failure is hard to overlook.** `history_average` hands back a `bool`. If it returned 0 for "no values", nobody could tell it from a real average of 0.
5. **`const` where nothing is changed.** So everybody sees from the prototype that the function only reads.
6. **It is small.** Three functions. There is no `history_get_next_place` "just in case".

One thing is not perfect: the structure is *open*. Its members are in the header file, so everybody can see and use them. The secret is protected only by the sentence "do not touch the members". With an opaque type, the compiler would protect it. But then the user does not know the size, and cannot create a variable of this type. The module would have to get the memory with `malloc`. For a small program, the sentence is enough.

## Hard to misuse [Core]

A good interface makes the right thing easy, and the wrong thing difficult. A few examples:

| Easy to misuse | Better | Why |
|---|---|---|
| `void set_time(int, int, int);` | `void set_time(struct time t);` | in `set_time((struct time){.hour = 7, .minute = 30})`, one sees what each number means |
| `file_open(name, true, false)` | `file_open(name, OPEN_READ)` | what do `true` and `false` mean? With the constant of an enum, one can read the call |
| `int get_level(void);` returns -1 for an error | `bool get_level(int *level);` | -1 could be a real value one day |
| `char *name(void);` | `const char *name(void);`, with "do not free" | it is clear to whom it belongs |
| first `init`, then `start`, then `set_speed`, in this order | one function `motor_new(speed)` | there is no wrong order any more |

And always say **who owns the memory**. There are only three possibilities, and each has its usual sentence:

- "The caller must free the result with `free`." (handed over)
- "The result is valid until the next call." or "... as long as the list exists." (only borrowed)
- "The caller provides the buffer." (`void name_get(char *buffer, size_t size)`)

The third one is the most robust, and the most popular in firmware: nobody has to free anything.

## Where do I cut? [Core]

Nobody finds the right division at the first attempt. Begin with *one* file. If it becomes confusing, look for groups:

- **Same prefix?** If six functions begin with `history_`, they want to move out.
- **Same variables?** Functions that use the same `static` variable belong into one file.
- **Same reason for a change?** What always has to be changed at the same time belongs into one file.

The other way round, there are signs of a *bad* cut:

- A change always affects two files at the same time. → Perhaps they are one module.
- A module hands over so many details to another that both have to know everything. → The border is in the wrong place.
- Two header files include each other. → Put what both need into a third module.
- You cannot test it without starting the whole program. → Too much coupling.

```flow alt="Can you say in one sentence without and what the module does? If no, split it. If yes: does a typical change affect only this file? If no, move the border. If yes, leave it as it is."
Can you say in one sentence, without "and", what the module does? -yes-> Does a typical change touch only this file? -yes-> Leave it as it is [good]
Can you say in one sentence, without "and", what the module does? -no-> Split it into two
Does a typical change touch only this file? -no-> Move something to the other side of the border
```

**What if a lower module has to tell an upper one something?** For example, `keyboard.c` must report to `main.c` that a key was pressed. It must not include the header file of the upper module. Otherwise, there is a circle. The solution has three steps:

1. `keyboard.h` offers a function `void keyboard_on_press(void (*handler)(char key));`.
2. At the start, `main` calls it once and hands over one of its own functions. `keyboard.c` stores the address in a `static` variable.
3. If a key is pressed, `keyboard.c` calls the function behind this address. It does not know what this function does, or where it comes from.

You know this from [Function pointers](06-08-function-pointers.md).

::: in-firmware Test it without hardware
Think of the program in a heating control. One part decides when the heating is switched on. Another part switches the real wire. If they are in different modules, you can compile the first one *on your PC*, and test it in a second, with a debugger and sanitizers. Only the small module for the wire needs the real device. If both are mixed in one function, somebody must stand beside the device with a thermometer for each test.
:::

## Mistakes everyone makes [Core]

::: mistake A module that everybody depends on
It begins harmlessly: `common.h`, with two constants. A year later, it contains 80 declarations, and every file includes it.

**What you see:** after each change to it, the whole program must be compiled again. And nobody dares to delete anything in it.

**Why:** "common" is not a topic. Everything fits into it.

**Fixed:** split it by topics. Constants belong to the module whose secret they are. What is really used everywhere is surprisingly little.

**How to avoid it:** no files with the names `common`, `utils`, `helpers`, `misc`. If you cannot think of a better name, you do not know yet what the module is supposed to be.
:::

::: mistake Asking for the inside in place of giving a task
```c file=ask.c
#include <stdio.h>

struct tank {
    int litres;
    int capacity;
};

/* code in some other file: it has to know how a tank works */
static void fill_by_asking(struct tank *t, int amount)
{
    if (t->litres + amount <= t->capacity) {
        t->litres += amount;
    } else {
        t->litres = t->capacity;
    }
}

/* in tank.c: the tank knows it itself. Hands back how much was taken */
static int tank_fill(struct tank *t, int amount)
{
    int room = t->capacity - t->litres;
    int taken = amount < room ? amount : room;

    t->litres += taken;
    return taken;
}

int main(void)
{
    struct tank a = {.litres = 90, .capacity = 100};
    struct tank b = a;

    fill_by_asking(&a, 30);
    printf("%d\n", a.litres);

    int taken = tank_fill(&b, 30);

    printf("%d taken, %d\n", taken, b.litres);
    return 0;
}
```

```output for=ask.c
100
10 taken, 100
```

**What you see:** both work.

**Why it is a problem:** in a real program, the lines of the first function would stand in many files, wherever somebody fills a tank. (Here, everything is in one file only to keep the example short.) If a safety limit of 95 percent is added one day, you must find all of them.

**Fixed:** a function that does the *whole* task, and says what came of it.

**How to avoid it:** if you test a member of a structure and then change it, and you are not in the module of this structure, a function is missing in that module.
:::

Some shorter ones:

- **Dividing by kinds of code**: `structs.h`, `enums.h`, `functions.c`. Then every topic is in every file.
- **Too many tiny modules.** A file with one function of three lines is only a burden.
- **Planning for everything.** Parameters and functions "for later" are hardly ever the ones that one needs later. They have to be tested and explained all the same.
- **`printf` in the depths.** A module that calculates should not print anything. It hands back a result, and the caller decides.

::: wondering
**How large should a module be?** Often from 100 to 500 lines. But the topic counts, and not the number.

**May a module consist of several `.c` files?** Yes, if it becomes large. Then it has a public header file and an internal one. You have seen this in [Headers in bigger programs](09-08-headers-in-bigger-programs.md).

**And if I notice later that I have cut wrongly?** Then move the border. As long as the header file is only used by you, this is a matter of an hour, and the tests tell you whether everything still works.
:::

::: tip Write the call first
Before you write a module, write a piece of the program that *uses* it, as if it already existed. Is the call easy to read? Does one have to know something that one should not need to know? You find mistakes in an interface most quickly by trying to use it, and at this moment, a correction does not cost anything.
:::

::: bug-story The same program, divided twice
In December 1972, David Parnas published a paper with only six pages. The question was: how should one divide a program into modules? As an example, he took a small program that makes an index for finding titles. From "The Old Man", it makes three lines, one beginning with each word: "The Old Man", "Old Man The", "Man The Old". Then it sorts all the lines. Parnas divided this program twice.

The first way was the one that most programmers would have chosen at that time. One draws the steps as boxes with arrows, a flow chart: read in, make the additional lines, sort, print. Each box becomes a module. The second way was new. Each module got *one decision* that it kept secret from the others: how are the lines stored? When are they sorted?

Then he asked the question from the beginning of this chapter: what happens if something changes? If the lines are to be stored in a different way, for example? With the first division, every module worked directly on the stored lines. So *every* module had to be changed. With the second division, only one module knew how the lines were stored, and the others called its functions. So only this one had to be changed.

Parnas wrote that it is almost always wrong to begin with a flow chart. That was a bold sentence, because this was the usual way at that time. Today, his idea is called "information hiding", and you use it in every good header file. The six pages are still worth reading.
:::

## Changing an interface that others use [Deeper]

As long as only you use a module, you may change everything. As soon as others do, every line of the header file is a promise. There are changes that do not hurt anybody, and others that break programs:

| Change | Do users notice it? |
|---|---|
| a new function | no |
| make a function faster or repair it | no (unless somebody relied on the mistake) |
| a new member at the end of an *open* structure | everything must be compiled again, because the size has changed |
| the same in an *opaque* structure | no, because they do not know its size |
| one more parameter | programs that call this function can no longer be compiled |
| the same prototype with a different meaning | nobody notices it, and everything calculates wrongly: the worst case |

If you must change the meaning, change the *name* as well, for example to `history_average_rounded`, and remove the old name. Then everybody who uses the old one gets an error, and not a wrong result.

Many projects tell their users about such changes with a version number of three parts, as in 2.4.1. If only the last number grows, there are only repairs. If the middle one grows, something was added. If the first one grows, old programs may no longer work and must be adapted. This is called *semantic versioning*.

## The exact rules [Expert]

The C standard knows no modules. It only knows translation units and linkage. What this chapter says about them is experience, and not a rule of the language. Some things that the standard library itself shows, for better and for worse:

- `FILE *` is an excellent opaque type. It has been working for more than forty years, on all systems.
- `strtok` keeps a secret *state* in a `static` variable. That is why one cannot cut two texts at the same time. POSIX had to add `strtok_r`, with the state as a parameter.
- `fgets(buffer, size, file)` has the file at the end, and `fprintf(file, ...)` at the beginning. Nobody can remember this.
- `gets(buffer)` had no parameter for the size. It could not be used safely by anybody, and was the only function ever to be removed from the library (C11).

## Exercises [Core]

Save your answers in `my-work/09-13/`, and check them from there with
`python3 ../../tools/try.py 09-13 1`.

::: exercise 1 Predict, then change
A module with one secret variable. What does the program print?

```c file=ex1-start.c
#include <stdio.h>

/* --- the module --- */
static int current = 1;

static int sequence_next(void)
{
    int result = current;

    current *= 2;
    return result;
}

/* --- the user --- */
int main(void)
{
    int a = sequence_next();
    int b = sequence_next();

    printf("%d %d\n", a, b);

    /* a second sequence, please */
    int c = sequence_next();

    printf("%d\n", c);
    return 0;
}
```

```output for=ex1-start.c predict
1 2
4
```

The user wanted a second sequence that begins at 1 again. Save it as `ex1.c`, and change the module so that there can be any number of sequences: with a `struct sequence`, whose address is the first parameter. The last line should be 1.

::: hint
The state is a secret variable of the module. How many of them can there be? `strtok` has the same problem: one cannot cut two texts at the same time.
:::

::: hint
`struct sequence { int current; };` and `struct sequence first = {1};`
:::

::: solution
```c file=ex1.c
#include <stdio.h>

/* --- the module --- */
struct sequence {
    int current;                /* begin with 1 */
};

static int sequence_next(struct sequence *s)
{
    int result = s->current;

    s->current *= 2;
    return result;
}

/* --- the user --- */
int main(void)
{
    struct sequence first = {1};
    struct sequence second = {1};
    int a = sequence_next(&first);
    int b = sequence_next(&first);

    printf("%d %d\n", a, b);

    int c = sequence_next(&second);

    printf("%d\n", c);
    return 0;
}
```

```output for=ex1.c
1 2
1
```
:::
:::

::: exercise 2 Complete the module from its header
The header file is the contract. Write `stock.c` so that it is fulfilled, special cases included. Make a folder `ex2`. Save the first file there as `stock.h` and the second one as `main.c`, and change the line in it to `#include "stock.h"`. Then write `stock.c`. (The names with `ex2` are only needed in this book.)

```c file=ex2-stock.h
#ifndef STOCK_H
#define STOCK_H

#include <stdbool.h>

/* The stock of one article. Create it with {0}. */
struct stock {
    int pieces;
    int reserved;
};

/* Adds pieces. A negative number is ignored. */
void stock_deliver(struct stock *s, int pieces);

/* Reserves pieces for a customer. Returns false, and changes nothing,
   if fewer are free, or if the number is not positive. */
bool stock_reserve(struct stock *s, int pieces);

/* Hands out up to pieces of the reserved ones. They leave the stock.
   Returns how many it was: 0 for a negative number. */
int stock_ship(struct stock *s, int pieces);

/* Pieces that are neither reserved nor shipped. */
int stock_free(const struct stock *s);

#endif
```

```c file=ex2.c with="ex2-stock.c"
#include <assert.h>
#include <stdio.h>
#include "ex2-stock.h"

int main(void)
{
    struct stock s = {0};

    assert(!stock_reserve(&s, 1));
    stock_deliver(&s, 10);
    stock_deliver(&s, -5);
    assert(stock_free(&s) == 10);
    assert(stock_reserve(&s, 7) && stock_free(&s) == 3);
    assert(!stock_reserve(&s, 4) && !stock_reserve(&s, 0));
    assert(stock_free(&s) == 3);
    assert(stock_ship(&s, 5) == 5);
    assert(stock_ship(&s, 5) == 2);
    assert(stock_ship(&s, -1) == 0);
    assert(s.pieces == 3 && stock_free(&s) == 3);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

::: hint
Which rule always holds between the two members? `reserved` is never larger than `pieces`.
:::

::: hint
When shipping, both numbers become smaller.
:::

::: solution
```c file=ex2-stock.c part
#include "ex2-stock.h"

void stock_deliver(struct stock *s, int pieces)
{
    if (pieces > 0) {
        s->pieces += pieces;
    }
}

bool stock_reserve(struct stock *s, int pieces)
{
    if (pieces <= 0 || pieces > stock_free(s)) {
        return false;
    }
    s->reserved += pieces;
    return true;
}

int stock_ship(struct stock *s, int pieces)
{
    int shipped = pieces < s->reserved ? pieces : s->reserved;

    if (shipped < 0) {
        return 0;
    }
    s->pieces -= shipped;
    s->reserved -= shipped;
    return shipped;
}

int stock_free(const struct stock *s)
{
    return s->pieces - s->reserved;
}
```
:::
:::

::: exercise 3 Repair the interface
This module works, but its interface invites mistakes. In `main`, the user has made two kinds of mistakes: in all three calls of `clock_print`, the numbers are in the wrong order, and one of them prints the special value -1 as if it were a time. Change the *interface* so that these mistakes are no longer possible, and `main` accordingly. The program should print `12:30`, `no alarm`, `alarm 07:00`. Save everything in one file, `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

static int alarm_hour = -1;
static int alarm_minute;

/* minute, hour */
static void clock_print(int minute, int hour)
{
    printf("%02d:%02d\n", hour, minute);
}

static void alarm_set(int hour, int minute)
{
    alarm_hour = hour;
    alarm_minute = minute;
}

/* Returns the hour. Minutes are in *minute. If there is no alarm, -1. */
static int alarm_get(int *minute)
{
    *minute = alarm_minute;
    return alarm_hour;
}

int main(void)
{
    int minute = 0;

    clock_print(12, 30);

    int hour = alarm_get(&minute);

    printf("alarm ");
    clock_print(hour, minute);

    alarm_set(7, 0);
    hour = alarm_get(&minute);
    printf("alarm ");
    clock_print(hour, minute);
    return 0;
}
```

::: hint
A type `struct time { int hour; int minute; };` solves the confusion about the order everywhere.
:::

::: hint
`bool alarm_get(struct time *t)`: `false` means that there is none. Then the special case is hard to overlook.
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stdio.h>

struct time {
    int hour;
    int minute;
};

static struct time alarm_time;
static bool alarm_active;

static void time_print(struct time t)
{
    printf("%02d:%02d\n", t.hour, t.minute);
}

static void alarm_set(struct time t)
{
    alarm_time = t;
    alarm_active = true;
}

/* Returns false, and does not touch *t, if no alarm is set. */
static bool alarm_get(struct time *t)
{
    if (!alarm_active) {
        return false;
    }
    *t = alarm_time;
    return true;
}

static void alarm_print(void)
{
    struct time t = {0};

    if (alarm_get(&t)) {
        printf("alarm ");
        time_print(t);
    } else {
        printf("no alarm\n");
    }
}

int main(void)
{
    time_print((struct time){.hour = 12, .minute = 30});
    alarm_print();
    alarm_set((struct time){.hour = 7});
    alarm_print();
    return 0;
}
```

```output for=ex3.c
12:30
no alarm
alarm 07:00
```

The old interface had everything that makes trouble: two different orders of the same parameters, a special value in place of an answer, and results through two channels.
:::
:::

::: exercise 4 From an empty file
Divide this program into modules. It reads the prices of articles, and prints a bill. At the moment, everything is in one function, and three decisions are mixed: what an article is and how it is read, how the discount is calculated, and what the bill looks like.

```c file=ex4-before.c input="lamp 2500 2\nbulb 300 10\n"
#include <stdio.h>

int main(void)
{
    char names[20][32];
    int cents[20];
    int pieces[20];
    int n = 0;
    long total = 0;

    while (n < 20 && scanf("%31s %d %d", names[n], &cents[n], &pieces[n]) == 3) {
        n++;
    }
    for (int i = 0; i < n; i++) {
        long price = (long)cents[i] * pieces[i];

        if (pieces[i] >= 10) {
            price = price * 90 / 100;
        }
        printf("%-10s %3d %8ld.%02ld\n", names[i], pieces[i], price / 100, price % 100);
        total += price;
    }
    printf("%-14s %8ld.%02ld\n", "total", total / 100, total % 100);
    return 0;
}
```

```output for=ex4-before.c
lamp 2500 2
bulb 300 10
lamp         2       50.00
bulb        10       27.00
total                77.00
```

Write, in the folder `ex4`:

- `article.h`, `article.c`: the type for an article, `article_read`, and `article_price` (with the discount)
- `bill.h`, `bill.c`: prints a bill for an array of articles. It knows nothing about the discount.
- `main.c`: as short as possible

The output must stay the same.

::: hint
`bool article_read(struct article *a)`, `long article_price(const struct article *a)`, `void bill_print(const struct article *articles, size_t count)`
:::

::: hint
Check with the question from this chapter: if the discount begins at 20 pieces from tomorrow on, how many files must be touched? And if the bill gets a heading?
:::

::: solution
`article.h`:

```c file=ex4-article.h
#ifndef ARTICLE_H
#define ARTICLE_H

#include <stdbool.h>

struct article {
    char name[32];
    int cents;                  /* for one piece */
    int pieces;
};

/* Reads "name cents pieces". Returns false at the end of the input. */
bool article_read(struct article *a);

/* In cents, for all pieces, with the discount for large numbers. */
long article_price(const struct article *a);

#endif
```

`article.c`:

```c file=ex4-article.c part
#include "ex4-article.h"

#include <stdio.h>

enum { DISCOUNT_FROM = 10, DISCOUNT_PERCENT = 10 };

bool article_read(struct article *a)
{
    return scanf("%31s %d %d", a->name, &a->cents, &a->pieces) == 3;
}

long article_price(const struct article *a)
{
    long price = (long)a->cents * a->pieces;

    if (a->pieces >= DISCOUNT_FROM) {
        price = price * (100 - DISCOUNT_PERCENT) / 100;
    }
    return price;
}
```

`bill.h`:

```c file=ex4-bill.h
#ifndef BILL_H
#define BILL_H

#include <stddef.h>

struct article;

void bill_print(const struct article *articles, size_t count);

#endif
```

`bill.c`:

```c file=ex4-bill.c part
#include "ex4-bill.h"

#include <stdio.h>
#include "ex4-article.h"

static void print_money(long cents)
{
    printf(" %8ld.%02ld\n", cents / 100, cents % 100);
}

void bill_print(const struct article *articles, size_t count)
{
    long total = 0;

    for (size_t i = 0; i < count; i++) {
        long price = article_price(&articles[i]);

        printf("%-10s %3d", articles[i].name, articles[i].pieces);
        print_money(price);
        total += price;
    }
    printf("%-14s", "total");
    print_money(total);
}
```

`main.c`:

```c file=ex4.c with="ex4-article.c ex4-bill.c" input="lamp 2500 2\nbulb 300 10\n"
#include "ex4-article.h"
#include "ex4-bill.h"

int main(void)
{
    enum { MAX = 20 };
    struct article articles[MAX];
    size_t count = 0;

    while (count < MAX && article_read(&articles[count])) {
        count++;
    }
    bill_print(articles, count);
    return 0;
}
```

```output for=ex4.c
lamp 2500 2
bulb 300 10
lamp         2       50.00
bulb        10       27.00
total                77.00
```

```output for=ex4.c input=""
total                 0.00
```

More lines than before, that is true. But each question now has *one* place at which the answer stands.
:::
:::

::: challenge 5 Exchange the inside
Write a module for a set of whole numbers, with this header file:

```c file=ex5-set.h
#ifndef SET_H
#define SET_H

#include <stdbool.h>
#include <stddef.h>

/* A set of whole numbers. Each one is in it at most once. */
struct set;

/* NULL if there is no memory. The caller must give it to set_free. */
struct set *set_new(void);
void set_free(struct set *s);                   /* NULL is allowed */

/* false: no memory. If the value is there already, nothing happens: true. */
bool set_add(struct set *s, int value);
bool set_contains(const struct set *s, int value);
size_t set_count(const struct set *s);

#endif
```

and with this `main.c`:

```c file=ex5.c with="ex5-set.c" input="5 3 5 9 3 3 -2\n"
#include <stdio.h>
#include "ex5-set.h"

int main(void)
{
    struct set *seen = set_new();
    int value = 0;

    if (seen == NULL) {
        return 1;
    }
    while (scanf("%d", &value) == 1) {
        if (set_contains(seen, value)) {
            printf("%d again\n", value);
        } else if (!set_add(seen, value)) {
            set_free(seen);
            return 1;
        }
    }
    printf("%zu different ones\n", set_count(seen));
    set_free(seen);
    return 0;
}
```

```output for=ex5.c
5 3 5 9 3 3 -2
5 again
3 again
3 again
4 different ones
```

First write the inside as a growing array that is searched from front to back. When everything works, write a *second* version of `set.c` with a sorted array and a binary search (compare with the value in the middle, and go on only in the half in which the number must be). Neither the header file nor `main.c` may be changed by a single character. That is the test of whether the interface is good.

::: hint
For the sorted version: a private function `static size_t position(const struct set *s, int value)` finds the first place whose value is not smaller. Both `set_contains` and `set_add` need it.
:::

::: hint
When inserting in the middle, `memmove(to, from, bytes)` shifts the rest by one place.
:::

::: solution
The second version. (The first one is the growing list that you already know several times over.)

```c file=ex5-set.c part
#include "ex5-set.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct set {
    int *values;                /* sorted, no duplicates */
    size_t count;
    size_t capacity;
};

/* The first place whose value is not smaller. From 0 to count. */
static size_t position(const struct set *s, int value)
{
    size_t low = 0;
    size_t high = s->count;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (s->values[middle] < value) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low;
}

struct set *set_new(void)
{
    return calloc(1, sizeof(struct set));
}

void set_free(struct set *s)
{
    if (s != NULL) {
        free(s->values);
        free(s);
    }
}

bool set_contains(const struct set *s, int value)
{
    size_t p = position(s, value);

    return p < s->count && s->values[p] == value;
}

static bool grow(struct set *s)
{
    size_t capacity = s->capacity == 0 ? 8 : s->capacity * 2;

    if (capacity > SIZE_MAX / sizeof *s->values) {
        return false;
    }

    int *larger = realloc(s->values, capacity * sizeof *larger);

    if (larger == NULL) {
        return false;
    }
    s->values = larger;
    s->capacity = capacity;
    return true;
}

bool set_add(struct set *s, int value)
{
    size_t p = position(s, value);

    if (p < s->count && s->values[p] == value) {
        return true;
    }
    if (s->count == s->capacity && !grow(s)) {
        return false;
    }
    memmove(s->values + p + 1, s->values + p, (s->count - p) * sizeof *s->values);
    s->values[p] = value;
    s->count++;
    return true;
}

size_t set_count(const struct set *s)
{
    return s->count;
}
```

In Part 14, you could write a third version with a hash table, which is faster still. `main.c` would not notice this one either.
:::
:::

## Quiz [Core]

```quiz
Q: Which sentence describes a good module?
- [ ] It contains all functions of the same kind, for example all that print :: This is a division by steps, and every change affects many files.
- [x] It knows one secret, and everybody else needs to know as little as possible about it :: Yes. High cohesion, low coupling.
- [ ] It is as small as possible :: Too small is also a burden. The topic counts.
why: One cuts around decisions that can change.

Q: A function returns -1 if there is no value. What is the danger?
- [ ] -1 is slower than `false` :: The speed is the same.
- [ ] The compiler reports an error :: It does not report anything. That is exactly the problem.
- [x] The caller forgets to check, and calculates on with -1 :: Yes. Or -1 becomes a real value one day.
why: `bool f(int *result)` makes the special case visible.

Q: What does a comment in the header file have to say if a function hands back a pointer?
- [ ] How the function works inside :: This is a secret of the module.
- [x] Whether the caller must free it, and how long it is valid :: Yes. The type does not say this.
- [ ] How many bytes a pointer has :: Everybody can find this out.
why: Ownership is part of the contract.

Q: You have changed the meaning of a function that others use, but not its prototype. Why is this the worst case?
- [ ] The linker reports many errors :: It would be good if it did.
- [ ] The header file must be longer now :: This is no problem.
- [x] Nobody gets a message, and all the old programs calculate wrongly :: Yes. So change the name as well.
why: An error while translating is a gift. A silent change is a trap.
```

## Summary [Core]

::: summary
- Cut around the decisions that can change, and not along the steps of the program.
- High cohesion: one sentence without "and". Low coupling: know as little as possible about others.
- Test question: how many files does a change touch?
- An interface: one prefix, the thing first, special cases in the comment, failures that cannot be overlooked, small.
- Always say who owns the memory.
- Do not ask for the inside, but give a task.
- As soon as others use it, the header file is a promise.

| Instead of | Better |
|---|---|
| special value as an error | `bool f(..., int *result)` |
| three `int` in a row | a structure |
| `true, false, true` | flags or enums with names |
| secret state | a structure as the first parameter |
| `utils.c` | a module for each topic |
:::

A good module can be useful in many programs. How do you pass it on, without everybody having to copy your `.c` files? One packs it into a library. How this is done, with a static and with a shared one, comes in the next chapter.
