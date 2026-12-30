# Make for real projects

This Makefile builds a program from two source files. It also builds one from two hundred, without a single change:

```make file=project.mk
CC := gcc
CFLAGS := -std=c17 -Wall -Wextra -g
CPPFLAGS := -Iinclude -MMD -MP

SOURCES := $(wildcard src/*.c)
OBJECTS := $(SOURCES:src/%.c=build/%.o)

.PHONY: all clean

all: build/diary

build/diary: $(OBJECTS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/%.o: src/%.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

build:
	mkdir -p $@

clean:
	rm -rf build

-include $(OBJECTS:.o=.d)
```

It expects your `.c` files in a folder `src`, and your headers in a folder `include`. The Makefile itself lies beside these two folders, under the name `Makefile`.

No source file is named in it, and no header. If you put a new `.c` file into the folder `src`, it belongs to the program at the next `make`. And if you change a header, exactly those files are translated again that include it.

At first sight, it looks as if a cat had walked over the keyboard: `$^`, `$@`, `$<`, `%`. But there are only four new ideas in it: a rule for many files, names that `make` finds by itself, a folder for the results, and lists of headers that the compiler writes. This chapter explains them one after the other. At the end, you can read every line, and copy the file into your own projects.

::: goals
- Write one rule for many files, with `%` and the automatic variables
- Let `make` find the source files, and keep your own folder clean
- Let the compiler write the lists of headers, with `-MMD -MP`
- Build a debug and a release version side by side
- Find the cause of the usual messages of `make`
:::

## The example [Core]

A small diary for temperatures. The source files lie in `src`, and the header lies in `include`:

```c file=diary.h
#ifndef DIARY_H
#define DIARY_H

struct reading {
    int hour;
    int degrees;
};

void print_reading(const struct reading *r);

#endif
```

```c file=diary.c part
#include "diary.h"

#include <stdio.h>

void print_reading(const struct reading *r)
{
    printf("%d:00, %d degrees\n", r->hour, r->degrees);
}
```

```c file=main.c with="diary.c"
#include "diary.h"

int main(void)
{
    const struct reading morning = {.hour = 8, .degrees = 21};

    print_reading(&morning);
    return 0;
}
```

```output for=main.c
8:00, 21 degrees
```

```console setup="mkdir src include; mv main.c diary.c src; mv diary.h include; cp project.mk Makefile"
$ ls include src
include:
diary.h

src:
diary.c	 main.c
$ make
mkdir -p build
gcc -Iinclude -MMD -MP -std=c17 -Wall -Wextra -g -c src/diary.c -o build/diary.o
gcc -Iinclude -MMD -MP -std=c17 -Wall -Wextra -g -c src/main.c -o build/main.o
gcc  build/diary.o build/main.o  -o build/diary
$ ./build/diary
8:00, 21 degrees
$ make
make: Nothing to be done for 'all'.
```

Compare what `make` prints with the Makefile above. Somewhere, `$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@` has become a complete command, once for each file. How?

## One rule for many files [Core]

In the last chapter, there was one rule for each object file. All of them looked alike:

`main.o` is made from `main.c`, `clock.o` is made from `clock.c`, and so on.

A **pattern rule** says this once. The `%` stands for any text, and it is the *same* text on both sides:

```
build/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@
```

Suppose that `make` needs `build/diary.o`. It compares this name with `build/%.o`. It fits if `%` is `diary`. Then the source must be `src/diary.c`.

But what should the recipe say? It does not know the names, because they are different each time. For this, there are the **automatic variables**. `make` fills them in anew for each target:

| Variable | Meaning | For `build/diary.o` |
|---|---|---|
| `$@` | the target | `build/diary.o` |
| `$<` | the *first* prerequisite | `src/diary.c` |
| `$^` | *all* prerequisites, without repetition | `src/diary.c` |

You can remember them like this: `$@` is what we are aiming **at**. `$<` is an arrow that points to the left, to the first one. And `$^` looks up, at the whole list.

Why `$<` for translating, and `$^` for linking? A `.c` file is translated together with its headers. But only the first one, the `.c` file, may be in the command. When linking, all object files are needed:

```
build/diary: $(OBJECTS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@
```

```quiz
Q: The rule is `app: main.o list.o`, and the recipe is `gcc $^ -o $@`. Which command does `make` carry out?
- [ ] `gcc main.o -o app` :: This would be `$<`, only the first one.
- [ ] `gcc app -o main.o list.o` :: It is the other way round: `$@` is the target.
- [x] `gcc main.o list.o -o app` :: Yes. `$^` are all prerequisites, and `$@` is the target.
why: `$@` is the target, `$<` the first prerequisite, `$^` all of them.
```

## Finding the files [Core]

Now the two lines at the beginning:

```
SOURCES := $(wildcard src/*.c)
OBJECTS := $(SOURCES:src/%.c=build/%.o)
```

- **`$(wildcard src/*.c)`** asks for the names of all files in `src` that end in `.c`. The `*` means the same as in the terminal: any text. The result is `src/diary.c src/main.c`. (Files in folders *below* `src` are not found. For those, you would add `src/*/*.c`, and make more folders in `build`.)
- **`$(SOURCES:src/%.c=build/%.o)`** takes this list, and changes each name: from `src/%.c` to `build/%.o`. The result is `build/diary.o build/main.o`. A name that does not fit stays as it is.

(`:=` means that the value is calculated once, here and now. With `=`, `make` would look into the folder again each time the variable is used.)

If you are ever unsure what is in a variable, let `make` tell you. `$(info ...)` prints a text while the Makefile is being read:

```make file=info.mk
SOURCES := $(wildcard src/*.c)
OBJECTS := $(SOURCES:src/%.c=build/%.o)
$(info sources: $(SOURCES))
$(info objects: $(OBJECTS))

all:
```

```console setup="mkdir src include; mv main.c diary.c src; mv diary.h include"
$ make -f info.mk
sources: src/diary.c src/main.c
objects: build/diary.o build/main.o
make: Nothing to be done for 'all'.
```

### A folder of its own for the results

All results go into the folder `build`. This has three advantages. Your source folder stays clean. `clean` is a single command, `rm -rf build`, and cannot delete anything of yours. And there can be several such folders, as you will see soon.

But GCC does not create folders. So there is a rule for the folder itself:

```
build/%.o: src/%.c | build

build:
	mkdir -p $@
```

New is the vertical line. Behind it stand prerequisites for which only one thing matters: they must *exist*. Their time does not matter. Why is this needed? The time of a folder changes whenever a file is created in it. If `build` were a normal prerequisite, each new object file would make the folder newer, and so all others would be out of date again.

## The forgotten header [Core]

Until now, one thing was missing in the pattern rule: the headers. `build/%.o: src/%.c` does not say that `diary.o` also depends on `diary.h`. What happens then? Let us try it, with a shorter Makefile, in which the lists of headers are missing:

```make file=forgetful.mk
CC := gcc
CFLAGS := -std=c17 -Wall -Wextra -g -Iinclude
SOURCES := $(wildcard src/*.c)
OBJECTS := $(SOURCES:src/%.c=build/%.o)

build/diary: $(OBJECTS)
	$(CC) $^ -o $@

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	mkdir -p $@
```

The diary should now also store the day. So you add a member at the beginning of the structure in `diary.h`, and print it in `diary.c`. In `main.c`, there is nothing to do for now. (It does not name the new member, so the day gets the value 0 there.) (The `sed` commands make these two changes.)

```console varying-output setup="mkdir src include; mv main.c diary.c src; mv diary.h include; cp forgetful.mk Makefile"
$ make && ./build/diary
mkdir -p build
gcc -std=c17 -Wall -Wextra -g -Iinclude -c src/diary.c -o build/diary.o
gcc -std=c17 -Wall -Wextra -g -Iinclude -c src/main.c -o build/main.o
gcc build/diary.o build/main.o -o build/diary
8:00, 21 degrees
$ sed -i 's/    int hour;/    int day;\n    int hour;/' include/diary.h
$ sed -i 's/"%d:00/"day %d, %d:00/; s/r->hour/r->day, r->hour/' src/diary.c
$ make && ./build/diary
gcc -std=c17 -Wall -Wextra -g -Iinclude -c src/diary.c -o build/diary.o
gcc build/diary.o build/main.o -o build/diary
day 8, 21:00, -1425420288 degrees
```

Look at what `make` has translated: only `diary.c`. And the result is nonsense. It should be `day 0, 8:00, 21 degrees`.

What has happened? `make` did not know that `main.c` includes the header. So `main.o` is still the old one:

| | `main.o` (old) | `diary.o` (new) |
|---|---|---|
| believes that the structure is | `hour`, `degrees` | `day`, `hour`, `degrees` |
| first number, 8 | is the hour | is the day |
| second number, 21 | is the temperature | is the hour |
| third number | does not exist | is the temperature. It is read from the memory *behind* the structure, and whatever happens to be there is printed. |

Two parts of the same program have different ideas of the same structure. There was no error message, neither from GCC nor from the linker. This is one of the nastiest traps in building C programs. The mistake is in *no* source file. You can search for days.

::: mental-model The recipe that lists what was really used
You ask a cook for a list of all ingredients, so that you know when a dish must be cooked again. If the cook writes the list from memory, they forget the pinch of salt. It would be better if somebody stood beside them in the kitchen, and wrote down each thing at the moment when it is taken from the shelf. This list is complete, and it is never out of date.

For a C file, there is somebody who takes every header from the shelf: the preprocessor. So let *it* write the list.

**Where this breaks down:** the list is written *while* cooking. Before the first time, there is none. But this does no harm: then the dish has to be cooked anyway.
:::

## The compiler writes the list: -MMD -MP [Core]

You know `gcc -MM` from [Headers in bigger programs](09-08-headers-in-bigger-programs.md): it prints which files a source file depends on, and in exactly the form of a Makefile rule. `-MMD` does the same *on the side*. It translates as usual, and in addition writes the list into a file with the ending `.d`:

```console setup="mkdir src include; mv main.c diary.c src; mv diary.h include; cp project.mk Makefile"
$ make > /dev/null
$ ls build
diary  diary.d	diary.o	 main.d	 main.o
$ cat build/main.d
build/main.o: src/main.c include/diary.h
include/diary.h:
```

```flow alt="make calls gcc with -MMD. gcc writes main.o and main.d. At the next make, make reads main.d, and knows all headers."
`make` calls `gcc -MMD -c src/main.c` -> GCC reads `main.c` and all its headers -> It writes `main.o`, and the list `main.d` -> The next `make` reads `main.d` -> It knows which headers `main.o` depends on [good]
```

Look at the first line of `main.d`. This is a rule without a recipe: "`build/main.o` depends on `src/main.c` and on `include/diary.h`." So it completes our pattern rule, in which the header was missing. (`make` allows several rules for the same target, as long as only one of them has a recipe. It puts their prerequisites together. The one from the rule with the recipe comes first, so `$<` is still the `.c` file.)

Now `make` must only read these files. This is the last line of the Makefile:

```
-include $(OBJECTS:.o=.d)
```

`include` reads another file as if its text were written here, like `#include` in C. `$(OBJECTS:.o=.d)` is a short form of the replacement from above: only the ending is changed, from `.o` to `.d`. And the `-` in front of it says: "do not complain if a file does not exist". For at the first `make`, there are no `.d` files yet.

Now change the header, and see what happens:

```console continue
$ touch include/diary.h
$ make
gcc -Iinclude -MMD -MP -std=c17 -Wall -Wextra -g -c src/diary.c -o build/diary.o
gcc -Iinclude -MMD -MP -std=c17 -Wall -Wextra -g -c src/main.c -o build/main.o
gcc  build/diary.o build/main.o  -o build/diary
```

Both files are translated again. Nobody had to write down a list.

What is `-MP` good for? Look at the second line in `main.d`: `include/diary.h:`, a target without anything. It protects you if you *delete or rename* a header one day. You also remove the `#include` from `main.c`, and type `make`. But `make` first reads the *old* `main.d`, and there it still says that `main.o` needs this header. The file is not there, and there is no rule for it. So `make` would stop: `No rule to make target 'include/diary.h'`. The additional line is such a rule. It says: "for this file, there is nothing to do." So `make` goes on, translates `main.c`, and gets a new list.

So the recipe is always the same: **`-MMD -MP` in the options, and `-include` with the `.d` files at the end.** (At the end, because the first target in the file is the one that `make` builds by default. The rules from the `.d` files must not get there.)

```quiz
Q: You add `#include "units.h"` to `src/main.c`, and `units.h` is an old file. Then you type `make`. Does `make` know about the new header?
- [ ] No, `make clean` is needed first :: `main.c` itself has changed. This is enough.
- [x] It translates `main.c`, because it has changed, and GCC writes a new `main.d` with `units.h` in it :: Yes. From then on, changes in `units.h` are noticed as well.
- [ ] Yes, because `make` reads the `#include` lines :: `make` never reads C. It is GCC that writes the list.
why: A list can only become wrong if a file in the list changes. And then it is written anew.
```

::: bug-story Harmful, although everybody did it
In the 1990s, the Australian programmer Peter Miller saw the same problems in one large project after another. The builds were slow. Sometimes, `make` did too little, and the finished program was wrong. So people started it twice, to be on the safe side, or deleted everything and began again.

All these projects were organised in the same way. Each folder had a Makefile of its own. The one at the top went into each folder, one after the other, and started another `make` there. This was the usual advice in those days.

Miller showed what was wrong with it. Each of these small `make` programs saw only its own folder. Imagine a header `parse.h` that no human writes. Another program creates it, in the folder `parse`, whenever something changes there. The folder `main` uses this header. If `make` comes to the folder `main` *first*, it still finds the old `parse.h`, and translates with that. Only afterwards does it come to `parse`, and the new header is created. Now the program is finished, and wrong. If you start everything a second time, `main` finds the new header. That is why building twice helped.

So it was not `make` that failed. It decided correctly, but from an incomplete list. Miller called his article "Recursive Make Considered Harmful" ("recursive" because `make` calls `make`). His advice was: *one* `make` for the whole project, which knows *all* dependencies, and the compiler writes the lists of headers. This is what our Makefile does.
:::

## Debug and release side by side [Core]

For debugging, you want `-O0` and the sanitizers, and for the users, `-O2`. If both versions used the same folder, `make` would mix object files from both. So each version gets a folder of its own:

```make file=modes.mk
MODE ?= debug

CC := gcc
CPPFLAGS := -Iinclude -MMD -MP
CFLAGS := -std=c17 -Wall -Wextra

ifeq ($(MODE),release)
CFLAGS += -O2
else
CFLAGS += -g -O0 -fsanitize=address,undefined
LDFLAGS += -fsanitize=address,undefined
endif

BUILD := build/$(MODE)
SOURCES := $(wildcard src/*.c)
OBJECTS := $(SOURCES:src/%.c=$(BUILD)/%.o)

$(BUILD)/diary: $(OBJECTS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $@

-include $(OBJECTS:.o=.d)
```

```console setup="mkdir src include; mv main.c diary.c src; mv diary.h include; cp modes.mk Makefile"
$ make
mkdir -p build/debug
gcc -Iinclude -MMD -MP -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined -c src/diary.c -o build/debug/diary.o
gcc -Iinclude -MMD -MP -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined -c src/main.c -o build/debug/main.o
gcc -fsanitize=address,undefined build/debug/diary.o build/debug/main.o  -o build/debug/diary
$ make MODE=release
mkdir -p build/release
gcc -Iinclude -MMD -MP -std=c17 -Wall -Wextra -O2 -c src/diary.c -o build/release/diary.o
gcc -Iinclude -MMD -MP -std=c17 -Wall -Wextra -O2 -c src/main.c -o build/release/main.o
gcc  build/release/diary.o build/release/main.o  -o build/release/diary
$ ls build
debug  release
```

- `MODE ?= debug` means: `debug`, if nobody has chosen something else.
- `ifeq (A,B)` ... `else` ... `endif` chooses between lines, similar to `#if` in C.
- `+=` adds something at the end of a variable.

Now you can switch between both, and `make` never translates more than necessary.

## Reading the messages of make [Core]

`make` is short with its messages. These are the usual ones:

| Message | It usually means |
|---|---|
| `missing separator` | spaces in place of the tab |
| `No rule to make target 'x', needed by 'y'` | `x` does not exist, and no rule fits. A spelling mistake, a wrong folder, or a header that was deleted (without `-MP`). |
| `*** [Makefile:16: build/main.o] Error 1` | the *command* in line 16 of the Makefile has failed. The real message stands above it. |
| `Nothing to be done for 'all'`, although something has changed | a missing prerequisite, or you are in the wrong folder |
| `warning: overriding recipe for target 'x'` | two rules with a recipe for the same target. The second one wins. |
| `gccc: No such file or directory` | the *shell* does not find a program: a spelling mistake, or it is not installed |

The second message is worth a closer look. In this project, somebody has mistyped a folder in the pattern:

```make file=typo.mk
build/%.o: source/%.c
	gcc -c $< -o $@

build/diary: build/main.o build/diary.o
	gcc $^ -o $@
```

```console setup="mkdir src include build; mv main.c diary.c src; mv diary.h include"
$ make -f typo.mk build/diary
make: *** No rule to make target 'build/main.o', needed by 'build/diary'.  Stop.
```

"No rule to make target `build/main.o`" sounds wrong at first. There *is* a rule! But a pattern rule counts only if its prerequisite exists, or can be made. There is no `source/main.c`. So for `make`, the rule does not fit, and it says so in its own way. Read this message like this: **"I do not know how to get this file. Check the names on both sides."**

If you do not know *why* `make` builds something, ask with `--trace`:

```console setup="mkdir src include; mv main.c diary.c src; mv diary.h include; cp project.mk Makefile; make > /dev/null; touch include/diary.h"
$ make --trace | grep update
Makefile:16: update target 'build/diary.o' due to: include/diary.h
Makefile:16: update target 'build/main.o' due to: include/diary.h
Makefile:13: update target 'build/diary' due to: build/diary.o build/main.o
```

It names the line in the Makefile, the target and the reason: this prerequisite was newer.

::: tip Let the Makefile explain itself
Many projects have a target `help`, which prints the possible commands with a few lines of `@echo`. Whoever sees your project for the first time types `make help`, and knows what to do.
:::

::: in-firmware One more file, and one more trap
In firmware projects, two more kinds of files belong to the prerequisites. The *linker script* decides where everything lies in the memory of the chip. If you change it, the program must be linked again. So it belongs in the rule of the program (which is often called `firmware.elf` there): `firmware.elf: $(OBJECTS) chip.ld`. But then it is also in `$^`, and gets into the command as if it were an object file. That is why such Makefiles write `$(OBJECTS)` in the recipe, and not `$^`.

The second one is the Makefile itself. In firmware, options change often, for example a `-D` with the clock speed of the chip. If you add `Makefile` to the pattern rule, `build/%.o: src/%.c Makefile | build`, everything is built anew after each change of an option. (`$<` still stands for the `.c` file, because it comes first.)
:::

## Mistakes everyone makes [Core]

::: mistake -o is missing in the pattern rule
```make file=no-o.mk
CC := gcc

build/%.o: src/%.c
	$(CC) -Iinclude -c $<
```

```console setup="mkdir src include build; mv main.c diary.c src; mv diary.h include"
$ make -f no-o.mk build/main.o
gcc -Iinclude -c src/main.c
$ make -f no-o.mk build/main.o
gcc -Iinclude -c src/main.c
$ ls build *.o
main.o

build:
```

**What you see:** `make` carries out the same command again and again. And in your main folder, there is suddenly a `main.o`.

**Why:** without `-o`, GCC puts the result into the current folder. The rule had promised `build/main.o`, but this file never comes into being. So it is missing the next time as well.

**Fixed:** `$(CC) -Iinclude -c $< -o $@`

**How to avoid it:** each recipe should create exactly the file `$@`. So `$@` should appear in nearly every recipe.
:::

::: mistake A new file with a function that is already there
Because of `wildcard`, *every* `.c` file in `src` belongs to the program. Somebody makes a copy, before changing something:

```console setup="mkdir src include; mv main.c diary.c src; mv diary.h include; cp project.mk Makefile"
$ cp src/diary.c src/diary-old.c
$ make 2>&1 | grep -o 'multiple definition.*;'
multiple definition of `print_reading';
```

**What you see:** the linker complains about a function that is there twice.

**Why:** `src/diary-old.c` was found, translated and linked as well.

**Fixed:** delete the copy.

**How to avoid it:** do not keep old versions as copies. For that, there is Git, in [11-11](11-11-git-basics.md). Some projects do without `wildcard` for this reason, and list their files by hand.
:::

Some shorter ones:

- **`$@` in the shell.** In a script, `$@` means something quite different: all arguments. In a Makefile, it is always the target.
- **`$(wildcard ...)` for files that do not exist yet.** It finds only what is there at the start. That is why we look for the `.c` files, and calculate the names of the `.o` files from them.
- **`-MMD` without `-include`.** Then the lists are written, and nobody reads them.
- **A space at the end of a variable.** `BUILD := build ` contains the space, and `$(BUILD)/x` becomes two words.
- **Spaces in file names.** `make` separates names by spaces, and cannot handle them properly. Do not use any.

::: wondering
**Do I have to be able to write this from memory?** No. Nearly nobody writes a Makefile from an empty page. One copies the last good one, and changes the name of the program. But you should be able to *read* it. Otherwise, you cannot repair it.

**Why does the pattern rule not simply contain `include/*.h` as prerequisites?** You can do this: `build/%.o: src/%.c $(wildcard include/*.h)`. It is safe, but each change in any header then translates *everything*. For a small project, this is quite all right.

**If this Makefile is so good, why does the next chapter begin with another tool?** Because it is made for GCC, for Linux and for one program. As soon as Windows, other compilers, libraries and tests are added, it becomes long. CMake writes such files for you.
:::

## Some more tools [Deeper]

**Functions of `make`.** `wildcard` and `info` are two of many. `$(shell command)` runs a command, and hands back its output, for example the version from Git. `$(filter %.c,$(FILES))` keeps only the names that fit. `$(notdir src/main.c)` is `main.c`. And `$(patsubst src/%.c,build/%.o,$(SOURCES))` is the long form of the replacement that we have used.

**Values for a single target.** An option can also belong to one target, and to everything that it needs:

```
build/slow.o: CFLAGS += -O3
```

This translates only `slow.c` with `-O3`.

**`.DELETE_ON_ERROR:`** as a line of its own is recommended for every Makefile. If a command fails after it has already written half of a file, `make` then deletes this file. Otherwise, the next `make` would take the half-finished file for up to date.

**Faster builds.** `make -j` works on several files at the same time, normally one for each core of the processor. In the terminal, you type `make -j$(nproc)`: `nproc` is a small program that prints the number of cores. And the tool `ccache`, in front of the compiler (`CC := ccache gcc`), remembers earlier results. If exactly the same text is translated again, for example after a `make clean`, it hands back the old result.

## The exact rules [Expert]

- `%` in a pattern matches any text that is not empty. In the prerequisites, it stands for the same text, the *stem*. In the recipe, `$*` is the stem.
- If several pattern rules fit, GNU Make takes the one with the shortest stem, so the most exact one.
- `$^` leaves out repetitions, and prerequisites behind `|`. `$+` keeps repetitions, and `$?` contains only the prerequisites that are newer than the target.
- `VAR = x` is replaced at each use, `VAR := x` at once. With `=`, the value is calculated each time, which can be expensive with `$(shell ...)`. `A = $(A) x` is an error, because it would never end. `A := $(A) x` and `A += x` work.
- `-MMD` leaves out the headers of the system, such as `stdio.h`. `-MD` lists them, too.

## Exercises [Core]

Save your answers in `my-work/11-06/`, and check them from there with
`python3 ../../tools/try.py 11-06 1`. (Again, these are C programs: they do in small what `make` does.) There is also an exercise that no script checks. Take your `ex4` from the last chapter. Put the two `.c` files into a folder `src`, and the header into `include`. Copy the Makefile from the beginning of this chapter beside them, and change the name `diary` to `ex4`. It is solved if `make` builds the program, and if `touch include/power.h` leads to two translations.

::: exercise 1 Predict, then change
This program does what `$(SOURCES:src/%.c=build/%.o)` does. What does it print?

```c file=ex1-start.c
#include <stdio.h>
#include <string.h>

static void print_object(const char *source)
{
    int stem = (int)strlen(source) - 4 - 2;     /* without src/ and .c */

    printf("build/%.*s.o\n", stem, source + 4);
}

int main(void)
{
    print_object("src/main.c");
    print_object("src/list/node.c");
    return 0;
}
```

```output for=ex1-start.c predict
build/main.o
build/list/node.o
```

Save it as `ex1.c`. The program believes everything. `docs/readme.txt` would become nonsense. Change the function so that it checks both: does the name begin with `src/`, does it end with `.c`, and is there at least one character in between? If something does not fit, the name stays as it is, as `make` does it. For the names `src/main.c`, `docs/readme.txt`, `src/.c` and `src/list/node.c`, it should print:

```
build/main.o
docs/readme.txt
src/.c
build/list/node.o
```

::: hint
`strncmp(name, "src/", 4)` checks the beginning.
:::

::: hint
Check the length first. `source + length - 2` is only allowed if there are at least two characters.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

static void print_object(const char *source)
{
    size_t length = strlen(source);

    if (length < 7 || strncmp(source, "src/", 4) != 0
        || strcmp(source + length - 2, ".c") != 0) {
        printf("%s\n", source);
        return;
    }
    printf("build/%.*s.o\n", (int)(length - 6), source + 4);
}

int main(void)
{
    print_object("src/main.c");
    print_object("docs/readme.txt");
    print_object("src/.c");
    print_object("src/list/node.c");
    return 0;
}
```

```output for=ex1.c
build/main.o
docs/readme.txt
src/.c
build/list/node.o
```

`src/` has 4 characters, `.c` has 2, and at least one must be in between: together 7. `||` stops at the first true condition, so `source + length - 2` is never calculated for a name that is too short.
:::
:::

::: exercise 2 Complete the automatic variables
Complete the function `expand`. It prints a recipe, and replaces `$@` by the target, `$<` by the first prerequisite, and `$^` by all of them, with one space between them. `$$` becomes a single `$`. All other characters stay as they are. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

struct rule {
    const char *target;
    const char *needs[4];
    int need_count;
};

static void expand(const char *recipe, const struct rule *rule)
{
    /* your code here */
    printf("\n");
}

int main(void)
{
    const struct rule object = {"build/main.o", {"src/main.c", "diary.h"}, 2};
    const struct rule program = {"diary", {"main.o", "diary.o"}, 2};

    expand("gcc -c $< -o $@", &object);
    expand("gcc $^ -lm -o $@", &program);
    expand("echo $$HOME costs 5$", &program);
    return 0;
}
```

It should print:

```
gcc -c src/main.c -o build/main.o
gcc main.o diary.o -lm -o diary
echo $HOME costs 5$
```

::: hint
Go through the recipe character by character. For a `$`, look at the next character with a `switch`, and skip it afterwards.
:::

::: hint
The last `$` in the third recipe is followed by the end mark. Take care not to skip that.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>

struct rule {
    const char *target;
    const char *needs[4];
    int need_count;
};

static void print_all(const struct rule *rule)
{
    for (int i = 0; i < rule->need_count; i++) {
        printf("%s%s", i > 0 ? " " : "", rule->needs[i]);
    }
}

static void expand(const char *recipe, const struct rule *rule)
{
    for (const char *p = recipe; *p != '\0'; p++) {
        if (*p != '$') {
            putchar(*p);
            continue;
        }
        switch (p[1]) {
        case '@':
            printf("%s", rule->target);
            p++;
            break;
        case '<':
            printf("%s", rule->need_count > 0 ? rule->needs[0] : "");
            p++;
            break;
        case '^':
            print_all(rule);
            p++;
            break;
        case '$':
            putchar('$');
            p++;
            break;
        default:
            putchar('$');
            break;
        }
    }
    printf("\n");
}

int main(void)
{
    const struct rule object = {"build/main.o", {"src/main.c", "diary.h"}, 2};
    const struct rule program = {"diary", {"main.o", "diary.o"}, 2};

    expand("gcc -c $< -o $@", &object);
    expand("gcc $^ -lm -o $@", &program);
    expand("echo $$HOME costs 5$", &program);
    return 0;
}
```

```output for=ex2.c
gcc -c src/main.c -o build/main.o
gcc main.o diary.o -lm -o diary
echo $HOME costs 5$
```

`p[1]` is always allowed, because `*p` is a `$`, and so not the end mark. Only in the known cases, `p` moves on by one more.
:::
:::

::: exercise 3 Repair the pattern
The function `match` compares a name with a pattern that contains one `%`. If it fits, it copies the *stem* (the text for which the `%` stands) into `stem`, and hands back `true`. The program should print:

```
build/%.o with build/main.o: main
build/%.o with build/main.d: no
%.o with .o: no
a%a with a: no
lib%.a with libshapes.a: shapes
```

It has three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool match(const char *pattern, const char *name, char *stem, size_t size)
{
    const char *percent = strchr(pattern, '%');
    size_t before = (size_t)(percent - pattern);
    size_t after = strlen(percent);
    size_t length = strlen(name);

    if (length < before + after) {
        return false;
    }
    if (strncmp(name, pattern, before) != 0
        || strcmp(name + length - after, percent + 1) != 0) {
        return false;
    }

    size_t stem_length = length - before;

    if (stem_length >= size) {
        return false;
    }
    memcpy(stem, name + before, stem_length);
    stem[stem_length] = '\0';
    return true;
}

static void show(const char *pattern, const char *name)
{
    char stem[40] = "";

    printf("%s with %s: %s\n", pattern, name,
           match(pattern, name, stem, sizeof stem) ? stem : "no");
}

int main(void)
{
    show("build/%.o", "build/main.o");
    show("build/%.o", "build/main.d");
    show("%.o", ".o");
    show("a%a", "a");
    show("lib%.a", "libshapes.a");
    return 0;
}
```

::: hint
`strlen(percent)` counts the `%` as well. How long is only the part behind it?
:::

::: hint
The stem must have at least one character. And from which two ends must something be taken away, to get its length?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool match(const char *pattern, const char *name, char *stem, size_t size)
{
    const char *percent = strchr(pattern, '%');

    if (percent == NULL) {
        return false;
    }

    size_t before = (size_t)(percent - pattern);
    size_t after = strlen(percent + 1);
    size_t length = strlen(name);

    if (length < before + after + 1) {
        return false;
    }
    if (strncmp(name, pattern, before) != 0
        || strcmp(name + length - after, percent + 1) != 0) {
        return false;
    }

    size_t stem_length = length - before - after;

    if (stem_length >= size) {
        return false;
    }
    memcpy(stem, name + before, stem_length);
    stem[stem_length] = '\0';
    return true;
}

static void show(const char *pattern, const char *name)
{
    char stem[40] = "";

    printf("%s with %s: %s\n", pattern, name,
           match(pattern, name, stem, sizeof stem) ? stem : "no");
}

int main(void)
{
    show("build/%.o", "build/main.o");
    show("build/%.o", "build/main.d");
    show("%.o", ".o");
    show("a%a", "a");
    show("lib%.a", "libshapes.a");
    return 0;
}
```

```output for=ex3.c
build/%.o with build/main.o: main
build/%.o with build/main.d: no
%.o with .o: no
a%a with a: no
lib%.a with libshapes.a: shapes
```

The mistakes: the length behind the `%` was one too large, an empty stem was allowed, and the end was not taken away from the stem. The solution also handles a pattern without `%`. Before, `strlen` would have been called with `NULL`. The example with `a%a` is important: the `a` at the beginning must not count for the end as well.
:::
:::

::: exercise 4 From an empty file
Write a small `gcc -MM`. The program `ex4.c` gets the name of a source file as its argument, and reads the text of this file from the standard input. So you start it with `./ex4 main.c < main.c`. It prints a rule with all headers that are included in quotes. For `./ex4 main.c` and the input

```
#include <stdio.h>
#include "diary.h"
  #  include "units.h"
#include "diary.h"
// see "notes.h"
int x;
```

it prints

```
main.o: main.c diary.h units.h
```

- Before and after the `#`, there can be spaces or tabs.
- Headers in angle brackets are left out. A header that occurs twice is listed only once.
- The target has the same name as the source file, with `.o` in place of `.c`. If the name does not end in `.c`, or without exactly one argument, print `Usage: ex4 FILE.c` on `stderr`, and hand back 2.
- At most 50 headers, each with at most 99 characters, are needed.

::: hint
`sscanf` can do most of the work. A space in the format skips any number of spaces and tabs, also none.
:::

::: hint
`sscanf(line, " # include \"%99[^\"]\"", name)` hands back 1 if a name was found.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" args="main.c" input="#include <stdio.h>\n#include \"diary.h\"\n  #  include \"units.h\"\n#include \"diary.h\"\n// see \"notes.h\"\nint x;\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_HEADERS 50

static bool is_known(char headers[][100], int count, const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(headers[i], name) == 0) {
            return true;
        }
    }
    return false;
}

int main(int argc, char *argv[])
{
    static char headers[MAX_HEADERS][100];
    char line[500] = "";
    int count = 0;
    size_t length = argc == 2 ? strlen(argv[1]) : 0;

    if (length < 3 || strcmp(argv[1] + length - 2, ".c") != 0) {
        fprintf(stderr, "Usage: ex4 FILE.c\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[100] = "";

        if (sscanf(line, " # include \"%99[^\"]\"", name) == 1
            && !is_known(headers, count, name) && count < MAX_HEADERS) {
            strcpy(headers[count], name);
            count++;
        }
    }
    printf("%.*s.o: %s", (int)(length - 2), argv[1], argv[1]);
    for (int i = 0; i < count; i++) {
        printf(" %s", headers[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c
#include <stdio.h>
#include "diary.h"
  #  include "units.h"
#include "diary.h"
// see "notes.h"
int x;
main.o: main.c diary.h units.h
```

```output for=ex4.c args="empty.c" input="int y;\n"
int y;
empty.o: empty.c
```

```output for=ex4.c args="notes.txt" input="" exit=2
Usage: ex4 FILE.c
```

GCC does more: it also looks into the headers themselves, and lists what *they* include. And it knows `#if`, so it does not list a header that is cut out. That is why one asks the compiler, and does not search the text oneself.
:::
:::

::: challenge 5 One pattern rule at work
Combine exercises 2 and 3. Write `ex5.c`. The input consists of a pattern rule, its recipe, and then one target in each line:

```
build/%.o: src/%.c common.h
gcc -c $< -o $@
build/main.o
build/diary.o
notes.txt
```

For each target that fits the pattern, print the finished command. For all others, print the message of `make`:

```
gcc -c src/main.c -o build/main.o
gcc -c src/diary.c -o build/diary.o
No rule to make target 'notes.txt'
```

- The rule has exactly one target pattern, and 1 to 8 prerequisites. In a prerequisite without `%`, nothing is replaced.
- Lines have at most 199 characters, and finished names at most 99. If something is too long or does not fit this description, print `bad rule` on `stderr`, and hand back 2.
- In the recipe, `$@`, `$<`, `$^` and `$$` are needed.

::: hint
Take the functions `match` and `expand` from the exercises, and make room for 8 prerequisites. New is only a function that puts the stem in place of the `%`.
:::

::: hint
First cut the rule at the colon, and then the rest with `strtok`. For each target: `match` the pattern, build all prerequisites with the stem, and then `expand`.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="build/%.o: src/%.c common.h\ngcc -c $< -o $@\nbuild/main.o\nbuild/diary.o\nnotes.txt\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_NEEDS 8
#define MAX_NAME 100

struct rule {
    const char *target;                 /* patterns, or finished names */
    const char *needs[MAX_NEEDS];
    int need_count;
};

static bool read_line(char *line, int size)
{
    if (fgets(line, size, stdin) == NULL) {
        return false;
    }
    line[strcspn(line, "\n")] = '\0';
    return true;
}

static bool split_rule(char *line, struct rule *rule)
{
    char *colon = strchr(line, ':');

    if (colon == NULL) {
        return false;
    }
    *colon = '\0';
    rule->target = line;
    rule->need_count = 0;
    for (char *word = strtok(colon + 1, " "); word != NULL;
         word = strtok(NULL, " ")) {
        if (rule->need_count == MAX_NEEDS) {
            return false;
        }
        rule->needs[rule->need_count] = word;
        rule->need_count++;
    }
    return strchr(rule->target, '%') != NULL && rule->need_count > 0;
}

/* The pattern must contain a %. */
static bool match(const char *pattern, const char *name, char stem[MAX_NAME])
{
    const char *percent = strchr(pattern, '%');
    size_t before = (size_t)(percent - pattern);
    size_t after = strlen(percent + 1);
    size_t length = strlen(name);

    if (length < before + after + 1 || length - before - after >= MAX_NAME
        || strncmp(name, pattern, before) != 0
        || strcmp(name + length - after, percent + 1) != 0) {
        return false;
    }
    memcpy(stem, name + before, length - before - after);
    stem[length - before - after] = '\0';
    return true;
}

/* Puts the stem in place of the %. false if there is no room. */
static bool fill_in(char out[MAX_NAME], const char *pattern, const char *stem)
{
    const char *percent = strchr(pattern, '%');
    int length = 0;

    if (percent == NULL) {
        length = snprintf(out, MAX_NAME, "%s", pattern);
    } else {
        length = snprintf(out, MAX_NAME, "%.*s%s%s", (int)(percent - pattern),
                          pattern, stem, percent + 1);
    }
    return length >= 0 && length < MAX_NAME;
}

static void expand(const char *recipe, const struct rule *rule)
{
    for (const char *p = recipe; *p != '\0'; p++) {
        if (*p != '$' || p[1] == '\0' || strchr("@<^$", p[1]) == NULL) {
            putchar(*p);
            continue;
        }
        p++;
        if (*p == '@') {
            printf("%s", rule->target);
        } else if (*p == '<') {
            printf("%s", rule->needs[0]);
        } else if (*p == '$') {
            putchar('$');
        } else {
            for (int i = 0; i < rule->need_count; i++) {
                printf("%s%s", i > 0 ? " " : "", rule->needs[i]);
            }
        }
    }
    printf("\n");
}

static bool build(const struct rule *pattern, const char *recipe,
                  const char *target)
{
    char stem[MAX_NAME] = "";
    char names[MAX_NEEDS][MAX_NAME];
    struct rule finished = {target, {NULL}, pattern->need_count};

    if (!match(pattern->target, target, stem)) {
        printf("No rule to make target '%s'\n", target);
        return true;
    }
    for (int i = 0; i < pattern->need_count; i++) {
        if (!fill_in(names[i], pattern->needs[i], stem)) {
            return false;
        }
        finished.needs[i] = names[i];
    }
    expand(recipe, &finished);
    return true;
}

int main(void)
{
    char rule_line[200] = "";
    char recipe[200] = "";
    char target[200] = "";
    struct rule pattern = {NULL, {NULL}, 0};
    bool good = read_line(rule_line, sizeof rule_line)
        && read_line(recipe, sizeof recipe) && split_rule(rule_line, &pattern);

    while (good && read_line(target, sizeof target)) {
        good = build(&pattern, recipe, target);
    }
    if (!good) {
        fprintf(stderr, "bad rule\n");
        return 2;
    }
    return 0;
}
```

```output for=ex5.c
build/%.o: src/%.c common.h
gcc -c $< -o $@
build/main.o
gcc -c src/main.c -o build/main.o
build/diary.o
gcc -c src/diary.c -o build/diary.o
notes.txt
No rule to make target 'notes.txt'
```

```output for=ex5.c input="lib%.a: %.o extra.o\nar rcs $@ $^ # $$5\nlibshapes.a\n"
lib%.a: %.o extra.o
ar rcs $@ $^ # $$5
libshapes.a
ar rcs libshapes.a shapes.o extra.o # $5
```

```output for=ex5.c input="no colon here\nx\n" exit=2
no colon here
x
bad rule
```

`strchr("@<^$", p[1])` would also find the end mark of the text `"@<^$"`, if `p[1]` were `'\0'`. That is why this case is asked for first.
:::
:::

## Quiz [Core]

```quiz
Q: In `build/%.o: src/%.c`, what does `$<` stand for when `build/list.o` is made?
- [ ] `build/list.o` :: This is the target, `$@`.
- [ ] `list` :: This is the stem, the text for the `%`.
- [x] `src/list.c` :: Yes. The first prerequisite.
why: `$@` is the target, and `$<` the first prerequisite.

Q: You have changed only a header. `make` says "Nothing to be done". What is missing in the Makefile?
- [x] The `.d` files: `-MMD -MP` for the compiler, and `-include` for `make` :: Yes. Without them, `make` does not know which files include the header.
- [ ] `.PHONY` for the header :: A header is a real file.
- [ ] `$(wildcard include/*.h)` in `SOURCES` :: Then the headers would be translated and linked like source files.
why: Until it is repaired, `make clean` helps. But one forgets that at the wrong moment.

Q: Why does the `-` stand in front of `-include $(OBJECTS:.o=.d)`?
- [ ] It says that the files are read last :: The order is given by the place in the file.
- [x] At the first build, these files do not exist yet, and `make` should not complain about it :: Yes. Then everything has to be translated anyway.
- [ ] It deletes the files afterwards :: They are needed at the next `make`.
why: The lists are created while translating.

Q: `make` reports `*** [Makefile:14: build/main.o] Error 1`. Where is the mistake?
- [ ] In line 14 of the Makefile :: This line contains the command that has failed. The command itself is usually fine.
- [ ] In `build/main.o` :: This file was not even made.
- [x] Probably in `main.c`: the message of GCC above this line tells more :: Yes. `make` only reports that the command has ended with exit status 1.
why: Scroll up to the first message, as always.

Q: Why do a debug build and a release build need different folders?
- [x] `make` compares only times, and would mix object files with different options :: Yes. It does not notice that the options have changed.
- [ ] Because both programs must have different names :: They can have the same name, if they lie in different folders.
- [ ] Because GCC cannot overwrite any files :: It can, and does it all the time.
why: Object files with `-fsanitize` in only one part of the program would not even link.
```

## Summary [Core]

::: summary
- `build/%.o: src/%.c`: one rule for all files. `%` is the same text on both sides.
- `$@` target, `$<` first prerequisite, `$^` all prerequisites.
- `$(wildcard src/*.c)` finds files, and `$(SOURCES:src/%.c=build/%.o)` changes names.
- `| build` means: it must exist, but its time does not matter.
- A forgotten header leads to a program whose parts do not fit together. `-MMD -MP` and `-include` prevent it.
- One folder for each set of options.

| To do this | Write this |
|---|---|
| lists of headers | `CPPFLAGS := -MMD -MP`, and `-include $(OBJECTS:.o=.d)` |
| what is in a variable? | `$(info $(SOURCES))` |
| why is this built? | `make --trace` |
| only look | `make -n` |
| a value from outside | `MODE ?= debug`, then `make MODE=release` |
| all cores | `make -j$(nproc)` |
:::

You now have a Makefile that is good enough for most projects on Linux. A friend with Windows and Visual Studio cannot do anything with it. Another one wants to use Clang, and a third one your library in a project of their own. Must there be a new build file for each of them? No, only one, on a higher level.
