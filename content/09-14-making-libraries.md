# Making libraries

You have been using `printf` since your very first program. Where is it? On your computer, the C library is there twice: as `libc.so.6`, which the loader brings in, and as an archive for static linking, `libc.a`. One can look into the archive. (`ar t` lists its content.)

```console match="printf\.o[\s\S]*strlen\.o" varying-output
$ ar t /usr/lib/x86_64-linux-gnu/libc.a | wc -l
2233
$ ar t /usr/lib/x86_64-linux-gnu/libc.a | grep -E '^(printf|strlen|malloc|qsort)\.o'
qsort.o
printf.o
malloc.o
strlen.o
```

The C library is a parcel with a good two thousand object files in it. There is no magic: somebody has written `strlen.c`, translated it with `gcc -c`, and put the result into an archive, together with all the others.

You can do the same with your own modules. It takes one single command.

::: goals
- Pack your own modules into a static library, and use it
- Build a shared library, and know when it is the better choice
- Understand why the order in the `gcc` command matters
- Give others everything that they need for using your library
:::

## The parts [Core]

Our library is to be called `shapes`. It has two modules:

```c file=shapes.h
#ifndef SHAPES_H
#define SHAPES_H

/* Areas in square units. All lengths must be 0 or more. */
double shapes_rectangle(double width, double height);
double shapes_circle(double radius);

/* The version of the library, as text. */
const char *shapes_version(void);

#endif
```

```c file=rectangle.c part
#include "shapes.h"

double shapes_rectangle(double width, double height)
{
    return width * height;
}
```

```c file=circle.c part
#include "shapes.h"

static const double pi = 3.14159265358979;

double shapes_circle(double radius)
{
    return pi * radius * radius;
}

const char *shapes_version(void)
{
    return "1.0.0";
}
```

And a program that wants to use it:

```c file=garden.c with="rectangle.c circle.c"
#include <stdio.h>
#include "shapes.h"

int main(void)
{
    double lawn = shapes_rectangle(12.0, 8.0) - shapes_circle(2.0);

    printf("shapes %s\n", shapes_version());
    printf("lawn without the pond: %.1f\n", lawn);
    return 0;
}
```

```output for=garden.c
shapes 1.0.0
lawn without the pond: 83.4
```

At the moment, everything is translated together. Now we separate the library from the user.

## A static library [Core]

```console
$ gcc -std=c17 -Wall -Wextra -O2 -c rectangle.c circle.c
$ ar rcs libshapes.a rectangle.o circle.o
$ ar t libshapes.a
rectangle.o
circle.o
$ gcc -std=c17 garden.c -L. -lshapes -o garden
$ ./garden
shapes 1.0.0
lawn without the pond: 83.4
```

Step by step:

1. **`gcc -c`** makes the object files. You know this.
2. **`ar rcs libshapes.a ...`** packs them into an **archive**. `r` means "put in or replace", `c` "create if necessary", and `s` "write a table of contents", so that the linker finds the names quickly.
3. **`-L.`** says: "also look for libraries in this folder". **`-lshapes`** says: "use the library `shapes`". The linker puts `lib` in front and `.so` or `.a` behind it.

The name must therefore begin with `lib`. You could also write the file directly into the command: `gcc garden.c libshapes.a`. That is the same.

What does the linker take out of the archive? **Only the object files that are needed.** If the program only calls `shapes_rectangle`, then `circle.o` stays outside. That is why libraries often consist of many small files, with one function each.

After linking, the archive is no longer needed. The machine code is in the program. This is what "static" means.

::: mental-model The tool box
An object file is a single tool. An archive is a tool box: many tools under one name, and easy to carry. When building, the linker opens the box, takes out what is needed, and leaves the rest in it. The finished piece of furniture does not need the box any more.

A *shared* library is a workshop around the corner instead. You do not take anything home, you only note down the address. Everybody uses the same tools, and if the saw is replaced by a better one, all of them have it at once. But on the day when the workshop is closed, nobody can work.

**Where this breaks down:** real tools are in one place. From a static library, each program takes *copies*.
:::

## A shared library [Core]

```console continue
$ gcc -std=c17 -O2 -fPIC -shared rectangle.c circle.c -o libshapes.so
$ rm libshapes.a
$ gcc -std=c17 garden.c -L. -lshapes -Wl,-rpath,'$ORIGIN' -o garden
$ ./garden
shapes 1.0.0
lawn without the pond: 83.4
$ ldd garden | grep shapes | cut -d' ' -f1
	libshapes.so
```

- **`-fPIC`** produces code that works at any address (*position-independent code*). The library lands somewhere different in each program.
- **`-shared`** says: "not a program, but a library".
- **`-Wl,-rpath,'$ORIGIN'`** tells the loader where to look: in the folder of the program. You know this from [Loading a program](09-05-loading-a-program.md).

The machine code is now *not* in `garden`. To prove it, we exchange the library, without touching the program. (`sed` copies the file, and replaces one text with another.)

```console continue
$ sed 's/1.0.0/1.0.1/' circle.c > circle2.c
$ gcc -std=c17 -O2 -fPIC -shared rectangle.c circle2.c -o libshapes.so
$ ./garden
shapes 1.0.1
lawn without the pond: 83.4
```

`garden` was not translated again, and yet it speaks of version 1.0.1. This is how security updates work: one file is replaced, and hundreds of programs are repaired.

(If both `libshapes.a` and `libshapes.so` are in the folder, the linker takes the *shared* one, unless you write `-static`. We deleted the archive only to be sure that nothing comes from it.)

## Which one? [Core]

| You want | Take |
|---|---|
| one single file that needs no other files | static, and link the C library statically as well, with `-static` |
| to use your modules in your own programs | static, it is the simplest |
| many programs with the same code, and to repair it once for all | shared |
| parts that a running program loads only when they are wanted, such as extensions of an editor (plugins) | shared |
| firmware | static, there is no loader |

```flow alt="Do many programs share the code, or must it be exchangeable without building the programs again? If yes, and there is an operating system, a shared library. Otherwise a static one."
Do many programs share it, or must it be replaced without building them again? -no-> A static library
Do many programs share it, or must it be replaced without building them again? -yes-> Is there an operating system with a loader? -yes-> A shared library
Is there an operating system with a loader? -no-> A static library is the only way
```

And there is a third possibility, which is popular in C: **no library at all.** You simply copy the `.c` and `.h` files into your project. For small things, that is often the simplest solution. The database SQLite, with its one large file, is often used in this way.

## The order matters [Core]

```console continue
$ gcc -std=c17 -c rectangle.c circle.c && ar rcs libshapes.a rectangle.o circle.o && rm libshapes.so
$ gcc -std=c17 -L. -lshapes garden.c -o garden 2>&1 | grep -c 'undefined reference'
3
$ gcc -std=c17 -L. garden.c -lshapes -o garden && echo "linked"
linked
```

The same files, only in a different order. The first attempt fails. (`grep -c` counts the lines with "undefined reference": three.)

Why? The linker reads the command **from left to right, and only once**. When it comes to `-lshapes` in the first attempt, it asks: "Is anything missing at the moment?" No, nothing has been read yet. So it takes nothing out of the box, and puts it away. After that comes `garden.c`, and *it* needs something. Too late.

The rule: **whoever needs something stands in front of the one who delivers it.** First your files, then your libraries, and then those that your libraries need, such as `-lm`.

```quiz
Q: `libmap.a` uses functions from `libmath3d.a`. What is the right order?
- [ ] `gcc -lmath3d -lmap main.c` :: Everything is the wrong way round here.
- [ ] `gcc main.c -lmath3d -lmap` :: When the linker reads `-lmath3d`, nobody needs it yet.
- [x] `gcc main.c -lmap -lmath3d` :: Yes. `main.c` needs `map`, and `map` needs `math3d`.
why: From those who need it to those who deliver it.
```

## Handing it to others [Core]

What does somebody need who wants to use your library?

1. **The header file**, `shapes.h`.
2. **The library**, `libshapes.a` or `libshapes.so`, for *their* processor and system.
3. **The command**: which `-l`, and in which order?
4. **A description**, and an example that can be copied.
5. **A licence.** Without one, nobody may legally use it, even if it is openly on the internet.

The usual places on a Linux system are `/usr/local/include` for header files, and `/usr/local/lib` for libraries. The compiler looks there by itself.

For the third point, there is a small tool, **`pkg-config`**. The author of a library writes a small text file with its options, and installs it together with the library. For `shapes`, it is called `shapes.pc`. Then nobody has to remember the options. Here, we write such a file ourselves, as an example for a library in the folder `/opt/shapes`. `Cflags` are the options for the compiler, and `Libs` those for the linker:

```console needs="pkg-config"
$ printf 'Name: shapes\nDescription: areas\nVersion: 1.0.0\nLibs: -L/opt/shapes/lib -lshapes -lm\nCflags: -I/opt/shapes/include\n' > shapes.pc
$ PKG_CONFIG_PATH=. pkg-config --cflags --libs shapes
-I/opt/shapes/include -L/opt/shapes/lib -lshapes -lm
```

(`PKG_CONFIG_PATH=.` says: also look for these files here. Installed libraries bring theirs along in a folder of the system.) In a command, one writes `gcc main.c $(pkg-config --cflags --libs shapes)`. The shell first runs the command in `$( )`, and then puts its output in this place. (On Ubuntu, you may have to install the tool: `sudo apt install pkg-config`.)

::: in-firmware The library from the manufacturer
For small chips, you often get libraries without the source text: for the radio, for motor control, for encryption. A folder contains an `.a` file and a few header files. Such a library is made for one kind of processor and for certain options of the compiler. Often, its name says for which ones. If they do not fit your own options, the linker refuses. And ask *before* buying: who repairs a mistake in it, five years from now?
:::

## Mistakes everyone makes [Core]

::: mistake Collisions with foreign names
```c file=my-list.c part
#include <stdio.h>

void list_print(void);

void list_print(void)
{
    printf("my list\n");
}
```

```c file=their-list.c part
#include <stdio.h>

void list_print(void);

void list_print(void)
{
    printf("their list\n");
}
```

```c file=clash.c part
void list_print(void);

int main(void)
{
    list_print();
    return 0;
}
```

```console continue
$ gcc -std=c17 -c their-list.c my-list.c
$ ar rcs libtheir.a their-list.o
$ gcc -std=c17 clash.c my-list.o -L. -ltheir -o clash && ./clash
my list
$ ar rcs libmy.a my-list.o
$ gcc -std=c17 clash.c -L. -ltheir -lmy -o clash && ./clash
their list
```

**What you see:** no error. But depending on the command, a different function is called.

**Why:** out of an archive, the linker only takes what is still missing. In the last command, it finds a `list_print` in `libtheir.a`, and takes it. When it comes to `libmy.a`, nothing is missing any more. So it does not take `my-list.o` at all, and there are not two definitions to complain about.

**Fixed:** names with a prefix: `mylib_list_print`.

**How to avoid it:** *every* public name of a library gets its prefix, without exception. Everything that is needed in only one file gets `static`. And a helper function that several files of your library need gets the prefix as well, but is not in the header file. Check with `nm -g libshapes.a | grep ' T '`.
:::

::: mistake Header file and library do not match
You change `struct config` in the header file, and translate your program. But the library is still the old one.

**What you see:** the program starts. And then it calculates with strange numbers, or it crashes somewhere.

**Why:** your program believes that the structure has 24 bytes, and the library believes 16. Nobody compares this.

**Fixed:** build the library again.

**How to avoid it:** let a tool such as [`make`](11-05-make-basics.md) decide what must be built again. For a library that others use, there is one more help. Write the version into the header file as well, `#define SHAPES_VERSION_MAJOR 1`, and let a function return the number of the library that is really there. At the start, the program compares the first number of both. If it is different, the two do not fit together, and the program stops with a message. (A difference in the last number, as between 1.0.0 and 1.0.1, does no harm.)
:::

Some shorter ones:

- **`-llibshapes`.** The `lib` is put in front by the linker itself. So: `-lshapes`.
- **Old object files in the archive.** `ar r` replaces files of the same name, but never deletes the others. Delete the archive first if you have removed a module.
- **Forgetting `-fPIC` for a shared library.** The linker reports: "relocation ... can not be used when making a shared object; recompile with -fPIC".
- **`printf` or `exit` in a library.** A library should never end the program, and not write onto the screen without being asked. It reports errors to the caller.

::: wondering
**Can I see how large a library is in my program?** `size libshapes.a` shows how many bytes each object file in it needs. And what really got into your program is shown by `size garden`, or by the map file from [Symbols and linking](09-04-symbols-and-linking.md).

**Are libraries for Linux and Windows the same?** No. The machine code may be similar, but the format of the files, the names, and the rules for calling are different. You need to build one for each system.

**What does the number in `libc.so.6` mean?** It is the version of the *interface*. As long as it stays the same, old programs run with the new library. For the C library, it has been 6 since the 1990s.
:::

::: tip Test it like a stranger
Create an empty folder, copy only the header file, the library and your example into it, and follow your own description, word by word. In this way, you find out in five minutes what you have forgotten. Nobody else will tell you: they will simply take a different library.
:::

::: bug-story Eleven lines
On 22 March 2016, thousands of programmers all over the world suddenly could not build their programs any more. Large, well-known projects were affected. The error message was the same everywhere: a library with the name `left-pad` was missing.

`left-pad` was a library for the language JavaScript, and it had eleven lines. It put spaces or zeros in front of a text, until it had a certain length. In C, `%10s` does this for you. But one small library had used it, and a larger one had used the small one, and so on. Each time such a project was built, all these small libraries were fetched from one central store on the internet. In the end, many thousands of projects needed these eleven lines, and hardly anybody knew it.

Its author, Azer Koçulu, had had a dispute with a company about the name of another one of his packages. The operator of the store gave the name to the company. So Koçulu withdrew all of his packages, more than 250. That was his right at the time. Among them was `left-pad`.

The operator then took a step that it had never taken before, and put the old version of `left-pad` back against the will of its author. The lesson is still being discussed today: a library saves you work. But each one is also a promise by somebody whom you do not know. For eleven lines, ask yourself whether you need this promise.
:::

## Versions of a shared library [Deeper]

On a system, there are often three names for the same library:

(A *link* in the file system is a second name that points to another file. `ln -s target name` creates one. It has nothing to do with the linker.)

- `libshapes.so.1.0.0`: the real file.
- `libshapes.so.1`: a link to it. This name is the **soname**, and the *loader* looks for it. The `1` stands for the interface. The option `-Wl,-soname,...` writes this name into the library when it is built.
- `libshapes.so`: a link as well. The *linker* looks for it when building.

```console
$ gcc -std=c17 -fPIC -shared -Wl,-soname,libshapes.so.1 rectangle.c circle.c -o libshapes.so.1.0.0
$ ln -s libshapes.so.1.0.0 libshapes.so.1 && ln -s libshapes.so.1 libshapes.so
$ gcc -std=c17 garden.c -L. -lshapes -Wl,-rpath,'$ORIGIN' -o garden
$ readelf -d garden | grep -o 'libshapes.*]'
libshapes.so.1]
```

(`readelf -d` shows what is noted for the loader, and `grep -o` prints only the part that fits.) When linking, the linker read the soname in the library and wrote it into the program: `libshapes.so.1`, and not the exact version. If there is a version 1.0.1, one puts the new file into the folder and lets the link `libshapes.so.1` point to it. The program then uses the new one. If one day the interface changes in such a way that old programs would break, the soname becomes `libshapes.so.2`. Both can then be installed side by side, and every program finds its own one.

So the promise is: **as long as the number stays the same, nothing that worked breaks.** Whoever maintains a shared library must know exactly which changes break this promise. See the table in [Designing modules](09-13-designing-modules.md).

## The exact rules [Expert]

- The C standard mentions libraries only in passing: in translation phase 8, "library components are linked to satisfy external references".
- An archive is searched only for symbols that are *undefined at this moment*. If an object file from it needs something from another archive further to the left, the search has failed. With `-Wl,--start-group ... --end-group`, archives are searched several times.
- From a shared library, nothing is copied, so the order would not matter for it in principle. But the option `--as-needed`, which is the default on Ubuntu, leaves out those that nobody has needed up to this point. That is why the order matters there, too.
- When the loader connects the names, it looks first in the program and then in the libraries, in their order. The first definition with the right name is used, also for calls *within* a shared library, unless its symbols are hidden (see [Loading a program](09-05-loading-a-program.md)).
- With `dlopen`, `dlsym` and `dlclose` (POSIX), a program can load a library while it is running. See Part 15.

## Exercises [Core]

Save your answers in `my-work/09-14/`, and check them from there with
`python3 ../../tools/try.py 09-14 1`.

::: exercise 1 Predict, then change
What does this program print? `strrchr` finds the *last* place of a character.

```c file=ex1-start.c
#include <stdio.h>
#include <string.h>

/* libshapes.so.1.0.1 -> shapes */
static void library_name(const char *file, char *name, size_t size)
{
    const char *begin = strncmp(file, "lib", 3) == 0 ? file + 3 : file;
    const char *end = strrchr(begin, '.');
    size_t length = end != NULL ? (size_t)(end - begin) : strlen(begin);

    snprintf(name, size, "%.*s", (int)length, begin);
}

int main(void)
{
    char name[32] = "";

    library_name("libshapes.a", name, sizeof name);
    printf("%s\n", name);
    library_name("libshapes.so.1.0.1", name, sizeof name);
    printf("%s\n", name);
    return 0;
}
```

```output for=ex1-start.c predict
shapes
shapes.so.1.0
```

Save it as `ex1.c`, and remove a single letter so that both lines are `shapes`.

::: hint
Which point is the last one in the second name?
:::

::: hint
There is a function that looks from the front.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <string.h>

/* libshapes.so.1.0.1 -> shapes */
static void library_name(const char *file, char *name, size_t size)
{
    const char *begin = strncmp(file, "lib", 3) == 0 ? file + 3 : file;
    const char *end = strchr(begin, '.');
    size_t length = end != NULL ? (size_t)(end - begin) : strlen(begin);

    snprintf(name, size, "%.*s", (int)length, begin);
}

int main(void)
{
    char name[32] = "";

    library_name("libshapes.a", name, sizeof name);
    printf("%s\n", name);
    library_name("libshapes.so.1.0.1", name, sizeof name);
    printf("%s\n", name);
    return 0;
}
```

```output for=ex1.c
shapes
shapes
```
:::
:::

::: exercise 2 Complete the library
Write a small library `texts` with the header file below, and build a static library from it. Make a folder `ex2` in `my-work/09-14`. Save the header file there as `texts.h`, and the test program as `main.c`, with the line `#include "texts.h"`. Then write `trim.c` and `count.c`. (The names with `ex2` are only needed in this book.)

```c file=ex2-texts.h
#ifndef TEXTS_H
#define TEXTS_H

#include <stddef.h>

/* Removes spaces, tabs and line ends at both ends, in place. Returns text. */
char *texts_trim(char *text);

/* How many times does c appear in text? */
size_t texts_count(const char *text, char c);

#endif
```

```c file=ex2.c with="ex2-trim.c ex2-count.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ex2-texts.h"

int main(void)
{
    char a[] = "  hello world \n";
    char b[] = " \t ";
    char c[] = "x";

    assert(strcmp(texts_trim(a), "hello world") == 0);
    assert(a[0] == 'h');
    assert(strcmp(texts_trim(b), "") == 0);
    assert(strcmp(texts_trim(c), "x") == 0);
    assert(texts_count("banana", 'a') == 3);
    assert(texts_count("", 'a') == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

Build it with these commands, and check with `ar t libtexts.a`:

```console not-tested="the files trim.c and count.c are written by the reader"
$ gcc -std=c17 -Wall -Wextra -c trim.c count.c
$ ar rcs libtexts.a trim.o count.o
$ gcc -std=c17 main.c -L. -ltexts -o ex2
```

::: hint
For `texts_trim`: find the first and the last character that is not a space. Then move the text to the front with `memmove`, and set the end mark.
:::

::: hint
`isspace((unsigned char)c)` from `ctype.h` recognises all the kinds of white space.
:::

::: solution
`trim.c`:

```c file=ex2-trim.c part
#include "ex2-texts.h"

#include <ctype.h>
#include <string.h>

char *texts_trim(char *text)
{
    const char *begin = text;
    size_t length = 0;

    while (isspace((unsigned char)*begin)) {
        begin++;
    }
    length = strlen(begin);
    while (length > 0 && isspace((unsigned char)begin[length - 1])) {
        length--;
    }
    memmove(text, begin, length);
    text[length] = '\0';
    return text;
}
```

`count.c`:

```c file=ex2-count.c part
#include "ex2-texts.h"

size_t texts_count(const char *text, char c)
{
    size_t count = 0;

    for (; *text != '\0'; text++) {
        if (*text == c) {
            count++;
        }
    }
    return count;
}
```
:::
:::

::: exercise 3 Repair the library
A library for counters. It works in this small program. But as a *library*, it has faults that would annoy every user: in the header file, in the names, in what is public, and in how it treats an error. Make a folder `ex3`, and save the three files there as `counter.h`, `counter.c` and `main.c`, with `#include "counter.h"`. Then repair the first two, and adapt `main.c`. You may choose new names for the functions. The output should be `3`, then `limit reached`. And a program should be able to use several counters at the same time.

```c file=ex3-counter-starter.h
int value;
void init(int limit);
int add(void);
```

```c file=ex3-counter-starter.c part
#include "ex3-counter-starter.h"

#include <stdio.h>
#include <stdlib.h>

int maximum;

void init(int limit)
{
    value = 0;
    maximum = limit;
}

int add(void)
{
    if (value == maximum) {
        printf("limit reached\n");
        exit(0);
    }
    value++;
    return value;
}
```

```c file=ex3-starter.c starter with="ex3-counter-starter.c"
#include <stdio.h>
#include "ex3-counter-starter.h"

int main(void)
{
    init(3);
    add();
    add();
    add();
    printf("%d\n", value);
    add();
    return 0;
}
```

::: hint
What must be at the beginning and the end of every header file? What must not be in it? And what will happen to the names `init` and `add` in a large program?
:::

::: hint
A library must not end the program. So how does `counter_add` report that it is not possible? And for several counters: put the value and the limit into a structure.
:::

::: solution
`counter.h`:

```c file=ex3-counter.h
#ifndef COUNTER_H
#define COUNTER_H

#include <stdbool.h>

/* Create it with {.limit = ...}. Do not touch the members. */
struct counter {
    int value;
    int limit;
};

/* Returns false, and changes nothing, if the limit is reached. */
bool counter_add(struct counter *c);

int counter_value(const struct counter *c);

#endif
```

`counter.c`:

```c file=ex3-counter.c part
#include "ex3-counter.h"

bool counter_add(struct counter *c)
{
    if (c->value >= c->limit) {
        return false;
    }
    c->value++;
    return true;
}

int counter_value(const struct counter *c)
{
    return c->value;
}
```

`main.c`:

```c file=ex3.c with="ex3-counter.c"
#include <stdio.h>
#include "ex3-counter.h"

int main(void)
{
    struct counter c = {.limit = 3};

    for (int i = 0; i < 3; i++) {
        counter_add(&c);
    }
    printf("%d\n", counter_value(&c));
    if (!counter_add(&c)) {
        printf("limit reached\n");
    }
    return 0;
}
```

```output for=ex3.c
3
limit reached
```

The four faults: a variable defined in the header file (and no guard), names without a prefix, a public variable `maximum`, and a library that prints and ends the program of its user. That there can now be several counters is a bonus.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that works like the linker with archives, reading from left to right. The standard input consists of lines in the order of the command:

```
file main needs draw
lib shapes offers draw needs sqrt
lib m offers sqrt
```

Each line has a kind (`file` or `lib`), a name, and then any number of `offers NAME` and `needs NAME`. A `file` is always taken. A `lib` is taken only if it offers something that is missing *at this moment*. If something is taken, all its offers and all its needs count. At the end, print which ones were taken, and then either `linked` or the names that are still missing, separated by spaces, in the order in which they were needed:

```
taken: main shapes m
linked
```

If one swaps the last two lines, the result is

```
taken: main shapes
undefined: sqrt
```

A missing name leads to the return value 1. At most 50 symbols with at most 31 characters each, lines of at most 200 characters.

::: hint
Keep a table of the symbols with the states "needed" and "offered". Missing is what is needed and not offered.
:::

::: hint
You have to look at a `lib` line twice: once to decide whether it is taken, and then to take over its symbols. So copy the line before `strtok` destroys it.
:::

::: solution
```c file=ex4.c input="file main needs draw\nlib shapes offers draw needs sqrt\nlib m offers sqrt\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { SYMBOLS = 50, NAME = 32, LINE = 202 };

struct symbol {
    char name[NAME];
    bool needed;
    bool offered;
};

static struct symbol symbols[SYMBOLS];
static int symbol_count;

/* Creates the symbol if it is new. NULL: the table is full. */
static struct symbol *symbol_get(const char *name)
{
    for (int i = 0; i < symbol_count; i++) {
        if (strcmp(symbols[i].name, name) == 0) {
            return &symbols[i];
        }
    }
    if (symbol_count == SYMBOLS) {
        return NULL;
    }
    snprintf(symbols[symbol_count].name, NAME, "%s", name);
    symbol_count++;
    return &symbols[symbol_count - 1];
}

/* Goes through "offers X needs Y ...".
   take false: only answers whether something missing is offered.
   take true: takes over all the symbols. */
static bool scan(const char *rest, bool take)
{
    char copy[LINE] = "";
    bool useful = false;

    snprintf(copy, sizeof copy, "%s", rest);

    const char *what = strtok(copy, " \n");

    while (what != NULL) {
        const char *name = strtok(NULL, " \n");

        if (name == NULL) {
            break;
        }

        bool offers = strcmp(what, "offers") == 0;

        if (take) {
            struct symbol *s = symbol_get(name);

            if (s != NULL) {
                s->offered = s->offered || offers;
                s->needed = s->needed || !offers;
            }
        } else if (offers) {
            for (int i = 0; i < symbol_count; i++) {
                if (strcmp(symbols[i].name, name) == 0
                    && symbols[i].needed && !symbols[i].offered) {
                    useful = true;
                }
            }
        }
        what = strtok(NULL, " \n");
    }
    return useful;
}

int main(void)
{
    char line[LINE] = "";
    bool complete = true;

    static char taken[LINE * 10];

    while (fgets(line, sizeof line, stdin) != NULL) {
        char kind[8] = "";
        char name[NAME] = "";
        int used = 0;

        if (sscanf(line, "%7s %31s %n", kind, name, &used) != 2) {
            continue;
        }
        if (strcmp(kind, "file") == 0 || scan(line + used, false)) {
            size_t length = strlen(taken);

            scan(line + used, true);
            snprintf(taken + length, sizeof taken - length, " %s", name);
        }
    }

    printf("taken:%s\n", taken);
    for (int i = 0; i < symbol_count; i++) {
        if (symbols[i].needed && !symbols[i].offered) {
            printf("%s %s", complete ? "undefined:" : "", symbols[i].name);
            complete = false;
        }
    }
    printf("%s\n", complete ? "linked" : "");
    return complete ? 0 : 1;
}
```

```output for=ex4.c
file main needs draw
lib shapes offers draw needs sqrt
lib m offers sqrt
taken: main shapes m
linked
```

```output for=ex4.c input="file main needs draw\nlib m offers sqrt\nlib shapes offers draw needs sqrt\n" exit=1
file main needs draw
lib m offers sqrt
lib shapes offers draw needs sqrt
taken: main shapes
undefined: sqrt
```

```output for=ex4.c input="lib shapes offers draw\nfile main needs draw\n" exit=1
lib shapes offers draw
file main needs draw
taken: main
undefined: draw
```

`%n` in `sscanf` stores how many characters have been read up to this point. The last example is exactly the mistake with `-lshapes` in front of the file.
:::
:::

::: challenge 5 A library with a plugin table
Write a library `convert` for units, to which its users can add new ones themselves:

```c file=ex5-convert.h
#ifndef CONVERT_H
#define CONVERT_H

#include <stdbool.h>

/* Turns a value from one unit into another one. */
typedef double Conversion(double value);

/* Adds a conversion, for example from "km" to "mile". Both names are copied.
   Returns false if the table is full, a name is too long (more than 15
   characters), or the pair exists already. */
bool convert_add(const char *from, const char *to, Conversion *function);

/* Returns false, and does not touch *result, if there is no such pair. */
bool convert(double value, const char *from, const char *to, double *result);

#endif
```

The library already knows `km` to `mile` (times 0.621371) and back. The user adds Celsius and Fahrenheit:

```c file=ex5.c with="ex5-convert.c"
#include <stdio.h>
#include "ex5-convert.h"

static double to_fahrenheit(double c)
{
    return c * 9.0 / 5.0 + 32.0;
}

static void show(double value, const char *from, const char *to)
{
    double result = 0.0;

    if (convert(value, from, to, &result)) {
        printf("%.1f %s = %.1f %s\n", value, from, result, to);
    } else {
        printf("%s to %s: unknown\n", from, to);
    }
}

int main(void)
{
    show(10.0, "km", "mile");
    show(10.0, "mile", "km");
    show(25.0, "C", "F");
    if (!convert_add("C", "F", to_fahrenheit)) {
        return 1;
    }
    show(25.0, "C", "F");
    printf("%s\n", convert_add("km", "mile", to_fahrenheit) ? "added" : "refused");
    return 0;
}
```

```output for=ex5.c
10.0 km = 6.2 mile
10.0 mile = 16.1 km
C to F: unknown
25.0 C = 77.0 F
refused
```

There is room for at least 20 conversions. No public name except the two from the header file may be visible: check with `nm -g`.

::: hint
A `static` table of structures with `from`, `to` and `function`. The first two entries can be there from the beginning, with an initialiser.
:::

::: hint
A private function `find(from, to)` is needed by both of them.
:::

::: solution
```c file=ex5-convert.c part
#include "ex5-convert.h"

#include <stddef.h>
#include <string.h>

enum { ENTRIES = 32, NAME = 16 };

struct entry {
    char from[NAME];
    char to[NAME];
    Conversion *function;
};

static double km_to_mile(double value)
{
    return value * 0.621371;
}

static double mile_to_km(double value)
{
    return value / 0.621371;
}

static struct entry entries[ENTRIES] = {
    {"km", "mile", km_to_mile},
    {"mile", "km", mile_to_km}
};
static size_t entry_count = 2;

static const struct entry *find(const char *from, const char *to)
{
    for (size_t i = 0; i < entry_count; i++) {
        if (strcmp(entries[i].from, from) == 0 && strcmp(entries[i].to, to) == 0) {
            return &entries[i];
        }
    }
    return NULL;
}

bool convert_add(const char *from, const char *to, Conversion *function)
{
    if (entry_count == ENTRIES || strlen(from) >= NAME || strlen(to) >= NAME
        || function == NULL || find(from, to) != NULL) {
        return false;
    }

    struct entry *e = &entries[entry_count];

    strcpy(e->from, from);
    strcpy(e->to, to);
    e->function = function;
    entry_count++;
    return true;
}

bool convert(double value, const char *from, const char *to, double *result)
{
    const struct entry *e = find(from, to);

    if (e == NULL) {
        return false;
    }
    *result = e->function(value);
    return true;
}
```

The library calls functions that did not exist when it was translated. In this way, one can extend it without having its source text.
:::
:::

## Quiz [Core]

```quiz
Q: What is `libshapes.a`?
- [ ] A program that is started when needed :: It cannot run. It only contains building blocks.
- [x] An archive with object files :: Yes. Nothing more than a parcel with a table of contents.
- [ ] A file with the prototypes :: This is `shapes.h`.
why: `ar t` shows what is in it.

Q: Where is the code of a *shared* library when the program runs?
- [ ] In the program file :: This would be so with a static one.
- [x] In the file of the library, which the loader brings into memory as well :: Yes.
- [ ] In the header file :: There are only declarations in it.
why: That is why it can be exchanged without building the program again.

Q: `gcc -lshapes main.c` fails, and `gcc main.c -lshapes` works. Why?
- [ ] The first word must always be a `.c` file :: `gcc` does not demand this.
- [ ] `-l` options are always ignored at the beginning :: The library is looked at. But nothing is needed yet.
- [x] The linker reads from left to right, and takes from a library only what is missing at this moment :: Yes.
why: Whoever needs it stands in front of the one who delivers it.

Q: Why does every public function of a library get a prefix such as `shapes_`?
- [ ] So that the linker finds it faster :: The speed is not the point.
- [ ] The C standard demands it :: It says nothing about it.
- [x] So that its names do not collide with those of the user or of other libraries :: Yes.
why: All public names of a program are in *one* large room.
```

## Summary [Core]

::: summary
- A static library is an archive of object files. The linker copies what is needed into the program.
- A shared library stays a file of its own. All programs use the same one, and it can be exchanged.
- In the command, whoever needs something stands in front of the one who delivers it.
- A library consists of the header file, the binary file, the options, a description and a licence.
- Public names get a prefix, and everything else `static`.
- A library does not print anything, does not end the program, and reports errors to its caller.

| To do this | Write this |
|---|---|
| static library | `ar rcs libx.a a.o b.o` |
| look into it | `ar t libx.a`, `nm libx.a` |
| shared library | `gcc -fPIC -shared a.c b.c -o libx.so` |
| use it | `gcc main.c -L. -lx` |
| find the options | `pkg-config --cflags --libs x` |
| only public names | `nm -g libx.a \| grep ' T '` |
:::

"Reports errors to its caller": this sounds simple, and it is one of the difficult things in C. The functions of the C library have their own way of doing it, with a return value *and* a mysterious variable with the name `errno`. Before you open your first file, you should know it.
