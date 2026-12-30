# Symbols and linking

Two files. The first one has two variables, and prints them:

```c file=tank.c broken with="sensor.c"
#include <stdio.h>

int level = 7;
int alarm_at = 9;

void read_sensor(void);

int main(void)
{
    read_sensor();
    printf("level %d, alarm at %d\n", level, alarm_at);
    return 0;
}
```

```c file=sensor.c part
extern double level;        /* is in tank.c */

void read_sensor(void)
{
    level = 1.5;
}
```

```output for=tank.c
level 0, alarm at 1073217536
```

`alarm_at` was 9, and nobody has touched it. Compiler: no warning. Linker: no message. And yet there is an absurd number in it. If this program controlled a real tank, its alarm would never go off.

The mistake is only visible if one looks at both files side by side: in one, `level` is an `int` with 4 bytes, and in the other one a `double` with 8 bytes:

```layers alt="In memory, level has 4 bytes, and directly behind it lies alarm_at with 4 bytes. For sensor.c, level is a double with 8 bytes. So when it writes 1.5, it fills both variables."
Bytes | 0 to 3 | 4 to 7
`tank.c` thinks | `level` | `alarm_at`
`sensor.c` thinks | `level`, a `double` | the second half of `level`
After `level = 1.5` | first half of the 1.5 | second half of the 1.5
```

So when `sensor.c` writes its 8 bytes, it writes over `alarm_at` as well. The compiler never sees both at the same time. The linker does see both. But what does it see exactly? Only a *name*. In this chapter, you look at the world through the eyes of the linker, and learn why it overlooks some things and complains about others.

::: goals
- Read the list of names in an object file with `nm`
- Understand how the linker fills the gaps
- Find the cause of "undefined reference" and "multiple definition" without guessing
- Keep names private with `static`
:::

## Names in an object file [Core]

For the linker, an object file consists of a few blocks of bytes (the code, the data) and a list of names. Such a name is called a **symbol**. A symbol stands for an *address*: here begins this function, here lies this variable. There is nothing more in it. No type, no parameters.

Here is a file with a bit of everything:

```c file=parts.c part
int square(int x);                      /* is somewhere else */

int calls;                              /* 0 at the start */
int limit = 3;
static int secret = 7;
const char title[] = "Squares";

static int helper(int x)
{
    calls++;
    return square(x) + secret;
}

int compute(int x)
{
    return helper(x) + limit;
}
```

The tool `nm` (for "names") shows its symbol table:

```console
$ gcc -std=c17 -c parts.c
$ nm parts.o
0000000000000000 B calls
0000000000000032 T compute
0000000000000000 t helper
0000000000000000 D limit
0000000000000004 d secret
                 U square
0000000000000000 R title
```

On the left is the place within its block, in hex, in the middle a letter, and on the right the name. The letter says in which block the thing lies (or, with `U`, that it is not here at all):

| Letter | Meaning | Example |
|---|---|---|
| `T` | code ("text") | `compute` |
| `D` | data with a start value | `limit` |
| `B` | data that is 0 at the start (BSS) | `calls` |
| `R` | read-only data | `title` |
| `U` | **undefined**: is needed here, but is not here | `square` |

And one more rule: **capital letters are public, and small ones private.** `helper` and `secret` have a small `t` and a small `d`, because they are `static`. They are in the file, but nobody from outside may use them.

You will not find any local variables here. They live on the stack or in registers, and have no fixed address. So the linker is not interested in them.

::: mental-model The notice board
Each object file comes to the linker with two lists: "I **offer**: `compute`, `limit`, `calls`, `title`" and "I am **looking for**: `square`". The linker collects all offers on a large notice board. Then it goes through the searches. For each one, there must be exactly *one* offer.

No offer: "undefined reference". Two offers: "multiple definition". What is marked with `static` is not put on the board at all.

**Where this breaks down:** suppose that somebody is looking for a "table" to eat at, and somebody else offers a "table" with numbers in it. A person would ask. The linker compares only the names, and connects the two. This is exactly what went wrong at the beginning.
:::

## Filling the gaps: relocation [Core]

What does the gap in the machine code look like? `objdump` shows it. `-d` means "disassemble", so "show the machine code as assembly", and `-r` "show the notes". (`-M intel` chooses the way of writing that you know, and `grep -A1` shows one more line after each hit.)

```console continue
$ gcc -std=c17 -O1 -c parts.c
$ objdump -dr -M intel parts.o | grep -A1 'call '
   f:	e8 00 00 00 00       	call   14 <compute+0x14>
			10: R_X86_64_PLT32	square-0x4
```

`e8` is the instruction "call". The four bytes behind it should contain a distance: how far is it from the end of this instruction to the function? They are all 0: here is the gap. The line below it is the note: "At this place, put in the distance to `square`." Such a note is called a **relocation**.

You can ignore the rest. (`call 14` means nothing yet. The zeros say "distance 0", and so `objdump` shows the address directly behind the instruction. `R_X86_64_PLT32` is the kind of note, and `-0x4` a small correction, because the gap begins 4 bytes before the end of the instruction.)

Now we link it with a file that offers `square`, and look at the same place again:

```c file=use-parts.c with="parts.c square.c"
#include <stdio.h>

int compute(int x);

int main(void)
{
    printf("%d\n", compute(5));
    return 0;
}
```

```c file=square.c part
int square(int x)
{
    return x * x;
}
```

```output for=use-parts.c
35
```

```console continue varying-output
$ gcc -std=c17 -O1 use-parts.c parts.c square.c -o use-parts
$ objdump -d -M intel use-parts | grep 'call.*<square>'
    118c:	e8 0f 00 00 00       	call   11a0 <square>
```

The gap is filled. Let us check it. The instruction begins at `118c` and has 5 bytes, so it ends at `1191`. The bytes `0f 00 00 00` are the number `f` (the lowest byte comes first). And `1191` + `f` = `11a0`, the address of `square`. (On your computer, the addresses can be different ones, but the calculation is right there, too.)

That is all that a linker does with the code: put blocks one behind the other, look up names, enter numbers.

```flow alt="The linker reads all object files. It puts all offered names on a list. If a name is offered twice, it reports multiple definition. Then it looks for each searched name. If it is missing, it looks in the libraries. If it is not there either: undefined reference. Otherwise it fills in the address."
The linker collects all names that the files *offer* -> Is a name offered twice? -yes-> "multiple definition" [bad]
Is a name offered twice? -no-> Then it takes each name that a file *looks for* -> Is it offered by a file or a library? -yes-> Fill in the address [good]
Is it offered by a file or a library? -no-> "undefined reference" [bad]
```

```quiz
Q: `nm` shows a line with `U printf`. What does it mean?
- [ ] `printf` is unused :: On the contrary, it is needed.
- [ ] `printf` is an error :: In an object file, this is quite normal.
- [x] The file calls `printf`, but does not contain it :: Yes, "undefined" here. Somebody else has to deliver it.
why: U is a search, and all the other capital letters are offers.
```

## "undefined reference" [Core]

The search has found no offer. There are five usual reasons:

1. **The file is missing in the command.** `gcc main.c` in place of `gcc main.c square.c`.
2. **The library is missing.** `-lm` for `cbrt`, for example.
3. **A spelling mistake.** `Square`, or `sqaure`.
4. **The function is `static`** in its file, and so private.
5. **It was only declared, and never written.** There is a prototype, and nothing more.

`nm` helps you to find out which one it is. (In the first command, `grep -i` ignores capital and small letters. In the second one, `grep -E 'square|:'` shows the lines with `square` or with a colon, so that you see the names of the files as well.)

```console continue
$ nm square.o parts.o 2>/dev/null | grep -i square
                 U square
$ gcc -std=c17 -c square.c
$ nm square.o parts.o | grep -iE 'square|:'
square.o:
0000000000000000 T square
parts.o:
                 U square
```

(`2>/dev/null` hides an error message: `square.o` does not exist yet.) At first, only `parts.o` is there, and it is *looking for* `square`. After compiling the second file, there is an offer (`T`). So this is how you read the result:

- There is a line with a capital `T`: the function exists. Then its `.o` or `.c` file is missing in the command (reason 1).
- There is a small `t`: it is `static` (reason 4).
- There is an offer with nearly the same name: a spelling mistake (reason 3).
- There are only lines with `U`: none of your files contains it. Either you have never written it (reason 5), or it comes from a library, and its manual page says which one (reason 2).

## "multiple definition" [Core]

```c file=one.c part
int counter = 1;

int next(void)
{
    return counter;
}
```

```c file=two.c part
int counter = 2;

int main(void)
{
    return counter;
}
```

```console continue
$ gcc -std=c17 one.c two.c -o both
/usr/bin/x86_64-linux-gnu-ld.bfd: /tmp/cce8GcNI.o:(.data+0x0): multiple definition of `counter'; /tmp/cc6epb30.o:(.data+0x0): first defined here
collect2: error: ld returned 1 exit status
```

The name behind `multiple definition of` is what counts. (If you compile and link in one step, GCC gives the object files strange names in `/tmp`. Here, they are those of `two.c` and `one.c`. `nm` or `grep counter *.c` tells you where the definitions are.) Both files offer a `counter`. Which one is meant? The linker refuses to choose.

So the rule is: **each public name has exactly one definition in the whole program.** What does "definition" mean here? The following table is worth learning by heart:

| Written outside of all functions | It is |
|---|---|
| `int counter = 1;` | a definition: here it is, with this value |
| `extern int counter;` | a declaration: it is somewhere else |
| `static int counter;` | a definition that is private to this file |
| `int counter;` | a **tentative** definition (see below) |
| `int next(void);` | a declaration |
| `int next(void) { ... }` | a definition |

For repairing it, there are two ways. Do both files really need the *same* variable? Then one defines it, and the others write `extern`. (Better still: they do not share the variable at all, but call functions.) Did both files only happen to choose the same name? Then `static` in front of both.

**Make `static` a habit.** Everything that only one file needs gets `static`: helper functions, tables, counters. Then no name can collide, the compiler warns about unused functions, and it can optimise better, because it sees all the uses.

## int counter; without a value [Core]

What does `int counter;` mean outside of a function, without `extern` and without a start value? C calls it a **tentative definition**: "Perhaps this is the definition. If in the rest of the file a real one comes, that one counts. If not, then it is this one, with the value 0."

Within *one* file, this is harmless:

```c file=tentative.c
#include <stdio.h>

int counter;
int counter;
int counter = 5;

int main(void)
{
    printf("%d\n", counter);
    return 0;
}
```

```output for=tentative.c
5
```

But what if it is written in *two* files? By the rules, these are two definitions, and so an error. For decades, however, Unix compilers were more generous: they marked such variables specially, and the linker made *one* variable out of all those with the same name. One can say that they were put into a common pot. This was the option `-fcommon`. Since GCC 10, from 2020, the strict variant `-fno-common` is the default:

```console continue
$ printf 'int counter;\nint main(void) { return counter; }\n' > a.c
$ printf 'int counter;\nvoid count(void) { counter++; }\n' > b.c
$ gcc -std=c17 a.c b.c -o common
/usr/bin/x86_64-linux-gnu-ld.bfd: /tmp/ccIUXoY5.o:(.bss+0x0): multiple definition of `counter'; /tmp/ccq37n2I.o:(.bss+0x0): first defined here
collect2: error: ld returned 1 exit status
$ gcc -std=c17 -fcommon a.c b.c -o common && echo "works"
works
```

Do not use `-fcommon` as a solution. It only hides that two files use the same variable, perhaps without knowing about each other.

## What the linker does not see [Core]

Back to the tank from the beginning. The linker had one search for `level` and one offer. So: everything in order. It entered the address. That one file writes 8 bytes there and the other one has only reserved 4 is written nowhere in the symbol table. So `1.5` was written over `level` *and* over its neighbour `alarm_at`. (As a `double`, 1.5 is `3ff80000 00000000` in hex. On a PC, the lower half, here only zeros, is stored first. So it landed in `level`, and the upper half in `alarm_at`: `0x3ff80000` is 1073217536.)

The same holds for functions. If you write `int area(int w, int h);` in one file, and in the other one it is `int area(double w, double h)`, both compiler and linker are satisfied. But on a PC, whole numbers and `double`s are handed over in different registers. So the function looks for its parameters in the wrong place, and calculates nonsense.

The remedy is a header file of your own. It is a text file with declarations, for example `tank.h`, and `#include "tank.h"` copies it into each `.c` file that needs it. The quotation marks say: "look in my own folder first". In the command for `gcc`, it is not named. [A whole chapter](09-07-header-files.md) is about it. Here, one rule is enough: **write each declaration only once, in a header file, and include it everywhere, also in the file with the definition.** Then the compiler sees both in *one* translation unit, and can compare them:

```c file=both-sides.c should-fail
extern double level;        /* as if it came from the header file */

int level = 7;

int main(void)
{
    return level;
}
```

```output for=both-sides.c tool=compiler
both-sides.c:3:5: error: conflicting types for ‘level’; have ‘int’
    3 | int level = 7;
      |     ^~~~~
both-sides.c:1:15: note: previous declaration of ‘level’ with type ‘double’
    1 | extern double level;        /* as if it came from the header file */
      |               ^~~~~
```

::: in-firmware The map file
On a small chip, one always wants to know *what* fills the memory. The linker can write down everything that it has done: which function lies at which address, from which file it comes, and how large it is. This is called a map file. With `gcc main.c -Wl,-Map=out.map`, you get one with the name `out.map`. If the memory for the program is full, one looks there first. Quite often, it turns out that a single `printf` with `%f` has brought many kilobytes with it, because printing a `double` correctly is a lot of work. More in [GCC: linking and size](11-03-gcc-linking-and-size.md).
:::

## Mistakes everyone makes [Core]

::: mistake A variable in a header file
```c file=settings.h
int brightness = 5;
```

```c file=screen.c part
#include "settings.h"

int main(void)
{
    return brightness;
}
```

```c file=lamp.c part
#include "settings.h"

int lamp(void)
{
    return brightness;
}
```

```console continue
$ gcc -std=c17 screen.c lamp.c -o light
/usr/bin/x86_64-linux-gnu-ld.bfd: /tmp/ccbWIgS8.o:(.data+0x0): multiple definition of `brightness'; /tmp/ccpERHFG.o:(.data+0x0): first defined here
collect2: error: ld returned 1 exit status
```

**What you see:** "multiple definition of `brightness`", although the line is written only once.

**Why:** `#include` copies it into *both* files. So both offer it.

**Fixed:** `extern int brightness;` in the header file, and `int brightness = 5;` in exactly one `.c` file.

**How to avoid it:** a header file contains only declarations and types. Nothing in it may take up memory in the finished program.
:::

::: mistake Forgetting the prototype and guessing it
```c file=guess.c should-fail
#include <stdio.h>

int main(void)
{
    double r = cube(2.0);

    printf("%f\n", r);
    return 0;
}

double cube(double x)
{
    return x * x * x;
}
```

```output for=guess.c tool=compiler
guess.c: In function ‘main’:
guess.c:5:16: error: implicit declaration of function ‘cube’ [-Wimplicit-function-declaration]
    5 |     double r = cube(2.0);
      |                ^~~~
guess.c: At top level:
guess.c:11:8: error: conflicting types for ‘cube’; have ‘double(double)’
   11 | double cube(double x)
      |        ^~~~
guess.c:5:16: note: previous implicit declaration of ‘cube’ with type ‘int()’
    5 |     double r = cube(2.0);
      |                ^~~~
```

**What you see:** "implicit declaration of function". In older versions of GCC, this was only a warning.

**Why:** when the compiler reads the call, it does not know `cube` yet. Early C then simply assumed that it returns an `int`. With a second file, such a program would even have been linked, and would have calculated rubbish.

**Fixed:** a prototype before `main`, or the right `#include`.

**How to avoid it:** always include the header file of a function in place of writing its prototype yourself. (In this chapter, the small programs do write it themselves, so that you see what the linker gets. In real programs, that is exactly the trap from the beginning. In the message, `int()` means "a function that returns an `int`, with unknown parameters".)
:::

Some shorter ones:

- **Names such as `list`, `init`, `count`, `error`** as public functions. Sooner or later, somebody else has the same idea. Put a word in front that says what it belongs to: `tank_init`.
- **Your own function `read`, `write`, `time` or `remove`.** These names belong to the C library. If another library in your program is looking for `read`, the linker finds *your* offer first, and the library calls your function by mistake.
- **`extern int x = 5;`** This is a definition in spite of `extern`. GCC warns.
- **Linking the old object file.** You have corrected everything, and the error is still there. Delete all `.o` files, and translate again.

::: wondering
**Does the size of the symbol table matter?** For the running program, no: it is not loaded. With `strip`, you remove it from the finished file. That makes the file smaller, but then GDB no longer knows any names.

**Why can one define `static` functions of the same name in two files?** Because they never get onto the notice board. For the linker, these are two different things.

**What about C++?** In this related language, the types of the parameters are built into the symbol: `area(double, double)` becomes `_Z4areadd`. So the linker notices wrong types there.
:::

::: tip Ask both sides
For every linker error, two questions are enough: *Who is looking for the name?* That is in the message. *Who offers it?* That is said by `nm *.o | grep name`. (For this, compile your files with `gcc -c *.c` first, so that there are `.o` files.) After that, there is nothing left to guess.
:::

::: bug-story The day the pot was closed
From the first days of Unix, one could write `int counter;` in a header file, include it in ten files, and it worked. All ten definitions landed in the common pot, and the linker made *one* variable out of them. According to the C standard, that was never right. But because it worked, hardly anybody noticed it, and thousands of programs were written like that.

In spring 2020, GCC 10 came out. Its authors wanted to follow the standard and to report such mistakes, and had changed one single default value: `-fcommon` became `-fno-common`. Suddenly, a great number of old, tried and tested programs could no longer be linked. "Multiple definition", it said, over and over again. The people who maintain Linux systems such as Fedora, Gentoo and openSUSE wrote long lists and instructions, and repaired one program after the other. Mostly, only a single word was missing: `extern`.

Sometimes, however, something worse came to light: two files that had used the same variable for years without knowing it. The pot had hidden real mistakes.
:::

## Weak symbols [Deeper]

Besides "offered" and "looked for", there is something in between: a **weak** symbol. It is an offer that steps back if there is a better one:

```c file=weak.c
#include <stdio.h>

/* the usual version, if nobody delivers another one */
__attribute__((weak)) const char *greeting(void)
{
    return "Hello";
}

int main(void)
{
    printf("%s\n", greeting());
    return 0;
}
```

```output for=weak.c
Hello
```

```console continue
$ printf 'const char *greeting(void)\n{\n    return "Moin";\n}\n' > north.c
$ gcc -std=c17 weak.c north.c -o weak && ./weak
Moin
$ gcc -std=c17 -c weak.c && nm weak.o | grep greeting
0000000000000000 W greeting
```

`weak.c` was not changed, and there is no "multiple definition" either. A normal offer is called *strong*, and it wins against a weak one. In the output of `nm`, a weak symbol has the letter `W`. (`__attribute__((weak))` is an extension of GCC and Clang.)

This is important in firmware. The code that a manufacturer delivers with a chip contains a weak function for each event of the hardware (button pressed, timer finished), which does nothing. If you write a function with the *same name*, it takes its place. And if you misspell the name, nothing happens: the weak one stays in place, and nobody complains. That is a popular way to lose an afternoon.

## The exact rules [Expert]

- C speaks of **linkage**. A name with *external linkage* means the same thing in all files, one with *internal linkage* only within one file (`static`), and one without linkage only in its block. Everything about it is in [Sharing names between files](09-09-sharing-names-between-files.md).
- If a name with external linkage is used, there must be exactly one definition of it in the whole program. If it is not used, there may be none, but never two. If a program breaks this rule, its behaviour is undefined, and the standard does not demand any message. That the linker reports it is a service.
- All declarations of the same object or function must have compatible types, also across files. Otherwise, the behaviour is undefined. If you compile with `-flto`, GCC looks at all files together at the end, and can report some of these cases.
- The multiple definitions in a common pot are named in an annex of the standard as a "common extension".
- For names with external linkage, the standard only promises that the first 31 characters are compared. In practice, there is no limit.

## Exercises [Core]

Save your answers in `my-work/09-04/`, and check them from there with
`python3 ../../tools/try.py 09-04 1`.

::: exercise 1 Predict, then change
What does this program print? (`extern int value;` inside of `main` means the variable `value` of the file.)

```c file=ex1-start.c
#include <stdio.h>

int value;

static int value_twice(void)
{
    return value * 2;
}

int main(void)
{
    extern int value;

    printf("%d ", value);
    value = 4;
    {
        int value = 100;

        value++;
        printf("%d ", value);
    }
    printf("%d\n", value_twice());
    return 0;
}

int value = 3;
```

```output for=ex1-start.c predict
3 101 8
```

Save it as `ex1.c`. Compile it with `gcc -std=c17 -c ex1.c`, and compare the output of `nm ex1.o` with your expectation: which names are there, and with which letters? Then change one line so that the output becomes `0 101 8`.

::: hint
There is one tentative definition and one real one. Which one counts?
:::

::: hint
Without a start value in the whole file, the variable is 0.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int value;

static int value_twice(void)
{
    return value * 2;
}

int main(void)
{
    extern int value;

    printf("%d ", value);
    value = 4;
    {
        int value = 100;

        value++;
        printf("%d ", value);
    }
    printf("%d\n", value_twice());
    return 0;
}

int value;
```

```output for=ex1.c
0 101 8
```

`nm` now shows `B value` and no longer `D value`. The inner `value` with 100 does not appear at all, and `value_twice` has a small `t`.
:::
:::

::: exercise 2 Complete the linker's question
This function gets the lines of `nm` output as text, and says what this symbol is: `U` means that the file needs it, another capital letter that it offers it, and a small letter that it is private. Everything else is no line with a symbol. Complete `classify`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

enum symbol { SYMBOL_BAD, SYMBOL_OFFERED, SYMBOL_PRIVATE, SYMBOL_NEEDED };

/* Reads "0000000000000004 T name" or "                 U name".
   name gets at most 31 characters. */
static enum symbol classify(const char *line, char name[32])
{
    /* your code here */
}

int main(void)
{
    char name[32] = "";

    assert(classify("0000000000000032 T compute", name) == SYMBOL_OFFERED);
    assert(strcmp(name, "compute") == 0);
    assert(classify("0000000000000004 d secret", name) == SYMBOL_PRIVATE);
    assert(strcmp(name, "secret") == 0);
    assert(classify("                 U square", name) == SYMBOL_NEEDED);
    assert(strcmp(name, "square") == 0);
    assert(classify("parts.o:", name) == SYMBOL_BAD);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Two forms, two attempts with `sscanf`: first with a hexadecimal number in front, and then without.
:::

::: hint
`%*x` reads a hexadecimal number and throws it away. It is not counted in the result: `sscanf(line, "%*x %c %31s", &letter, name) == 2`. A space in the format skips any number of spaces, also none at all. For the second form, there must be at least one space behind the letter: `%*[ ]` reads one or more spaces and throws them away.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

enum symbol { SYMBOL_BAD, SYMBOL_OFFERED, SYMBOL_PRIVATE, SYMBOL_NEEDED };

/* Reads "0000000000000004 T name" or "                 U name".
   name gets at most 31 characters. */
static enum symbol classify(const char *line, char name[32])
{
    char letter = ' ';

    if (sscanf(line, "%*x %c %31s", &letter, name) != 2
        && sscanf(line, " %c%*[ ]%31s", &letter, name) != 2) {
        return SYMBOL_BAD;
    }
    if (letter == 'U') {
        return SYMBOL_NEEDED;
    }
    if (!isalpha((unsigned char)letter)) {
        return SYMBOL_BAD;
    }
    return isupper((unsigned char)letter) ? SYMBOL_OFFERED : SYMBOL_PRIVATE;
}

int main(void)
{
    char name[32] = "";

    assert(classify("0000000000000032 T compute", name) == SYMBOL_OFFERED);
    assert(strcmp(name, "compute") == 0);
    assert(classify("0000000000000004 d secret", name) == SYMBOL_PRIVATE);
    assert(strcmp(name, "secret") == 0);
    assert(classify("                 U square", name) == SYMBOL_NEEDED);
    assert(strcmp(name, "square") == 0);
    assert(classify("parts.o:", name) == SYMBOL_BAD);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the scoreboard
Three files, and the linker and the compiler complain. The program should print `Ada 3`, `Bob 1`. Make a folder `ex3` with `main.c`, `score.c` and `score.h`, and compile with `gcc -std=c17 -Wall -Wextra main.c score.c -o ex3`. (The long names in the `#include` lines belong to this book. Write `#include "score.h"`.) There are four mistakes. None of them is in the calculations.

```c file=ex3-starter.c starter with="ex3-score-starter.c"
#include <stdio.h>
#include "ex3-score-starter.h"

static void show(const char *name, int player)
{
    printf("%s %d\n", name, score_get(player));
}

int main(void)
{
    score_add(0, 2);
    score_add(1, 1);
    score_add(0, 1);
    show("Ada", 0);
    show("Bob", 1);
    return 0;
}
```

```c file=ex3-score-starter.h
int points[2];

void score_add(int player, int count);
double score_get(int player);
```

```c file=ex3-score-starter.c part
int points[2] = {0, 0};

static void score_add(int player, int count)
{
    points[player] += count;
}

int score_get(int player)
{
    return points[player];
}
```

::: hint
`score.c` does not include its own header file. Add this first. What does the compiler notice then?
:::

::: hint
Does anybody outside of `score.c` need the array `points`? Then where does it belong, and with which word in front?
:::

::: solution
`main.c`:

```c file=ex3.c with="ex3-score.c"
#include <stdio.h>
#include "ex3-score.h"

static void show(const char *name, int player)
{
    printf("%s %d\n", name, score_get(player));
}

int main(void)
{
    score_add(0, 2);
    score_add(1, 1);
    score_add(0, 1);
    show("Ada", 0);
    show("Bob", 1);
    return 0;
}
```

`score.h`:

```c file=ex3-score.h
void score_add(int player, int count);
int score_get(int player);
```

`score.c`:

```c file=ex3-score.c part
#include "ex3-score.h"

static int points[2] = {0, 0};

void score_add(int player, int count)
{
    points[player] += count;
}

int score_get(int player)
{
    return points[player];
}
```

```output for=ex3.c
Ada 3
Bob 1
```

The four: the variable in the header file, the missing `#include` of its own header, `static` in front of a function that others need, and the wrong return type, which nobody would have noticed without the `#include`. (With you, the header file is called `score.h`.)
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that does the first half of a linker's work. The input describes files and their symbols:

```
file main
needs draw
needs printf
offers main
file screen
offers draw
offers main
```

At the end, it reports for each `needs` line whose name is never offered, `undefined reference to NAME (FILE)`, and for each second offer, `multiple definition of NAME (FILE, first in FILE)`. The double offers come first, in the order of the input, and then the missing ones. If everything is all right, it prints `linked`. For errors, it returns 1.

```
multiple definition of main (screen, first in main)
undefined reference to printf (main)
```

At most 200 symbols, and names of at most 31 characters.

::: hint
A `struct symbol` with `name`, `file` and `bool offered`. Read everything first, and then check.
:::

::: hint
A helper function `const struct symbol *find_offer(const char *name)` returns the *first* offer of a name. For the second offer, this is a different element than itself.
:::

::: solution
```c file=ex4.c input="file main\nneeds draw\nneeds printf\noffers main\nfile screen\noffers draw\noffers main\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { SYMBOLS = 200, NAME = 32 };

struct symbol {
    char name[NAME];
    char file[NAME];
    bool offered;
};

static struct symbol symbols[SYMBOLS];
static int count;

static const struct symbol *find_offer(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (symbols[i].offered && strcmp(symbols[i].name, name) == 0) {
            return &symbols[i];
        }
    }
    return NULL;
}

int main(void)
{
    char what[8] = "";
    char name[NAME] = "";
    char file[NAME] = "?";
    int errors = 0;

    while (count < SYMBOLS && scanf("%7s %31s", what, name) == 2) {
        if (strcmp(what, "file") == 0) {
            strcpy(file, name);
        } else {
            struct symbol *s = &symbols[count];

            strcpy(s->name, name);
            strcpy(s->file, file);
            s->offered = strcmp(what, "offers") == 0;
            count++;
        }
    }

    for (int i = 0; i < count; i++) {
        const struct symbol *first = find_offer(symbols[i].name);

        if (symbols[i].offered && first != &symbols[i]) {
            printf("multiple definition of %s (%s, first in %s)\n",
                   symbols[i].name, symbols[i].file, first->file);
            errors++;
        }
    }
    for (int i = 0; i < count; i++) {
        if (!symbols[i].offered && find_offer(symbols[i].name) == NULL) {
            printf("undefined reference to %s (%s)\n", symbols[i].name, symbols[i].file);
            errors++;
        }
    }
    if (errors == 0) {
        printf("linked\n");
    }
    return errors == 0 ? 0 : 1;
}
```

```output for=ex4.c exit=1
file main
needs draw
needs printf
offers main
file screen
offers draw
offers main
multiple definition of main (screen, first in main)
undefined reference to printf (main)
```

```output for=ex4.c input="file a\noffers main\nneeds f\nfile b\noffers f\n" exit=0
file a
offers main
needs f
file b
offers f
linked
```
:::
:::

::: challenge 5 A linker that fills gaps
Now the second half. The "machine code" consists of numbers. Each file has a name, some code, and symbols with their place in it:

```
file main
code 10 0 20 0
offers main 0
gap 1 draw
gap 3 color
file screen
code 50 51 52
offers draw 1
offers color 2
```

Places are counted from 0, and each number takes one address. `gap 1 draw` means: at place 1 of this file, put in the address of `draw`. All the files are put one behind the other, beginning at address 100. So `main` lies at 100 to 103, and `screen` at 104 to 106. `draw` is at place 1 of `screen`, so at address 105.

Print the symbols with their addresses in the order of the input, and then the finished code:

```
main 100
draw 105
color 106
code 10 105 20 106 50 51 52
```

For an unknown symbol, print `undefined reference to NAME`, and return 1. You may assume at most 20 files, 100 numbers, 50 symbols and 50 gaps, and otherwise correct input.

::: hint
While reading, you already know where each file begins: at 100 plus the number of numbers read so far. So `offers draw 1` can be turned into an address at once.
:::

::: hint
The gaps can only be filled when everything has been read, because `draw` comes later than its use. So remember the gaps with their *absolute* place in the large array.
:::

::: solution
```c file=ex5.c input="file main\ncode 10 0 20 0\noffers main 0\ngap 1 draw\ngap 3 color\nfile screen\ncode 50 51 52\noffers draw 1\noffers color 2\n"
#include <stdio.h>
#include <string.h>

enum { START = 100, NUMBERS = 100, SYMBOLS = 50, GAPS = 50, NAME = 32 };

struct symbol {
    char name[NAME];
    int address;
};

struct gap {
    char name[NAME];
    int place;                  /* index into code */
};

struct program {
    int code[NUMBERS];
    int size;
    int file_start;             /* index at which the current file begins */
    struct symbol symbols[SYMBOLS];
    int symbol_count;
    struct gap gaps[GAPS];
    int gap_count;
};

static void read_program(struct program *p)
{
    char word[NAME] = "";

    while (scanf("%31s", word) == 1) {
        if (strcmp(word, "file") == 0) {
            if (scanf("%31s", word) != 1) {
                return;
            }
            p->file_start = p->size;
        } else if (strcmp(word, "code") == 0) {
            int number = 0;

            while (p->size < NUMBERS && scanf("%d", &number) == 1) {
                p->code[p->size] = number;
                p->size++;
            }
        } else if (strcmp(word, "offers") == 0 && p->symbol_count < SYMBOLS) {
            struct symbol *s = &p->symbols[p->symbol_count];
            int place = 0;

            if (scanf("%31s %d", s->name, &place) != 2) {
                return;
            }
            s->address = START + p->file_start + place;
            p->symbol_count++;
        } else if (strcmp(word, "gap") == 0 && p->gap_count < GAPS) {
            struct gap *g = &p->gaps[p->gap_count];
            int place = 0;

            if (scanf("%d %31s", &place, g->name) != 2) {
                return;
            }
            g->place = p->file_start + place;
            p->gap_count++;
        }
    }
}

/* Hands back 0 if there is no such symbol. */
static int address_of(const struct program *p, const char *name)
{
    for (int i = 0; i < p->symbol_count; i++) {
        if (strcmp(p->symbols[i].name, name) == 0) {
            return p->symbols[i].address;
        }
    }
    return 0;
}

int main(void)
{
    static struct program p;

    read_program(&p);
    for (int i = 0; i < p.gap_count; i++) {
        int address = address_of(&p, p.gaps[i].name);

        if (address == 0) {
            printf("undefined reference to %s\n", p.gaps[i].name);
            return 1;
        }
        if (p.gaps[i].place >= 0 && p.gaps[i].place < p.size) {
            p.code[p.gaps[i].place] = address;
        }
    }

    for (int i = 0; i < p.symbol_count; i++) {
        printf("%s %d\n", p.symbols[i].name, p.symbols[i].address);
    }
    printf("code");
    for (int i = 0; i < p.size; i++) {
        printf(" %d", p.code[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex5.c
file main
code 10 0 20 0
offers main 0
gap 1 draw
gap 3 color
file screen
code 50 51 52
offers draw 1
offers color 2
main 100
draw 105
color 106
code 10 105 20 106 50 51 52
```

```output for=ex5.c input="file main\ncode 1 0\noffers main 0\ngap 1 lost\n" exit=1
file main
code 1 0
offers main 0
gap 1 lost
undefined reference to lost
```

It works in two passes: first give everything its place, and then fill the gaps. A real linker does exactly this. The only difference is that its machine code is real.
:::
:::

## Quiz [Core]

```quiz
Q: What does the linker know about a function in an object file?
- [x] Its name and its place :: Yes, nothing more. (And whether it is public.)
- [ ] Its name, its parameters and its return type :: The types are gone after the compiler.
- [ ] Its source text :: This is no longer in the file.
why: That is why two files can contradict each other in the types without anybody noticing.

Q: A helper function is used only in one file. How do you write it?
- [x] With `static` :: Yes. Then its name is private and cannot collide.
- [ ] With `extern` :: This would say that it is somewhere else.
- [ ] Into the header file :: Then it would be in every file that includes it.
why: What nobody else needs does not belong on the notice board.

Q: `nm *.o | grep draw` shows only `U draw`, twice. What is the problem?
- [ ] There are two definitions :: `U` is no definition, but a search.
- [ ] `draw` is private :: Then you would see a small letter.
- [x] Two files need `draw`, and none offers it :: Yes. A file or a library is missing.
why: Two searches and no offer: undefined reference.

Q: What belongs into a header file?
- [ ] `int brightness = 5;` :: This would be a definition in each file that includes it.
- [x] `extern int brightness;` :: Yes, a declaration may appear as often as you like.
- [ ] `static int brightness;` :: Then every file would get a variable of its *own*.
why: Announce often, define once.
```

## Summary [Core]

::: summary
- A symbol is a name for an address. An object file has a table of names that it offers and names that it needs.
- The linker puts the blocks one behind the other, gives each name its address, and fills in the gaps (relocation).
- Each public name has exactly one definition. `static` makes a name private.
- `int x;` outside of functions is a tentative definition. In two files, this has been an error since GCC 10.
- The linker does not know any types. Only a common header file protects against contradictions.
- For every error of the linker: who is looking for it, and who offers it?

| To do this | Write this |
|---|---|
| show symbols | `nm file.o` |
| who offers the name? | `nm *.o \| grep name` |
| machine code with notes | `objdump -dr file.o` |
| private to a file | `static int helper(void)` |
| variable from another file | `extern int level;` |
| offer that steps back | `__attribute__((weak))` |
:::

One symbol has stayed open in all our programs: `printf`. In the finished program, too, `nm` still shows it as `U`. (Or it shows `puts`. GCC uses this simpler function in place of `printf` if there is only a fixed text to print.) The linker has let it through all the same. It did find an offer, but only in the C library, which is a *shared* library: its code is not copied into the program. Who fills this last gap, and when? In the next chapter, you follow a program from pressing Enter to the first line of `main`.
