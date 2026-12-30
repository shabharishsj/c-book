# Sharing names between files

Three files, three times the word `volume`. What does the program print?

```c file=radio.c with="knob.c screen.c"
#include <stdio.h>

int volume = 3;

void knob_turn(void);
void screen_show(void);

int main(void)
{
    knob_turn();
    screen_show();
    printf("main: %d\n", volume);
    return 0;
}
```

```c file=knob.c part
extern int volume;

void knob_turn(void)
{
    volume++;
}
```

```c file=screen.c part
#include <stdio.h>

static int volume = 100;

void screen_show(void);

void screen_show(void)
{
    volume--;
    printf("screen: %d\n", volume);
}
```

```output for=radio.c
screen: 99
main: 4
```

Three times the same name, but only *two* variables. `knob.c` and `radio.c` mean the same one. `screen.c` has one of its own. The difference is made by two small words: `extern` and `static`. (In a real program, the line with `extern` belongs into a header file. Here, it stands in `knob.c` only so that you see everything at once.)

You have already met both several times, always with a short explanation. Now comes the complete one. Behind it is one single question: **if the same name appears twice, does it mean the same thing?** The answer to it is called *linkage*.

::: goals
- Tell the three kinds of linkage apart, and recognise them in the source text
- Share a variable between files, without two definitions
- Know the four meanings of `static`
- Decide whether a variable should be shared at all
:::

## The three kinds [Core]

**External linkage.** The name means the same thing in the *whole program*. The linker takes care of it. Functions, and variables that stand outside of all functions, have it, unless you say something else. One also says that they are *public*.

**Internal linkage.** The name means the same thing in the *whole file*, and nobody else knows it. This is what `static` does outside of functions. One also says that they are *private*.

**No linkage.** The name is not connected with the same name anywhere else. This is so for local variables, parameters, types and enum constants.

| Written | Where | Linkage | Who can use it |
|---|---|---|---|
| `int volume;` | outside | external | all files |
| `static int volume;` | outside | internal | only this file |
| `int area(int w);` | outside | external | all files |
| `static int area(int w);` | outside | internal | only this file |
| `extern int volume;` | outside | external (unless a `static` one of this name stands above it) | this file, too: the variable itself is defined somewhere else |
| `int volume;` | in a function | none | only this block |
| `static int volume;` | in a function | none | only this block, but it lives for ever |

If you want to know what the compiler has understood, ask `nm`: a capital letter means external, and a small one that the name stays in this file. Normal local variables do not appear at all. (A `static` variable *in a function* does appear, with a small letter and a number behind its name. A `static int calls` becomes `calls.0`, for example. It needs a fixed place in memory, after all. But nobody can use this name.)

```console
$ gcc -std=c17 -c radio.c knob.c screen.c
$ nm radio.o knob.o screen.o | grep -E ':|volume'
radio.o:
0000000000000000 D volume
knob.o:
                 U volume
screen.o:
0000000000000000 d volume
```

::: mental-model First names
In a family, everybody calls the father "Dad". In the neighbouring family, "Dad" is somebody else, and nobody is confused. This is **internal** linkage: within the four walls, the name is clear.

The registration number of a car, on the other hand, means exactly one car in the whole country. This is **external** linkage. That is why there must not be two cars with the same number.

And if somebody says "that one there" and points at something, it holds only in this moment, in this place: **no** linkage.

**Where this breaks down:** a child can go to the neighbours and talk to the other "Dad". A file cannot do this. The `static` variable of another file cannot be reached by its name at all.
:::

```quiz
Q: Two files both contain `static int errors = 0;`. How many variables are there?
- [x] Two, one for each file :: Yes. They have nothing to do with each other.
- [ ] One, because the name is the same :: Names with `static` are private. And without it, the linker would report two definitions.
- [ ] None, because the linker reports an error :: Private names never reach the linker's list.
why: `static` keeps the name inside of the file.
```

## Sharing a variable [Core]

If several files really are to use the same variable, there is exactly one right pattern. It has three parts:

```c file=config.h
#ifndef CONFIG_H
#define CONFIG_H

extern int config_brightness;       /* 1. the declaration, for everybody */

#endif
```

```c file=config.c part
#include "config.h"

int config_brightness = 50;         /* 2. the definition, exactly once */
```

```c file=lamp.c with="config.c"
#include <stdio.h>
#include "config.h"                 /* 3. everybody who uses it includes the header */

int main(void)
{
    config_brightness += 10;
    printf("%d\n", config_brightness);
    return 0;
}
```

```output for=lamp.c
60
```

`extern` says: "There is a variable with this name and this type. It is defined somewhere. Do not create any memory for it here."

`config.c` includes its own header here as well. So the compiler sees `extern int` and `int` side by side, and reports it if the types do not match. If the types did not match and nobody noticed, one file would read the bytes of the variable in the wrong way. You have seen this in [Symbols and linking](09-04-symbols-and-linking.md).

For **functions**, you never need the word `extern`. A prototype without a body is a declaration in any case. `extern int area(int w);` and `int area(int w);` mean exactly the same.

For **constant tables**, the same pattern is right: `extern const char *const month_names[12];` in the header, and the definition with the names in one `.c` file. (The first `const` protects the letters, and the second one the pointers in the table.) If a table is needed only in one file, write `static const`: without `static`, a `const` variable is public in C as well, and can collide with others. (In C++, it is private by itself.)

## But should one? [Core]

A shared variable is like a whiteboard in a corridor. Everybody can read it, everybody can wipe it and write on it. If something wrong is written on it one day, nobody knows who it was. Ask yourself with each shared variable:

- Who may change it? Everybody?
- Must it be in a certain range?
- Must something else happen when it changes, for example the screen be redrawn?

If there is even one such rule, do not rely on every programmer remembering it. Put the rule into a function, and let everybody use this function:

```c file=brightness.h
#ifndef BRIGHTNESS_H
#define BRIGHTNESS_H

int brightness_get(void);
void brightness_set(int percent);       /* limited to 0 to 100 */

#endif
```

```c file=brightness.c part
#include "brightness.h"

static int brightness = 50;             /* nobody else can reach it */

int brightness_get(void)
{
    return brightness;
}

void brightness_set(int percent)
{
    if (percent < 0) {
        percent = 0;
    } else if (percent > 100) {
        percent = 100;
    }
    brightness = percent;
}
```

```c file=lamp2.c with="brightness.c"
#include <stdio.h>
#include "brightness.h"

int main(void)
{
    brightness_set(brightness_get() + 80);
    printf("%d\n", brightness_get());
    return 0;
}
```

```output for=lamp2.c
100
```

The variable is `static` now, and so private. Everything goes through two functions. If the value is ever wrong, you put a breakpoint into `brightness_set`, and see at once who did it.

```flow alt="Do several files need this value? If no, a local variable or static. If yes: can it be handed over as a parameter? Then do that. If not: a static variable with functions. An extern variable only for constants, or if there are really no rules."
Do several files need this value? -no-> A local variable, or `static` in the file
Do several files need this value? -yes-> Can you hand it over as a parameter? -yes-> Hand it over, best in a structure [good]
Can you hand it over as a parameter? -no-> A `static` variable, with functions that read and change it
```

The very best solution is often to pass it on: a `struct thermostat *` that is handed from function to function. Then the program can also have two thermostats.

So when is an `extern` variable all right? For constant tables, and for the rare value that really has no rules at all.

## The four meanings of static [Core]

No other word in C has so many different meanings. Here they are, side by side:

| Written | Meaning |
|---|---|
| `static int count;` outside of functions | private to this file |
| `static int area(int w)` | private to this file |
| `static int count;` in a function | keeps its value between the calls |
| `void f(int a[static 10])` | "the array has at least 10 elements" |

The first two are about the **name**: who can see it? The third one is about the **lifetime**: how long does it exist? These are two completely different things. A variable outside of functions lives until the end of the program in any case, with or without `static`.

The fourth one is rare, and you will hardly need it. It stands in the brackets of an array parameter, and says to the caller: "you must hand over at least 10 elements". If GCC can see that an array is too small, it can warn. If nobody notices, the behaviour is undefined.

::: in-firmware What the interrupt shares
In firmware, there is one case in which one cannot do without shared variables: an interrupt function is called by the hardware, and one cannot hand anything over to it. So it writes into a variable, and the main program reads it. Such a variable is `static`, too. Two things are in the same file with it: the interrupt function, which stores for example a received character, and a normal function with which the rest of the program fetches this character. And the variable needs the word `volatile` from [What the optimiser may do](09-02-what-the-optimiser-may-do.md), because it changes without the main program seeing it. You will see this pattern in [UART with interrupts](17-09-uart-with-interrupts.md).
:::

## Mistakes everyone makes [Core]

::: mistake extern in the header, but defined nowhere
```c file=counter.h
#ifndef COUNTER_H
#define COUNTER_H

extern int counter;

#endif
```

```c file=nobody.c part
#include "counter.h"

int main(void)
{
    return counter;
}
```

```console continue
$ gcc -std=c17 nobody.c -o nobody 2>&1 | grep undefined
nobody.c:(.text+0xa): undefined reference to `counter'
```

**What you see:** "undefined reference to `counter`", although it is "declared".

**Why:** everybody says "it is somewhere". But nobody has created it.

**Fixed:** `int counter;` in exactly one `.c` file.

**How to avoid it:** write the pair at the same time: the line with `extern`, and at once the definition for it.
:::

::: mistake A variable that hides another one
```c file=shadow.c broken
#include <stdio.h>

static int total = 0;

static void add(int value)
{
    int total = 0;

    total += value;
}

int main(void)
{
    add(5);
    add(7);
    printf("%d\n", total);
    return 0;
}
```

```output for=shadow.c
0
```

**What you see:** 0 in place of 12.

**Why:** in `add`, a *new* `total` is declared, without linkage. It covers the outer one (*shadowing*). The sum goes into the local one, and disappears.

**Fixed:** delete the line `int total = 0;` in `add`.

**How to avoid it:** add `-Wshadow` to the command of `gcc`. It reports such places. (`-Wall` and `-Wextra` do not contain it.) And give variables of a whole file a longer name than local ones.
:::

Some shorter ones:

- **`extern int volume = 3;`** This is a definition in spite of the `extern`, because it has a value. If such a line is in a header file and two `.c` files include it, there is "multiple definition".
- **Prototypes with `static` in the header file.** Then every file that includes it expects its own function, and GCC warns: "declared `static` but never defined".
- **First without, then with `static`**: `int helper(void);` and later `static int helper(void) { ... }`. GCC reports: "static declaration follows non-static declaration".
- **Short public names.** If a library has a public variable `n`, and a user of it also has one, there is "multiple definition". Or, worse, both use the same variable without knowing it. Public names need the name of the module in front: `tank_count`.

::: wondering
**Is there something between "one file" and "everybody"?** Not in the language itself. But in shared libraries, one can hide names. You have seen it in [Loading a program](09-05-loading-a-program.md).

**Do types have linkage?** No. `struct tank` in two files is described twice, once per translation unit. That is why it is in a header file: so that both descriptions are equal.

**Why does `extern` in a function work?** `extern int volume;` in a block creates nothing new. It means the `volume` outside of all functions, in this file or in another one. It is allowed, but nobody expects it there. Declarations belong into header files.
:::

::: tip static first
In your `.c` files, write `static` in front of every function except `main`, and in front of every variable that stands outside of functions, until another file needs it. Then remove it, and put the declaration into the header file at the same moment. So the public list of a module contains exactly what it should, and nothing by accident.
:::

::: fun-fact A database in one single file
SQLite is a small database, and probably the most widespread one in the world: it is in every telephone and in every browser. It is written in C, and its source text consists of more than a hundred files.

But if you download it, you mainly get *one*: `sqlite3.c`, with far more than two hundred thousand lines. A small program has copied all the files one behind the other. It is called the "amalgamation". In the hundred files, many functions must be public, because the files call each other. In one single file, this is no longer necessary. So the small program writes one word in front of nearly every function that is not meant for the users: `static`.

This has two advantages. The users only have to add one file to their project, and nothing in it can collide with their own names. And the compiler now sees everything in *one* translation unit. It knows that nobody from outside calls these functions. So it can put their content directly at the place of the call, and leave the functions themselves out. According to the developers, the same code becomes 5 to 10 percent faster in this way, only because the compiler is allowed to know more.
:::

## Scope, linkage and lifetime [Deeper]

Three properties are often mixed up. They are independent of each other:

- **Scope**: in which part of the *source text* does the name hold? In a block, in the file from here on, in the prototype.
- **Linkage**: do two declarations of the name mean the same thing?
- **Lifetime** (in the standard: *storage duration*): how long does the object *live*? For the block, for the whole program, or from `malloc` to `free`?

| | Scope | Linkage | Lifetime |
|---|---|---|---|
| `int a;` outside | from here to the end of the file | external | program |
| `static int b;` outside | from here to the end of the file | internal | program |
| `int c;` in a function | block | none | block |
| `static int d;` in a function | block | none | program |
| memory from `malloc` | has no name | none | until `free` |

So there is a question for each of them. "Why can I not use this name here?" is about scope. "Why does the other file have its own variable?" is about linkage. And "why has the value gone?" is about lifetime.

## The exact rules [Expert]

- If a declaration of the same name with internal or external linkage is visible, a declaration with `extern` takes over its linkage. So after `static int x;`, the line `extern int x;` means the *private* one. In all other cases, the linkage is external.
- If the same identifier has both internal and external linkage in one translation unit, the behaviour is undefined.
- `extern` with an initialiser outside of functions is a definition. Inside of a function, it is an error.
- Function declarations inside of a block may only have `extern` (or nothing).
- A program can do several things at the same time, in so-called *threads* ([Threads](13-11-threads.md)). `_Thread_local` creates one variable for each of them. Outside of functions, it can be combined with `static` or `extern`.
- An `inline` function without `static` has external linkage, with the special rules from [Inline functions](09-06-inline-functions.md).
- In `a[static 10]`, the size is part of the contract: if the caller hands over fewer elements or `NULL`, the behaviour is undefined.

## Exercises [Core]

Save your answers in `my-work/09-09/`, and check them from there with
`python3 ../../tools/try.py 09-09 1`.

::: exercise 1 Predict, then change
What does this program print? For each `n`, ask which one is meant.

```c file=ex1-start.c
#include <stdio.h>

static int n = 10;

static int next(void)
{
    static int n = 0;

    n++;
    return n;
}

static void change(void)
{
    n += 5;
}

static void show(void)
{
    printf("%d\n", n);
}

int main(void)
{
    int n = 100;

    next();
    change();
    printf("%d %d\n", n, next());
    show();
    return 0;
}
```

```output for=ex1-start.c predict
100 2
15
```

Save it as `ex1.c`. Delete one single line so that the last line of the output is 17 and the first one `100 17`.

::: hint
There are three different variables `n`. Which lifetime does each of them have?
:::

::: hint
Without its own `n`, `next` changes the one of the file. Count: 10, then `next`, `change`, `next`.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

static int n = 10;

static int next(void)
{

    n++;
    return n;
}

static void change(void)
{
    n += 5;
}

static void show(void)
{
    printf("%d\n", n);
}

int main(void)
{
    int n = 100;

    next();
    change();
    printf("%d %d\n", n, next());
    show();
    return 0;
}
```

```output for=ex1.c
100 17
17
```

`-Wshadow` would have warned about two of the three.
:::
:::

::: exercise 2 Complete the number dispenser
`main.c` and `id.h` are finished. Write `id.c`. Nobody from outside may reach its variables. Make a folder `ex2`, and save the two files there as `id.h` and `main.c` (this is `ex2.c`). In `main.c`, change the line to `#include "id.h"`. (The `ex2-` in the names is only needed in this book.)

```c file=ex2-id.h
#ifndef ID_H
#define ID_H

/* Hands out numbers: 1, 2, 3, ... or from another start value on. */
int id_next(void);

/* The next number will be start. */
void id_restart(int start);

/* How many numbers have been handed out altogether, also before a restart? */
int id_total(void);

#endif
```

```c file=ex2.c with="ex2-id.c"
#include <assert.h>
#include <stdio.h>
#include "ex2-id.h"

int main(void)
{
    assert(id_total() == 0);
    assert(id_next() == 1);
    assert(id_next() == 2);
    id_restart(100);
    assert(id_next() == 100);
    assert(id_next() == 101);
    assert(id_total() == 4);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

::: hint
Two `static` variables outside of the functions, because all three functions need them.
:::

::: hint
Which start value must the variable for the next number have so that the first one is 1?
:::

::: solution
```c file=ex2-id.c part
#include "ex2-id.h"

static int upcoming = 1;
static int total = 0;

int id_next(void)
{
    int id = upcoming;

    upcoming++;
    total++;
    return id;
}

void id_restart(int start)
{
    upcoming = start;
}

int id_total(void)
{
    return total;
}
```
:::
:::

::: exercise 3 Repair the game
Three files. The program should print `score 10, lives 2`. There are three mistakes, all about linkage. Make a folder `ex3`, and save the files there as `game.h`, `main.c` and `game.c`, in this order. In both `.c` files, write `#include "game.h"`.

```c file=ex3-game-starter.h
#ifndef GAME_H
#define GAME_H

static int score;
extern int lives = 3;

void game_hit(void);
void game_lose_life(void);

#endif
```

```c file=ex3-starter.c starter with="ex3-game-starter.c"
#include <stdio.h>
#include "ex3-game-starter.h"

int main(void)
{
    game_hit();
    game_lose_life();
    printf("score %d, lives %d\n", score, lives);
    return 0;
}
```

```c file=ex3-game-starter.c part
#include "ex3-game-starter.h"

void game_hit(void)
{
    score += 10;
}

static void game_lose_life(void)
{
    lives--;
}
```

::: hint
How many variables `score` are there? And how many definitions of `lives`?
:::

::: hint
In the header file, only `extern` without a value. In `game.c`, the definitions. And which function is private although others need it?
:::

::: solution
`game.h`:

```c file=ex3-game.h
#ifndef GAME_H
#define GAME_H

extern int score;
extern int lives;

void game_hit(void);
void game_lose_life(void);

#endif
```

`game.c`:

```c file=ex3-game.c part
#include "ex3-game.h"

int score = 0;
int lives = 3;

void game_hit(void)
{
    score += 10;
}

void game_lose_life(void)
{
    lives--;
}
```

`main.c`:

```c file=ex3.c with="ex3-game.c"
#include <stdio.h>
#include "ex3-game.h"

int main(void)
{
    game_hit();
    game_lose_life();
    printf("score %d, lives %d\n", score, lives);
    return 0;
}
```

```output for=ex3.c
score 10, lives 2
```

It would be nicer with `static` variables and two functions `game_score()` and `game_lives()`. Then `main` could not grant itself any lives by accident.
:::
:::

::: exercise 4 From an empty file
Write a module `log.h` and `log.c` that remembers the last three messages, and a `main.c`. Work in the folder `ex4`.

- `void log_add(const char *text)`: stores a copy with at most 39 characters
- `int log_total(void)`: how many messages there have been altogether
- `void log_print(void)`: prints the stored ones, the oldest one first, each with its number

All the variables are private. `main` reads lines until the end of the input, stores each one, and then calls `log_print`:

```
start
pump on
pump off
stop
2: pump on
3: pump off
4: stop
```

(The first four lines are typed.)

::: hint
A ring with three places, as in [the thermostat](05-99-wrap-up.md): `total % 3` is the place for the next one.
:::

::: hint
`nm log.o` should show exactly three capital `T`, and the variables with a small `b`.
:::

::: solution
`log.h`:

```c file=ex4-log.h
#ifndef LOG_H
#define LOG_H

/* Keeps the last few messages. Longer texts are cut off. */
void log_add(const char *text);

/* How many messages there have been, also the forgotten ones. */
int log_total(void);

void log_print(void);

#endif
```

`log.c`:

```c file=ex4-log.c part
#include "ex4-log.h"

#include <stdio.h>

enum { KEPT = 3, LENGTH = 40 };

static char messages[KEPT][LENGTH];
static int total;

void log_add(const char *text)
{
    snprintf(messages[total % KEPT], LENGTH, "%s", text);
    total++;
}

int log_total(void)
{
    return total;
}

void log_print(void)
{
    int first = total > KEPT ? total - KEPT : 0;

    for (int i = first; i < total; i++) {
        printf("%d: %s\n", i + 1, messages[i % KEPT]);
    }
}
```

`main.c`:

```c file=ex4.c with="ex4-log.c" input="start\npump on\npump off\nstop\n"
#include <stdio.h>
#include <string.h>
#include "ex4-log.h"

int main(void)
{
    char line[100] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        log_add(line);
    }
    log_print();
    if (log_total() == 0) {
        printf("nothing\n");
    }
    return 0;
}
```

```output for=ex4.c
start
pump on
pump off
stop
2: pump on
3: pump off
4: stop
```

```output for=ex4.c input="only one\n"
only one
1: only one
```

```output for=ex4.c input=""
nothing
```

A log is one of the few things for which private variables of a module are really suitable: there is exactly one of it, and everybody writes into it.
:::
:::

::: challenge 5 Who is meant?
Write a program that finds out for each use of a name which definition is meant, as the linker does it. In the input, `file radio` says that the next lines belong to the file `radio`. `public` and `private` define a name there, and `use` uses one:

```
file radio
public volume
use volume
file screen
private volume
use volume
use colour
file knob
use volume
```

A private name of the *same* file has priority, even if it is defined only after the use. After that comes the public one, no matter in which file it is, also in a later one. For each `use`, print one line:

```
radio: volume -> radio
screen: volume -> screen
screen: colour -> undefined
knob: volume -> radio
```

If a name is public more than once, print `volume: defined twice` for each one after the first, before everything else, and return 1 in the end. If something is undefined, return 1 as well. At most 100 lines, and names of at most 31 characters.

::: hint
First read everything into an array of structures: kind, name, file. Then two passes: first the double definitions, and then the uses.
:::

::: hint
`const struct entry *find(enum kind kind, const char *name, const char *file)`: `file` may be `NULL`, meaning "in any file".
:::

::: solution
```c file=ex5.c input="file radio\npublic volume\nuse volume\nfile screen\nprivate volume\nuse volume\nuse colour\nfile knob\nuse volume\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { ENTRIES = 100, NAME = 32 };
enum kind { KIND_PUBLIC, KIND_PRIVATE, KIND_USE, KIND_COUNT };

struct entry {
    enum kind kind;
    char name[NAME];
    char file[NAME];
};

static struct entry entries[ENTRIES];
static int entry_count;

static bool read_all(void)
{
    static const char *const words[KIND_COUNT] = {
        [KIND_PUBLIC] = "public", [KIND_PRIVATE] = "private", [KIND_USE] = "use"
    };
    char word[NAME] = "";
    char name[NAME] = "";
    char file[NAME] = "?";

    while (entry_count < ENTRIES && scanf("%31s %31s", word, name) == 2) {
        int kind = 0;

        if (strcmp(word, "file") == 0) {
            strcpy(file, name);
            continue;
        }
        while (kind < KIND_COUNT && strcmp(words[kind], word) != 0) {
            kind++;
        }
        if (kind == KIND_COUNT) {
            return false;
        }
        entries[entry_count].kind = (enum kind)kind;
        strcpy(entries[entry_count].name, name);
        strcpy(entries[entry_count].file, file);
        entry_count++;
    }
    return true;
}

/* file may be NULL: then in any file. Hands back the first one, or NULL. */
static const struct entry *find(enum kind kind, const char *name, const char *file)
{
    for (int i = 0; i < entry_count; i++) {
        const struct entry *e = &entries[i];

        if (e->kind == kind && strcmp(e->name, name) == 0
            && (file == NULL || strcmp(e->file, file) == 0)) {
            return e;
        }
    }
    return NULL;
}

int main(void)
{
    bool ok = read_all();

    for (int i = 0; i < entry_count; i++) {
        const struct entry *e = &entries[i];

        if (e->kind == KIND_PUBLIC && find(KIND_PUBLIC, e->name, NULL) != e) {
            printf("%s: defined twice\n", e->name);
            ok = false;
        }
    }
    for (int i = 0; i < entry_count; i++) {
        const struct entry *e = &entries[i];

        if (e->kind != KIND_USE) {
            continue;
        }

        const struct entry *target = find(KIND_PRIVATE, e->name, e->file);

        if (target == NULL) {
            target = find(KIND_PUBLIC, e->name, NULL);
        }
        printf("%s: %s -> %s\n", e->file, e->name,
               target != NULL ? target->file : "undefined");
        ok = ok && target != NULL;
    }
    return ok ? 0 : 1;
}
```

```output for=ex5.c exit=1
file radio
public volume
use volume
file screen
private volume
use volume
use colour
file knob
use volume
radio: volume -> radio
screen: volume -> screen
screen: colour -> undefined
knob: volume -> radio
```

```output for=ex5.c input="file a\npublic x\nfile b\npublic x\nuse x\n" exit=1
file a
public x
file b
public x
use x
x: defined twice
b: x -> a
```

```output for=ex5.c input="file a\nuse f\nfile b\npublic f\n" exit=0
file a
use f
file b
public f
a: f -> b
```
:::
:::

## Quiz [Core]

```quiz
Q: What does `static` in front of a function mean?
- [ ] It keeps its values between two calls :: This holds for `static` *variables in* a function.
- [ ] It is executed only once :: How often it runs is decided by the callers.
- [x] Its name is known only in this file :: Yes, internal linkage.
why: Outside of functions, `static` is about the name.

Q: Where does the line `extern int speed;` belong?
- [x] Into the header file :: Yes. And the definition, `int speed;`, into exactly one `.c` file.
- [ ] Into every `.c` file, written by hand :: Then nobody notices if one of them writes `double`.
- [ ] Nowhere, `extern` is out of date :: For functions, it is superfluous, but for shared variables, it is necessary.
why: One declaration for everybody, and one definition.

Q: What is better than a shared variable in most cases?
- [ ] A variable with a particularly long name :: This prevents collisions, but not that everybody changes it.
- [ ] A copy in each file :: They would soon be different.
- [x] A `static` variable with functions, or a structure that is passed as a parameter :: Yes.
why: Then there is one place at which the rules are kept.

Q: `static int calls;` stands inside of a function. Which is right?
- [ ] It can be read by the whole file :: Its scope is the block.
- [x] It lives until the end of the program, but is visible only in the function :: Yes.
- [ ] It begins at 0 with each call :: It keeps its value. It is set to 0 only once, at the start.
why: Scope and lifetime are two different questions.
```

## Summary [Core]

::: summary
- Linkage answers the question whether the same name means the same thing: in the whole program (external), in the file (internal), or not at all (none).
- Functions, and variables outside of functions, are external, unless `static` is in front of them.
- Sharing a variable: `extern` in the header, one definition in a `.c` file, and everybody includes the header.
- Mostly, a private variable with functions is better, or a structure that is passed on.
- Scope, linkage and lifetime are three independent properties.
- Write `static` in front of everything until somebody needs it from outside.

| To do this | Write this |
|---|---|
| private to the file | `static int count;`, `static int helper(void)` |
| announce for all | `extern int level;` in the `.h` file |
| define once | `int level = 0;` in one `.c` file |
| keep between calls | `static int calls = 0;` in the function |
| find hidden names | `-Wshadow` |
| see the linkage | `nm file.o`: capital letter or small one |
:::

The compiler watches over names, types and linkage. But one tool in the chain knows nothing about all that: the preprocessor. It replaces text, and it does not ask. This makes it powerful and treacherous. Now it is the turn of the macros.
