# Make basics

You have repaired a mistake in `clock.c`. You build the program, start it, and the mistake is still there. You read the line again. It is right. You add a `printf`, and it does not appear. After half an hour, you begin to doubt your eyes.

This session shows what has happened. Our program consists of two files, and each one was translated by itself:

```c file=clock.h
#ifndef CLOCK_H
#define CLOCK_H

int minutes(int hours);

#endif
```

```c file=clock.c part
#include "clock.h"

int minutes(int hours)
{
    return hours * 6;           /* BROKEN: an hour has 60 minutes */
}
```

```c file=trip.c part
#include <stdio.h>

#include "clock.h"

int main(void)
{
    printf("3 hours are %d minutes\n", minutes(3));
    return 0;
}
```

```console
$ gcc -std=c17 -Wall -Wextra -c trip.c clock.c
$ gcc trip.o clock.o -o trip && ./trip
3 hours are 18 minutes
$ sed -i 's/hours \* 6;/hours * 60;/' clock.c
$ gcc trip.o clock.o -o trip && ./trip
3 hours are 18 minutes
```

(`sed` does here what you would do in the editor: it repairs the line in `clock.c`.) The source text is right now. But look at the last command: it only *links*. You forgot to translate `clock.c` again before. So the linker took the old `clock.o`, which still contains the mistake. You have searched for half an hour in a source text that was already correct.

A computer is much better than you at remembering what must be done again after a change. The program for this is called `make`.

::: goals
- Write a `Makefile` with targets, prerequisites and recipes
- Explain how `make` decides what is out of date
- Avoid repetition with variables
- Use `all`, `clean` and `.PHONY` in the usual way
- Recognise the most common messages for beginners
:::

## The first rule [Core]

`make` reads a file with the name `Makefile`. In it, there are **rules**. A rule says how *one* file is made:

```make file=first.mk
trip: trip.c clock.c clock.h
	gcc -std=c17 -Wall -Wextra trip.c clock.c -o trip
```

Read it like this: "`trip` is made from `trip.c`, `clock.c` and `clock.h`. If you need it, carry out this command."

- In front of the colon stands the **target**, the file that is to be made.
- Behind the colon stand the **prerequisites**, the files that it is made from.
- Below stands the **recipe**, one or more commands for the shell.

One thing is important, and cannot be seen on paper: **in front of each line of a recipe stands a tab character, not spaces.** It is the key to the left of the `Q`.

In this chapter, there are several Makefiles, so each one has a name of its own here. With `-f`, you tell `make` which one to take. If your file is called `Makefile`, you type only `make`.

```console
$ make -f first.mk
gcc -std=c17 -Wall -Wextra trip.c clock.c -o trip
$ ./trip
3 hours are 18 minutes
$ make -f first.mk
make: 'trip' is up to date.
$ touch clock.c
$ make -f first.mk
gcc -std=c17 -Wall -Wextra trip.c clock.c -o trip
```

Follow the four calls:

1. The first `make` prints the command, and carries it out. In this fresh folder, there was no `trip` yet.
2. The program runs. (The result is wrong again, because in this book, each block of commands begins with the files as they are printed above, so without the repair.)
3. The second `make` does *nothing*. `trip` is already there, and none of the files has changed.
4. `touch` sets the time of `clock.c` to now, as if you had just saved it. And `make` builds again.

You did not have to remember what you had changed. That is the whole idea.

::: mental-model The cook who looks at the clock
In a kitchen, a soup stands on the shelf. On its label is the time when it was cooked. The ingredients have such labels, too. Somebody orders soup. The cook does not taste anything. They only compare the labels: "The soup is from 10 o'clock. The carrots were delivered at 9, the potatoes at 9:30. So the soup is still fine." But if new carrots have come at 11, the soup is cooked again.

The soup is the target, the ingredients are the prerequisites, the way of cooking is the recipe. If an ingredient must first be made itself, such as the stock, the cook looks at *its* ingredients before.

**Where this breaks down:** the cook knows that there are carrots in a carrot soup. `make` knows nothing about C. If you do not write down an ingredient, `make` will never miss it.
:::

## How make decides [Core]

Each file has a time at which it was last changed. `ls -l` shows it. `make` needs nothing else:

```flow alt="Does the target exist? No: run the recipe. Yes: is one of the prerequisites newer than the target? Yes: run the recipe. No: do nothing, up to date."
Is there a file with the name of the target? -yes-> Is a prerequisite newer than the target? -no-> Do nothing: it is up to date [good]
Is there a file with the name of the target? -no-> Run the recipe
Is a prerequisite newer than the target? -yes-> Run the recipe
```

But `make` does not begin with this question. If there is a rule for one of the prerequisites, it first brings *this* file up to date, in the same way. Only then does it compare the times. So first the stock, and then the soup.

This has two consequences that are easily forgotten:

- **`make` does not look at the content.** If you only change a comment, or save a file without any change, everything that depends on it is built again. This costs time, but it is never wrong.
- **The options are not a prerequisite.** If you change `-O0` into `-O2` in the Makefile, `make` still says "up to date", because no *file* named in the rule is newer. After changing options, build everything again, with `make clean` (see below) or with `make -B`, which treats everything as out of date.

```quiz
Q: The rule is `game: game.c map.c`. The program also includes `map.h`, and you have just changed this header. What does `make` do?
- [ ] It builds again, because `game.c` includes the header :: `make` does not read your C files. It does not know this.
- [x] Nothing: "`game` is up to date" :: Yes. `map.h` is not in the list, so `make` never looks at it.
- [ ] It reports that `map.h` is missing in the rule :: It cannot know that either.
why: An ingredient that you do not write down is not checked. In the next chapter, the compiler writes these lists for you.
```

## Rules that lead to rules [Core]

With the first Makefile, each change translates *both* files. With two, this does not matter. With two hundred, it does. So we make an object file for each source file first, and then link them, as in [How the build works](09-03-how-the-build-works.md):

```make file=second.mk
trip: trip.o clock.o
	gcc trip.o clock.o -o trip

trip.o: trip.c clock.h
	gcc -std=c17 -Wall -Wextra -c trip.c

clock.o: clock.c clock.h
	gcc -std=c17 -Wall -Wextra -c clock.c
```

Now there are three rules. `trip` needs two object files, and for each of them, there is a rule that says how it is made:

```flow tree alt="trip needs trip.o and clock.o. trip.o needs trip.c and clock.h. clock.o needs clock.c and clock.h."
`trip` needs -> `trip.o`, which needs -> `trip.c`
`trip.o`, which needs -> `clock.h`
`trip` needs -> `clock.o`, which needs -> `clock.c`
`clock.o`, which needs -> `clock.h`, the same file
```

`make` begins with `trip`, and follows the arrows until it comes to files that you have written yourself. Then it works its way back, and builds only what is out of date:

```console
$ make -f second.mk
gcc -std=c17 -Wall -Wextra -c trip.c
gcc -std=c17 -Wall -Wextra -c clock.c
gcc trip.o clock.o -o trip
$ touch clock.c
$ make -f second.mk
gcc -std=c17 -Wall -Wextra -c clock.c
gcc trip.o clock.o -o trip
$ touch clock.h
$ make -f second.mk
gcc -std=c17 -Wall -Wextra -c trip.c
gcc -std=c17 -Wall -Wextra -c clock.c
gcc trip.o clock.o -o trip
```

After the change in `clock.c`, only this file is translated, and then everything is linked. `trip.o` stays as it is. But the header is a prerequisite of both object files. After a change there, both must be translated.

Which target does `make` want to build, if you do not name any? **The first one in the file.** That is why the finished program stands at the top. With `make -f second.mk clock.o`, or simply `make clock.o`, you ask for a certain one.

And the order of the *other* rules does not matter. A Makefile is not a list of steps that are carried out from top to bottom. It is a list of facts: "this is made from that". `make` finds the order by itself.

## Variables: say it once [Core]

In `second.mk`, the options stand there twice. With more files, you would have to change them in many places. So `make` has **variables**. They are texts with a name. You write `NAME = text`, and get the text with `$(NAME)`:

```make file=third.mk
CC = gcc
CFLAGS = -std=c17 -Wall -Wextra -g
OBJECTS = trip.o clock.o

trip: $(OBJECTS)
	$(CC) $(OBJECTS) -o trip

trip.o: trip.c clock.h
	$(CC) $(CFLAGS) -c trip.c

clock.o: clock.c clock.h
	$(CC) $(CFLAGS) -c clock.c
```

```console
$ make -f third.mk
gcc -std=c17 -Wall -Wextra -g -c trip.c
gcc -std=c17 -Wall -Wextra -g -c clock.c
gcc trip.o clock.o -o trip
```

The names are not chosen by chance. Everybody who works with `make` knows them, and `make` itself uses them, too:

| Variable | Meaning |
|---|---|
| `CC` | the C compiler |
| `CFLAGS` | options for the compiler |
| `CPPFLAGS` | options for the preprocessor: `-I`, `-D` |
| `LDFLAGS` | options for linking: `-L`, `-Wl,...` |
| `LDLIBS` | the libraries at the end: `-lm` |

In this small program, we need only the first two. You will use the others in the [next chapter](11-06-make-for-real-projects.md). With these names, somebody who builds your program can choose something else, without changing the file. What stands on the command line wins over the file:

```console continue
$ make -f third.mk -B CFLAGS="-std=c17 -O2"
gcc -std=c17 -O2 -c trip.c
gcc -std=c17 -O2 -c clock.c
gcc trip.o clock.o -o trip
```

(`-B` is needed because no file has changed.)

### $(NAME), $NAME and $$NAME

The round brackets are important. Without them, `make` takes only the *one* letter after the `$`.

There is a second trap. The lines of a recipe are carried out by the shell, and the shell has variables of its own, also with a `$`. `make` looks at the line first, and replaces everything that begins with `$`. If you mean a variable of the *shell*, write `$$`. `make` turns this into a single `$`, and hands it on. (`show` in this Makefile is only a name for the command, and no file. More about it in the next section.)

```make file=dollar.mk
PLACE = here

show:
	@echo "with brackets: $(PLACE)"
	@echo "without: $PLACE"
	@echo "from the shell: $$GUEST"
```

```console
$ GUEST=Ada make -f dollar.mk
with brackets: here
without: LACE
from the shell: Ada
```

`$PLACE` became the empty variable `$P`, and the letters `LACE`. And `$$GUEST` reached the shell as `$GUEST`. There, the variable had the value `Ada`, because we have set it in front of the command. (The `@` in front of a command says: do not print the command itself, only its output.)

## all, clean and .PHONY [Core]

Not every target has to be a file. You will find these two in nearly every Makefile:

```make file=fourth.mk
CC = gcc
CFLAGS = -std=c17 -Wall -Wextra -g
OBJECTS = trip.o clock.o

.PHONY: all clean

all: trip

trip: $(OBJECTS)
	$(CC) $(OBJECTS) -o trip

trip.o: trip.c clock.h
	$(CC) $(CFLAGS) -c trip.c

clock.o: clock.c clock.h
	$(CC) $(CFLAGS) -c clock.c

clean:
	rm -f trip $(OBJECTS)
```

- **`all`** stands at the top, and names everything that should be built normally. It has no recipe, only prerequisites. If a second program is added later, you write it there as well.
- **`clean`** deletes everything that can be made again. (`-f` means that `rm` does not complain about files that are not there.) It is called with `make clean`, and never by itself, because nothing depends on it.

`make` believes that a target is a file. So it looks whether there is a file with the name `clean`. Usually, there is none, and the recipe is carried out. But what if somebody creates a file with this name?

```console
$ make -f fourth.mk > /dev/null
$ touch clean
$ make -f fourth.mk clean
rm -f trip trip.o clock.o
$ grep -v PHONY fourth.mk > without.mk
$ make -f without.mk clean
make: 'clean' is up to date.
```

`fourth.mk` still works, thanks to the line with **`.PHONY`** ("phony" means "not real"). It says: these names are not files, never look for them. In `without.mk`, this line is missing. There, `make` finds a file `clean`. The rule for it names no prerequisites, so nothing can be newer than this file. For `make`, it is up to date for ever, and nothing is deleted.

::: tip Look first, then build
`make -n` prints the commands, but does not carry them out. Use it for Makefiles that somebody else has written, and before a `make clean` that you do not know. `make -j` builds several files at the same time, on all processors. In large projects, this saves most of the waiting time. It works correctly only if all prerequisites are written down.
:::

::: fun-fact The morning with a correct program
In the middle of the 1970s, Stuart Feldman worked at Bell Labs, where Unix and C were made. One day, his colleague Steve Johnson came storming into his office. He was angry, because he had been looking for a mistake in a program that was *correct*. The mistake was already repaired in the source text. But he had forgotten to translate this file again. The same had happened to Feldman, too. Exactly like you at the beginning of this chapter.

So Feldman wrote a small program that remembers this: `make`. In a later interview, he dated it to about 1976.

And the tab? `make` must be able to tell the commands in a Makefile apart from the other lines. At that time, there was a new tool, Lex, which helps with taking texts apart. Feldman wanted to try it out, and got into difficulties with it. So he took the simplest thing that worked: if a line begins with a tab, it is a command. A few weeks later, he already had about a dozen users, most of them friends. Changing the rule would have broken their files, and he did not want to do that to them.

By now, `make` is about fifty years old. The tab is still there.
:::

::: in-firmware The same tool for the chip
Many firmware projects are built with `make`. Only the variables are different: `CC = arm-none-eabi-gcc`, and the options of the chip in `CFLAGS`. Often there is one more target, `flash`, which copies the finished program into the chip. It depends on the program. So `make flash` first builds everything that has changed, and then copies it. You can never put an old version on the chip by mistake.
:::

## Mistakes everyone makes [Core]

::: mistake Spaces in place of the tab
```make file=spaces.mk
trip: trip.c clock.c clock.h
    gcc -std=c17 trip.c clock.c -o trip
```

```console
$ make -f spaces.mk
spaces.mk:2: *** missing separator.  Stop.
```

**What you see:** `missing separator`, with the number of the line. This message does not say a word about tabs, and thousands of people have searched the web for it.

**Why:** `make` recognises a recipe only by the tab at the beginning. A line with spaces looks to it like something else, for which a `:` or a `=` is missing.

**Fixed:** delete the spaces, and press the tab key.

**How to avoid it:** many editors put in spaces when you press the tab key. VS Code knows that a Makefile needs real tabs, if the file has the name `Makefile` or the ending `.mk`. To check, use `cat -A Makefile`: it shows a tab as `^I`.
:::

::: mistake cd in a line of its own
```make file=cd.mk
where:
	cd /tmp
	pwd

together:
	cd /tmp && pwd
```

```console
$ make -f cd.mk where
cd /tmp
pwd
~/11-05-make-basics
$ make -f cd.mk together
cd /tmp && pwd
/tmp
```

**What you see:** in the first case, `pwd` prints the old folder. The `cd` had no effect.

**Why:** `make` starts a *new* shell for each line of a recipe. The first shell goes to `/tmp`, and then it ends. The second one knows nothing about it. The same holds for variables of the shell.

**Fixed:** write both into one line, with `&&`.

**How to avoid it:** think of each line of a recipe as a letter to somebody who has not read the last one.
:::

Some shorter ones:

- **Forgetting a header in the prerequisites.** Then you change the header, and `make` translates only a part of the files. Then one part of your program works with the old version of a structure, and another part with the new one. This leads to very strange crashes. The [next chapter](11-06-make-for-real-projects.md) solves this for good.
- **`No rule to make target 'clok.c', needed by 'trip'`.** Nearly always a spelling mistake, or a missing file.
- **`make: 'clean' is up to date.`** `.PHONY` is missing.
- **A recipe that makes something else than the target.** If the rule says `trip`, but the command creates `Trip`, `make` builds it again each time.
- **Working through a Makefile from top to bottom in your head.** Begin with the target, and ask: what does it need?

::: wondering
**Why not a simple list of commands in a script?** For a small program, a script is fine. But it builds *everything* each time. `make` builds only what is needed, and knows the order by itself.

**What happens if one command fails?** `make` looks at the exit status of each command. If it is not 0, `make` stops at once: `*** [second.mk:5: trip.o] Error 1`. GCC writes no object file if there is an error, so nothing faulty gets into the program. The real reason stands above this line. Scroll up to the first message of GCC.

**Is make only for C?** No. Whenever files are made from other files, it is useful: pictures, documents, reports from data.
:::

## Rules that make already knows [Deeper]

Take a folder without a Makefile, with only this small program in it, `level.c`:

```c file=level.c quiet
#include <stdio.h>

int main(void)
{
    printf("level 1\n");
    return 0;
}
```

Type `make level`. It works! `make` has built-in rules, and one of them says how a program is made from a `.c` file with the same name.

```console
$ mkdir empty
$ cp level.c empty
$ cd empty
$ make level
cc     level.c   -o level
$ make -p 2> /dev/null | grep '^LINK.c ='
LINK.c = $(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) $(TARGET_ARCH)
```

(`make -p` prints everything that `make` knows, and `LINK.c` is the command in this built-in rule.) You see the names from the table again: `CC`, `CFLAGS`, `CPPFLAGS` and `LDFLAGS`. `CC` has the start value `cc`, on Linux usually another name for GCC. The others are empty, and that is why the command above is so short. So `make CFLAGS="-std=c17 -Wall" level` gives you a quick translation with your own options.

This is good to know for small experiments. In a project, write your own rules. Then everybody can see what happens.

## The exact rules [Expert]

- `make` was standardised by POSIX. The book uses GNU Make, the usual one on Linux. macOS brings along a very old version of it (3.81), and BSD systems have another program with the same name, and partly other rules.
- "Newer" means *really* newer. If the times are equal, the target counts as up to date. Modern file systems store fractions of a second, so this rarely matters.
- If the clock of your computer was wrong, or files come from another computer, a file can have a time in the future. `make` then warns with `Clock skew detected`. `touch` on the files helps.
- `A = $(B)` stores the text `$(B)`. What is in `B` is looked up only when `A` is used, so also after `B` has changed further down. `A := $(B)` looks into `B` at once, and stores the result. In longer Makefiles, `:=` is easier to understand.
- `NAME ?= text` sets a variable only if nobody has set it before, neither the Makefile nor an environment variable. `NAME += text` adds something at the end.
- The order is: the command line beats the Makefile, and the Makefile beats the environment. With `make -e`, the environment beats the Makefile.
- If a recipe is interrupted, `make` tries to delete a half-finished target. If a command *fails*, it leaves the file, unless the Makefile contains the line `.DELETE_ON_ERROR:`.

## Exercises [Core]

Save your answers in `my-work/11-05/`, and check them from there with
`python3 ../../tools/try.py 11-05 1`. The exercises are C programs, so that they can be checked. In the solution of exercise 4, there is a complete Makefile to compare with yours.

::: exercise 1 Predict, then change
This program decides like `make`. The times are simple numbers: a larger one is newer, and 0 means that the file does not exist. What does it print?

```c file=ex1-start.c
#include <stdbool.h>
#include <stdio.h>

static bool must_build(int target, const int *needs, int count)
{
    for (int i = 0; i < count; i++) {
        if (needs[i] > target) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    const int needs[] = {10, 25, 14};

    printf("%d\n", must_build(20, needs, 3));
    printf("%d\n", must_build(30, needs, 3));
    printf("%d\n", must_build(0, needs, 0));
    return 0;
}
```

```output for=ex1-start.c predict
1
0
0
```

The last line is not right for a real `make`. If the target does not exist, it must *always* be built, even if it has no prerequisites. Save the program as `ex1.c`, and repair this. It should also print words, `build` or `up to date`:

```
build
up to date
build
```

::: hint
The question about the target itself belongs in front of the loop.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

static bool must_build(int target, const int *needs, int count)
{
    if (target == 0) {
        return true;
    }
    for (int i = 0; i < count; i++) {
        if (needs[i] > target) {
            return true;
        }
    }
    return false;
}

static void report(int target, const int *needs, int count)
{
    printf("%s\n", must_build(target, needs, count) ? "build" : "up to date");
}

int main(void)
{
    const int needs[] = {10, 25, 14};

    report(20, needs, 3);
    report(30, needs, 3);
    report(0, needs, 0);
    return 0;
}
```

```output for=ex1.c
build
up to date
build
```

This is the reason why `clean` works: there is no file with this name, so its recipe is carried out each time.
:::
:::

::: exercise 2 Complete the rule reader
This program reads one line of a Makefile, such as `trip: trip.o clock.o`, and takes it apart. Complete the function `split_rule`. It cuts the line at the first colon. The text in front of it is the target. Then it cuts the rest into words at the spaces, and stores a pointer to each one in `needs`. It hands back the number of words, or -1 if there is no colon. At most `max` words are stored, and the rest is ignored. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>
#include <string.h>

#define MAX_NEEDS 8

/* Cuts line into pieces. Hands back how many prerequisites there are. */
static int split_rule(char *line, char **target, char *needs[], int max)
{
    /* your code here */
    return -1;
}

static void show(const char *text)
{
    char line[100] = "";
    char *target = NULL;
    char *needs[MAX_NEEDS] = {NULL};

    snprintf(line, sizeof line, "%s", text);

    int count = split_rule(line, &target, needs, MAX_NEEDS);

    if (count < 0) {
        printf("missing separator\n");
        return;
    }
    printf("[%s] needs %d:", target, count);
    for (int i = 0; i < count; i++) {
        printf(" [%s]", needs[i]);
    }
    printf("\n");
}

int main(void)
{
    show("trip: trip.o clock.o");
    show("clean:");
    show("all:   trip");
    show("just some words");
    return 0;
}
```

It should print:

```
[trip] needs 2: [trip.o] [clock.o]
[clean] needs 0:
[all] needs 1: [trip]
missing separator
```

::: hint
`strchr` finds the colon. If you write `'\0'` there, the target ends at this place.
:::

::: hint
`strtok(rest, " ")` hands back the first word, and `strtok(NULL, " ")` each following one, until `NULL` comes.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

#define MAX_NEEDS 8

/* Cuts line into pieces. Hands back how many prerequisites there are. */
static int split_rule(char *line, char **target, char *needs[], int max)
{
    char *colon = strchr(line, ':');
    int count = 0;

    if (colon == NULL) {
        return -1;
    }
    *colon = '\0';
    *target = line;
    for (char *word = strtok(colon + 1, " "); word != NULL && count < max;
         word = strtok(NULL, " ")) {
        needs[count] = word;
        count++;
    }
    return count;
}

static void show(const char *text)
{
    char line[100] = "";
    char *target = NULL;
    char *needs[MAX_NEEDS] = {NULL};

    snprintf(line, sizeof line, "%s", text);

    int count = split_rule(line, &target, needs, MAX_NEEDS);

    if (count < 0) {
        printf("missing separator\n");
        return;
    }
    printf("[%s] needs %d:", target, count);
    for (int i = 0; i < count; i++) {
        printf(" [%s]", needs[i]);
    }
    printf("\n");
}

int main(void)
{
    show("trip: trip.o clock.o");
    show("clean:");
    show("all:   trip");
    show("just some words");
    return 0;
}
```

```output for=ex2.c
[trip] needs 2: [trip.o] [clock.o]
[clean] needs 0:
[all] needs 1: [trip]
missing separator
```

The pointers in `needs` lead into the array `line`. So they may only be used as long as `line` lives, which is the case here.
:::
:::

::: exercise 3 Repair the little make
This program contains a small `make`. Each rule has a name, a time (0: does not exist) and a list of prerequisites, by index, which ends with -1. The function `update` brings a target up to date. It first does this for all prerequisites, then decides, and if necessary, it "builds": it prints the name, and gives the target a new time.

`clock.c` was changed at time 50, after everything else had been built. So the program should print:

```
building clock.o
building trip
```

It prints something else. It has two mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>

struct rule {
    const char *name;
    int time;
    int needs[4];               /* ends with -1 */
};

static int now = 100;

static void update(struct rule *all, int index)
{
    struct rule *target = &all[index];
    bool build = target->time == 0;

    for (int i = 0; target->needs[i] != -1; i++) {
        const struct rule *need = &all[target->needs[i]];

        if (need->time < target->time) {
            build = true;
        }
        update(all, target->needs[i]);
    }
    if (build) {
        now++;
        target->time = now;
        printf("building %s\n", target->name);
    }
}

int main(void)
{
    struct rule all[] = {
        {"trip", 40, {1, 2, -1}},
        {"trip.o", 30, {3, 5, -1}},
        {"clock.o", 31, {4, 5, -1}},
        {"trip.c", 10, {-1}},
        {"clock.c", 50, {-1}},
        {"clock.h", 12, {-1}},
    };

    update(all, 0);
    return 0;
}
```

::: hint
When is a target out of date: if the prerequisite is older, or if it is newer?
:::

::: hint
`clock.o` gets a new time while `trip` is being updated. When must `trip` look at this time, before or after?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

struct rule {
    const char *name;
    int time;
    int needs[4];               /* ends with -1 */
};

static int now = 100;

static void update(struct rule *all, int index)
{
    struct rule *target = &all[index];
    bool build = target->time == 0;

    for (int i = 0; target->needs[i] != -1; i++) {
        const struct rule *need = &all[target->needs[i]];

        update(all, target->needs[i]);
        if (need->time > target->time) {
            build = true;
        }
    }
    if (build) {
        now++;
        target->time = now;
        printf("building %s\n", target->name);
    }
}

int main(void)
{
    struct rule all[] = {
        {"trip", 40, {1, 2, -1}},
        {"trip.o", 30, {3, 5, -1}},
        {"clock.o", 31, {4, 5, -1}},
        {"trip.c", 10, {-1}},
        {"clock.c", 50, {-1}},
        {"clock.h", 12, {-1}},
    };

    update(all, 0);
    return 0;
}
```

```output for=ex3.c
building clock.o
building trip
```

First bring the prerequisites up to date, then compare the times. This is the heart of `make`, in fewer than 20 lines. Change the time of `clock.h` to 60, and think about what will be built, before you try it.
:::
:::

::: exercise 4 From an empty file
Write a program in *three* files, and a Makefile for it. The program prints a small table with squares and cubes.

1. `power.h` and `power.c`: two functions `long square(long x)` and `long cube(long x)`.
2. `main.c`: prints a line for each number from 1 to 4, in the form `1 1 1`: the number, its square, its cube.
3. `Makefile`: builds the program `ex4` by way of object files. With variables for the compiler, the options and the object files, and with `all` and `clean`.

Make a folder `my-work/11-05/ex4/` for all of them. The program should print:

```
1 1 1
2 4 8
3 9 27
4 16 64
```

Then test your Makefile. `make` a second time must do nothing. After `touch power.c`, only one file may be translated. After `touch power.h`, two. After `make clean`, only your own four files may be left.

::: hint
Begin with the finished program: what does it need? `main.o` and `power.o`. And what does each of these need?
:::

::: hint
`fourth.mk` from this chapter is nearly what you need. Only the names are different.
:::

::: solution
`power.h`:

```c file=ex4-power.h
#ifndef POWER_H
#define POWER_H

long square(long x);
long cube(long x);

#endif
```

`power.c`:

```c file=ex4-power.c part
#include "ex4-power.h"

long square(long x)
{
    return x * x;
}

long cube(long x)
{
    return x * square(x);
}
```

`main.c`:

```c file=ex4.c with="ex4-power.c" flags="-Wshadow -Wconversion"
#include <stdio.h>

#include "ex4-power.h"

int main(void)
{
    for (long i = 1; i <= 4; i++) {
        printf("%ld %ld %ld\n", i, square(i), cube(i));
    }
    return 0;
}
```

```output for=ex4.c
1 1 1
2 4 8
3 9 27
4 16 64
```

`Makefile`. (In the book, the files have other names, so that they do not get mixed up with those of the other exercises: `ex4.c` is your `main.c`.)

```make file=ex4.mk
CC = gcc
CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -g
OBJECTS = ex4.o ex4-power.o

.PHONY: all clean

all: ex4

ex4: $(OBJECTS)
	$(CC) $(OBJECTS) -o ex4

ex4.o: ex4.c ex4-power.h
	$(CC) $(CFLAGS) -c ex4.c

ex4-power.o: ex4-power.c ex4-power.h
	$(CC) $(CFLAGS) -c ex4-power.c

clean:
	rm -f ex4 $(OBJECTS)
```

And the test:

```console
$ make -f ex4.mk
gcc -std=c17 -Wall -Wextra -Wpedantic -g -c ex4.c
gcc -std=c17 -Wall -Wextra -Wpedantic -g -c ex4-power.c
gcc ex4.o ex4-power.o -o ex4
$ make -f ex4.mk
make: Nothing to be done for 'all'.
$ touch ex4-power.c
$ make -f ex4.mk
gcc -std=c17 -Wall -Wextra -Wpedantic -g -c ex4-power.c
gcc ex4.o ex4-power.o -o ex4
$ make -f ex4.mk clean
rm -f ex4 ex4.o ex4-power.o
```

The second time, `make` says `Nothing to be done for 'all'`, and not `up to date`, because `all` is not a file.
:::
:::

::: challenge 5 A make that reads its file
Combine exercises 2 and 3. Write `ex5.c`. It reads a small Makefile without recipes from the standard input (`./ex5 < rules.txt`). After a line with `---`, a list follows with the time of each file that exists. A file that is not in this list does not exist yet. At the end of the input, the program says what a `make` would build for the first target, and in which order:

```
trip: trip.o clock.o
trip.o: trip.c clock.h
clock.o: clock.c clock.h
---
trip.c 10
clock.c 50
clock.h 12
trip.o 30
clock.o 31
trip 40
```

gives

```
build clock.o
build trip
```

- If there is nothing to do, print `'trip' is up to date`, with the name of the first target.
- If a file does not exist, and there is no rule for it either, print `no rule to make 'clock.c'`, and stop with exit status 2.
- Something that has been built is newer than everything else.
- At most 50 files with at most 8 prerequisites each, and no circles. Names have at most 39 characters.

::: hint
One structure for each file: name, time, whether there is a rule for it, and the indices of its prerequisites. A function `find_or_add(name)` hands back the index of a file, and creates an entry if there is none.
:::

::: hint
`update` from exercise 3 stays nearly as it is. It needs one more question at the beginning, for a file with the time 0 and without a rule.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="trip: trip.o clock.o\ntrip.o: trip.c clock.h\nclock.o: clock.c clock.h\n---\ntrip.c 10\nclock.c 50\nclock.h 12\ntrip.o 30\nclock.o 31\ntrip 40\n"
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FILES 50
#define MAX_NEEDS 8

struct file {
    char name[40];
    int time;                   /* 0: does not exist */
    bool has_rule;
    int needs[MAX_NEEDS];
    int need_count;
};

static struct file files[MAX_FILES];
static int file_count = 0;
static int build_count = 0;

static int find_or_add(const char *name)
{
    for (int i = 0; i < file_count; i++) {
        if (strcmp(files[i].name, name) == 0) {
            return i;
        }
    }
    if (file_count == MAX_FILES) {
        fprintf(stderr, "too many files\n");
        exit(EXIT_FAILURE);
    }
    snprintf(files[file_count].name, sizeof files[file_count].name, "%s", name);
    file_count++;
    return file_count - 1;
}

/* name: need need ... */
static void read_rule(char *line)
{
    char *colon = strchr(line, ':');

    if (colon == NULL) {
        return;
    }
    *colon = '\0';

    struct file *target = &files[find_or_add(line)];

    target->has_rule = true;
    for (char *word = strtok(colon + 1, " \n");
         word != NULL && target->need_count < MAX_NEEDS;
         word = strtok(NULL, " \n")) {
        target->needs[target->need_count] = find_or_add(word);
        target->need_count++;
    }
}

static void read_all(void)
{
    char line[400] = "";
    bool rules = true;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (strcmp(line, "---\n") == 0) {
            rules = false;
        } else if (rules) {
            read_rule(line);
        } else {
            char name[40] = "";
            int time = 0;

            if (sscanf(line, "%39s %d", name, &time) == 2) {
                files[find_or_add(name)].time = time;
            }
        }
    }
}

static void update(int index)
{
    struct file *target = &files[index];
    bool build = target->time == 0;

    if (build && !target->has_rule) {
        printf("no rule to make '%s'\n", target->name);
        exit(2);
    }
    for (int i = 0; i < target->need_count; i++) {
        update(target->needs[i]);
        if (files[target->needs[i]].time > target->time) {
            build = true;
        }
    }
    if (build) {
        build_count++;
        target->time = INT_MAX - MAX_FILES + build_count;
        printf("build %s\n", target->name);
    }
}

int main(void)
{
    read_all();
    if (file_count == 0) {
        fprintf(stderr, "no rules\n");
        return 2;
    }
    update(0);
    if (build_count == 0) {
        printf("'%s' is up to date\n", files[0].name);
    }
    return 0;
}
```

```output for=ex5.c
trip: trip.o clock.o
trip.o: trip.c clock.h
clock.o: clock.c clock.h
---
trip.c 10
clock.c 50
clock.h 12
trip.o 30
clock.o 31
trip 40
build clock.o
build trip
```

```output for=ex5.c input="a: b\n---\nb 5\na 9\n"
a: b
---
b 5
a 9
'a' is up to date
```

```output for=ex5.c input="a: b c\nb: d\n---\nc 5\n" exit=2
a: b c
b: d
---
c 5
no rule to make 'd'
```

`INT_MAX - MAX_FILES + build_count` is newer than any normal time, and each file that is built later is newer still. Since a file is built at most once, 50 numbers are enough. With circles, `update` would never come to an end. The real `make` notices them, and says `Circular a <- b dependency dropped`.
:::
:::

## Quiz [Core]

```quiz
Q: How does `make` know that a target must be built again?
- [ ] It compares the content of the source files with the last version :: It keeps no copies of old versions.
- [x] It compares the times of the files :: Yes. If a prerequisite is newer than the target, the recipe is carried out.
- [ ] It asks GCC :: `make` does not know what the commands mean.
why: That is why `touch` is enough to trigger a build.

Q: `make` says `Makefile:7: *** missing separator.  Stop.` What do you do?
- [x] Look at line 7, and replace the spaces at its beginning by a tab :: Yes. This is by far the most common cause.
- [ ] Add a semicolon at the end of line 7 :: A Makefile is not C.
- [ ] Install a newer version of `make` :: It has been like this for fifty years.
why: `cat -A Makefile` shows a tab as `^I`.

Q: You change `CFLAGS` in the Makefile from `-O0` to `-O2`, and type `make`. What happens?
- [ ] Everything is translated with `-O2` :: Only if something is out of date. A changed option does not make any file in the rules newer.
- [ ] An error, because the object files do not fit any more :: Object files with different `-O` levels can be linked without a problem.
- [x] Nothing, if no source file has changed :: Yes. Use `make clean` before, or `make -B`.
why: `make` compares files, and an option is not a file.

Q: What is `.PHONY: clean` good for?
- [ ] It makes `clean` run automatically after each build :: Nothing depends on `clean`, so it runs only if you ask for it.
- [ ] It hides the commands of `clean` :: An `@` in front of a command does this.
- [x] `clean` works even if there is a file with this name :: Yes. `make` then does not look for a file at all.
why: Without it, "make: 'clean' is up to date" may appear.

Q: Which target does `make` build if you name none?
- [ ] The one with the name `all` :: Only if it stands at the top. The name itself has no special meaning.
- [x] The first one in the file :: Yes. That is why `all` usually stands at the top.
- [ ] All of them, one after the other :: Then `clean` would delete everything again.
why: The order of the other rules does not matter.
```

## Summary [Core]

::: summary
- A rule: target, colon, prerequisites, and below it, with a **tab**, the recipe.
- `make` compares times: is a prerequisite newer than the target?
- It works from the target down to the source files, and builds only what is necessary.
- Write down *every* file that is needed, headers as well.
- Variables: `NAME = text`, and `$(NAME)`. The command line wins.
- `all` at the top, `clean` for tidying up, and both in `.PHONY`.
- Each line of a recipe gets a new shell.

| To do this | Write this |
|---|---|
| build the first target | `make` |
| only look | `make -n` |
| build everything again | `make -B`, or `make clean` and then `make` |
| several at the same time | `make -j` |
| another option, just once | `make -B CFLAGS="-std=c17 -O2"` |
| another file name | `make -f other.mk` |
| see the tabs | `cat -A Makefile` |
:::

For each new file, you now need a new rule with three lines, and in it a list of all headers. With thirty files, nobody keeps these lists right. In the next chapter, one single rule is enough for all of them, and the compiler writes the lists.
