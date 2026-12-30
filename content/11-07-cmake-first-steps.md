# CMake first steps

In 1999, the National Library of Medicine of the United States wanted a free library for medical pictures. It should find organs and bones in the pictures of a scanner. Researchers everywhere should be able to use it, no matter which computer they had. Some worked with Unix, and others with Windows.

This caused a problem that had nothing to do with medicine. On Unix, one built such a library with scripts and Makefiles. On Windows, one used Visual Studio, which cannot do anything with a Makefile. It has project files of its own. So the usual solution was to describe the same program *twice*. Whenever somebody added a source file, they had to write it into both descriptions. But the people with Unix only thought of the Makefile, and the people with Visual Studio only of their project file. So the library could be built on one system, and not on the other.

So the library engaged a small company, Kitware, and asked it to solve this. Its idea was: we describe the program only *once*, in a neutral form. A tool reads this description, and *writes* the Makefile for the one and the Visual Studio project for the other. This tool became CMake. Today, a very large part of all C and C++ projects uses it.

::: goals
- Say what CMake does, and what it leaves to other tools
- Write a `CMakeLists.txt` for a small program
- Use the two steps: configure, then build
- Choose a build type, and know its options
- Use Ninja in place of `make`
:::

## A build file that writes build files [Core]

CMake does not translate anything. It does not even call the compiler for your files. It *writes* files for another tool, and this one does the work:

```flow alt="CMakeLists.txt is read by cmake. It writes a Makefile, or build.ninja, or a Visual Studio project. make, ninja or Visual Studio reads this and calls the compiler. The result is the program."
`CMakeLists.txt`, written by you -> `cmake` reads it, and looks at your computer -> It writes files for a build tool -> The build tool calls the compiler -> The program [good]
```

Which build tool that is depends on the computer. On Linux, it is `make`, if you say nothing else. On Windows, it is usually Visual Studio. You can choose. The part of CMake that writes the files for a certain build tool is called a **generator**, because it *generates* files. So there is one generator for `make`, one for Visual Studio, and one for Ninja, a tool that you will meet below.

::: mental-model The architect and the building firms
You tell an architect what kind of house you want: three rooms, a kitchen, a garden door. The architect draws the plans, in exactly the form in which the local building firm needs them. In another country, there is another firm with other habits. The same architect draws other plans for it, from the same wishes.

- Your wishes are the `CMakeLists.txt`.
- The architect is `cmake`. They do not lay a single brick.
- The plans are the Makefile, or the files for Ninja.
- The building firm is `make`, Ninja or Visual Studio.

**Where this breaks down:** an architect asks if a wish makes no sense. CMake does ask about some things, but many it simply carries out.
:::

## The smallest CMakeLists.txt [Core]

CMake is a package of its own. `cmake --version` shows whether you have it. If not, install it on Ubuntu with `sudo apt install cmake`.

Make a new folder for the example, `my-work/11-07/garden/`. It has two source files and a header:

```c file=area.h
#ifndef AREA_H
#define AREA_H

int area(int length, int width);

#endif
```

```c file=area.c part
#include "area.h"

int area(int length, int width)
{
    return length * width;
}
```

```c file=garden.c with="area.c"
#include <stdio.h>

#include "area.h"

int main(void)
{
    printf("%d square metres\n", area(12, 7));
    return 0;
}
```

```output for=garden.c
84 square metres
```

And this is the description. It lies in the same folder, and must have exactly this name, `CMakeLists.txt`:

```cmake file=CMakeLists.txt
cmake_minimum_required(VERSION 3.21)
project(garden LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(garden garden.c area.c)
target_compile_options(garden PRIVATE -Wall -Wextra -Wpedantic)
```

Every line is a **command**: a name, and round brackets with words in them. The words are separated by spaces, not by commas. Line by line:

- **`cmake_minimum_required(VERSION 3.21)`**: this file was written for CMake 3.21 or newer. An older version stops with a message. A newer one behaves in important points as 3.21 did. This line always comes first.
- **`project(garden LANGUAGES C)`**: the name of the project, and its language. With this, CMake looks for a C compiler. Without `LANGUAGES C`, it would also look for a C++ compiler.
- **`set(NAME VALUE)`** sets a variable. `CMAKE_C_STANDARD` is 17: this becomes `-std=c17` or `-std=gnu17`.
- `CMAKE_C_STANDARD_REQUIRED ON`: if the compiler does not know C17, stop. Otherwise, CMake would quietly take an older version.
- `CMAKE_C_EXTENSIONS OFF`: `c17`, and not `gnu17`. For POSIX functions, write `ON`.
- **`add_executable(garden garden.c area.c)`**: make a program with the name `garden` from these files.
- **`target_compile_options(garden PRIVATE ...)`**: these options are for the translation of `garden`. (For a program, always write `PRIVATE` here. The next chapter explains why.)

Three things are *not* there: no rule for object files, no list of headers, no tab. CMake knows how C is built.

## Two steps: configure and build [Core]

Type the following commands in the folder with your files:

```console setup="export CLICOLOR=0" match="Build files have been written to[\s\S]*Built target garden[\s\S]*84 square metres"
$ cmake -S . -B build
-- The C compiler identification is GNU 15.2.0
-- Detecting C compiler ABI info
-- Detecting C compiler ABI info - done
-- Check for working C compiler: /usr/bin/cc - skipped
-- Detecting C compile features
-- Detecting C compile features - done
-- Configuring done (0.4s)
-- Generating done (0.0s)
-- Build files have been written to: ~/11-07-cmake-first-steps/build
$ cmake --build build
[ 33%] Building C object CMakeFiles/garden.dir/garden.c.o
[ 66%] Building C object CMakeFiles/garden.dir/area.c.o
[100%] Linking C executable garden
[100%] Built target garden
$ ./build/garden
84 square metres
```

**Step 1, configure:** `cmake -S . -B build`. `-S` names the folder with the source files (and with `CMakeLists.txt`), and `-B` the folder for the results. CMake looks for the compiler, tries it out, and writes the build files. (`/usr/bin/cc` is another name for GCC here. `skipped` is no problem: CMake has already seen that the compiler works, and leaves out one more test.)

**Step 2, build:** `cmake --build build`. This calls the build tool, here `make`. You could also type `make -C build`. But `cmake --build` works with every generator.

What is in the folder now?

```console continue
$ ls build
CMakeCache.txt	CMakeFiles  Makefile  cmake_install.cmake  garden
```

A Makefile! It has several hundred lines, and nobody is meant to read it. `CMakeCache.txt` is the memory of CMake: which compiler was found, and which settings you have chosen.

How often do you need which step? Step 1 only once. After that, only step 2:

```console continue
$ cmake --build build
[100%] Built target garden
$ touch area.h
$ cmake --build build
[ 33%] Building C object CMakeFiles/garden.dir/area.c.o
[ 66%] Building C object CMakeFiles/garden.dir/garden.c.o
[100%] Linking C executable garden
[100%] Built target garden
```

The first command translates nothing, because everything was up to date. After the change in the header, the last command translates both files. CMake also uses the lists of headers in `.d` files that you know from [Make for real projects](11-06-make-for-real-projects.md), and you did not have to do anything for it. Even if you change `CMakeLists.txt`, step 2 is enough. The build tool notices it, and calls `cmake` again by itself.

::: tip Everything in build may be deleted
Nothing in the folder `build` was made by you. If anything is strange, delete the whole folder with `rm -rf build`, and begin with step 1. This helps surprisingly often, especially if you have changed the compiler or have moved the project. That is also why `build` never belongs into Git.
:::

```quiz
Q: You have changed `garden.c`. What do you type?
- [ ] `cmake -S . -B build`, and then `cmake --build build` :: The first command does no harm, but it is not necessary.
- [x] `cmake --build build` :: Yes. The folder is already configured.
- [ ] `gcc garden.c area.c -o garden` :: This works for two files. But then you no longer need CMake.
why: Configure once, and then only build.
```

## Targets [Core]

`garden` is a **target**: something that is to be built. A project can have several. You can build one by itself, with `--target`:

```cmake file=two.cmake
cmake_minimum_required(VERSION 3.21)
project(garden LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

add_executable(garden garden.c area.c)
add_executable(fence fence.c)
```

```c file=fence.c
#include <stdio.h>

int main(void)
{
    printf("%d metres of fence\n", 2 * (12 + 7));
    return 0;
}
```

```output for=fence.c
38 metres of fence
```

```console setup="export CLICOLOR=0; cp two.cmake CMakeLists.txt; cmake -S . -B build > /dev/null"
$ cmake --build build --target fence
[ 50%] Building C object CMakeFiles/fence.dir/fence.c.o
[100%] Linking C executable fence
[100%] Built target fence
$ cmake --build build
[ 20%] Building C object CMakeFiles/garden.dir/garden.c.o
[ 40%] Building C object CMakeFiles/garden.dir/area.c.o
[ 60%] Linking C executable garden
[ 60%] Built target garden
[100%] Built target fence
```

(In the folder `code/` of this book, the file is called `two.cmake`, because there can be only one `CMakeLists.txt`. In your folder, simply change your `CMakeLists.txt`. The next `cmake --build build` notices it. The same holds for the other examples with a name of their own.)

The important idea of today's CMake is: **everything belongs to a target.** The sources, the options, the include folders, the libraries. There are older commands that hold for the whole project, such as `add_compile_options` in this file. For warnings that you want everywhere, this is fine. For everything else, use the commands that begin with `target_`. Many old examples on the internet do it differently. You recognise them by `include_directories` and `link_libraries`, without `target_` in front.

## Build types [Core]

You know the difference between a debug and a release build. In CMake, there is a variable for that, `CMAKE_BUILD_TYPE`. It has four usual values:

| Type | Options for GCC | For |
|---|---|---|
| `Debug` | `-g` | looking for mistakes |
| `Release` | `-O3 -DNDEBUG` | the users |
| `RelWithDebInfo` | `-O2 -g -DNDEBUG` | the users, with a table for the debugger |
| `MinSizeRel` | `-Os -DNDEBUG` | as small as possible |

You choose it in step 1, with `-D`. (This is the `-D` of `cmake`. It sets a variable of *CMake*, and has nothing to do with the macros of GCC's `-D`.) If you give each type a folder of its own with `-B`, you can have both side by side:

```console setup="export CLICOLOR=0"
$ cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug > /dev/null
$ cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release > /dev/null
$ cmake --build build/debug > /dev/null
$ cmake --build build/release --verbose | grep -o 'cc .*-Wpedantic'
cc   -O3 -DNDEBUG -std=c17 -Wall -Wextra -Wpedantic
cc   -O3 -DNDEBUG -std=c17 -Wall -Wextra -Wpedantic
```

`--verbose` shows the real commands. (Here, `grep` picks out their first part, up to the warnings. There is one for each file.) You need `--verbose` whenever you are not sure which options arrive at the compiler.

Two traps are in this table:

- **If you choose nothing, the type is empty.** Then there is neither `-g` nor `-O`. You get a slow program that the debugger does not understand either. So always choose one.
- **Three of the four types switch off `assert`**, with `-DNDEBUG`. This is intended. But it means that a program can behave differently in the release build, if somebody has put something important into an `assert`. (See exercise 3.)

## Ninja [Core]

`make` is about fifty years old, and does much more than building. **Ninja** is a build tool that can do only one thing: carry out what another program has written down for it, and as fast as possible. Its files are not made to be written by hand. Together with CMake, this is no disadvantage.

You choose it with `-G` in step 1. Everything else stays the same. If you already have a folder `build`, delete it first with `rm -rf build`:

```console setup="export CMAKE_BUILD_PARALLEL_LEVEL=1"
$ cmake -S . -B build -G Ninja > /dev/null
$ cmake --build build
[1/3] Building C object CMakeFiles/garden.dir/garden.c.o
[2/3] Building C object CMakeFiles/garden.dir/area.c.o
[3/3] Linking C executable garden
$ cmake --build build
ninja: no work to do.
```

- Ninja uses all cores by itself. With `make`, you have to ask for it: `cmake --build build -j`.
- It prints one line for each step, with a counter. On a real screen, it overwrites this line again and again. Only warnings and errors stay visible.
- In a large project, the step "is there anything to do at all?" is much faster than with `make`.

On Ubuntu, the package is called `ninja-build`. If you do not have it, `make` does the same job.

A folder belongs to *one* generator. If you want to change it, take a new folder, or delete the old one. Otherwise, this happens. (`Unix Makefiles` is CMake's name for the files for `make`.)

```console continue
$ cmake -S . -B build -G "Unix Makefiles" 2>&1 | head -n 2
CMake Error: Error: generator : Unix Makefiles
Does not match the generator used previously: Ninja
```

::: fun-fact Ninja and the browser
Evan Martin worked on the web browser Chrome at Google. Chrome consisted of around 40,000 files of C++ at that time. If he changed one of them and typed `make`, it took so long until the *first* file was translated that he forgot what he had been working on. `make` had to think about all the files first.

So in 2010, he wrote a build tool as an experiment. It leaves all the thinking to another program, which does it once, and writes the result into a simple file. For Chrome, it then needed less than a second to find out that there was nothing to do. If everything goes well, it prints only one single line. Hence the name: it is quiet, and strikes quickly.

It was made for one project. But CMake learned to write files for it, and so everybody can use it today.
:::

## When something goes wrong [Core]

There are now several programs that can complain. Again, the first question is: who is speaking?

| Message | Speaker | Meaning |
|---|---|---|
| `CMake Error at CMakeLists.txt:8 (add_executable):` | CMake, step 1 | something is wrong in this line of `CMakeLists.txt` |
| `area.c:5:12: error: ...` | the compiler, step 2 | something is wrong in your C code |
| `undefined reference to 'area'` | the linker, step 2 | a file is missing in `add_executable` (or a library, see the next chapter) |
| `make: *** [Makefile:91: all] Error 2` | the build tool | only a consequence. The real message stands further up. |

Here, somebody has mistyped a file name:

```cmake file=typo.cmake
cmake_minimum_required(VERSION 3.21)
project(garden LANGUAGES C)

add_executable(garden garden.c aera.c)
```

```console setup="cp typo.cmake CMakeLists.txt"
$ cmake -S . -B build 2>&1 | grep -A 3 'CMake Error' | head -n 4
CMake Error at CMakeLists.txt:4 (add_executable):
  Cannot find source file:

    aera.c
```

The message names the line and the command, and then the reason. CMake writes a lot below it. As with GCC, **the first error is the important one.**

::: in-firmware CMake for chips
For a long time, firmware was built with the programs of the chip makers, by clicking. Today, several of them use CMake. The Pico SDK for the Raspberry Pi Pico does, and so does Zephyr, a well-known operating system for small devices. ESP-IDF, for the chips of Espressif, is based on it as well.

For a chip, CMake must know that it should use `arm-none-eabi-gcc` in place of `gcc`. This is written in a small file of its own, a *toolchain file*. You will write one in [11-10](11-10-cmake-beyond-your-computer.md).
:::

## Mistakes everyone makes [Core]

::: mistake Configuring in the source folder
Somebody has read "type `cmake .`" in an old guide:

```console
$ cmake . > /dev/null
$ ls | grep -i cmake
CMakeCache.txt
CMakeFiles
CMakeLists.txt
cmake_install.cmake
ex1.cmake
ex4.cmake
two.cmake
typo.cmake
```

**What you see:** between your own files, there are suddenly `CMakeCache.txt`, a folder `CMakeFiles`, a Makefile and more. (`grep` shows only the names that contain "cmake". Those that end in `.cmake` are the examples of this book.) And if you later do it properly with `-B build`, there can be confusion, because the old cache is still there.

**Why:** without `-B`, the current folder is the build folder as well.

**Fixed:** delete the files that were created, `rm -r CMakeCache.txt CMakeFiles Makefile cmake_install.cmake`. Then `cmake -S . -B build`.

**How to avoid it:** always write `-S . -B build`.
:::

::: mistake A new source file that nobody knows
You write a new file `price.c` and use its function. Step 2 ends with `undefined reference`.

**What you see:** the linker does not find the function, although the file is there, and is correct.

**Why:** `price.c` is not in `add_executable`. For CMake, it does not exist.

**Fixed:** `add_executable(garden garden.c area.c price.c)`

**How to avoid it:** after creating a new `.c` file, open `CMakeLists.txt` at once. There is a command that finds all files by itself, `file(GLOB ...)`. But CMake only looks at step 1. If a colleague adds a file, your build folder does not notice it. So the makers of CMake advise against it, and writing the names by hand is the usual way.
:::

Some shorter ones:

- **`CMakeList.txt`.** The `s` is missing. `CMakeLists.txt`, with capital letters as shown.
- **Commas between the file names.** `add_executable(a b.c, c.c)` looks for a file with the name `b.c,`.
- **Forgetting `-DCMAKE_BUILD_TYPE`.** Neither fast nor ready for the debugger.
- **`set(CMAKE_C_FLAGS "-Wall")`.** You will see this in old examples. It holds for the whole project, and throws away options that somebody has given on the command line. Use `target_compile_options`.
- **Editing the generated Makefile.** At the next change of `CMakeLists.txt`, your work is gone.

::: wondering
**Is CMake a kind of `make`?** No, in spite of the name. It writes the files that `make` reads. With Ninja, there is no `make` at all.

**Do I need CMake for a program with one file?** No. `gcc` with a few options is enough. For a program with several files that only you use, a Makefile is fine. CMake is worth it as soon as there are tests, libraries, other systems or other people. And many editors, such as VS Code and CLion, understand CMake projects directly.

**Must I learn the whole language of CMake?** No. It has variables, loops and functions, and it is not a beautiful language. About ten commands are enough for most projects. You know five of them now.
:::

## The memory of CMake [Deeper]

The file `CMakeCache.txt` contains all decisions, one in each line: name, type and value.

```console
$ cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug > /dev/null
$ grep -E '^CMAKE_(BUILD_TYPE|C_COMPILER|C_FLAGS_RELEASE):' build/CMakeCache.txt
CMAKE_BUILD_TYPE:STRING=Debug
CMAKE_C_COMPILER:FILEPATH=/usr/bin/cc
CMAKE_C_FLAGS_RELEASE:STRING=-O3 -DNDEBUG
```

Everything that you set with `-D` is remembered here. That is why you need not repeat `-DCMAKE_BUILD_TYPE=Debug` when you call `cmake` again. In [11-09](11-09-cmake-options-tests-presets.md), you will put settings of your own into this memory.

`cmake -L build` lists the most important entries, and `ccmake build` shows them in a small program in the terminal, where you can change them. (On Ubuntu, it is in the package `cmake-curses-gui`.)

**Your own options for a build type.** You can see in the output that `CMAKE_C_FLAGS_RELEASE` is `-O3 -DNDEBUG`. If you prefer `-O2`, write `-DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG"` in step 1.

**The compiler.** CMake takes `cc`. For another one, set it at the very first step 1 of a folder: `-DCMAKE_C_COMPILER=clang`.

## The exact rules [Expert]

- Command names may be written in capital or small letters, `ADD_EXECUTABLE` or `add_executable`. Names of variables and targets are case-sensitive.
- `${NAME}` is the value of a variable. An unknown name gives an empty text, without an error. With `cmake --warn-uninitialized`, CMake reports it.
- A list is a text with semicolons: `set(FILES a.c b.c)` stores `a.c;b.c`. In quotes, `"a.c b.c"` is *one* word with a space.
- Visual Studio and Xcode are *multi-config* generators: one folder contains all build types. There, `CMAKE_BUILD_TYPE` has no effect. You choose in step 2: `cmake --build build --config Release`. For Ninja, there is a variant of this kind, too: `Ninja Multi-Config`.
- `cmake_minimum_required(VERSION 3.21)` also sets the *policies*. They decide whether CMake behaves in the old or the new way, where something was changed later. With `3.21...4.0`, you say: "tested up to 4.0, so use the new behaviour up to there." CMake 4 no longer accepts files that ask for a version below 3.5.

## Exercises [Core]

Save your answers in `my-work/11-07/`, and check them from there with
`python3 ../../tools/try.py 11-07 1`.

::: exercise 1 Predict, then change
This program finds out how it was built. The checks of this book translate it without `-DNDEBUG`. What does it print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
#ifdef NDEBUG
    printf("asserts are off\n");
#else
    printf("asserts are on\n");
#endif
    return 0;
}
```

```output for=ex1-start.c predict
asserts are on
```

What would it print with each of the four build types? Save it as `ex1.c`. Add a second line that says which version of the garden program this is. The version comes from outside, as a macro `GARDEN_VERSION`, which stands for a text in quotes. If nobody has set it, it should be `unknown`:

```
asserts are on
version unknown
```

Then make a folder of its own, copy `ex1.c` into it, and write a `CMakeLists.txt` for it. Build it as `Debug` and as `Release`, in two folders. To set the version, there is a command that does the same as `-D` of GCC: `target_compile_definitions(ex1 PRIVATE GARDEN_VERSION="1.4")`.

::: hint
You know the pattern from [GCC for everyday work](11-02-gcc-for-everyday-work.md): `#ifndef`, `#define`, `#endif`.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

#ifndef GARDEN_VERSION
#define GARDEN_VERSION "unknown"
#endif

int main(void)
{
#ifdef NDEBUG
    printf("asserts are off\n");
#else
    printf("asserts are on\n");
#endif
    printf("version %s\n", GARDEN_VERSION);
    return 0;
}
```

```output for=ex1.c
asserts are on
version unknown
```

```cmake file=ex1.cmake
cmake_minimum_required(VERSION 3.21)
project(ex1 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(ex1 ex1.c)
target_compile_options(ex1 PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(ex1 PRIVATE GARDEN_VERSION="1.4")
```

```console setup="cp ex1.cmake CMakeLists.txt"
$ cmake -S . -B debug -DCMAKE_BUILD_TYPE=Debug > /dev/null
$ cmake --build debug > /dev/null && ./debug/ex1
asserts are on
version 1.4
$ cmake -S . -B release -DCMAKE_BUILD_TYPE=Release > /dev/null
$ cmake --build release > /dev/null && ./release/ex1
asserts are off
version 1.4
```

Only `Debug` leaves the asserts on. The three others set `NDEBUG`. `target_compile_definitions` is the CMake form of `-D`, and it takes care of the quotes for the shell.
:::
:::

::: exercise 2 Complete the cache reader
The lines in `CMakeCache.txt` have the form `NAME:TYPE=VALUE`. Lines that begin with `#` or `//` are comments. Complete the function `split_entry`: it cuts the line into its three parts, and hands back `false` for comments and for lines that do not have this form. The value may be empty, and may itself contain `:` and `=`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct entry {
    char *name;
    char *type;
    char *value;
};

/* Cuts the line into pieces. The pointers lead into the line. */
static bool split_entry(char *line, struct entry *entry)
{
    /* your code here */
    return false;
}

static void show(const char *text)
{
    char line[200] = "";
    struct entry entry = {NULL, NULL, NULL};

    snprintf(line, sizeof line, "%s", text);
    if (split_entry(line, &entry)) {
        printf("[%s] [%s] [%s]\n", entry.name, entry.type, entry.value);
    } else {
        printf("no entry\n");
    }
}

int main(void)
{
    show("CMAKE_BUILD_TYPE:STRING=Debug");
    show("CMAKE_C_FLAGS:STRING=");
    show("GARDEN_URL:STRING=http://example.org/?a=1");
    show("//Path to a program.");
    show("# This is the CMakeCache file.");
    show("just a line = with an equals sign");
    return 0;
}
```

It should print:

```
[CMAKE_BUILD_TYPE] [STRING] [Debug]
[CMAKE_C_FLAGS] [STRING] []
[GARDEN_URL] [STRING] [http://example.org/?a=1]
no entry
no entry
no entry
```

::: hint
First look for the first `=`. The `:` must stand in front of it.
:::

::: hint
Write `'\0'` over the `=`. Then `strchr(line, ':')` looks only in the part in front of it.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct entry {
    char *name;
    char *type;
    char *value;
};

/* Cuts the line into pieces. The pointers lead into the line. */
static bool split_entry(char *line, struct entry *entry)
{
    char *equals = strchr(line, '=');

    if (line[0] == '#' || strncmp(line, "//", 2) == 0 || equals == NULL) {
        return false;
    }
    *equals = '\0';

    char *colon = strchr(line, ':');

    if (colon == NULL) {
        return false;
    }
    *colon = '\0';
    entry->name = line;
    entry->type = colon + 1;
    entry->value = equals + 1;
    return true;
}

static void show(const char *text)
{
    char line[200] = "";
    struct entry entry = {NULL, NULL, NULL};

    snprintf(line, sizeof line, "%s", text);
    if (split_entry(line, &entry)) {
        printf("[%s] [%s] [%s]\n", entry.name, entry.type, entry.value);
    } else {
        printf("no entry\n");
    }
}

int main(void)
{
    show("CMAKE_BUILD_TYPE:STRING=Debug");
    show("CMAKE_C_FLAGS:STRING=");
    show("GARDEN_URL:STRING=http://example.org/?a=1");
    show("//Path to a program.");
    show("# This is the CMakeCache file.");
    show("just a line = with an equals sign");
    return 0;
}
```

```output for=ex2.c
[CMAKE_BUILD_TYPE] [STRING] [Debug]
[CMAKE_C_FLAGS] [STRING] []
[GARDEN_URL] [STRING] [http://example.org/?a=1]
no entry
no entry
no entry
```
:::
:::

::: exercise 3 It works, until the release
This program takes three plants from a list, and prints how many are left. In the `Debug` build, it prints `2 left`. In the `Release` build, it prints `5 left`. Repair it so that it is right in both. Save it as `ex3.c`. The test translates it with `-DNDEBUG`, like a release build.

```c file=ex3-starter.c starter flags="-DNDEBUG"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

static int plants = 5;

static bool take_plant(void)
{
    if (plants == 0) {
        return false;
    }
    plants--;
    return true;
}

int main(void)
{
    for (int i = 0; i < 3; i++) {
        assert(take_plant());
    }
    printf("%d left\n", plants);
    return 0;
}
```

::: hint
What is left of `assert(...)` if `NDEBUG` is defined?
:::

::: hint
Store the result in a variable first. But then, in the release build, GCC warns that nobody uses this variable. Is an `assert` the right tool here at all?
:::

::: solution
```c file=ex3.c flags="-DNDEBUG"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static int plants = 5;

static bool take_plant(void)
{
    if (plants == 0) {
        return false;
    }
    plants--;
    return true;
}

int main(void)
{
    for (int i = 0; i < 3; i++) {
        if (!take_plant()) {
            fprintf(stderr, "no plants left\n");
            return EXIT_FAILURE;
        }
    }
    printf("%d left\n", plants);
    return 0;
}
```

```output for=ex3.c
2 left
```

With `NDEBUG`, the *whole* `assert` disappears, together with the call in it. So nothing that the program needs may stand inside of an `assert`. And an empty shelf is not a mistake of the programmer. It can really happen. So a normal check with `if` is right here.
:::
:::

::: exercise 4 From an empty file
Write a program in three files with a `CMakeLists.txt`. It converts temperatures.

1. `temperature.h` and `temperature.c`: `double to_fahrenheit(double celsius)`, so `celsius * 9 / 5 + 32`.
2. `main.c`: prints a table from -10 to 30 degrees in steps of 10, with one decimal place.
3. `CMakeLists.txt`: C17 without extensions, the usual warnings, the program `ex4`.

```
-10.0 C = 14.0 F
0.0 C = 32.0 F
10.0 C = 50.0 F
20.0 C = 68.0 F
30.0 C = 86.0 F
```

Put everything into the folder `my-work/11-07/ex4/`, and build it as `Debug`, with Ninja if you have it. Then delete the folder `build`, and see whether two commands are enough to get everything back.

::: hint
Copy the `CMakeLists.txt` from the beginning of the chapter, and change the name of the project, the name of the target, and the names of the two `.c` files. The header need not be named.
:::

::: hint
Count with an `int` in the loop, and not with a `double`.
:::

::: solution
`temperature.h`:

```c file=ex4-temperature.h
#ifndef TEMPERATURE_H
#define TEMPERATURE_H

double to_fahrenheit(double celsius);

#endif
```

`temperature.c`:

```c file=ex4-temperature.c part
#include "ex4-temperature.h"

double to_fahrenheit(double celsius)
{
    return celsius * 9 / 5 + 32;
}
```

`main.c`:

```c file=ex4.c with="ex4-temperature.c" flags="-Wshadow -Wconversion"
#include <stdio.h>

#include "ex4-temperature.h"

int main(void)
{
    for (int celsius = -10; celsius <= 30; celsius += 10) {
        printf("%.1f C = %.1f F\n", (double)celsius, to_fahrenheit(celsius));
    }
    return 0;
}
```

```output for=ex4.c
-10.0 C = 14.0 F
0.0 C = 32.0 F
10.0 C = 50.0 F
20.0 C = 68.0 F
30.0 C = 86.0 F
```

`CMakeLists.txt` (with the names that the files have in this book):

```cmake file=ex4.cmake
cmake_minimum_required(VERSION 3.21)
project(ex4 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(ex4 ex4.c ex4-temperature.c)
target_compile_options(ex4 PRIVATE -Wall -Wextra -Wpedantic)
```

```console setup="cp ex4.cmake CMakeLists.txt"
$ cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug > /dev/null
$ cmake --build build | tail -n 1
[3/3] Linking C executable ex4
$ ./build/ex4 | head -n 2
-10.0 C = 14.0 F
0.0 C = 32.0 F
```
:::
:::

::: challenge 5 A CMake of your own
Write `ex5.c`, a tiny generator. It reads lines such as

```
add_executable(garden garden.c area.c)
add_executable(fence fence.c)
```

from the input, and writes a Makefile:

```
all: garden fence

garden: garden.o area.o
	$(CC) $^ -o $@

fence: fence.o
	$(CC) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
```

- After each rule comes an empty line, except after the last one. In front of the commands stands a tab.
- Around the brackets and between the words, there can be additional spaces. Empty lines are allowed.
- For any other command, print `Unknown command "NAME"` on `stderr`, with the name that stands there, and hand back 1. For a file that does not end in `.c`, print `Not a C file: NAME`, and also hand back 1. In both cases, no Makefile should appear on `stdout`.
- At most 20 programs with at most 20 files each. A line has at most 299 characters.

::: hint
First read *everything* into structures, and check it. Only write when you know that there is no mistake.
:::

::: hint
`strtok(line, " ()\n")` cuts at spaces and at brackets at the same time. The first word is the command, the second the name of the program, and then come the files.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="add_executable(garden garden.c area.c)\nadd_executable( fence   fence.c )\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_PROGRAMS 20
#define MAX_FILES 20

struct program {
    char line[300];                     /* the pointers lead into it */
    const char *name;
    const char *files[MAX_FILES];
    int file_count;
};

static bool ends_in_c(const char *name)
{
    size_t length = strlen(name);

    return length > 2 && strcmp(name + length - 2, ".c") == 0;
}

/* Takes program->line apart. false after an error message. */
static bool parse(struct program *program)
{
    const char *command = strtok(program->line, " ()\n");

    if (strcmp(command, "add_executable") != 0) {
        fprintf(stderr, "Unknown command \"%s\"\n", command);
        return false;
    }
    program->name = strtok(NULL, " ()\n");
    if (program->name == NULL) {
        fprintf(stderr, "add_executable needs a name\n");
        return false;
    }
    for (const char *file = strtok(NULL, " ()\n");
         file != NULL && program->file_count < MAX_FILES;
         file = strtok(NULL, " ()\n")) {
        if (!ends_in_c(file)) {
            fprintf(stderr, "Not a C file: %s\n", file);
            return false;
        }
        program->files[program->file_count] = file;
        program->file_count++;
    }
    return true;
}

static void write_makefile(const struct program *programs, int count)
{
    printf("all:");
    for (int i = 0; i < count; i++) {
        printf(" %s", programs[i].name);
    }
    printf("\n\n");
    for (int i = 0; i < count; i++) {
        printf("%s:", programs[i].name);
        for (int k = 0; k < programs[i].file_count; k++) {
            const char *file = programs[i].files[k];

            printf(" %.*s.o", (int)strlen(file) - 2, file);
        }
        printf("\n\t$(CC) $^ -o $@\n\n");
    }
    printf("%%.o: %%.c\n\t$(CC) $(CFLAGS) -c $< -o $@\n");
}

int main(void)
{
    static struct program programs[MAX_PROGRAMS];
    char line[300] = "";
    int count = 0;

    while (count < MAX_PROGRAMS && fgets(line, sizeof line, stdin) != NULL) {
        if (line[strspn(line, " ()\n")] == '\0') {
            continue;                           /* an empty line */
        }
        strcpy(programs[count].line, line);
        if (!parse(&programs[count])) {
            return 1;
        }
        count++;
    }
    write_makefile(programs, count);
    return 0;
}
```

```output for=ex5.c
add_executable(garden garden.c area.c)
add_executable( fence   fence.c )
all: garden fence

garden: garden.o area.o
	$(CC) $^ -o $@

fence: fence.o
	$(CC) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
```

```output for=ex5.c input="add_executable(a a.c)\n\nadd_exe(b b.c)\n" exit=1
add_executable(a a.c)

add_exe(b b.c)
Unknown command "add_exe"
```

```output for=ex5.c input="add_executable(a a.c a.h)\n" exit=1
add_executable(a a.c a.h)
Not a C file: a.h
```

The pointers lead into `programs[count].line`, and not into the variable `line`, because this one gets new content for each line. A mistake of this kind is easy to make: then all programs would have the names of the last line.

The real CMake does much more, of course. But its basic idea is really this: read a description, and write a build file.
:::
:::

## Quiz [Core]

```quiz
Q: What does `cmake -S . -B build` do?
- [ ] It translates all files, and puts the program into `build` :: This happens only in the second step, `cmake --build build`.
- [x] It reads `CMakeLists.txt`, looks for the compiler, and writes files for the build tool into `build` :: Yes. This is the step "configure".
- [ ] It copies the source files into `build` :: They stay where they are.
why: Step 1 plans, and step 2 builds.

Q: You call `cmake -S . -B build` without a build type, and build. Which options does GCC get for optimising and debugging?
- [x] None: neither `-O` nor `-g` :: Yes. The empty build type is a trap for beginners.
- [ ] `-g`, because `Debug` is the default :: There is no default.
- [ ] `-O2`, like most programs :: You must ask for this.
why: Always write `-DCMAKE_BUILD_TYPE=Debug` or another one.

Q: What is the task of Ninja?
- [ ] It replaces CMake :: CMake writes the files for Ninja.
- [ ] It replaces GCC :: Ninja calls GCC.
- [x] It replaces `make`: it carries out the commands that CMake has written down :: Yes. `-G Ninja` chooses it.
why: CMake is the architect, and Ninja one of the building firms.

Q: The message is `CMake Error at CMakeLists.txt:12 (target_link_libraries)`. Which file do you open?
- [ ] The Makefile in `build` :: It is generated. You do not change anything there.
- [ ] `main.c` :: No C file has been translated yet.
- [x] `CMakeLists.txt`, line 12 :: Yes. CMake names the file, the line and the command.
why: This error comes from step 1. GCC has not started yet.

Q: What is the safest way of starting anew, if a build folder is in a strange state?
- [ ] Install CMake again :: The program is fine.
- [x] Delete the folder `build`, and configure again :: Yes. Everything in it can be made again.
- [ ] Delete `CMakeLists.txt` :: This is *your* file. It cannot be made again.
why: Whatever is generated may be deleted at any time.
```

## Summary [Core]

::: summary
- CMake reads one description, `CMakeLists.txt`, and writes files for `make`, Ninja, Visual Studio or others.
- Two steps: configure once, then build again and again.
- Everything is made in the folder `build`, and it may be deleted at any time.
- A target is something that is built. Options, sources and libraries belong to a target.
- Always choose a build type. All except `Debug` switch off `assert`.
- First look for `CMake Error`, and then for messages of the compiler.

| To do this | Write this |
|---|---|
| configure | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug` |
| with Ninja | `-G Ninja` in addition |
| build | `cmake --build build` |
| only one target | `cmake --build build --target garden` |
| see the real commands | `cmake --build build --verbose` |
| a program | `add_executable(name a.c b.c)` |
| warnings | `target_compile_options(name PRIVATE -Wall -Wextra)` |
| like `-D` | `target_compile_definitions(name PRIVATE LIMIT=5)` |
| begin anew | `rm -rf build` |
:::

`area.c` could also be useful for the program with the fence. Must it be translated twice then? And how does a project with ten folders stay clear? For this, one makes libraries inside of one's own project. And then, the little word `PRIVATE` suddenly becomes important.
