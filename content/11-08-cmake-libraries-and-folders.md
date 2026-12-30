# CMake libraries and folders

A project for a weather station has two parts: a library that calculates, and a program that prints. The library is translated without a single message. Then comes the program, and GCC says:

`fatal error: climate.h: No such file or directory`

But the library uses exactly the same header, and there it was found! The files are all in the right place. Nothing is misspelt. In the end, *one word* in a file called `CMakeLists.txt` is changed, from `PRIVATE` to `PUBLIC`, and everything builds.

These two words, and a third one, `INTERFACE`, are the most important idea in CMake. Many people use them for years by trial and error: "try the other one if it does not work". But they answer a simple question, and after this chapter, you will not have to guess.

::: goals
- Make a library inside of a project, and use it in several programs
- Decide between `PUBLIC`, `PRIVATE` and `INTERFACE` with one question
- Divide a project into folders, each with its own `CMakeLists.txt`
- Use libraries that are installed on your system, such as `libm`
:::

## A library in the project [Core]

When does one need a library inside of a single project? In two cases:

- Several programs use the same files: the real program, a small tool, and the tests.
- A part of the project is complete in itself, with a clear border. A library makes this border visible.

This is the calculating part. It works out the *dew point*: the temperature at which the water in the air begins to form drops, for example on a cold window. (The formula is a well-known approximation. You need not understand it.)

```c file=climate.h
#ifndef CLIMATE_H
#define CLIMATE_H

/* Temperature in degrees Celsius, humidity in percent (more than 0). */
double dew_point(double temperature, double humidity);

#endif
```

```c file=climate.c part
#include "climate.h"

#include <math.h>

double dew_point(double temperature, double humidity)
{
    double x = log(humidity / 100.0)
        + 17.62 * temperature / (243.12 + temperature);

    return 243.12 * x / (17.62 - x);
}
```

```c file=station.c with="climate.c" flags="-lm"
#include <stdio.h>

#include "climate.h"

int main(void)
{
    printf("drops form below %.1f degrees\n", dew_point(21.0, 55.0));
    return 0;
}
```

```output for=station.c
drops form below 11.6 degrees
```

At first, everything lies in one folder. This is the `CMakeLists.txt`. The library is one more target:

```cmake file=flat.cmake
cmake_minimum_required(VERSION 3.21)
project(station LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(climate climate.c)
target_link_libraries(climate PRIVATE m)

add_executable(station station.c)
target_link_libraries(station PRIVATE climate)
```

```console setup="export CLICOLOR=0; cp flat.cmake CMakeLists.txt; cmake -S . -B build > /dev/null"
$ cmake --build build
[ 25%] Building C object CMakeFiles/climate.dir/climate.c.o
[ 50%] Linking C static library libclimate.a
[ 50%] Built target climate
[ 75%] Building C object CMakeFiles/station.dir/station.c.o
[100%] Linking C executable station
[100%] Built target station
$ ./build/station
drops form below 11.6 degrees
```

- **`add_library(climate climate.c)`** makes a static library, `libclimate.a`. With `add_library(climate SHARED climate.c)`, it would be a shared one, and CMake would add `-fPIC` by itself.
- **`target_link_libraries(station PRIVATE climate)`** says: `station` uses the library `climate`. CMake now knows two things. `climate` must be built first. And it must be named when linking.
- **`target_link_libraries(climate PRIVATE m)`** is for the logarithm `log`. There is no target with the name `m`. So CMake takes it for a library of the system, and writes `-lm`.

Look closely: `station` does *not* mention `m` at all. But `-lm` is needed when `station` is linked, because a static library cannot be linked by itself. CMake notices this, and adds it. (This is a special rule for linking static libraries. For everything else, one of three words decides what is passed on. This is our real topic.)

## One question for three words [Core]

Now the parts get folders of their own, as in most projects:

```flow tree alt="The project folder station contains CMakeLists.txt, the folder climate and the folder app. climate contains CMakeLists.txt, include with climate.h, and src with climate.c. app contains CMakeLists.txt and station.c."
`station/` -> `CMakeLists.txt`
`station/` -> `climate/` -> `CMakeLists.txt`, for the library
`climate/` -> `include/climate.h`
`climate/` -> `src/climate.c`
`station/` -> `app/` -> `CMakeLists.txt`, for the program
`app/` -> `station.c`
```

If you want to follow along, type this in the folder of your project:

```console setup="export CLICOLOR=0"
$ mkdir -p climate/include climate/src app
$ mv climate.h climate/include
$ mv climate.c climate/src
$ mv station.c app
```

The file in the main folder becomes short. It contains only what holds for everybody, and names the subfolders. (We will come back to it.)

```cmake file=root.cmake
cmake_minimum_required(VERSION 3.21)
project(station VERSION 1.2 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_subdirectory(climate)
add_subdirectory(app)
```

The header is now in the folder `climate/include`. So somebody must give the compiler `-I climate/include`. The question is: *who needs it?*

- `climate.c` needs it, because it includes `climate.h`.
- `station.c` needs it, too, for the same reason.

In CMake, one writes this down only once, at the *library*. It knows best where its headers are. And a word says who should get the setting:

| Word | Used for the library itself | Handed on to everybody who uses it |
|---|---|---|
| `PRIVATE` | yes | no |
| `INTERFACE` | no | yes |
| `PUBLIC` | yes | yes |

So the question is always: **who needs this: only I myself, only my users, or both?**

For the folder with the header, the answer is "both". So it is `PUBLIC`. This is `climate/CMakeLists.txt`:

```cmake file=climate.cmake
add_library(climate src/climate.c)
target_include_directories(climate PUBLIC include)
target_compile_options(climate PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(climate PRIVATE m)
```

- **`target_include_directories(climate PUBLIC include)`**: `-I` for the folder `include`, for me and for everybody who uses me.
- The warnings are `PRIVATE`. They are my own business. Whoever uses my library should decide about their warnings themselves.
- `m` is `PRIVATE`. That we calculate a logarithm is a detail of `climate.c`. `climate.h` does not mention it.

The program then needs no `-I` at all. It says only that it uses the library, and gets everything that is handed on. This is `app/CMakeLists.txt`:

```cmake file=app.cmake
add_executable(station station.c)
target_link_libraries(station PRIVATE climate)
target_compile_options(station PRIVATE -Wall -Wextra -Wpedantic)
```

::: mental-model What is written on the shop window
Think of a restaurant. In the kitchen hangs a note: "The knives are in the left drawer." This is only for the cooks: `PRIVATE`. On the door stands: "Please pay in cash." This is only for the guests: `INTERFACE`. And there is a sign: "Closed on Monday." Cooks and guests must know that: `PUBLIC`.

The restaurant writes each note once, and hangs it up in the right place. Whoever becomes a guest reads what concerns guests, without having to ask.

**Where this breaks down:** a guest who reads a kitchen note by chance does no harm. In a program, a detail that is handed on by mistake can become a habit: suddenly, somebody uses it, and you can never change it again.
:::

### What happens with the wrong word?

```console setup="export CLICOLOR=0; mkdir -p climate/include climate/src app; cp root.cmake CMakeLists.txt; mv climate.h climate/include; mv climate.c climate/src; mv station.c app; cp climate.cmake climate/CMakeLists.txt; cp app.cmake app/CMakeLists.txt; cmake -S . -B build > /dev/null"
$ sed -i 's/PUBLIC include/PRIVATE include/' climate/CMakeLists.txt
$ cmake --build build 2>&1 | grep -E 'Built|error'
[ 50%] Built target climate
~/11-08-cmake-libraries-and-folders/app/station.c:3:10: fatal error: climate.h: No such file or directory
$ sed -i 's/PRIVATE include/PUBLIC include/' climate/CMakeLists.txt
$ cmake --build build 2>&1 | grep -E 'Built|error'
[ 50%] Built target climate
[100%] Built target station
```

This is the message from the beginning of the chapter. With `PRIVATE`, the library keeps the folder for itself. It is built, and `station` does not find the header. With `PUBLIC`, both have it.

What about the opposite mistake, `PUBLIC` where `PRIVATE` would be enough? Then everything builds. So nobody notices it. Suppose that you write `target_include_directories(climate PUBLIC include src)`. In `src`, there is a header that is meant only for yourself, `tables.h`. Now `station.c` can include it as well, and one day, somebody does. When you change `tables.h` later, *their* program breaks, although you believed that nobody but you used this file. So begin with `PRIVATE`, and take `PUBLIC` only if your users really need it.

There is a simple test: **do my users need it in order to include my header?**

- They need the folder in which my header lies. So `include` is `PUBLIC`.
- Suppose that `climate.h` contains the line `#include "units.h"`, and `units.h` belongs to another library, `units`. Whoever includes my header includes this one, too. So they need the library `units` as well: `PUBLIC`.
- If only `climate.c` includes `units.h`, my users never see it: `PRIVATE`.

And `INTERFACE`? It is for libraries that consist only of headers, for example with small `static inline` functions, as in [Inline functions](09-06-inline-functions.md). They have no `.c` file, so there is nothing to translate, and no "I myself". Such a library `units` would have its own folder with a header in `units/include`, and this `CMakeLists.txt`:

```cmake file=units.cmake
add_library(units INTERFACE)
target_include_directories(units INTERFACE include)
```

It is used like every other library: `target_link_libraries(station PRIVATE units)`.

```quiz
Q: Your library reads settings with the help of the library `json`. Only `settings.c` includes `json.h`. Your own header `settings.h` does not mention it. Which word is right in `target_link_libraries(settings ??? json)`?
- [x] `PRIVATE` :: Yes. It is a detail of your library. You can change to another library later, and nobody notices.
- [ ] `PUBLIC` :: It would work. But every user would then get `json` as well, and might use it.
- [ ] `INTERFACE` :: Then your own `settings.c` would not find the header.
why: Do my users need it in order to include `settings.h`? No. So `PRIVATE`.
```

## One CMakeLists.txt for each folder [Core]

Now back to the file in the main folder. It has one new command. **`add_subdirectory(climate)`** goes into this folder, and reads the `CMakeLists.txt` there. After that, it goes on here. Some things to know about it:

- `cmake_minimum_required` and `project` stand only in the main file.
- Paths in a `CMakeLists.txt` begin in *its* folder. So in `climate/CMakeLists.txt`, it is `src/climate.c`, and not `climate/src/climate.c`.
- The names of targets hold for the whole project. `app` can use `climate`, although the target was made in another folder. That is why each name may exist only once.
- Variables that you set in a subfolder are not visible in the main file. The other way round, they are. That is why the lines with `CMAKE_C_STANDARD` stand *before* `add_subdirectory`.

Building works as before. The results lie in the same folders inside `build`:

```console setup="export CLICOLOR=0; mkdir -p climate/include climate/src app; cp root.cmake CMakeLists.txt; mv climate.h climate/include; mv climate.c climate/src; mv station.c app; cp climate.cmake climate/CMakeLists.txt; cp app.cmake app/CMakeLists.txt"
$ cmake -S . -B build > /dev/null
$ cmake --build build
[ 25%] Building C object climate/CMakeFiles/climate.dir/src/climate.c.o
[ 50%] Linking C static library libclimate.a
[ 50%] Built target climate
[ 75%] Building C object app/CMakeFiles/station.dir/station.c.o
[100%] Linking C executable station
[100%] Built target station
$ ./build/app/station
drops form below 11.6 degrees
$ find build -name '*.a'
build/climate/libclimate.a
```

::: bug-story Auto-hell, and two weeks in January
KDE is a graphical desktop for Linux with hundreds of programs. In 2005, it was built with a group of older tools, the *autotools*. They were so complicated that the developers had their own word for them: "auto-hell". Hardly anybody dared to change the build files. One copied them from another program, and hoped for the best.

In the summer of 2005, the developers met, and decided to look for something else. They chose another tool, SCons, and several people began to rebuild everything with it. In January 2006, one of them wrote to the others: the work had been going on for months, and it seemed to be still months away from being usable. There were difficulties on systems other than Linux, and little help from the makers of the tool.

So KDE decided to give up this attempt as well. In the same month, a developer who knew CMake tried it with that. He wrote a small script that turned the old build files into new ones. The makers of CMake helped, and repaired what was missing. After about two weeks, the basic libraries of KDE compiled. A little later, they did so on Linux, Mac and Windows.

KDE stayed with CMake, and this made it well known. It also shows how to choose a tool: with a small attempt on the real project, and not by a comparison of lists.
:::

## Libraries of the system [Core]

`m` was easy: the linker finds it by its name. Most other libraries also have headers in a folder of their own, and sometimes need options. For this, CMake has the command **`find_package`**. It looks for a library, and creates a target for it:

```
find_package(Threads REQUIRED)
target_link_libraries(station PRIVATE Threads::Threads)
```

This is for programs with threads (Part 13). How do you find out what the target is called? It is written in the manual of the library, or for well-known ones in that of CMake: `cmake --help-module FindThreads`. `REQUIRED` means: if it is not there, stop in step 1, with a clear message. This is much better than an error of the linker in step 2.

Targets with `::` in their name always come from outside. The two colons have a practical advantage. If you misspell such a name, CMake notices it at once. With a simple name such as `climat`, it believes that you mean a library of the system, writes `-lclimat`, and only the linker complains:

```console setup="export CLICOLOR=0; sed 's/station PRIVATE climate/station PRIVATE climat/' flat.cmake > CMakeLists.txt"
$ cmake -S . -B build > /dev/null
$ cmake --build build 2>&1 | grep -E 'error|cannot'
/usr/bin/x86_64-linux-gnu-ld.bfd: cannot find -lclimat: No such file or directory
collect2: error: ld returned 1 exit status
```

That is why many projects give their own libraries a second name of this kind, with one more line: `add_library(station::climate ALIAS climate)`. Then they use only this one.

::: tip pkg-config, for all the others
Some libraries know nothing about CMake. Many of these bring along a small text file with the ending `.pc` for the tool `pkg-config`, which you know from [Making libraries](09-14-making-libraries.md). CMake can ask it:

```cmake file=pkg.cmake
cmake_minimum_required(VERSION 3.21)
project(player LANGUAGES C)

find_package(PkgConfig REQUIRED)
pkg_check_modules(BEEP REQUIRED IMPORTED_TARGET beep)

add_executable(player player.c)
target_link_libraries(player PRIVATE PkgConfig::BEEP)
```

The small `beep` at the end is the name of the library: `pkg_check_modules` looks for a file `beep.pc`. The capital `BEEP` in front is a name that you choose. From both, you get the target `PkgConfig::BEEP`, with all folders, libraries and options. Do not forget the word `IMPORTED_TARGET`, because without it, there is no such target.

Here is a tiny library `beep` to try it out. It consists only of a header with a setting. The header lies in a folder `beep-include`, and `beep.pc` beside this folder. (`Cflags` are the options for the compiler, and `${pcfiledir}` is the folder in which the `.pc` file lies.)

```c file=beep.h
#define BEEP_COUNT 3
```

```text file=beep.pc
Name: beep
Description: A tiny library for trying out pkg-config
Version: 1.0
Cflags: -I${pcfiledir}/beep-include
```

```c file=player.c part
#include <stdio.h>

#include "beep.h"

int main(void)
{
    for (int i = 0; i < BEEP_COUNT; i++) {
        printf("beep ");
    }
    printf("\n");
    return 0;
}
```

```console needs="pkg-config" setup="export CLICOLOR=0; mkdir beep-include; mv beep.h beep-include; cp pkg.cmake CMakeLists.txt"
$ PKG_CONFIG_PATH=$PWD cmake -S . -B build | grep beep
-- Checking for module 'beep'
--   Found beep, version 1.0
$ cmake --build build > /dev/null && ./build/player
beep beep beep 
```

(`PKG_CONFIG_PATH` names an additional folder with `.pc` files. `$PWD` is the current folder with its full path.)
:::

::: in-firmware The same division helps on a chip
In firmware, the most important border runs between *calculating* and *hardware*. Put the first part into a library of its own, which includes no header of the chip. Then the same library can be built twice: once with `arm-none-eabi-gcc` for the device, and once with the normal GCC for tests on the PC.

With CMake, you can even make sure that nobody crosses the border by accident. If the library `logic` is not linked with the library `drivers`, it does not get the include folder with the headers of the chip. An `#include "gpio.h"` in the calculating part then does not compile. The rule is no longer only in a document. The build checks it.
:::

## Mistakes everyone makes [Core]

::: mistake include_directories for everything
In many examples on the internet, you find this in the main file:

```
include_directories(climate/include sensors/include app/include)
```

**What you see:** it works. Every file finds every header.

**Why this is a problem:** *every* file finds *every* header. After a year, the library `climate` includes something from `app`, although it should know nothing about it. You notice it when you want to use the library in another project, and suddenly need half of the old one.

**Fixed:** `target_include_directories`, at the target to which the headers belong, with `PUBLIC` or `PRIVATE`.

**How to avoid it:** for folders, options and libraries, use only the commands that begin with `target_`. If an example does not do this, it is probably older than 2014.
:::

::: mistake Leaving out the word
```
target_link_libraries(station climate)
```

**What you see:** it works as well. This is the old form, without any of the three words. It hands on everything, much like `PUBLIC`.

**Why this is a problem:** if you write the old form at one place, and the new one at another place for the same target, CMake stops with a message that is hard to understand: "The keyword signature for target_link_libraries has already been used".

**Fixed:** `target_link_libraries(station PRIVATE climate)`

**How to avoid it:** always write one of the three words. For a program, it is always `PRIVATE`, because nobody can use a program as a library.
:::

Some shorter ones:

- **Two targets with the same name** in different folders. CMake refuses. Give them longer names, such as `climate_test`.
- **Putting private headers into `include`.** Whatever lies there, your users may use, and then you can no longer change it freely. Headers for yourself lie in `src`, beside the `.c` files.
- **`add_subdirectory` in the wrong order with settings.** Whatever is set *after* it does not reach the subfolder.
- **Listing the headers in `add_library`.** This is allowed, and useful for some editors. It has no influence on the build.
- **Making a library out of every single file.** A library should have a purpose that you can say in one sentence.

::: wondering
**Static or shared, what does `add_library` make?** Without a word, a static one, unless the variable `BUILD_SHARED_LIBS` is `ON`. So the person who builds the project can choose, with `-DBUILD_SHARED_LIBS=ON`. For the inner libraries of a program, static is nearly always right.

**Why does `station` find the header, although I have written `PRIVATE` in `target_link_libraries(station PRIVATE climate)`?** The word belongs to the target at the front. It means: "`station` needs `climate` for itself, and does not hand it on." What `climate` hands on to `station` is decided by the words at `climate`.

**Is this not too much for my small program?** Yes, for a program with three files, one `CMakeLists.txt` is enough. Divide it when you want to test a part by itself. That is mostly the first good reason.
:::

## More about targets [Deeper]

**A target for your warnings.** The same list of warnings for every target is tiring. An `INTERFACE` library can also consist of options only:

```
add_library(project_warnings INTERFACE)
target_compile_options(project_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion)

target_link_libraries(climate PRIVATE project_warnings)
```

Now each target that "links" with `project_warnings` gets the warnings. There is no library file behind it at all.

**Object libraries.** `add_library(core OBJECT a.c b.c)` translates the files, but makes no `.a` file. The object files go directly into everybody who uses `core`. This helps against a special trap of static libraries: the linker takes a file out of a `.a` only if somebody needs a name from it. So a file whose functions nobody calls by name can be lost, although it should run at the start of the program by itself (see the constructors in [Loading a program](09-05-loading-a-program.md)).

**A picture of your project.** `cmake --graphviz=graph.dot build` writes all targets and their connections into a file. The tool `dot` (package `graphviz`) makes a picture out of it. In a foreign project, this is often the quickest way to get an overview.

**Who has asked for this option?** `cmake --build build --verbose` shows the commands. If you wonder where an `-I` comes from, look at the libraries of the target, then at their libraries, and so on. Only `PUBLIC` and `INTERFACE` are handed on.

## The exact rules [Expert]

- Settings are handed on through several steps. If `a` uses `b` with `PUBLIC`, and `b` uses `c` with `PUBLIC`, then `a` and all its users get what `c` hands on. A `PRIVATE` in between ends the chain, with one exception: for a static library, the *linker* still needs the libraries behind it. So CMake hands on only this part, as with `m`.
- Inside, CMake keeps two lists for each kind of setting, one for the target itself and one for its users. `INCLUDE_DIRECTORIES` is for the target itself, and `INTERFACE_INCLUDE_DIRECTORIES` for the users. `PRIVATE` writes into the first, `INTERFACE` into the second, and `PUBLIC` into both.
- Relative paths in `target_include_directories` are completed with the current source folder.
- `target_sources(climate PRIVATE more.c)` adds files to a target later, also from a subfolder.
- An `ALIAS` target cannot be changed. Commands such as `target_compile_options` need the real name.

## Exercises [Core]

Save your answers in `my-work/11-08/`, and check them from there with
`python3 ../../tools/try.py 11-08 1`.

::: exercise 1 Predict, then change
This program plays the two columns of the table with the three words. What does it print?

```c file=ex1-start.c
#include <stdbool.h>
#include <stdio.h>

enum scope { SCOPE_PRIVATE, SCOPE_PUBLIC };

static bool for_myself(enum scope scope)
{
    return scope == SCOPE_PRIVATE || scope == SCOPE_PUBLIC;
}

static bool for_users(enum scope scope)
{
    return scope == SCOPE_PUBLIC;
}

int main(void)
{
    printf("PRIVATE: %d %d\n", for_myself(SCOPE_PRIVATE),
           for_users(SCOPE_PRIVATE));
    printf("PUBLIC: %d %d\n", for_myself(SCOPE_PUBLIC),
           for_users(SCOPE_PUBLIC));
    return 0;
}
```

```output for=ex1-start.c predict
PRIVATE: 1 0
PUBLIC: 1 1
```

Save it as `ex1.c`. Add `INTERFACE`. Print words in place of numbers, and use a loop over all three:

```
PRIVATE: me
INTERFACE: users
PUBLIC: me and users
```

::: hint
What do the two functions have to answer for `SCOPE_INTERFACE`?
:::

::: hint
A table with the three names, with the `enum` values as its indices.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

enum scope { SCOPE_PRIVATE, SCOPE_INTERFACE, SCOPE_PUBLIC, SCOPE_COUNT };

static bool for_myself(enum scope scope)
{
    return scope != SCOPE_INTERFACE;
}

static bool for_users(enum scope scope)
{
    return scope != SCOPE_PRIVATE;
}

int main(void)
{
    static const char *const names[SCOPE_COUNT] = {
        [SCOPE_PRIVATE] = "PRIVATE",
        [SCOPE_INTERFACE] = "INTERFACE",
        [SCOPE_PUBLIC] = "PUBLIC",
    };

    for (enum scope i = SCOPE_PRIVATE; i < SCOPE_COUNT; i++) {
        printf("%s: %s%s%s\n", names[i], for_myself(i) ? "me" : "",
               for_myself(i) && for_users(i) ? " and " : "",
               for_users(i) ? "users" : "");
    }
    return 0;
}
```

```output for=ex1.c
PRIVATE: me
INTERFACE: users
PUBLIC: me and users
```
:::
:::

::: exercise 2 Complete the chain
Each target in this program has a folder with headers, and uses at most three others. For each use, it is noted whether it is `PUBLIC`. Complete `collect`. It prints all folders that a *user* of the target gets: its own folder, and then those of all targets that it uses with `PUBLIC`, and so on. (All own folders are `PUBLIC` here.) Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>

struct use {
    int target;                 /* index, or -1 at the end */
    bool is_public;
};

struct target {
    const char *folder;
    struct use uses[4];
};

/* Prints what a user of this target gets. */
static void collect(const struct target *all, int index)
{
    /* your code here */
}

int main(void)
{
    const struct target all[] = {
        {"climate", {{1, true}, {2, false}, {-1, false}}},
        {"units", {{3, true}, {-1, false}}},
        {"tables", {{3, true}, {-1, false}}},
        {"types", {{-1, false}}},
    };

    for (int i = 0; i < 4; i++) {
        printf("users of %s get:", all[i].folder);
        collect(all, i);
        printf("\n");
    }
    return 0;
}
```

It should print:

```
users of climate get: climate units types
users of units get: units types
users of tables get: tables types
users of types get: types
```

::: hint
First print the own folder. Then go through the uses until -1.
:::

::: hint
For each use with `is_public`, the function calls itself.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

struct use {
    int target;                 /* index, or -1 at the end */
    bool is_public;
};

struct target {
    const char *folder;
    struct use uses[4];
};

/* Prints what a user of this target gets. */
static void collect(const struct target *all, int index)
{
    const struct target *target = &all[index];

    printf(" %s", target->folder);
    for (int i = 0; target->uses[i].target != -1; i++) {
        if (target->uses[i].is_public) {
            collect(all, target->uses[i].target);
        }
    }
}

int main(void)
{
    const struct target all[] = {
        {"climate", {{1, true}, {2, false}, {-1, false}}},
        {"units", {{3, true}, {-1, false}}},
        {"tables", {{3, true}, {-1, false}}},
        {"types", {{-1, false}}},
    };

    for (int i = 0; i < 4; i++) {
        printf("users of %s get:", all[i].folder);
        collect(all, i);
        printf("\n");
    }
    return 0;
}
```

```output for=ex2.c
users of climate get: climate units types
users of units get: units types
users of tables get: tables types
users of types get: types
```

`tables` does not appear at `climate`, because it is used there with `PRIVATE`. If `climate` used `tables` with `PUBLIC` as well, `types` would be printed twice. CMake removes such repetitions.
:::
:::

::: exercise 3 Repair the library
A small library calculates the mean of a list. The program limits each value to at most 100 before. It should print `mean 60.5`. There are three mistakes in the two files and the header. Make a folder `my-work/11-08/ex3/` with all three files in it. For your files, use the names `main.c`, `mean.c` and `mean.h`, and change the lines with `#include` accordingly. Build it with `gcc -std=c17 -Wall -Wextra main.c mean.c -o ex3`.

```c file=ex3-mean-starter.h
#ifndef MEAN_H
#define MEAN_H

double mean(const int *list, size_t count);

#endif
```

```c file=ex3-mean-starter.c part
#include "ex3-mean-starter.h"

#include <stddef.h>

/* No division by zero: at least 1. */
int limit(int x)
{
    return x < 1 ? 1 : x;
}

double mean(const int *list, size_t count)
{
    int sum = 0;

    for (size_t i = 0; i < count; i++) {
        sum += list[i];
    }
    return sum / limit((int)count);
}
```

```c file=ex3-starter.c starter with="ex3-mean-starter.c"
#include <stdio.h>

#include "ex3-mean-starter.h"

/* No value above 100. */
int limit(int x)
{
    return x > 100 ? 100 : x;
}

int main(void)
{
    int list[] = {250, 42, 7, 93};

    for (int i = 0; i < 4; i++) {
        list[i] = limit(list[i]);
    }
    printf("mean %.1f\n", mean(list, 4));
    return 0;
}
```

::: hint
The compiler does not know `size_t` in one of the files. A header must be complete in itself.
:::

::: hint
Two functions with the same name in two files. Nobody outside of its file needs either of them.
:::

::: hint
The sum is 242, and 242 / 4 as whole numbers is 60.
:::

::: solution
`mean.h`:

```c file=ex3-mean.h
#ifndef MEAN_H
#define MEAN_H

#include <stddef.h>

double mean(const int *list, size_t count);

#endif
```

`mean.c`:

```c file=ex3-mean.c part
#include "ex3-mean.h"

/* No division by zero: at least 1. */
static int limit(int x)
{
    return x < 1 ? 1 : x;
}

double mean(const int *list, size_t count)
{
    int sum = 0;

    for (size_t i = 0; i < count; i++) {
        sum += list[i];
    }
    return (double)sum / limit((int)count);
}
```

`main.c`:

```c file=ex3.c with="ex3-mean.c" flags="-Wshadow -Wconversion"
#include <stdio.h>

#include "ex3-mean.h"

/* No value above 100. */
static int limit(int x)
{
    return x > 100 ? 100 : x;
}

int main(void)
{
    int list[] = {250, 42, 7, 93};

    for (int i = 0; i < 4; i++) {
        list[i] = limit(list[i]);
    }
    printf("mean %.1f\n", mean(list, 4));
    return 0;
}
```

```output for=ex3.c
mean 60.5
```

In a library, everything that is not in the header should be `static`. Otherwise, the names of your library collide with those of your users one day, and they can do nothing about it.
:::
:::

::: exercise 4 From an empty file
Make a project with *one* library and *two* programs.

- The library `text` in the folder `text/` has one function, `size_t count_words(const char *line)`. Words are separated by spaces, tabs or new lines.
- The program `words` reads the whole standard input, line by line, and prints `N words`.
- The program `longest` prints the largest number of words in a single line, as `N in one line`.
- Both use the library. The library lies in `text/include` and `text/src`, the programs in `app/`. There are three `CMakeLists.txt`.

Make the project in a folder of its own, for example `my-work/11-08/words/`. The script knows nothing about CMake. So that it can check the program `words`, copy `words.c`, `text.c` and `text.h` into one folder, `my-work/11-08/ex4/`. `longest` you check yourself. For the input

```
the sun   shines

on my	garden
```

`words` prints `6 words`, and `longest` prints `3 in one line`. (Between `my` and `garden` is a tab. You may assume that no line has more than 999 characters.)

::: hint
`strspn(p, " \t\n")` tells how many separators there are at `p`, and `strcspn` how long the word is after that.
:::

::: hint
The three `CMakeLists.txt` are nearly those from this chapter. Which word belongs to the folder `include`?
:::

::: solution
`text/include/text.h`:

```c file=ex4-text.h
#ifndef TEXT_H
#define TEXT_H

#include <stddef.h>

/* Words are separated by spaces, tabs or new lines. */
size_t count_words(const char *line);

#endif
```

`text/src/text.c`:

```c file=ex4-text.c part
#include "ex4-text.h"

#include <string.h>

size_t count_words(const char *line)
{
    static const char separators[] = " \t\n";
    size_t count = 0;

    line += strspn(line, separators);
    while (*line != '\0') {
        count++;
        line += strcspn(line, separators);
        line += strspn(line, separators);
    }
    return count;
}
```

`app/words.c`:

```c file=ex4.c with="ex4-text.c" flags="-Wshadow -Wconversion" input="the sun   shines\n\non my\tgarden\n"
#include <stdio.h>

#include "ex4-text.h"

int main(void)
{
    char line[1000] = "";
    size_t total = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        total += count_words(line);
    }
    printf("%zu words\n", total);
    return 0;
}
```

```output for=ex4.c
the sun   shines

on my	garden
6 words
```

```output for=ex4.c input=""
0 words
```

`app/longest.c`:

```c file=ex4-longest.c with="ex4-text.c" flags="-Wshadow -Wconversion" input="the sun   shines\n\non my\tgarden\n"
#include <stdio.h>

#include "ex4-text.h"

int main(void)
{
    char line[1000] = "";
    size_t most = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        size_t count = count_words(line);

        if (count > most) {
            most = count;
        }
    }
    printf("%zu in one line\n", most);
    return 0;
}
```

```output for=ex4-longest.c
the sun   shines

on my	garden
3 in one line
```

The main `CMakeLists.txt`:

```cmake file=ex4-root.cmake
cmake_minimum_required(VERSION 3.21)
project(words LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

add_subdirectory(text)
add_subdirectory(app)
```

`text/CMakeLists.txt`:

```cmake file=ex4-text.cmake
add_library(text src/ex4-text.c)
target_include_directories(text PUBLIC include)
```

`app/CMakeLists.txt`:

```cmake file=ex4-app.cmake
add_executable(words ex4.c)
target_link_libraries(words PRIVATE text)

add_executable(longest ex4-longest.c)
target_link_libraries(longest PRIVATE text)
```

```console setup="export CLICOLOR=0; mkdir -p text/include text/src app; cp ex4-root.cmake CMakeLists.txt; mv ex4-text.h text/include; mv ex4-text.c text/src; mv ex4.c ex4-longest.c app; cp ex4-text.cmake text/CMakeLists.txt; cp ex4-app.cmake app/CMakeLists.txt"
$ cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug > /dev/null
$ cmake --build build | grep Built
[ 33%] Built target text
[ 66%] Built target words
[100%] Built target longest
$ printf 'one two\nthree\n' | ./build/app/longest
2 in one line
```

The library was built only once, and both programs use it.
:::
:::

::: challenge 5 The right order for the linker
You know that a library must stand *after* the files that need it. CMake works out this order by itself. Now you do the same. The input consists of lines such as `app: climate sensors`: `app` needs `climate` and `sensors`. Write `ex5.c`. It prints one line for the linker, beginning with the first target of the input. Each target stands in front of everything that it needs, and appears only once:

```
app: climate sensors
sensors: climate log
climate: units
log: units
```

gives

```
app sensors log climate units
```

Several orders can be right. So that yours can be checked, use this method: visit the first target. To *visit* a target means: visit all targets that it needs, in the order of the line, if they have not been visited yet. Then write its name into a list. At the end, print the list backwards.

- If a target needs itself, directly or by a detour, print only `circle at NAME`, and hand back 1. `NAME` is the target that you meet for the second time while its visit has not ended yet.
- At most 50 targets, with at most 10 needs each. A target without a line of its own needs nothing. Names have at most 39 characters, and lines at most 499.

::: hint
Three states for each target: not visited yet, visit has begun, visit has ended. If you come to a target whose visit has begun but not ended, there is a circle.
:::

::: hint
Work through the example on paper: `app` begins, then `climate`, then `units`. `units` ends first. So it is the first one in the list, and the last one in the output.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="app: climate sensors\nsensors: climate log\nclimate: units\nlog: units\n"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TARGETS 50
#define MAX_NEEDS 10

enum state { STATE_NEW, STATE_BEGUN, STATE_ENDED };

struct target {
    char name[40];
    int needs[MAX_NEEDS];
    int need_count;
    enum state state;
};

static struct target targets[MAX_TARGETS];
static int target_count = 0;

static int find_or_add(const char *name)
{
    for (int i = 0; i < target_count; i++) {
        if (strcmp(targets[i].name, name) == 0) {
            return i;
        }
    }
    if (target_count == MAX_TARGETS) {
        fprintf(stderr, "too many targets\n");
        exit(EXIT_FAILURE);
    }
    snprintf(targets[target_count].name, sizeof targets[0].name, "%s", name);
    target_count++;
    return target_count - 1;
}

static void read_targets(void)
{
    char line[500] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        const char *word = strtok(line, ": \n");

        if (word == NULL) {
            continue;
        }

        struct target *target = &targets[find_or_add(word)];

        for (word = strtok(NULL, ": \n");
             word != NULL && target->need_count < MAX_NEEDS;
             word = strtok(NULL, ": \n")) {
            target->needs[target->need_count] = find_or_add(word);
            target->need_count++;
        }
    }
}

/* Hands back -1, or the target at which a circle closes. */
static int visit(int index, int *order, int *order_count)
{
    struct target *target = &targets[index];

    if (target->state == STATE_ENDED) {
        return -1;
    }
    if (target->state == STATE_BEGUN) {
        return index;
    }
    target->state = STATE_BEGUN;
    for (int i = 0; i < target->need_count; i++) {
        int circle = visit(target->needs[i], order, order_count);

        if (circle >= 0) {
            return circle;
        }
    }
    target->state = STATE_ENDED;
    order[*order_count] = index;
    (*order_count)++;
    return -1;
}

int main(void)
{
    int order[MAX_TARGETS] = {0};
    int order_count = 0;

    read_targets();
    if (target_count == 0) {
        return 0;
    }

    int circle = visit(0, order, &order_count);

    if (circle >= 0) {
        printf("circle at %s\n", targets[circle].name);
        return 1;
    }
    for (int i = order_count - 1; i >= 0; i--) {
        printf("%s%s", targets[order[i]].name, i > 0 ? " " : "\n");
    }
    return 0;
}
```

```output for=ex5.c
app: climate sensors
sensors: climate log
climate: units
log: units
app sensors log climate units
```

```output for=ex5.c input="app: a\na: b\nb: a\n" exit=1
app: a
a: b
b: a
circle at a
```

```output for=ex5.c input="app: m\n"
app: m
app m
```

Why does this work? A name gets into the list only when everything that it needs is already there. So in the list, each target stands *after* its needs. Printed backwards, it stands in front of them. This method is called *topological sorting*. `make` and Ninja need it, too: there, one starts at the other end, with what needs nothing.
:::
:::

## Quiz [Core]

```quiz
Q: `target_include_directories(sound PUBLIC include)`. Who finds the headers in this folder?
- [ ] Only the files of `sound` :: This would be `PRIVATE`.
- [x] The files of `sound`, and all targets that use `sound` :: Yes, both.
- [ ] All targets of the project :: Only those that name `sound` in `target_link_libraries`.
why: Me and my users: `PUBLIC`.

Q: A library consists only of headers with `static inline` functions. Which line makes it?
- [x] `add_library(units INTERFACE)` :: Yes. There is nothing to translate, only something to hand on.
- [ ] `add_library(units PRIVATE)` :: `PRIVATE` is not possible here.
- [ ] `add_executable(units units.h)` :: This would be a program.
why: "Only my users need it": `INTERFACE`.

Q: In `climate/CMakeLists.txt` stands `add_library(climate climate/src/climate.c)`. CMake does not find the file. Why?
- [ ] The name of the library and of the folder must not be equal :: This is allowed, and common.
- [ ] `add_subdirectory` must stand behind `add_library` :: They stand in different files.
- [x] Paths begin in the folder of this `CMakeLists.txt` :: Yes. `src/climate.c` is right.
why: Each folder describes itself, and need not know where it lies.

Q: You write `target_link_libraries(app PRIVATE soundd)` by mistake. When do you notice it?
- [ ] At step 1, CMake checks all names :: It would do so for a name with `::`.
- [x] At step 2, the linker says `cannot find -lsoundd` :: Yes. CMake takes an unknown name for a library of the system.
- [ ] Not at all, wrong names are ignored :: The linker does not ignore them.
why: An `ALIAS` with `::` makes such a mistake visible earlier.

Q: Why is `PRIVATE` a better first choice than `PUBLIC`?
- [ ] It builds faster :: Hardly.
- [ ] It is needed for static libraries :: Both are possible for them.
- [x] Your users can rely on less, and so you can change more later :: Yes. If something is missing, the compiler tells you at once. If you hand on too much, nobody tells you.
why: Then ask: do my users need it in order to include my header?
```

## Summary [Core]

::: summary
- `add_library(name files)` makes a library in the project. `target_link_libraries(user PRIVATE name)` uses it.
- `PRIVATE`: for me. `INTERFACE`: for my users. `PUBLIC`: for both.
- Test: do my users need it in order to include my header? Then `PUBLIC`, otherwise `PRIVATE`. A library without `.c` files: `INTERFACE`.
- `add_subdirectory(folder)` reads the `CMakeLists.txt` there. Paths begin in its folder, and names of targets hold everywhere.
- `find_package(X REQUIRED)` looks for a library of the system, and gives you a target such as `X::X`.
- Without `::`, a misspelt name becomes a `-l` option.

| To do this | Write this |
|---|---|
| static library | `add_library(climate src/climate.c)` |
| shared library | `add_library(climate SHARED src/climate.c)` |
| only headers | `add_library(units INTERFACE)` |
| folder with my public headers | `target_include_directories(climate PUBLIC include)` |
| use a library | `target_link_libraries(station PRIVATE climate)` |
| the library `libm` | `target_link_libraries(climate PRIVATE m)` |
| subfolder | `add_subdirectory(climate)` |
| library with a `.pc` file | `pkg_check_modules(X REQUIRED IMPORTED_TARGET x)` |
:::

The project has a library now, and nobody has tested it yet. And whoever wants to build it must still remember `-S`, `-B`, `-G` and `-D`. Both can be written down, so that three short commands are enough for everybody: configure, build, test.
