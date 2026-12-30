# GCC stages and warnings

Three temperatures were measured last night: -4, -6 and -2 degrees. This program is meant to print the coldest one and the average. The right answer is: coldest -6, average -4.

```c file=night.c broken drop="-Wall -Wextra"
#include <stdio.h>

static int average(const int *list, unsigned count)
{
    int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += list[i];
    }
    return sum / count;
}

int main(void)
{
    const int night[] = {-4, -6, -2};
    int coldest = night[0];

    for (int i = 1; i < 3; i++) {
        if (night[i] < coldest) {
            coldest == night[i];
        }
    }
    printf("coldest %d, average %d\n", coldest, average(night, 3));
    return 0;
}
```

```output for=night.c
coldest -4, average 1431655761
```

Both numbers are wrong, and the average is absurd: more than a thousand million degrees. Now ask GCC what it thinks of this file. Ask four times, and each time with more options. The messages of GCC are long, so `2>&1 | grep warning` shows only the lines that contain the word `warning`:

```console
$ gcc -std=c17 night.c -o night 2>&1 | grep warning
$ gcc -std=c17 -Wall night.c -o night 2>&1 | grep warning
night.c:20:21: warning: statement with no effect [-Wunused-value]
$ gcc -std=c17 -Wall -Wextra night.c -o night 2>&1 | grep warning
night.c:7:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘unsigned int’ [-Wsign-compare]
night.c:20:21: warning: statement with no effect [-Wunused-value]
$ gcc -std=c17 -Wall -Wextra -Wconversion night.c -o night 2>&1 | grep warning
night.c:7:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘unsigned int’ [-Wsign-compare]
night.c:10:16: warning: conversion to ‘unsigned int’ from ‘int’ may change the sign of the result [-Wsign-conversion]
night.c:10:16: warning: conversion to ‘int’ from ‘unsigned int’ may change the sign of the result [-Wsign-conversion]
night.c:20:21: warning: statement with no effect [-Wunused-value]
```

The first time, GCC says nothing at all. The second time, it finds the first mistake: `==` in place of `=`, so `coldest` never gets a new value. Only the fourth time does it name line 10, `return sum / count;`, which spoils the average.

It is the same compiler and the same file each time. GCC is able to find these places, but it does not tell you unless you ask. In this chapter, you learn how to ask: for warnings, for one stage of the build, and for a certain version of C.

::: goals
- Stop GCC after any stage, and know which stage answers which question
- Choose warnings on purpose, and know what `-Wall` leaves out
- Deal with a warning properly, and silence one only where it is right
- Explain what `-std` changes, and why the book always writes it
- Recognise the most common errors of GCC, sorted by who is speaking
:::

## One command for each stage [Core]

You know the stages from [How the build works](09-03-how-the-build-works.md): preprocessor, compiler, assembler, linker. There, you looked at them to understand them. Now they become tools. Each one can answer a certain kind of question:

| Your question | Option | Look at |
|---|---|---|
| What did my macro or my `#include` turn into? | `-E` | C text, on the screen |
| Which instructions did the compiler choose? | `-S` | `name.s` |
| Is this one file correct, without the rest of the program? | `-c` | `name.o`, or the messages |
| Does the whole program fit together? | none of them | the program |

With `-o`, you choose the name of the result, whatever the stage. Without `-o`, GCC chooses it:

- `-E` writes to the screen.
- `-S` and `-c` keep the name of the source file, and change the ending: `night.s`, `night.o`.
- The finished program is called `a.out`. The name is short for "assembler output", and is more than fifty years old.

Here is a case for `-E`. A lamp shines for 1 hour in the evening, and today for 2 hours longer. So these are 3 hours, and the program should print them in minutes:

```c file=lamp.c broken
#include <stdio.h>

#define MINUTES(hours) (hours * 60)

int main(void)
{
    int evening = 1;

    printf("%d minutes\n", MINUTES(evening + 2));
    return 0;
}
```

```output for=lamp.c
121 minutes
```

3 hours are 180 minutes, so 121 is wrong. The C code in `main` looks right. In such a case, look at what the compiler really gets:

```console
$ gcc -std=c17 -E lamp.c | tail -n 7
int main(void)
{
    int evening = 1;

    printf("%d minutes\n", (evening + 2 * 60));
    return 0;
}
```

There it is: `(evening + 2 * 60)`. The macro put in the text as it was, and multiplication comes before addition. So the program calculates 1 + 120. The cure is the one from [Macros](09-10-macros.md): brackets round the parameter, `((hours) * 60)`.

### All stages at once

If you do not know yet at which stage something goes wrong, let GCC keep everything. `-save-temps` means "save the temporary files":

```console
$ gcc -std=c17 -save-temps lamp.c -o lamp
$ ls lamp*
lamp  lamp.c  lamp.i  lamp.o  lamp.s
```

The program is there as usual, and beside it the result of each stage: `.i` from the preprocessor, `.s` from the compiler, `.o` from the assembler. (Delete them afterwards. They are easily made again.)

```quiz
Q: You changed one file of a large program, and only want to know whether this file has mistakes. Which command is the quickest?
- [ ] `gcc -E motor.c` :: The preprocessor does not know C. It would not notice a missing semicolon.
- [x] `gcc -Wall -Wextra -c motor.c` :: Yes. The file goes through the compiler, with all its messages, and nothing is linked.
- [ ] `gcc -Wall -Wextra motor.c -o motor` :: This also calls the linker, and it complains that the other files are missing.
why: `-c` checks one translation unit by itself.
```

## What -Wall does not tell you [Core]

`-Wall` looks like "all warnings". It is not. The name is old. Over the years, GCC has learned many new warnings, but most of them were not added to `-Wall`, because this would have flooded old programs with messages. You can let GCC count for you. `-Q --help=warnings` prints a list of all warnings, and says for each one whether it is switched on:

```console
$ gcc -std=c17 -Q --help=warnings | grep -c enabled
116
$ gcc -std=c17 -Wall -Q --help=warnings | grep -c enabled
170
$ gcc -std=c17 -Wall -Wextra -Q --help=warnings | grep -c enabled
190
$ gcc -std=c17 -Wall -Wextra -Wpedantic -Q --help=warnings | grep -c enabled
194
```

(`grep -c` counts the lines that contain the word. Your numbers may differ, because every version of GCC has other warnings.)

So the options are *groups*. Each one switches on a whole set:

- **`-Wall`**: things that are nearly always a mistake, and easy to avoid. Examples: a statement without effect, a variable that nobody uses, a wrong letter in `printf`.
- **`-Wextra`**: another set, with a few more false alarms. Example: comparing a signed with an unsigned number. It does not contain `-Wall`, so write both.
- **`-Wpedantic`**: code that GCC understands, although it is not in the C standard that you chose with `-std`. Such code works with GCC, but another compiler may refuse it.

And beside the groups, there are single warnings which are in none of them. You have to name each one. These are worth it:

| Option | Warns about | More in |
|---|---|---|
| `-Wconversion` | a value that may change when it goes into another type | [04-08](04-08-integer-conversions.md) |
| `-Wshadow` | an inner variable that hides an outer one with the same name | [04-03](04-03-scope-and-lifetime.md) |
| `-Wformat=2` | formats for `printf` that are not fixed texts, and more | [10-10](10-10-variadic-functions.md) |
| `-Wundef` | an unknown name in `#if` | [09-12](09-12-conditional-compilation.md) |
| `-Wcast-qual` | a cast that takes away a `const` | [06-05](06-05-const-correctness.md) |
| `-Wstrict-prototypes` | `()` in place of `(void)` | [04-02](04-02-prototypes-and-copies.md) |

You already know the first line of a message. Now its end becomes useful. The name in square brackets is the name of the option:

```console
$ gcc -std=c17 -Wall -Wextra -c night.c 2>&1 | head -n 10
night.c: In function ‘average’:
night.c:7:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘unsigned int’ [-Wsign-compare]
    7 |     for (int i = 0; i < count; i++) {
      |                       ^
night.c: In function ‘main’:
night.c:20:21: warning: statement with no effect [-Wunused-value]
   20 |             coldest == night[i];
      |             ~~~~~~~~^~~~~~~~~~~
```

`[-Wsign-compare]` belongs to the first warning, and `[-Wunused-value]` to the second. With this name, you can look up a warning in the manual of GCC, or switch exactly this one on or off.

Sometimes the name is not one that you have typed. Above, `-Wconversion` brought messages with `[-Wsign-conversion]`. That is because options can contain others: `-Wconversion` switches on `-Wsign-conversion` as well, just as `-Wall` switches on `-Wunused-value`.

### Back to the cold night

Why was the average so large? `sum` is -12, and `count` is an `unsigned` 3. From [Integer conversions](04-08-integer-conversions.md), you know the rule: if an `int` meets an `unsigned`, the `int` is converted to `unsigned` first. -12 becomes 4,294,967,284. A third of that is 1,431,655,761, and this is the number that you saw. (That is why GCC gave two messages for this line. The first is about `sum`, which becomes `unsigned` for the division. The second is about the result, which must become an `int` again for the `return`.)

Look at how close the warnings came. `-Wextra` complained about line 7, `i < count`, where the same two types meet. The program works in this line, by good luck, because `i` is never negative. It would be easy to say: "This is harmless, I will ignore it." But the *cause*, an `unsigned` count next to `int` values, is the same as three lines below. Whoever repairs the cause, by writing `int count`, repairs the average as well:

```c file=night2.c flags="-Wconversion -Wshadow"
#include <stdio.h>

static int average(const int *list, int count)
{
    int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += list[i];
    }
    return sum / count;
}

int main(void)
{
    const int night[] = {-4, -6, -2};
    int coldest = night[0];

    for (int i = 1; i < 3; i++) {
        if (night[i] < coldest) {
            coldest = night[i];
        }
    }
    printf("coldest %d, average %d\n", coldest, average(night, 3));
    return 0;
}
```

```output for=night2.c
coldest -6, average -4
```

::: mental-model A proof-reader with a tick list
You give a text to a proof-reader. On a list, you tick what they should look for: spelling, commas, repeated words, foreign words. They look only for the things with a tick. If you have ticked only "spelling", and a comma is missing, they see it, and say nothing. It was not on the list.

`-Wall`, `-Wextra` and `-Wpedantic` are three ready-made lists with many ticks. `-Wshadow` is a single tick of your own.

**Where this breaks down:** a good proof-reader sometimes says: "The commas are fine, but did you really want to say this?" GCC never does. It knows C, and it does not know your plan. A program without a single warning can still calculate the wrong thing.
:::

## Some warnings need the optimiser [Core]

In this file, `level` gets a value only if the user has typed an argument behind the name of the program, so if `argc` is 2:

```c file=level.c part
#include <stdlib.h>

int start_level(int argc, char *argv[])
{
    int level;

    if (argc == 2) {
        level = atoi(argv[1]);
    }
    return level;
}
```

Without an argument, the function hands back an uninitialised variable. This is undefined behaviour, and GCC has a warning for it. It is even part of `-Wall`. But look at when it appears:

```console
$ gcc -std=c17 -Wall -Wextra -c level.c
$ gcc -std=c17 -Wall -Wextra -O2 -c level.c
level.c: In function ‘start_level’:
level.c:10:12: warning: ‘level’ may be used uninitialized [-Wmaybe-uninitialized]
   10 |     return level;
      |            ^~~~~
level.c:5:9: note: ‘level’ was declared here
    5 |     int level;
      |         ^~~~~
```

The first command prints nothing, the second one finds it. The only difference is `-O2`. To see this mistake, GCC has to follow all the ways through the function: "if `argc` is not 2, the program comes to line 10, and `level` has no value." It does this work only when it optimises, because it needs the same knowledge for making the program faster.

The word *may* in the message is meant seriously. GCC has found a way on which the variable has no value. It does not know whether your program ever takes this way.

So translate your program with `-O2` now and then, even if you do not need the speed yet. You get a second look at your code for free. The check script of this book does the same with every program: once with `-O0`, and once with `-O2`.

## What to do with a warning [Core]

There are three honest answers to a warning, and one bad one.

```flow alt="A warning appears. Do you understand why? If no, find out first. If yes: is the code wrong? If yes, repair the code. If no: can you write it so that your intention is clear? If yes, rewrite it. If no, silence this one warning at this one place, with a comment."
A warning appears -> Do you understand it? -yes-> Is the code wrong? -no-> Can the code say more clearly what you mean? -no-> Silence this one warning, only here, with a comment
Do you understand it? -no-> Find out first: change nothing yet
Is the code wrong? -yes-> Repair the code [good]
Can the code say more clearly what you mean? -yes-> Rewrite it [good]
```

**1. The code is wrong: repair it.** This is the most common case, as with the cold night.

**2. The code is right, but does not say what you mean: make it clearer.** Here is an example. A function for a button must have two parameters, because all such functions have the same type. This one needs only the first:

```c file=button.c
#include <stdio.h>

typedef void button_function(int button, int pressed);

static void on_button(int button, int pressed)
{
    (void)pressed;              /* this lamp only cares which button it was */
    printf("button %d\n", button);
}

int main(void)
{
    button_function *handler = on_button;

    handler(3, 1);
    return 0;
}
```

```output for=button.c
button 3
```

Without the line `(void)pressed;`, `-Wextra` says `unused parameter ‘pressed’`. The line does nothing. It evaluates the parameter and throws the value away. But it tells GCC, and every human reader: "I know about it, and I do not need it."

**3. The warning is wrong here, and there is no clearer way to write it: silence it at this place.** For this, there are commands to GCC in the source text. `-Wfloat-equal` warns whenever two floating-point numbers are compared with `==`, and it is usually right to do so. But this program itself stores 0.0 for "there was no measurement". The value was not calculated, so it is exactly 0.0, and `==` is right. The program is translated with `-Wfloat-equal` in addition, and GCC stays silent all the same:

```c file=mark.c flags="-Wfloat-equal"
#include <stdbool.h>
#include <stdio.h>

/* 0.0 means "never measured". It is stored, and never calculated. */
static bool never_measured(double weight)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-equal"
    return weight == 0.0;
#pragma GCC diagnostic pop
}

int main(void)
{
    const double weights[] = {71.5, 0.0, 70.9};

    for (int i = 0; i < 3; i++) {
        if (never_measured(weights[i])) {
            printf("day %d: no measurement\n", i + 1);
        } else {
            printf("day %d: %.1f kg\n", i + 1, weights[i]);
        }
    }
    return 0;
}
```

```output for=mark.c
day 1: 71.5 kg
day 2: no measurement
day 3: 70.9 kg
```

`push` remembers which warnings are on. `ignored` switches one of them off. `pop` brings back the state that `push` has remembered. So the silence holds for one line only, and `-Wfloat-equal` still watches over the rest of the file.

**The bad answer** is to change something, anything, until the message is gone. Here is a true story about where this can lead.

::: bug-story The line that made a warning
Two computers that want to talk secretly need a *key*: a very long number that nobody else knows. A computer makes it from random numbers. If somebody can guess these random numbers, they can calculate the same key, and read everything.

The library OpenSSL makes such numbers for a large part of the internet. It keeps a *pool*, a small piece of memory. Whenever something unpredictable is available, the library stirs it into the pool. Later, the random numbers are calculated from the pool.

Debian is a version of Linux. Very many servers use it, and Ubuntu is based on it. The people of Debian take programs such as OpenSSL, adapt them a little, and hand them on to their users. In 2006, this happened there:

1. Programmers checked their own programs with Valgrind, the tool that reports uninitialised memory. If a program used OpenSSL, Valgrind printed many warnings about OpenSSL. Between them, one could hardly find the warnings about one's own program.
2. So a Debian developer wanted to get rid of them. They traced the warnings back to two lines in OpenSSL. The lines looked the same, but stood in two different functions. Both stirred the content of a buffer into the pool.
3. The first line only stirred in what happened to be in the caller's buffer, often uninitialised memory. This was on purpose. It could not do any harm to the pool, and perhaps it helped a little. This line could be removed safely.
4. The second line was in the function through which *everything* gets into the pool. Now and then, a buffer with uninitialised bytes came along, and so Valgrind named this line as well. But the good random numbers from the operating system took the same way. Without this line, they did not get into the pool any more.
5. The developer was not sure, and asked on OpenSSL's mailing list whether both lines could go. Two people answered, and said more or less: yes, if it helps. Nobody pointed out that the second line was the important one.
6. In September 2006, the important line was taken out of Debian's version of OpenSSL. The warnings disappeared, and all programs ran as before.

One single value was still mixed in: the PID, the number that the system gives to each running program. On these systems, it was a number from 1 to 32,767. The same number led to the same "random" numbers, and these led to the same key. So for each kind and size of key, only 32,767 different keys were possible. An attacker can try all of them in a short time.

Nobody noticed for more than a year and a half, because the keys *looked* random. In May 2008, Luciano Bello found the mistake. All over the world, the owners of Debian and Ubuntu computers had to replace the keys that had been made in this time.

The tool was right: uninitialised memory did pass through both lines. The developer was careful, and even asked. The mistake was to make a warning go away before anybody had understood what the line was for.
:::

::: tip Make one warning an error
`-Werror` turns *all* warnings into errors. Often, it is better to choose. `-Werror=unused-value` does it for this one warning only, and all others stay warnings. And `-Wno-unused-parameter`, with `no-` in front of the name, switches a single warning off for the whole command. Use it only if a warning really does not suit a whole project.
:::

```quiz
Q: GCC says `unused variable ‘limit’`, and you are sure that you wrote this variable for a reason. What is the best first step?
- [ ] Delete the variable, then the warning is gone :: Perhaps. But if there was a reason for it, you have just thrown away a trace.
- [x] Look for the place where `limit` should have been used :: Yes. Perhaps the check against the limit is missing, or another name stands there.
- [ ] Write `(void)limit;` :: This says "I know that it is not needed". You do not know that yet.
why: First understand, then change. The warning is often the only visible part of a larger mistake.
```

## Which C? The option -std [Core]

C has several versions, as you know from [The story of C](01-08-the-story-of-c.md). GCC knows them all, and `-std` says which one your file is written in. A program can ask as well: the name `__STDC_VERSION__` is replaced by a number with the year and the month.

```c file=version.c quiet
#include <stdio.h>

int main(void)
{
    printf("%ld\n", __STDC_VERSION__);
    return 0;
}
```

```console
$ gcc -std=c11 version.c -o version && ./version
201112
$ gcc -std=c17 version.c -o version && ./version
201710
$ gcc -std=c23 version.c -o version && ./version
202311
$ gcc version.c -o version && ./version
202311
```

`201710` means October 2017. (It is a number of the type `long`, hence `%ld`.)

Look at the last command, without `-std`. The GCC with which this book was made is version 15, and it then takes C23. But another version of GCC takes another C. (`gnu17` is C17 with additions. More about it in a moment. `gcc --version` shows which version you have.)

| Version of GCC | Without `-std`, it takes |
|---|---|
| 5 to 7 | `gnu11` |
| 8 to 14 | `gnu17` |
| 15 and newer | `gnu23` |

So the same command can mean different languages on two computers. Does this matter? Here is a file in a very old style. The brackets in the second line are empty: "there is a function `add`, and I say nothing about its parameters." (It is called `old.c`, and it is wrong in modern C. Do not copy it.)

```c file=old.c part
#include <stdio.h>
int add();

int main(void)
{
    printf("%d\n", add(2, 3));
    return 0;
}

int add(int a, int b)
{
    return a + b;
}
```

```console
$ gcc -std=c17 old.c -o old && ./old
5
$ gcc -std=c23 old.c -o old && ./old
old.c: In function ‘main’:
old.c:6:20: error: too many arguments to function ‘add’; expected 0, have 2
    6 |     printf("%d\n", add(2, 3));
      |                    ^~~ ~
old.c:2:5: note: declared here
    2 | int add();
      |     ^~~
old.c: At top level:
old.c:10:5: error: conflicting types for ‘add’; have ‘int(int,  int)’
   10 | int add(int a, int b)
      |     ^~~
old.c:2:5: note: previous declaration of ‘add’ with type ‘int(void)’
    2 | int add();
      |     ^~~
```

In C17, it works. In C23, the same two brackets have a new meaning: `()` is now the same as `(void)`, "no parameters". So the call with two arguments is an error. The file has not changed. The language has.

::: fun-fact The update that broke old programs
This was not a theoretical problem. When GCC 15 appeared in spring 2025, its default changed from C17 to C23. Many old programs were built without any `-std`. Suddenly, they did not compile any more: because of `()`, or because they had defined a type `bool` of their own, and `bool` is now a word of the language itself. The GCC project wrote a page to help with the repairs. For programs that nobody could repair at once, it named a simple way out: choose an older standard with `-std`, for example `-std=gnu17`.

Whoever had written `-std` into the command from the start noticed nothing.
:::

So **always write `-std`.** It is a part of your program, just like the source text.

### c17 or gnu17?

Each version exists twice. `-std=c17` is the standard. `-std=gnu17` is the same, with the additions of GCC. These are the two differences that you will notice:

- **More functions in the headers.** With `c17`, the headers offer only what is in the C standard. Functions that come from POSIX, such as `strtok_r`, stay hidden, and you get `implicit declaration of function`. With `gnu17`, they are visible.
- **More words in the language.** With `gnu17`, `asm` and `typeof` have a special meaning, so you cannot use them as names of your own.

The rule of this book: `c17` for everything that needs only the standard, and `gnu17` as soon as you use functions of Linux.

One thing often surprises people: `-std=c17` does *not* forbid the extensions of GCC. Your program can still use most of them, and GCC says nothing. To be told about it, you need `-Wpedantic`:

```c file=binary.c part
int mask = 0b101;
```

```console
$ gcc -std=c17 -c binary.c
$ gcc -std=c17 -Wpedantic -c binary.c
binary.c:1:12: warning: binary constants are a C23 feature or GCC extension [-Wpedantic]
    1 | int mask = 0b101;
      |            ^~~~~
$ gcc -std=c23 -Wpedantic -c binary.c
```

Numbers in binary, with `0b`, are official only from C23 on. The first command says nothing about it. The second one warns. For the third one, everything is in order.

## The errors you will meet most [Core]

A large part of all messages comes from a small set of causes. The quickest way to the right one is the question that you know from [How the build works](09-03-how-the-build-works.md): **who is speaking?**

**`gcc` itself.** The line begins with `gcc:` or `cc1:`, and names no line of code. (`cc1` is the part of GCC that opens the source file.) The command is wrong, not the program:

```console
$ gcc -std=c17 -Wal night.c -o night
gcc: error: unrecognized command-line option ‘-Wal’; did you mean ‘-Wa,’?
$ gcc -std=c17 nigth.c -o night 2>&1 | head -n 1
cc1: fatal error: nigth.c: No such file or directory
$ gcc -std=c17 -o night
gcc: fatal error: no input files
compilation terminated.
```

A misspelt option, a misspelt file name, and no file at all. (The suggestion for the first one is wrong, by the way. `-Wal` should be `-Wall`.)

**The preprocessor and the compiler.** The line begins with the name of your file and a line number. These are the errors that come up again and again:

| The message contains | It usually means | Do this |
|---|---|---|
| `expected ‘;’ before` | the line *above* is not finished | look at its end |
| `‘totl’ undeclared` | misspelt name, or declared further down or in another block | compare the names letter by letter |
| `implicit declaration of function` | missing `#include`, missing prototype, or `c17` in place of `gnu17` | `man 3 name` shows the header |
| `conflicting types for` | two declarations of a function do not agree | compare the prototype with the definition |
| `too few arguments to function` | the call does not fit the prototype | read the `note` below it: it shows the declaration |
| `redefinition of` | the same thing defined twice, or a header without include guard | read the `note`: it shows the first one |
| `assignment to expression with array type` | `text = "abc"` for an array | `snprintf` or `strcpy`, see [06-10](06-10-string-functions.md) |
| `is a pointer; did you mean to use ‘->’` | a dot behind a pointer to a structure | write `->` |
| `has no member named` | misspelt member, or a wrong type | look at the definition of the structure |
| `storage size of ‘x’ isn’t known` | GCC has seen only `struct NAME;`, and not the members (an incomplete type) | include the header with the definition |
| `incompatible pointer type` | the address of the wrong kind of variable | check the types; do *not* silence it with a cast |
| `No such file or directory` at an `#include` | misspelt header, or a missing `-I folder` | next chapter |

**The linker.** The message contains `ld`, or ends with `ld returned 1 exit status`:

| The message contains | It usually means | Do this |
|---|---|---|
| `undefined reference to` | a `.c` file or a library is missing in the command, or a name is misspelt | add it; libraries go at the end |
| `multiple definition of` | two files define the same name | `static`, or only one definition, see [09-09](09-09-sharing-names-between-files.md) |
| `cannot find -lname` | the linker does not find this library | install it, or name its folder with `-L` |

One error deserves a full example, because you cannot *see* its cause. Somebody has copied a line from a web page:

```c file=copied.c should-fail
#include <stdio.h>

int main(void)
{
    printf(“Hello!\n”);
    return 0;
}
```

```output for=copied.c tool=compiler lines=1-9
copied.c: In function ‘main’:
copied.c:5:12: error: stray ‘\342’ in program
    5 |     printf(<U+201C>Hello!\n<U+201D>);
      |            ^~~~~~~~
copied.c:5:13: error: ‘Hello’ undeclared (first use in this function)
    5 |     printf(“Hello!\n”);
      |             ^~~~~
copied.c:5:13: note: each undeclared identifier is reported only once for each function it appears in
copied.c:5:18: error: expected ‘)’ before ‘!’ token
[...]
```

Look closely at the quotes in line 5 of the program. They are curved. Web pages and text programs like to replace the straight `"` by “ and ”, because they look nicer. For C, these are strange characters. GCC shows them with their Unicode numbers, `<U+201C>` and `<U+201D>`. In UTF-8, each of them consists of three bytes, and `\342` is the first of these bytes, written as an octal number. You need not decode it. If GCC speaks of a **stray** character ("one that has lost its way"), type the line again by hand.

```quiz
Q: GCC prints `gcc: error: unrecognized command-line option ‘-Wetxra’`. What is wrong?
- [ ] Line 1 of the program :: No line is named, and it begins with `gcc:`.
- [x] The command :: Yes. It should be `-Wextra`.
- [ ] A library is missing :: Then the linker would speak, with `ld` in the message.
why: Ask first who is speaking. Then you know where to look.
```

::: in-firmware On a chip, warnings are worth even more
On a chip, a mistake that a warning would have shown is much more expensive to find. There may be no screen and no error message, only a motor that sometimes stands still. That is why firmware teams usually switch on more than others: `-Wall -Wextra -Wconversion -Wshadow -Wundef` are common there. `-Wconversion` is especially useful, because numbers are constantly squeezed into registers of 8 or 16 bits. `-Wundef` matters because so many settings are made with `#if`.

The makers of chips deliver header files that sometimes produce warnings of their own. You cannot repair those. The option `-isystem`, further down, keeps them quiet without making your own code quieter.
:::

## Mistakes everyone makes [Core]

::: mistake Making a warning go away with a cast
All 300 parcels of an order have been packed, and the program writes this number down in a small variable. With `-Wconversion`, GCC warned about `packed = count`. So somebody has added a cast:

```c file=parcels.c broken flags="-Wconversion"
#include <stdio.h>

int main(void)
{
    int count = 300;
    unsigned char packed = (unsigned char)count;

    printf("%d parcels, %d packed\n", count, packed);
    return 0;
}
```

```output for=parcels.c
300 parcels, 44 packed
```

**What you see:** no warning, even with `-Wconversion`, and 256 parcels have disappeared: 300 - 256 = 44.

**Why:** a cast tells the compiler: "I know that the value may change, and I want that." So it is silent. But nobody had checked whether the value fits. An `unsigned char` holds 0 to 255.

**Fixed:** `int packed = count;`. If it has to be a small type, check before: `if (count <= UCHAR_MAX)`, with `limits.h`.

**How to avoid it:** a cast is a promise. Before you write one because of a warning, say aloud why the value fits.
:::

::: mistake Warnings that scroll past
```console
$ gcc -std=c17 -Wall -Wextra night.c -o night 2>&1 | tail -n 3 && ./night
night.c:20:21: warning: statement with no effect [-Wunused-value]
   20 |             coldest == night[i];
      |             ~~~~~~~~^~~~~~~~~~~
coldest -4, average 1431655761
```

**What you see:** some lines fly past, then a result. The program runs, so you go on working.

**Why:** a warning does not stop anything. If a program has several files, you often translate only the one that you have just changed. Then the warnings about the others do not appear again.

**Fixed:** repair each warning at once, when it appears for the first time. Then there are never many of them.

**How to avoid it:** use `-Werror` for your own work. Then a warning cannot be overlooked, because there is no program.
:::

Some shorter ones:

- **No `-std` in the command.** Then the version of GCC decides which language you write.
- **Switching off a warning for the whole project because of one line.** `-Wno-...` also hides the next ten places, and one of them is a real mistake.
- **Adding `-Wextra -Wconversion` to a large old program all at once.** You get two thousand warnings, and repair none. Switch on one after the other, or begin with the new files.
- **`-Werror` in programs that you give to others.** They may have a newer GCC with new warnings, and then your correct program does not build.
- **Believing that no warning means no mistake.** See the parcels.

::: wondering
**Why does GCC not simply switch on all warnings by itself?** Many contradict each other, or are only useful for certain projects. `-Wpadded`, for example, reports each gap in a structure. This is a help if you are saving memory, and a nuisance otherwise. Clang, the other large compiler, has an option `-Weverything`. Even its makers advise against using it for daily work.

**Do warnings make the program slower or larger?** No. They change nothing in the finished program. Only the translation takes a little longer.

**Can I have the warnings of the optimiser without its changes?** Not really: GCC finds them during the same work. But you can translate twice, once with `-O0 -g` for the debugger, and once with `-O2`, only for the messages.
:::

## Quiet headers, strict standard, own messages [Deeper]

**Headers that are not yours.** Suppose that you use a chip, and its maker (the *vendor*) has given you a header file for it. You have put it into the folder `vendor`. It contains a function that compares signed and unsigned numbers:

```c file=chip.h
static inline int is_ready(int status, unsigned mask)
{
    return status == mask;
}
```

```c file=device.c part
#include "chip.h"

int check(int status)
{
    return is_ready(status, 1u);
}
```

```console setup="mkdir vendor; mv chip.h vendor"
$ gcc -std=c17 -Wall -Wextra -I vendor -c device.c
In file included from device.c:1:
vendor/chip.h: In function ‘is_ready’:
vendor/chip.h:3:19: warning: comparison of integer expressions of different signedness: ‘int’ and ‘unsigned int’ [-Wsign-compare]
    3 |     return status == mask;
      |                   ^~
$ gcc -std=c17 -Wall -Wextra -isystem vendor -c device.c
```

`-I vendor` says: "also look for headers in this folder". `-isystem vendor` says the same, and adds: "treat them like the headers of the system". GCC does not print most warnings for such headers. Your own files stay under full observation.

**A strict standard.** `-Wpedantic` warns about extensions. `-pedantic-errors` refuses them. Use it if a program must also build with other compilers.

**Warnings that appear only in one version.** If a script must work with old and new versions of GCC, an unknown `-W` option is a problem: it is an error. But an unknown `-Wno-...` is not. GCC accepts it in silence, and mentions it only if there is another message as well.

**Your own warnings.** `#warning "the limit is only a guess"` lets GCC print this text whenever it translates the file, and `#error` stops the translation. `#error` is in every version of the standard. `#warning` is official only from C23 on, but GCC has known it for a long time.

## The exact rules [Expert]

- The standard requires "at least one diagnostic message" if a program breaks a syntax rule or a constraint. It does not say whether this must be an error or a warning, nor what it says. All warnings beyond that are a gift of the compiler.
- `-Wpedantic` does not find everything that is not standard C. The manual says so itself: it reports what the standard requires a message for, and some things more.
- `__STDC_VERSION__` is not defined in C89. The value for C99 is `199901L`, for C11 `201112L`, for C17 `201710L`, for C23 `202311L`.
- `-std=c17` and `-std=c18` are the same version. It was finished in 2017, and published in 2018.
- With `-std=c17`, GCC defines the macro `__STRICT_ANSI__`, and with `gnu17`, it does not. The headers of the C library look at it, and hide the functions of POSIX.
- The order of options counts for some warnings. If two options contradict each other, such as `-Wshadow -Wno-shadow`, the last one wins. But a single warning beats a group: `-Wno-unused-parameter -Wall -Wextra` still leaves this one switched off.

## Exercises [Core]

Save your answers in `my-work/11-01/`, and check them from there with
`python3 ../../tools/try.py 11-01 1`.

::: exercise 1 Predict, then change
The book translates with `-std=c17`. What does this program print then?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
#if __STDC_VERSION__ >= 202311L
    printf("C23 or newer\n");
#elif __STDC_VERSION__ >= 201112L
    printf("C11 or C17\n");
#else
    printf("older than C11\n");
#endif
    return 0;
}
```

```output for=ex1-start.c predict
C11 or C17
```

Save it as `ex1.c`. Change it so that it tells C17 apart from C11: it should print `C17` for the one, and `C11` for the other. The other two answers stay. Also let it print a second line. This line should be `strict` for `-std=c17`, and `with GNU extensions` for `-std=gnu17`. For this, ask with `#ifdef` whether the name `__STRICT_ANSI__` is defined: GCC defines it only for the strict versions. For `-std=c17`, the output is:

```
C17
strict
```

Try it with `-std=c11`, `-std=gnu17` and `-std=c23` as well.

::: hint
The number for C17 is `201710L`. Which question must come first, the one for C17 or the one for C11?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
#if __STDC_VERSION__ >= 202311L
    printf("C23 or newer\n");
#elif __STDC_VERSION__ >= 201710L
    printf("C17\n");
#elif __STDC_VERSION__ >= 201112L
    printf("C11\n");
#else
    printf("older than C11\n");
#endif
#ifdef __STRICT_ANSI__
    printf("strict\n");
#else
    printf("with GNU extensions\n");
#endif
    return 0;
}
```

```output for=ex1.c
C17
strict
```

The larger number must be asked for first. `201710L` is also larger than `201112L`, so the question for C11 would already be answered with yes.
:::
:::

::: exercise 2 Complete the counter
This program reads the messages of GCC, and counts the errors and the warnings. Complete the function `is_kind`. A message line looks like `night.c:19:21: warning: ...`. So the function should look for `: `, then the word, then `:`. The lines with source code between the messages must not be counted, even if the word `error` occurs in them. Save the program as `ex2.c`.

```c file=ex2-starter.c starter input="a.c:3:5: warning: unused variable\n    3 |     int error;\na.c:7:1: error: expected ;\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Does the line contain ": KIND:"? */
static bool is_kind(const char *line, const char *kind)
{
    /* your code here */
    return false;
}

int main(void)
{
    char line[500] = "";
    int errors = 0;
    int warnings = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (is_kind(line, "error")) {
            errors++;
        }
        if (is_kind(line, "warning")) {
            warnings++;
        }
    }
    printf("%d errors, %d warnings\n", errors, warnings);
    return errors == 0 ? 0 : 1;
}
```

For the three lines

```
a.c:3:5: warning: unused variable
    3 |     int error;
a.c:7:1: error: expected ;
```

it should print `1 errors, 1 warnings`. When it is finished, try it on a real program. `2>&1` sends the messages through the pipe:

`gcc -std=c17 -Wall -Wextra night.c 2>&1 | ./ex2`

::: hint
Build the text to look for with `snprintf`: a colon, a space, the kind, and a colon.
:::

::: hint
`strstr(line, wanted)` hands back `NULL` if the text does not occur.
:::

::: solution
```c file=ex2.c input="a.c:3:5: warning: unused variable\n    3 |     int error;\na.c:7:1: error: expected ;\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Does the line contain ": KIND:"? */
static bool is_kind(const char *line, const char *kind)
{
    char wanted[40] = "";

    snprintf(wanted, sizeof wanted, ": %s:", kind);
    return strstr(line, wanted) != NULL;
}

int main(void)
{
    char line[500] = "";
    int errors = 0;
    int warnings = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (is_kind(line, "error")) {
            errors++;
        }
        if (is_kind(line, "warning")) {
            warnings++;
        }
    }
    printf("%d errors, %d warnings\n", errors, warnings);
    return errors == 0 ? 0 : 1;
}
```

```output for=ex2.c
a.c:3:5: warning: unused variable
    3 |     int error;
a.c:7:1: error: expected ;
1 errors, 1 warnings
```

```output for=ex2.c input="all quiet\n" exit=0
all quiet
0 errors, 0 warnings
```

A line of *source code* that contains `: error:` in a string would still be counted. For a small helper, this is good enough. In exercise 5, you will be stricter.
:::
:::

::: exercise 3 Let the warnings lead you
This program should print the following three lines:

```
3 of 5 days above 20 degrees
warmest: 27
diary closed
```

It has four mistakes, and in addition one useless line that you may delete. GCC accepts it without a word if you give it no `-W` options. Translate it with `-std=c17 -Wall -Wextra -Wshadow`, understand each warning, and repair its *cause*. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    const int days[] = {18, 21, 27, 19, 24};
    int limit = 20;
    int above = 0;
    int warmest = days[0];

    for (int i = 0; i < 5; i++) {
        if (days[i] > 25)
            above++;
        if (days[i] > warmest) {
            int warmest = days[i];
        }
    }
    printf("%d of 5 days above 20 degrees\n", above);
    printf("warmest: %d\n", warmest);
    if (warmest = 0)
        printf("a frosty week\n");
        printf("diary closed\n");
    "end of the week\n";
    return 0;
}
```

The text `a frosty week` should appear only if the warmest day has 0 degrees or less.

::: hint
`unused variable ‘limit’`: where should the limit have been used?
:::

::: hint
`declaration of ‘warmest’ shadows a previous local`: there are two variables with this name. Which one is printed?
:::

::: hint
`suggest parentheses around assignment used as truth value` is GCC's way of saying: did you mean `==`? And `this ‘if’ clause does not guard` speaks about a line that looks as if it belongs to the `if`.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>

int main(void)
{
    const int days[] = {18, 21, 27, 19, 24};
    int limit = 20;
    int above = 0;
    int warmest = days[0];

    for (int i = 0; i < 5; i++) {
        if (days[i] > limit) {
            above++;
        }
        if (days[i] > warmest) {
            warmest = days[i];
        }
    }
    printf("%d of 5 days above %d degrees\n", above, limit);
    printf("warmest: %d\n", warmest);
    if (warmest <= 0) {
        printf("a frosty week\n");
    }
    printf("diary closed\n");
    return 0;
}
```

```output for=ex3.c
3 of 5 days above 20 degrees
warmest: 27
diary closed
```

The four causes: the limit was typed as 25 in place of the variable, a second `warmest` inside the block, `=` in place of a comparison, and the missing braces after this `if`. The useless line is the text without `printf`. The warning about `limit` is the most instructive one. Whoever only deletes the "unused" variable gets rid of the warning, and keeps the wrong result. (The frost question is better with `<=`, because temperatures can be below 0.)
:::
:::

::: exercise 4 From an empty file
Before you repair fifty warnings, you want to know which kinds there are. Write `ex4.c`. It reads the messages of GCC from the input. For each warning name in square brackets, it prints how often it occurs, in the order in which the names appear for the first time. For the input

```
a.c:3:9: warning: unused variable ‘x’ [-Wunused-variable]
a.c:8:5: warning: statement with no effect [-Wunused-value]
b.c:2:9: warning: unused variable ‘n’ [-Wunused-variable]
b.c:9:1: error: expected ‘;’ before ‘}’ token
```

it prints

```
2 -Wunused-variable
1 -Wunused-value
```

- A name stands between `[` and `]`, and begins with `-W`. There is at most one in each line. Lines without a name are ignored.
- You may assume at most 100 different names, each shorter than 60 characters. Ignore anything beyond that.
- If there was no warning name at all, print `no warnings`.

::: hint
Two pieces of information belong together: a name and its count. Make a structure, and an array of them.
:::

::: hint
`strstr(line, "[-W")` finds the beginning, and `strchr(begin, ']')` the end. The length is the difference of the two pointers.
:::

::: hint
A function `find(list, used, name)` hands back the index of a name, or -1. If it is -1, add the name at the end.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="a.c:3:9: warning: unused variable [-Wunused-variable]\na.c:8:5: warning: statement with no effect [-Wunused-value]\nb.c:2:9: warning: unused variable [-Wunused-variable]\nb.c:9:1: error: expected something\n"
#include <stdio.h>
#include <string.h>

#define MAX_NAMES 100
#define MAX_LENGTH 60

struct entry {
    char name[MAX_LENGTH];
    int count;
};

static int find(const struct entry *list, int used, const char *name)
{
    for (int i = 0; i < used; i++) {
        if (strcmp(list[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* Counts the name, and hands back how many entries are in use now. */
static int count_name(struct entry *list, int used, const char *name)
{
    int place = find(list, used, name);

    if (place >= 0) {
        list[place].count++;
        return used;
    }
    if (used == MAX_NAMES) {
        return used;
    }
    snprintf(list[used].name, sizeof list[used].name, "%s", name);
    list[used].count = 1;
    return used + 1;
}

int main(void)
{
    static struct entry list[MAX_NAMES];
    char line[1000] = "";
    int used = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char *begin = strstr(line, "[-W");
        char *end = begin == NULL ? NULL : strchr(begin, ']');

        if (end != NULL && end - begin - 1 < MAX_LENGTH) {
            *end = '\0';
            used = count_name(list, used, begin + 1);
        }
    }
    for (int i = 0; i < used; i++) {
        printf("%d %s\n", list[i].count, list[i].name);
    }
    if (used == 0) {
        printf("no warnings\n");
    }
    return 0;
}
```

```output for=ex4.c
a.c:3:9: warning: unused variable [-Wunused-variable]
a.c:8:5: warning: statement with no effect [-Wunused-value]
b.c:2:9: warning: unused variable [-Wunused-variable]
b.c:9:1: error: expected something
2 -Wunused-variable
1 -Wunused-value
```

```output for=ex4.c input="all quiet\n[-Wno end\n"
all quiet
[-Wno end
no warnings
```

Try it on a large program of yours: `gcc -Wall -Wextra -Wconversion -c file.c 2>&1 | ./ex4`. With `sort -rn` behind it, the most common one comes first.
:::
:::

::: challenge 5 Who is speaking?
Write `ex5.c`. It reads messages line by line, and prints for each line who is speaking. Test in this order:

1. The line begins with `gcc: `: print `the command`.
2. The line contains `undefined reference to`, `multiple definition of` or `cannot find -l`: print `the linker`.
3. The line has the form `NAME:LINE:COLUMN: KIND: ...`: print `the compiler, NAME line LINE`. `KIND` must be `error`, `fatal error` or `warning`. `LINE` and `COLUMN` must be numbers.
4. Otherwise, print `nobody`.

For the input

```
gcc: fatal error: no input files
lamp.c:7:12: error: expected something
main.c:(.text+0x1b): undefined reference to 'square'
    7 | say(": error:");
```

the four answers are

```
the command
the compiler, lamp.c line 7
the linker
nobody
```

Use a table for the second rule, so that a new text needs only one new line in your program.

::: hint
For the third rule, `sscanf` is convenient. `%99[^:]` reads up to 99 characters, up to the next colon. `%n` stores how many characters have been read so far. It is not counted in the result of `sscanf`. (You know `%n` from [10-10](10-10-variadic-functions.md) as dangerous. That is so only if a stranger can choose the format.)
:::

::: hint
`sscanf(line, "%99[^:]:%d:%d: %n", name, &row, &column, &used)` hands back 3 if the name and both numbers were found. Set `used` to 0 before. If it is larger than 0 afterwards, the kind begins at `line + used`.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="gcc: fatal error: no input files\nlamp.c:7:12: error: expected something\nmain.c:(.text+0x1b): undefined reference to 'square'\n    7 | say(\": error:\");\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define COUNT(list) (sizeof (list) / sizeof (list)[0])

static const char *const linker_texts[] = {
    "undefined reference to",
    "multiple definition of",
    "cannot find -l",
};

static const char *const kinds[] = {"error:", "fatal error:", "warning:"};

static bool starts_with(const char *text, const char *start)
{
    return strncmp(text, start, strlen(start)) == 0;
}

static bool is_linker(const char *line)
{
    for (size_t i = 0; i < COUNT(linker_texts); i++) {
        if (strstr(line, linker_texts[i]) != NULL) {
            return true;
        }
    }
    return false;
}

/* NAME:LINE:COLUMN: KIND: ... Stores the name and the line. */
static bool is_compiler(const char *line, char name[100], int *row)
{
    int column = 0;
    int used = 0;

    if (sscanf(line, "%99[^:]:%d:%d: %n", name, row, &column, &used) != 3
        || used == 0) {
        return false;
    }
    for (size_t i = 0; i < COUNT(kinds); i++) {
        if (starts_with(line + used, kinds[i])) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    char line[1000] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[100] = "";
        int row = 0;

        if (starts_with(line, "gcc: ")) {
            printf("the command\n");
        } else if (is_linker(line)) {
            printf("the linker\n");
        } else if (is_compiler(line, name, &row)) {
            printf("the compiler, %s line %d\n", name, row);
        } else {
            printf("nobody\n");
        }
    }
    return 0;
}
```

```output for=ex5.c
gcc: fatal error: no input files
the command
lamp.c:7:12: error: expected something
the compiler, lamp.c line 7
main.c:(.text+0x1b): undefined reference to 'square'
the linker
    7 | say(": error:");
nobody
```

```output for=ex5.c input="ld: cannot find -lfancy: No such file\na.c:x:3: error: no\na.c:2:3: note: declared here\nb.c:1:2: warning: careful\n"
ld: cannot find -lfancy: No such file
the linker
a.c:x:3: error: no
nobody
a.c:2:3: note: declared here
nobody
b.c:1:2: warning: careful
the compiler, b.c line 1
```

The outputs above show the typed lines and the answers mixed, as in a terminal. A `note` belongs to the message before it, so nobody new is speaking.
:::
:::

## Quiz [Core]

```quiz
Q: What does `-Wall` switch on?
- [ ] All warnings that GCC knows :: The name promises this, but it is not so. Count them with `-Q --help=warnings`.
- [ ] All warnings that the C standard asks for :: This is closer to `-Wpedantic`.
- [x] A group of warnings that nearly always show a mistake :: Yes. `-Wextra` adds more, and others you have to name one by one.
why: `-Wshadow` and `-Wconversion`, for example, are in none of the three groups.

Q: A variable may be used without a value. With `-Wall`, GCC says nothing. With `-Wall -O2`, it warns. Why?
- [x] Only the optimiser follows all the ways through the function :: Yes. That is where GCC finds out that one of them leaves the variable without a value.
- [ ] `-O2` creates the mistake :: The mistake is in your source text, in both cases.
- [ ] `-O2` contains `-Wextra` :: `-O` options do not switch on any group of warnings.
why: Translate with `-O2` now and then, only to read the messages.

Q: Your program builds at home. A friend with a newer GCC gets errors in the same file. The command was `gcc -Wall game.c -o game`. What is the most likely reason?
- [ ] The friend's computer has another processor :: This hardly ever leads to errors in C source text.
- [x] Without `-std`, the two versions of GCC take different versions of C :: Yes. GCC 15 changed its default to C23.
- [ ] `-Wall` finds more in a new version, and this stops the build :: New warnings are possible, but a warning does not stop anything without `-Werror`.
why: With `-std=c17` in the command, both computers read the same language.

Q: GCC warns about a line, and you are sure that the line is right. What do you do?
- [ ] Remove the line :: This is what happened with the random numbers of OpenSSL.
- [ ] Add `-w`, which switches off all warnings :: Then you do not see the next real mistake either.
- [x] Write the line more clearly, or silence this one warning at this place, with a comment :: Yes. And before that, check once more whether you really understand the message.
why: The silence should be as small as possible, and the reason should be written next to it.

Q: You get `undefined reference to ‘sqrt’`. Who is speaking, and what helps?
- [ ] The compiler; `#include <math.h>` :: Without the header, the message would be `implicit declaration`.
- [ ] The preprocessor; a missing macro :: `sqrt` is a function.
- [x] The linker; `-lm` at the end of the command :: Yes. The machine code of `sqrt` is in the library `libm`.
why: "undefined reference" always comes from the linker.
```

## Summary [Core]

::: summary
- `-E`, `-S` and `-c` stop after a stage. Each one answers another question. `-save-temps` keeps all the results.
- `-Wall`, `-Wextra` and `-Wpedantic` are groups. Together, they are still not all warnings.
- The name in square brackets is the option for this warning.
- Some warnings appear only with `-O2`.
- Understand a warning first. Then repair, rewrite, or silence it at this one place.
- Always write `-std`. Without it, the version of GCC chooses the language.
- Ask who is speaking: `gcc:` or `cc1:`, a file with a line number, or `ld`.

| To do this | Write this |
|---|---|
| see what a macro became | `gcc -std=c17 -E file.c \| tail` |
| check one file | `gcc -std=c17 -Wall -Wextra -c file.c` |
| keep the results of all stages | `-save-temps` |
| warnings for careful work | `-Wall -Wextra -Wpedantic -Wshadow -Wconversion` |
| make one warning an error | `-Werror=unused-value` |
| switch one off | `-Wno-unused-parameter` |
| "I know that this is unused" | `(void)name;` |
| which warnings are on? | `gcc -std=c17 -Wall -Q --help=warnings` |
:::

You can now make GCC talk. But messages are only one half of its options. The other half changes the *program*: whether it is fast, whether a debugger can look inside, where headers and libraries are found, and whether it watches over its own memory while it runs. This is the next chapter.
