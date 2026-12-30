# Loading a program

With which line does a C program begin? With `main`, you have learned. Look at this:

```c file=before.c
#include <stdio.h>

__attribute__((constructor)) static void hello(void)
{
    printf("I was here first.\n");
}

int main(void)
{
    printf("This is main.\n");
    return 0;
}
```

```output for=before.c
I was here first.
This is main.
```

Nobody has called `hello`. And `main` has not even begun yet when the first line appears. (`__attribute__((constructor))` is an extension of GCC. It says: "run this function before `main`". Such a function is called a *constructor*.)

So `main` is not the beginning. It is only the place at which *your* part begins. Between pressing Enter and this place, a surprising amount happens: the operating system creates a process, a second program is started that you have never heard of, files are searched for, addresses are entered. In this chapter, you look at all this step by step.

Two words are needed for this. The **kernel** is the core of the operating system. Only it may use the hardware: the disk, the screen, the memory. If a program wants something from it, for example to open a file or to write a text, it calls a function in the kernel. This is a **system call**.

::: goals
- Describe what happens between the start and `main`
- Know the difference between static and dynamic linking, and what each is good for
- Repair "error while loading shared libraries"
- Know what distinguishes a debug build from a release build
:::

## Two ways to get to printf [Core]

Your program calls `printf`. The machine code for it is in the C library. There are two ways to bring them together.

**Static linking:** the linker copies the machine code out of the library into your program. After that, it contains everything.

**Dynamic linking:** the linker only writes down: "needs `libc.so.6`, and from it `printf`." The library stays a file of its own, and is added at each start. This is the normal case on Linux.

```c file=hello.c
#include <stdio.h>

int main(void)
{
    printf("Hello\n");
    return 0;
}
```

```output for=hello.c
Hello
```

```console varying-output
$ gcc -std=c17 hello.c -o hello
$ gcc -std=c17 -static hello.c -o hello-static
$ wc -c hello hello-static
 15952 hello
816880 hello-static
832832 total
$ ldd hello
	linux-vdso.so.1 (0x00007cd0450d9000)
	libc.so.6 => /usr/lib/x86_64-linux-gnu/libc.so.6 (0x00007cd044e00000)
	/lib64/ld-linux-x86-64.so.2 (0x00007cd0450db000)
$ ldd hello-static
	not a dynamic executable
```

`ldd` shows which libraries a program needs, and where they have been found. The important line is the one with `libc.so.6`, the C library. (The other two are helpers: the first one is a small piece that the kernel provides, and the last one is the loader, which comes in a moment.) The static one needs none, and is fifty times as large.

| | Static | Dynamic |
|---|---|---|
| size of the program | large | small |
| memory with 100 running programs | everything 100 times | the library is there only *once* |
| a security hole in the library | every program must be linked again | exchange one file, and all are repaired |
| running on another computer | only needs the same kind of system | the right libraries must be there |
| start | a bit faster | the libraries must be found and connected |

The second and the third row are the reasons why nearly everything on Linux is linked dynamically. For a tool that you want to copy onto many different computers as one file, static is practical. Firmware is always static: there is nobody who could add anything.

(A static library ends in `.a`, and a dynamic one in `.so`, for *shared object*. On Windows, the second kind is called `.dll`. How to build both is shown in [Making libraries](09-14-making-libraries.md).)

## From Enter to main [Core]

```flow alt="The shell asks the kernel to start a program. The kernel creates the memory areas and starts the loader. The loader finds the libraries and fills in the addresses. Then it jumps to _start. This prepares the C library, runs the constructors, and calls main. The result of main goes to exit."
The shell: "Run `./hello`" -> The kernel creates the areas of memory, and starts the loader -> The loader finds the libraries, and fills in the missing addresses -> `_start`: prepares the C library -> The constructors run, here `hello` -> `main` runs -> `exit`: empties the buffers, and ends the program
```

**1. The shell** creates a new process, and asks the kernel: "Run the file `./hello` in it."

**2. The kernel** opens the file, and checks what kind it is. A program on Linux has the format **ELF**. At its beginning is written which parts of the file belong to which addresses. The kernel creates the areas that you know from [How memory behaves](07-01-how-memory-behaves.md): code, data, BSS and stack. It does not load much yet. The pages come only when they are needed.

**3. The loader.** In the file, there is one more note: "Before you start me, start *this program* first."

```console continue
$ readelf -l hello | grep interpreter
      [Requesting program interpreter: /lib64/ld-linux-x86-64.so.2]
```

This file says "interpreter", but it is the **dynamic loader**, `ld.so`. It reads what is needed, looks for the libraries, puts them into memory, and fills the last gaps. The relocations that the linker left open are now filled in.

**4. `_start`.** Now the loader jumps to the real first instruction of your program. It is not in `main`, but in a small piece of code that the linker has built into every program:

```console continue varying-output
$ readelf -h hello | grep 'Entry point'
  Entry point address:               0x1060
$ nm hello | grep -E ' (_start|main)$'
0000000000001060 T _start
0000000000001149 T main
```

`_start` prepares the C library, for example the buffer in which `printf` collects its text. Then the constructors are called, such as `hello` above.

**5. `main`** is called, with `argc` and `argv`. What it returns is handed over to `exit`. This function does three things. It calls the functions that the program has registered for the end. (With `atexit(bye);`, you say "call `bye` when the program ends". The one that was registered last is called first.) It writes out the text that is still in the buffer of `printf`. And it tells the kernel that the program is over.

With the tool `strace`, one can watch the conversation with the kernel. It shows every system call:

```console continue varying-output match="execve[\s\S]*libc\.so\.6[\s\S]*write\(1"
$ strace ./hello 2>&1 | grep -E 'execve|openat|write|exit_group'
execve("./hello", ["./hello"], 0x7fffa6db34c0 /* 15 vars */) = 0
openat(AT_FDCWD, "/etc/ld.so.cache", O_RDONLY|O_CLOEXEC) = 3
openat(AT_FDCWD, "/usr/lib/x86_64-linux-gnu/libc.so.6", O_RDONLY|O_CLOEXEC) = 3
write(1, "Hello\n", 6Hello
exit_group(0)                           = ?
$ strace ./hello 2>&1 | wc -l
37
$ strace ./hello-static 2>&1 | wc -l
19
```

In the first list, `execve` is the start of the program. With the two `openat`, the loader opens its list of libraries and the C library. (The 3 is the number that the kernel gives to the open file.) `write` prints your text, and `exit_group` is the end. (Behind the `6`, the `Hello` of the program itself has got into the list. Both write to the same screen.) All together, there are more than thirty system calls for a program that prints *one* line. The static version needs far fewer.

::: mental-model A theatre evening
The audience believes that the play begins when the curtain opens. That is `main`. But before that, somebody has rented the hall (the kernel), read the list "is needed: piano, two lamps" and fetched these from the store room (the loader), and switched on the light and given the first actor a sign (`_start`). After the last sentence, somebody clears up (`exit`).

With static linking, the company brings along its own piano, every evening. With dynamic linking, it relies on there being one in the house. If it is missing, the evening is cancelled *before* the curtain opens.

**Where this breaks down:** a theatre notices if somebody has put a different instrument into the store room under the name "piano". The loader takes whatever file has the right name. If somebody has exchanged it for an evil one, the program runs with that. The story at the end of this chapter is about this danger.
:::

```quiz
Q: What is the first thing that is executed when a dynamically linked program starts?
- [ ] `main` :: Before it, much has already happened.
- [ ] `printf` :: Only if somebody calls it.
- [x] The dynamic loader, which fetches the libraries :: Yes. Only after that does it jump into your program.
why: First the piano has to be there, and then the play can begin.
```

## When the loader does not find anything [Core]

We build a library of our own from this file, and a program that uses it:

```c file=greet.c part
const char *greeting(void)
{
    return "Hello from the library";
}
```

```c file=visitor.c with="greet.c"
#include <stdio.h>

const char *greeting(void);

int main(void)
{
    puts(greeting());
    return 0;
}
```

```output for=visitor.c
Hello from the library
```

```console continue
$ gcc -std=c17 -shared -fPIC greet.c -o libgreet.so
$ gcc -std=c17 visitor.c -L. -lgreet -o visitor
$ ./visitor
./visitor: error while loading shared libraries: libgreet.so: cannot open shared object file: No such file or directory
```

(`-shared` makes a library in place of a program, and `-fPIC` machine code that works at any address. `-lgreet` looks for `libgreet.so`.) The program was compiled and linked without a complaint, and yet it does not start! The linker has found the library, because `-L.` says "look here as well". But the *loader* knows nothing of this option. It is a different program, at a different time. It looks in this order:

1. in the folders that are named in `LD_LIBRARY_PATH`. This is an *environment variable*, one of the settings that the shell hands to every program,
2. in the folders that are written in the program itself (the **runpath**),
3. in the list of the system (`/etc/ld.so.cache`),
4. in `/lib` and `/usr/lib`.

So there are three ways to help it:

```console continue
$ LD_LIBRARY_PATH=. ./visitor
Hello from the library
$ gcc -std=c17 visitor.c -L. -lgreet -Wl,-rpath,'$ORIGIN' -o visitor
$ ./visitor
Hello from the library
```

- `LD_LIBRARY_PATH=.` in front of the command sets this variable for this one start only. The `.` means "the folder in which I am". This is for trying something out. Not as a permanent solution, because it holds for *all* programs that are started in this way.
- A runpath in the program. `$ORIGIN` means "in the same folder as the program itself". (`-Wl,` passes something on to the linker, and the comma stands for a space. The single quotes are necessary because the shell would otherwise replace `$ORIGIN` by a variable of its own.) This is good for programs that bring their own libraries along.
- For libraries that others have written, install them with the package manager of your system, on Ubuntu with `sudo apt install` and the name of the package. It puts them into a folder of the system, where the loader finds them.

```flow alt="error while loading shared libraries. First look with ldd which library is not found. Is it on the computer at all? If no, install the package. If yes, is it your own? Then set a runpath. For a short test, LD_LIBRARY_PATH."
`ldd` shows "not found" for a library -> Is this file anywhere on your computer? -no-> Install the package that contains it
Is this file anywhere on your computer? -yes-> Is it a library of your own? -yes-> Link with a runpath, `$ORIGIN`. For a short test: `LD_LIBRARY_PATH`
Is it a library of your own? -no-> It is probably another version, or for another kind of processor: install the right one
```

## Debug and release [Core]

One and the same program is normally built in two versions:

| | Debug build | Release build |
|---|---|---|
| options | `-O0 -g`, or `-Og -g` (only optimisations that do not disturb debugging), and the sanitizers | `-O2` |
| `assert` | active | mostly switched off with `-DNDEBUG` |
| speed | slow | fast |
| file | large, with names and line numbers | small |
| for whom | for you | for the users |

```c file=checks.c exit=SIGABRT broken
#include <assert.h>
#include <stdio.h>

static int half(int x)
{
    assert(x % 2 == 0);
    return x / 2;
}

int main(void)
{
    printf("%d\n", half(7));
    return 0;
}
```

```output for=checks.c
prog: checks.c:6: half: Assertion `x % 2 == 0' failed.
```

```console continue
$ gcc -std=c17 -O2 -DNDEBUG checks.c -o checks && ./checks
3
```

In the debug build, `assert` stops the program, because 7 is not even. (`prog` is the name of the program there.) In the release build, there is no check any more, and the user gets a wrong 3. `-DNDEBUG` defines the macro `NDEBUG`, and then `assert` becomes *nothing*. That is why an `assert` must never do anything important: `assert(fclose(f) == 0);` would no longer close the file in the release build.

Two pieces of advice:

- **Test the release build as well.** It is a different program, and undefined behaviour often shows itself only there.
- **Keep the debug information.** `-g` does not make the program slower, only the file larger. You can compile with `-O2 -g`, keep this program for yourself, and give the users a copy from which `strip program` has removed the names and line numbers. If it crashes at their place, they send you the address of the crash. With your copy, GDB can say which line this is.

## Only what has changed [Core]

With hundreds of files, one does not want to translate everything each time. The idea of the **incremental build** is simple: every file has the time of its last change. If `square.c` is *newer* than `square.o`, then `square.o` is out of date and must be made again. If not, it can stay.

For that, one must know what depends on what. And header files belong to it too: if `tank.h` changes, *all* files that include it must be translated again. Suppose that somebody adds a member to a structure in `tank.h`, and only some of the files are compiled again. Then one part of the program believes that the structure has 8 bytes, and the other one 12. Such mistakes are terrible to find.

No person keeps this in their head. The tools `make` and `ninja` do it, and GCC writes the list of the dependencies for them:

```console continue
$ gcc -std=c17 -MM visitor.c greet.c
visitor.o: visitor.c
greet.o: greet.c
```

(`-MM` leaves out the header files of the system, such as `stdio.h`. Here, there are no header files of our own yet. If `visitor.c` included `greet.h`, the first line would be `visitor.o: visitor.c greet.h`.) More in [Make basics](11-05-make-basics.md). And if something is very strange and cannot be explained: delete all `.o` files, and build everything anew. If the mistake is gone after that, an old object file was to blame.

::: in-firmware There is no loader
In a small chip, nobody starts your program. After switching on, the processor reads an address from a fixed place in the memory that keeps its content without power, and jumps there. So *you* have to supply everything that happens between Enter and `main` here: set up the stack, copy the start values of the variables into the memory for variables, set the others to 0, and then call `main`. These are about thirty lines, and in [Startup code](16-08-startup-code.md), you will write them yourself. And `main` must never end there, because there is nobody to whom it could return. So it contains a loop without an end.
:::

## Mistakes everyone makes [Core]

::: mistake Something important in assert
```c file=side-effect.c
#include <assert.h>
#include <stdio.h>

static int stock = 3;

static int take_one(void)
{
    if (stock == 0) {
        return 0;
    }
    stock--;
    return 1;
}

int main(void)
{
    assert(take_one());
    assert(take_one());
    printf("%d left\n", stock);
    return 0;
}
```

```output for=side-effect.c
1 left
```

```console continue
$ gcc -std=c17 -O2 -DNDEBUG side-effect.c -o side-effect && ./side-effect
3 left
```

**What you see:** in your debug build, one is left. In the release build that the users have, three are left.

**Why:** with `NDEBUG`, the *whole* expression in the brackets disappears, together with the call.

**Fixed:** call first, then check with a real `if`: `if (!take_one()) { return 1; }`, and in the same way for the second one.

**How to avoid it:** in `assert`, only *look*, and never change anything. (In the small test programs of this book, there are calls in `assert` that store something. That is all right, because such a test is never built with `NDEBUG`.)
:::

::: mistake "But it is installed!"
**What you see:** `error while loading shared libraries: libfoo.so.3: cannot open shared object file`, although `libfoo` is on the computer.

**Why:** mostly for one of these reasons: another *version* is installed (`libfoo.so.4`), the one for another processor type, or it is in a folder in which the loader does not look.

**Fixed:** `ldd ./program` shows the exact name that is looked for. `find / -name 'libfoo*' 2>/dev/null` shows what is really there.

**How to avoid it:** do not give another version the name `libfoo.so.3`. The number is a promise that the functions fit together. Install the right package.
:::

Some shorter ones:

- **`-L` and the loader.** `-L` helps only the linker. For the start, you need a runpath or one of the other ways.
- **Setting `LD_LIBRARY_PATH` permanently** in your settings. Then other programs suddenly get wrong libraries.
- **`gcc -g -O2` and wondering why the debugger jumps.** For looking around, take `-O0` or `-Og`.
- **`void main(void)`.** `main` must return an `int`. The code that has called it hands this number on as the exit status.

::: wondering
**Is `ld.so` a program or a library?** Both. It has an entry point of its own, and you can even call it: `/lib64/ld-linux-x86-64.so.2 ./hello`.

**Are all functions connected at the start?** Often only at the first call (*lazy binding*). In many systems today, for safety reasons, everything is connected at once.

**Can a program run without `main`?** Yes, if it brings its own `_start`. This is what happens in operating systems and firmware.
:::

::: tip Watch, and do not guess
Two tools answer nearly every question about the start: `ldd program` says *what* is needed, and `LD_DEBUG=libs ./program` lets the loader itself tell where it is looking. The second one prints a lot. But the answer is in it.
:::

::: bug-story Half a second
At the end of March 2024, Andres Freund, a developer of the database PostgreSQL, was measuring speeds on a test version of the Linux system Debian. For working on a distant computer, one logs in there with a program called SSH. Freund noticed that such a login took a lot of processor time, even if it failed: about half a second more than usual. Most people would have ignored it.

He looked further, and this is what he found:

1. The time was lost in `liblzma`, a library for compressing files. What does it have to do with logging in? Nothing. But on Debian, SSH needs a library of the system, and this one in turn needs `liblzma`. So the loader brings it in as well.
2. In this library, somebody had hidden a *back door*. This person had worked on the project for more than two years and had gained the trust of the others.
3. In the readable source text, there was hardly anything to see. The evil code was hidden in files that looked like test data. Only the *build* took it out and put it into the library.
4. When SSH was started, the code ran before `main`. It replaced the address of a function that checks the key of whoever logs in by the address of its own function.
5. So whoever had the right secret key could have run commands on every such computer. The additional work at each login was the half second.

Freund reported it at once, and the library was withdrawn. It had been out for a few weeks, and was already in several test versions of Linux systems, on the way to millions of servers. It was stopped because somebody wanted to know exactly where half a second had gone.

It is worth being curious about what happens before `main`.
:::

## Who sees which symbol? [Deeper]

In a shared library, all public functions are visible from outside by default, also those that were only meant for other files of the library. That is not good. If two libraries have a function with the same name, one of them gets the wrong one. And users begin to use functions that you wanted to change. So one makes everything invisible, and only opens what is meant for users:

```c file=mylib.c part
#define PUBLIC __attribute__((visibility("default")))

int helper_for_all_files(int x)
{
    return x + 1;
}

PUBLIC int mylib_double(int x)
{
    return helper_for_all_files(x - 1) * 2;
}
```

```console continue
$ gcc -std=c17 -shared -fPIC mylib.c -o all.so && nm -D all.so | grep ' T '
0000000000001119 T helper_for_all_files
000000000000112c T mylib_double
$ gcc -std=c17 -shared -fPIC -fvisibility=hidden mylib.c -o few.so && nm -D few.so | grep ' T '
000000000000110c T mylib_double
```

`nm -D` shows the *dynamic* symbols, the ones that the loader sees. With `-fvisibility=hidden`, only the marked one is left. So there are three levels: `static` (only this file), hidden (only this library), and default (everybody).

The loader has one more property that one should know: it takes the *first* symbol with the right name. With `LD_PRELOAD=./mine.so ./program`, the loader takes `mine.so` before all others. If it contains a function `malloc`, the program uses this one, without being compiled again. Valgrind and many debugging tools make use of this.

## The exact rules [Expert]

- For the C standard, there is only "program startup": before `main`, all objects with static storage duration are initialised. *How* a program is started, it does not say. For systems without an operating system ("freestanding"), even the name of the first function is implementation-defined.
- A return from `main` has the effect of `exit` with this value. If the closing brace is reached without a `return`, the value is 0 (only for `main`).
- The order of several constructors in different files is not fixed. They can be given priorities.
- Position-independent code (`-fPIC`) is needed so that a library works at any address. For programs, `-fPIE` is the default today, so that the system can choose a new address each time (ASLR).
- Some programs run with the rights of the administrator, although every user may start them (*setuid*). For them, the loader ignores `LD_LIBRARY_PATH` and `LD_PRELOAD`. Otherwise, everybody could give them an evil library, and it would run with these rights.
- There are two kinds of folders that can be written in the program. Today, `-Wl,-rpath` normally produces the one called `DT_RUNPATH`, and then the order of the search is as in the list above. An older kind, `DT_RPATH`, is searched even before `LD_LIBRARY_PATH`.

## Exercises [Core]

Save your answers in `my-work/09-05/`, and check them from there with
`python3 ../../tools/try.py 09-05 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>
#include <stdlib.h>

static void bye(void)
{
    printf("bye\n");
}

static void last(void)
{
    printf("last\n");
}

__attribute__((constructor)) static void early(void)
{
    printf("early\n");
}

int main(void)
{
    printf("main\n");
    atexit(last);
    atexit(bye);
    return 0;
}
```

```output for=ex1-start.c predict
early
main
bye
last
```

Save it as `ex1.c`. Change the program so that the output is `early`, `bye`, `main`, `last`. Each line appears once, and `main` must not call `bye`.

::: hint
What runs before `main`?
:::

::: hint
`early` may call other functions.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <stdlib.h>

static void bye(void)
{
    printf("bye\n");
}

static void last(void)
{
    printf("last\n");
}

__attribute__((constructor)) static void early(void)
{
    printf("early\n");
    bye();
}

int main(void)
{
    printf("main\n");
    atexit(last);
    return 0;
}
```

```output for=ex1.c
early
bye
main
last
```

In a normal program, one does without constructors. A reader looks for the beginning in `main`, and is right to do so.
:::
:::

::: exercise 2 Complete the search
The loader looks for a library in a list of folders that are separated by colons, as in `LD_LIBRARY_PATH`. Complete `nth_folder`: it copies folder number `n` (from 0) from the list to `folder`, and returns `false` if there is no such folder, or if it does not fit into `folder` with its end mark. (`size` is the size of this array.) An empty entry means the current folder, `.`. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool nth_folder(const char *list, int n, char *folder, size_t size)
{
    /* your code here */
}

int main(void)
{
    const char *list = "/opt/lib:/usr/lib::lib";
    char folder[16] = "";

    assert(nth_folder(list, 0, folder, sizeof folder) && strcmp(folder, "/opt/lib") == 0);
    assert(nth_folder(list, 1, folder, sizeof folder) && strcmp(folder, "/usr/lib") == 0);
    assert(nth_folder(list, 2, folder, sizeof folder) && strcmp(folder, ".") == 0);
    assert(nth_folder(list, 3, folder, sizeof folder) && strcmp(folder, "lib") == 0);
    assert(!nth_folder(list, 4, folder, sizeof folder));
    assert(!nth_folder(list, 0, folder, 8));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Skip `n` colons with `strchr`. If one is missing, there are not so many folders.
:::

::: hint
`strcspn(list, ":")` gives the length up to the next colon or to the end.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool nth_folder(const char *list, int n, char *folder, size_t size)
{
    for (int i = 0; i < n; i++) {
        list = strchr(list, ':');
        if (list == NULL) {
            return false;
        }
        list++;
    }

    size_t length = strcspn(list, ":");

    if (length == 0) {
        list = ".";
        length = 1;
    }
    if (length >= size) {
        return false;
    }
    memcpy(folder, list, length);
    folder[length] = '\0';
    return true;
}

int main(void)
{
    const char *list = "/opt/lib:/usr/lib::lib";
    char folder[16] = "";

    assert(nth_folder(list, 0, folder, sizeof folder) && strcmp(folder, "/opt/lib") == 0);
    assert(nth_folder(list, 1, folder, sizeof folder) && strcmp(folder, "/usr/lib") == 0);
    assert(nth_folder(list, 2, folder, sizeof folder) && strcmp(folder, ".") == 0);
    assert(nth_folder(list, 3, folder, sizeof folder) && strcmp(folder, "lib") == 0);
    assert(!nth_folder(list, 4, folder, sizeof folder));
    assert(!nth_folder(list, 0, folder, 8));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

The empty entry is a well-known trap, by the way: `LD_LIBRARY_PATH=:/opt/lib` also searches in the current folder, and there, somebody may have put a library of their own.
:::
:::

::: exercise 3 Repair it for the release
In the debug build, this program prints `2 loaded, first: lamp`. With `-DNDEBUG`, it goes wrong. Repair it so that both builds print the same. All three lines with `assert` are affected. Save it as `ex3.c`.

```c file=ex3-starter.c broken
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MAX = 4 };

static char names[MAX][16];
static int count;

static bool load(const char *name)
{
    if (count == MAX || strlen(name) >= sizeof names[0]) {
        return false;
    }
    strcpy(names[count], name);
    count++;
    return true;
}

int main(void)
{
    int loaded = 0;

    assert(load("lamp"));
    assert(load("fan"));
    assert((loaded = count) == 2);
    printf("%d loaded, first: %s\n", loaded, names[0]);
    return 0;
}
```

```output for=ex3-starter.c
2 loaded, first: lamp
```

```console continue
$ gcc -std=c17 -DNDEBUG ex3-starter.c -o ex3-release && ./ex3-release
0 loaded, first: 
```

::: hint
What is left of the three lines with `assert` if all of them disappear?
:::

::: hint
First do it and store the result, and then `assert` the result. If a variable is only used in `assert`, GCC warns in the release build that it is unused. `(void)ok;` satisfies it. Better still: treat the error properly.
:::

::: solution
```c file=ex3.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MAX = 4 };

static char names[MAX][16];
static int count;

static bool load(const char *name)
{
    if (count == MAX || strlen(name) >= sizeof names[0]) {
        return false;
    }
    strcpy(names[count], name);
    count++;
    return true;
}

int main(void)
{
    if (!load("lamp") || !load("fan")) {
        fprintf(stderr, "cannot load\n");
        return 1;
    }

    int loaded = count;

    assert(loaded == 2);
    printf("%d loaded, first: %s\n", loaded, names[0]);
    return 0;
}
```

```output for=ex3.c
2 loaded, first: lamp
```

`assert` is for mistakes in *your own* program. If something can go wrong through no fault of yours (a file is missing, the memory is full), it needs a real `if`, which is also there in the release build.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that decides what has to be built again. It reads lines until the end of the input. Each one describes one object file: its name, the time of its last change, and then the names of the files it depends on, with *their* times. A line has the form

```
main.o 100 main.c 90 tank.h 120
tank.o 130 tank.c 95 tank.h 120
util.o 0 util.c 50
```

For each object file, print `NAME: build (newer: FILE)` with the first newer file, or `NAME: up to date`. The time 0 for the object file means that it does not exist yet: `NAME: build (missing)`. In the last line, print whether it has to be linked: `link` if at least one was built, and otherwise `nothing to do`.

```
main.o: build (newer: tank.h)
tank.o: up to date
util.o: build (missing)
link
```

A line has at most 200 characters.

::: hint
Read a whole line with `fgets`, and then cut it with `strtok` at the spaces: name, time, name, time, ...
:::

::: hint
"Newer" means: the time of the source file is larger than that of the object file.
:::

::: solution
```c file=ex4.c input="main.o 100 main.c 90 tank.h 120\ntank.o 130 tank.c 95 tank.h 120\nutil.o 0 util.c 50\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The time in the next word of the line, or -1. */
static long next_time(void)
{
    const char *word = strtok(NULL, " \n");

    return word == NULL ? -1 : strtol(word, NULL, 10);
}

/* Hands back whether the object file must be built. */
static bool check(const char *object)
{
    long built = next_time();
    const char *source = NULL;

    if (built <= 0) {
        printf("%s: build (missing)\n", object);
        return true;
    }
    while ((source = strtok(NULL, " \n")) != NULL) {
        if (next_time() > built) {
            printf("%s: build (newer: %s)\n", object, source);
            return true;
        }
    }
    printf("%s: up to date\n", object);
    return false;
}

int main(void)
{
    char line[202] = "";
    bool link = false;

    while (fgets(line, sizeof line, stdin) != NULL) {
        const char *object = strtok(line, " \n");

        if (object != NULL && check(object)) {
            link = true;
        }
    }
    printf("%s\n", link ? "link" : "nothing to do");
    return 0;
}
```

```output for=ex4.c
main.o 100 main.c 90 tank.h 120
main.o: build (newer: tank.h)
tank.o 130 tank.c 95 tank.h 120
tank.o: up to date
util.o 0 util.c 50
util.o: build (missing)
link
```

```output for=ex4.c input="a.o 10 a.c 10\nb.o 20 b.c 5 b.h 6\n"
a.o 10 a.c 10
a.o: up to date
b.o 20 b.c 5 b.h 6
b.o: up to date
nothing to do
```

This is the core of `make`: compare times, and only do what is necessary.
:::
:::

::: challenge 5 The order of loading
Libraries need other libraries. Before a library is prepared, everything that it needs must be ready. Write a program that reads such dependencies until the end of the input, and prints the order in which they are prepared:

```
app: gui net
gui: draw base
net: base
draw: base
base:
```

The first name is the program. For it, the result is

```
base draw gui net app
```

The rule: for each library, first go through its dependencies from left to right, and then print itself, but each one only once. If a circle appears (`a` needs `b`, and `b` needs `a`), print `circle at NAME`, with the name that is needed again while it is still being prepared, and return 1. A name that is needed but has no line of its own is an error too: `not found: NAME`, result 1.

At most 50 libraries with at most 10 dependencies each, and names of at most 15 characters.

::: hint
A recursive function `bool prepare(const char *name)`. For each library, remember a state: untouched, in progress, done.
:::

::: hint
If you meet one with the state "in progress", you have come back to where you are at the moment: a circle.
:::

::: solution
```c file=ex5.c input="app: gui net\ngui: draw base\nnet: base\ndraw: base\nbase:\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LIBRARIES = 50, NEEDS = 10, NAME = 16 };
enum state { STATE_UNTOUCHED, STATE_IN_PROGRESS, STATE_DONE };

struct library {
    char name[NAME];
    char needs[NEEDS][NAME];
    int need_count;
    enum state state;
};

static struct library libraries[LIBRARIES];
static int count;

static void read_line(char *line)
{
    struct library *l = &libraries[count];
    const char *word = strtok(line, ": \n");

    if (word == NULL || count == LIBRARIES) {
        return;
    }
    snprintf(l->name, sizeof l->name, "%s", word);
    while (l->need_count < NEEDS && (word = strtok(NULL, ": \n")) != NULL) {
        snprintf(l->needs[l->need_count], NAME, "%s", word);
        l->need_count++;
    }
    count++;
}

static struct library *find(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(libraries[i].name, name) == 0) {
            return &libraries[i];
        }
    }
    return NULL;
}

/* order collects the names. An error is printed here. */
static bool prepare(const char *name, char *order, size_t size)
{
    struct library *l = find(name);

    if (l == NULL) {
        printf("not found: %s\n", name);
        return false;
    }
    if (l->state == STATE_DONE) {
        return true;
    }
    if (l->state == STATE_IN_PROGRESS) {
        printf("circle at %s\n", name);
        return false;
    }
    l->state = STATE_IN_PROGRESS;
    for (int i = 0; i < l->need_count; i++) {
        if (!prepare(l->needs[i], order, size)) {
            return false;
        }
    }
    l->state = STATE_DONE;

    size_t used = strlen(order);

    snprintf(order + used, size - used, "%s%s", used > 0 ? " " : "", name);
    return true;
}

int main(void)
{
    static char order[LIBRARIES * NAME + 1];
    char line[256] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        read_line(line);
    }
    if (count == 0 || !prepare(libraries[0].name, order, sizeof order)) {
        return 1;
    }
    printf("%s\n", order);
    return 0;
}
```

```output for=ex5.c
app: gui net
gui: draw base
net: base
draw: base
base:
base draw gui net app
```

```output for=ex5.c input="a: b\nb: c\nc: a\n" exit=1
a: b
b: c
c: a
circle at a
```

```output for=ex5.c input="a: b lost\nb:\n" exit=1
a: b lost
b:
not found: lost
```

The names are first collected and only printed at the end, so that nothing appears before an error message. The procedure is called *topological sorting*. `make`, package managers and the loader all use it.
:::
:::

## Quiz [Core]

```quiz
Q: Where is the machine code of `printf` in a dynamically linked program?
- [x] In the file of the C library, which the loader puts into memory as well :: Yes. In your program, there is only the name.
- [ ] In the program file :: This would be so with static linking.
- [ ] In the kernel :: The kernel only knows `write`, and not `printf`.
why: That is why the program has only about 16 KB.

Q: The linker was satisfied, but the start fails with "cannot open shared object file". What helps?
- [x] Telling the loader where the library is, for example with a runpath :: Yes. Or installing the library.
- [ ] `-L.` when linking :: This was for the linker. The loader does not know the option.
- [ ] Including the right header file :: The compiler finished its work long ago.
why: Linker and loader are two programs, and they search at different times.

Q: What is different in a release build with `-DNDEBUG`?
- [ ] The program contains no mistakes any more :: Unfortunately not. It only looks for fewer of them.
- [ ] `assert` prints a warning in place of stopping :: It does nothing at all.
- [x] All `assert` lines disappear, together with everything in the brackets :: Yes. So nothing important may be in them.
why: What must happen in any case does not belong into `assert`.

Q: You change a header file. What has to be translated again?
- [ ] Nothing, header files are not translated :: Their text is in all the files that include them.
- [ ] Only the `.c` file with the same name :: Other files can include it as well.
- [x] All `.c` files that include it, directly or by way of another one :: Yes.
why: Otherwise, two parts of the program have different ideas about the same thing.
```

## Summary [Core]

::: summary
- Before `main` come the kernel, the loader and `_start`. After `main` comes `exit`.
- Statically linked programs contain everything. Dynamically linked ones fetch their libraries at the start.
- The linker and the loader search separately. `-L` helps only the linker.
- `ldd` shows what is needed. A runpath with `$ORIGIN` lets a program find its own libraries.
- Debug builds check a lot, and release builds are fast. Test both.
- Nothing important in `assert`.
- An incremental build translates only what is out of date. Header files count as well.

| To do this | Write this |
|---|---|
| which libraries? | `ldd program` |
| what does the loader do? | `LD_DEBUG=libs ./program` |
| watch system calls | `strace ./program` |
| link statically | `gcc -static ...` |
| look beside the program | `-Wl,-rpath,'$ORIGIN'` |
| release build | `gcc -O2 -DNDEBUG ...` |
| list of dependencies | `gcc -MM file.c` |
:::

Now you know the way of a program from the text to the end. Back to the language: from now on, we want to write programs from several files ourselves, and for that, we need good header files. But a small question comes first. In the standard library, there are functions that are so short that calling them takes longer than their work. Can one put functions into a header file, without the linker complaining about "multiple definition"? One can, with a small word: `inline`.
