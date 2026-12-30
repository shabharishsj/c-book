# Part 11 wrap-up

You download a program. Beside it lies its source text, open for everybody to read. You read it, and find nothing bad. But was the program really made from *this* source text? Perhaps somebody has built in something else, on the computer where it was translated.

You could check it: translate the source text yourself, with the same tools, and compare both files byte for byte. If they are equal, everything is fine. In 2013, some people of the Linux distribution Debian wanted to do exactly that, with all their packages. They translated each one twice, for example at different times and in different folders. For very many of them, the two results were *not* equal, although nobody had manipulated anything.

What was the reason? Mostly harmless things. Many programs put the date and the time of the build into themselves. Others contained the name of the folder in which they were translated. Or the build took the files in the order in which the disk happened to deliver them.

So they repaired it, package by package. They removed the dates, sorted the lists of files, and asked the makers of the tools to change them as well. Four years later, more than 90 percent of their packages could be built again exactly. The name for it is **reproducible builds**.

This works only if the build is completely written down: which compiler, which options, which versions. A build that lives in somebody's memory cannot be repeated by anybody. Your thermostat consists of eight modules now, and is still translated with a long command that you have to remember. In this wrap-up, it gets a real build.

::: goals
- Divide a grown program into libraries, and describe it with CMake
- Decide for each setting whether it is `PUBLIC` or `PRIVATE`
- Configure, build and test with one command, for debugging, for the users and for a chip
- Keep the whole way in Git
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| say what `-Wall` leaves out, and why `-std` belongs in every command? | [GCC stages and warnings](11-01-gcc-stages-and-warnings.md) |
| say from the message whether `-I`, `-L` or `-l` is missing? | [GCC for everyday work](11-02-gcc-for-everyday-work.md) |
| find out who has brought a function into your program? | [GCC linking and size](11-03-gcc-linking-and-size.md) |
| choose a set of options for a release, and one for a chip? | [GCC security and target flags](11-04-gcc-security-and-target-flags.md) |
| explain why `make` sometimes does nothing? | [Make basics](11-05-make-basics.md) |
| let the compiler write the lists of headers? | [Make for real projects](11-06-make-for-real-projects.md) |
| write a `CMakeLists.txt` from memory, at least roughly? | [CMake first steps](11-07-cmake-first-steps.md) |
| choose between `PUBLIC`, `PRIVATE` and `INTERFACE` with one question? | [CMake libraries and folders](11-08-cmake-libraries-and-folders.md) |
| offer a setting, register a test, write a preset? | [CMake options, tests and presets](11-09-cmake-options-tests-presets.md) |
| build the same project for another processor? | [CMake beyond your computer](11-10-cmake-beyond-your-computer.md) |
| take back a commit, and resolve a conflict? | [Git basics](11-11-git-basics.md) |

## Project: thermostat, version 7 [Core]

### What is new

For the user, there is hardly anything new. The program can say which version it is:

```console setup="export CLICOLOR=0; mkdir -p control/include control/src data/include data/src app tests; cp root.cmake CMakeLists.txt; cp presets.json CMakePresets.json; cp control.cmake control/CMakeLists.txt; cp data.cmake data/CMakeLists.txt; cp app.cmake app/CMakeLists.txt; cp tests.cmake tests/CMakeLists.txt; mv device.h history.h control/include; mv device.c history.c control/src; mv storage.h moment.h journal.h report.h data/include; mv storage.c moment.c journal.c report.c data/src; mv ex1.c app/main.c; mv commands.h commands.c app; mv test-control.c test-data.c tests; cmake --preset release > /dev/null; cmake --build --preset release > /dev/null"
$ ./build/release/app/thermostat --version
thermostat 7.0.0, a reading every 10 min
```

Everything else is new for *you*, the developer. From now on, this is all that somebody must know who has just got your project:

```console setup="export CLICOLOR=0; mkdir -p control/include control/src data/include data/src app tests; cp root.cmake CMakeLists.txt; cp presets.json CMakePresets.json; cp control.cmake control/CMakeLists.txt; cp data.cmake data/CMakeLists.txt; cp app.cmake app/CMakeLists.txt; cp tests.cmake tests/CMakeLists.txt; mv device.h history.h control/include; mv device.c history.c control/src; mv storage.h moment.h journal.h report.h data/include; mv storage.c moment.c journal.c report.c data/src; mv ex1.c app/main.c; mv commands.h commands.c app; mv test-control.c test-data.c tests; cmake --workflow --preset debug > /dev/null" match="100% tests passed"
$ cmake --workflow --preset debug | grep 'tests passed'
100% tests passed, 0 tests failed out of 4
```

One command configures, builds with all sanitizers, and runs all tests.

### Three parts in place of one heap

Until now, all files lay in one folder. But there are borders inside of this program, and you have drawn them yourself, in Parts 9 and 10. Now they become visible:

```layers alt="Three parts. app contains main and commands, and uses data and control. data contains report, journal, moment and storage, and uses control. control contains device and history, and uses nothing."
`app` | `main`, `commands` | the program: options, menu, output
`data` | `report`, `journal`, `moment`, `storage` | a library: files, dates, statistics
`control` | `device`, `history` | a library: one minute of heating, no files, no clock
```

Each part may use only those *below* it. `control` is the most interesting one. It opens no file, prints nothing, and does not know what time it is. So it needs no operating system. This part could run on a chip just as it is, and in this project, you will prove it.

The folders:

```flow tree alt="The project folder thermostat contains CMakeLists.txt, CMakePresets.json, cortex-m3.cmake and .gitignore, and the folders control, data, app and tests. control and data have include and src."
`thermostat/` -> `CMakeLists.txt`, `CMakePresets.json`, `cortex-m3.cmake`, `.gitignore`
`thermostat/` -> `control/` -> `CMakeLists.txt`
`control/` -> `include/`: `device.h`, `history.h`
`control/` -> `src/`: `device.c`, `history.c`
`thermostat/` -> `data/` -> `CMakeLists.txt`, `include/`, `src/`: the same with `report`, `journal`, `moment`, `storage`
`thermostat/` -> `app/` -> `CMakeLists.txt`, `main.c`, `commands.h`, `commands.c`
`thermostat/` -> `tests/` -> `CMakeLists.txt`, `test-control.c`, `test-data.c`
```

### A setting that must be PUBLIC

Up to now, the thermostat stores a reading every 10 minutes. Somebody would like to have one every 5 minutes, and somebody else only every 30. This becomes a setting of the build, `THERMOSTAT_INTERVAL`.

The number stands in `device.h`, in the `enum`. So this header gets a default value that can be replaced from outside:

```c
#ifndef THERMOSTAT_INTERVAL
#define THERMOSTAT_INTERVAL 10
#endif

_Static_assert(THERMOSTAT_INTERVAL >= 1 && THERMOSTAT_INTERVAL <= 60,
               "THERMOSTAT_INTERVAL must be from 1 to 60");
```

In the `enum`, `INTERVAL = 10` then becomes `INTERVAL = THERMOSTAT_INTERVAL`. So all your C code can go on using the short name `INTERVAL`.

(`_Static_assert` checks while translating, as you know from [Values and constants](04-11-values-and-constants.md). A wrong value does not even get past the compiler.)

Now comes the question for which this part of the book was written: is this setting `PRIVATE` or `PUBLIC` for the library `control`? Think about it, before you read on.

The test is: do my users need it in order to include my header? The number stands in the *header*. `journal.c` and `commands.c` include `device.h`, and calculate with `INTERVAL`. Suppose that you write `PRIVATE`, and choose 5 minutes. Then the library is translated with 5, and everybody else with 10. The device stores a reading every 5 minutes, but the report believes that each one stands for 10. So it takes the time that has passed for twice as long as it was, and its share of heating is only half of the right one. Everything builds, and no tool complains. It is the same kind of mistake as the forgotten header in [Make for real projects](11-06-make-for-real-projects.md): two parts of a program with different ideas of the same thing.

So it must be `PUBLIC`: `target_compile_definitions(control PUBLIC THERMOSTAT_INTERVAL=${THERMOSTAT_INTERVAL})`.

With the *version* it is different. It appears only in `main.c`. No other file needs it: `PRIVATE`. It comes from the command `project(thermostat VERSION 7.0.0 LANGUAGES C)`, which stores it in the variable `PROJECT_VERSION`. You hand it over to C as a macro, with quotes, because it is a text:

`target_compile_definitions(thermostat PRIVATE THERMOSTAT_VERSION="${PROJECT_VERSION}")`

In `main.c`, there is an `#ifndef THERMOSTAT_VERSION` again, with the text `"unknown"` for a build that does not name any version.

Why does the program show a version number, and not the date of the build, with `__DATE__`? You know the reason from the story at the beginning: with a date in it, no two builds would be equal.

### Which library does the user of data need?

`storage.h` contains the type `struct settings`. It is defined in `device.h`, so `storage.h` includes this header. Whoever uses `data` therefore needs `control` as well. And `libm`, with `sqrt` for the spread? It is used only inside of `report.c`.

```
target_link_libraries(data
    PUBLIC control
    PRIVATE m)
```

### The same library on a chip

The preset `chip` uses the toolchain file for the Cortex-M3. There is no terminal and there are no files on this chip. So `data`, `app` and the tests make no sense there. The main `CMakeLists.txt` asks for it:

```
if(CMAKE_CROSSCOMPILING)
    message(STATUS "Building only the library control for ${CMAKE_SYSTEM_PROCESSOR}")
    return()
endif()
```

`CMAKE_CROSSCOMPILING` is true if there is a toolchain file for another system. `message(STATUS ...)` prints a line, and `return()` ends the reading of this file.

A library is not a program, and nobody can start it yet. But if it translates for the chip, without a single missing header, then the border is really tight. In Part 16, you add start code and a driver, and it will run.

### Step by step

Make a commit after *each* step. If something goes wrong, you know that the state before was good.

1. **Begin with version 6** (yours, or the solution from [Part 10](10-99-wrap-up.md)), all files in one folder `my-work/11-99/thermostat/`. These are `main.c` (called `ex1.c` in the solution), and `.c` and `.h` for `commands`, `report`, `journal`, `moment`, `storage`, `device` and `history`. Then `git init`, a `.gitignore` with `build/`, and also with `thermostat.conf` and `thermostat.log`, which the program writes. First commit.
2. **A flat `CMakeLists.txt`**: one `add_executable` with these eight `.c` files, C17, the usual warnings, and `target_link_libraries(thermostat PRIVATE m)`. It must build and run as before.
3. **Two test programs**, still in the same folder. You have written the functions for them already: `tests.c` in the solutions of [Part 9](09-99-wrap-up.md) and [Part 10](10-99-wrap-up.md). Sort these functions into two new files. `test-control.c` gets those for `history` and `device`, and `test-data.c` those for `storage`, `moment`, `journal` and `report`. Each file has its own `main`, which calls its tests, and `#undef NDEBUG` in the first line. Each one becomes an `add_executable` with the modules that it tests, and an `add_test`.
4. **The libraries**: move the files into the folders `control`, `data`, `app` and `tests`. Use `git mv OLD NEW`. It moves the file, and tells Git about it. Do this in a branch, `git switch -c folders`. When everything is built and tested again, merge it into `main`.
5. **`THERMOSTAT_INTERVAL`**: in the main `CMakeLists.txt` with `set(THERMOSTAT_INTERVAL 10 CACHE STRING "...")`, handed over in `control/CMakeLists.txt`, and used in `device.h`. In `test-control.c`, one more function checks that after `5 * INTERVAL` minutes, there are exactly five readings.
6. **The version**, and `--version` in `main.c`. Now also test the finished program, with two more `add_test`: `thermostat --version` must print the right line (`PASS_REGULAR_EXPRESSION`), and `thermostat -t "2027-02-29 06:00"` must be refused (`WILL_FAIL`), because this day does not exist.
7. **The presets.** `debug`: build type `Debug`, and the sanitizers in `CMAKE_C_FLAGS`. `release`: build type `RelWithDebInfo`. `chip`: build type `MinSizeRel`, with the toolchain file `cortex-m3.cmake`, which you know from [the last CMake chapter](11-10-cmake-beyond-your-computer.md). Each one has its own folder below `build`. And a workflow for `debug`.

::: tip Small steps are faster
It is tempting to do steps 2 to 7 in one evening, all at once. Then nothing builds, and you do not know which of forty changes was to blame. With small steps, something works at every moment. If a step fails, `git diff` shows the few lines among which the mistake must be, and `git restore .` brings you back to firm ground.
:::

::: project 1 The thermostat with a real build
Write version 7 in the folder `my-work/11-99/thermostat/`, with Git, CMake, tests and presets as described above.

For the program, this is new:

- The title is `THERMOSTAT 7`.
- `thermostat --version`, as the only argument, prints `thermostat VERSION, a reading every N min`, and nothing else. If the build does not name a version, it says `unknown`.
- The usage message has a second line, `       thermostat --version` (with 7 spaces in front).

Everything else stays as it is in version 6.

The build must be able to do this:

| Command | Result |
|---|---|
| `cmake --workflow --preset debug` | builds with warnings and sanitizers, and all tests pass |
| `cmake --preset release`, then `cmake --build --preset release` | an optimised program, without sanitizers |
| `cmake --preset debug -B build/five -DTHERMOSTAT_INTERVAL=5`, then `cmake --build build/five` and `ctest --test-dir build/five` | all tests pass with this value, too |
| `cmake --preset chip`, then `cmake --build --preset chip` | only `libcontrol.a`, for the Cortex-M3 |

The check script does not know CMake. It checks only the program, with all files in *one* folder. This command, in the folder `my-work/11-99/`, copies them there:

```
mkdir -p ex1 && cp thermostat/{control,data}/{src,include}/* thermostat/app/*.[ch] ex1/
```

After that, use `python3 ../../tools/try.py 11-99 1` as always. (`mkdir -p` does not complain if the folder is already there. The curly brackets are a short form of the shell for all combinations of the words in them, and `*.[ch]` means: all names that end in `.c` or `.h`.) The script takes all `.c` files in `ex1`, whatever they are called. Without CMake, the version is `unknown`, and this is what the script expects.

::: hint
For step 4, begin with `control`, because it uses nothing else. Leave the other files where they are until this library builds.
:::

::: hint
If a header is not found after moving: which target needs it, and does it name the right library in `target_link_libraries`?
:::

::: hint
If the tests with 5 minutes fail, look for places that contain the number 10, but mean `INTERVAL`. There are some in the old tests. In the one for the report stands `25.0 / 40.0`: the 40 are four readings of ten minutes each. In the one for the journal, there are lines with 10 minutes of heating, which must be accepted, and one with 11, which must not. Write these lines into the file with `fprintf` and `%d`, in place of `fputs`.
:::

::: hint
For the chip, the folders `data`, `app` and `tests` must not be read at all. So the `if` with `return()` stands behind `add_subdirectory(control)`, and in front of all others.
:::

::: solution
The main `CMakeLists.txt`:

```cmake file=root.cmake
cmake_minimum_required(VERSION 3.25)
project(thermostat VERSION 7.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)

set(THERMOSTAT_INTERVAL 10 CACHE STRING "Minutes between two readings (1-60)")

add_subdirectory(control)

if(CMAKE_CROSSCOMPILING)
    message(STATUS "Building only the library control for ${CMAKE_SYSTEM_PROCESSOR}")
    return()
endif()

add_subdirectory(data)
add_subdirectory(app)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
```

`control/CMakeLists.txt`:

```cmake file=control.cmake
add_library(control src/device.c src/history.c)
target_include_directories(control PUBLIC include)
target_compile_definitions(control
    PUBLIC THERMOSTAT_INTERVAL=${THERMOSTAT_INTERVAL})
```

`data/CMakeLists.txt`:

```cmake file=data.cmake
add_library(data src/journal.c src/moment.c src/report.c src/storage.c)
target_include_directories(data PUBLIC include)
target_link_libraries(data
    PUBLIC control
    PRIVATE m)
```

`app/CMakeLists.txt`:

```cmake file=app.cmake
add_executable(thermostat main.c commands.c)
target_link_libraries(thermostat PRIVATE data control)
target_compile_definitions(thermostat
    PRIVATE THERMOSTAT_VERSION="${PROJECT_VERSION}")
```

`tests/CMakeLists.txt`. Besides the two test programs, the finished program is tested, too:

```cmake file=tests.cmake
add_executable(test_control test-control.c)
target_link_libraries(test_control PRIVATE control)
add_test(NAME control COMMAND test_control)

add_executable(test_data test-data.c)
target_link_libraries(test_data PRIVATE data m)
add_test(NAME data COMMAND test_data)

add_test(NAME version COMMAND thermostat --version)
set_tests_properties(version PROPERTIES
    PASS_REGULAR_EXPRESSION "^thermostat ${PROJECT_VERSION}, a reading every ${THERMOSTAT_INTERVAL} min")

add_test(NAME refuses_wrong_date COMMAND thermostat -t "2027-02-29 06:00")
set_tests_properties(refuses_wrong_date PROPERTIES WILL_FAIL ON)
```

`WILL_FAIL ON` turns the result around: this test has passed if the program hands back something other than 0. The 29 February 2027 does not exist, so it must refuse.

`CMakePresets.json`:

```json file=presets.json
{
  "version": 6,
  "configurePresets": [
    {
      "name": "debug",
      "binaryDir": "${sourceDir}/build/debug",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug",
        "CMAKE_C_FLAGS": "-fsanitize=address,undefined -fno-sanitize-recover=all",
        "CMAKE_EXPORT_COMPILE_COMMANDS": "ON"
      }
    },
    {
      "name": "release",
      "binaryDir": "${sourceDir}/build/release",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "RelWithDebInfo"
      }
    },
    {
      "name": "chip",
      "binaryDir": "${sourceDir}/build/chip",
      "toolchainFile": "${sourceDir}/cortex-m3.cmake",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "MinSizeRel"
      }
    }
  ],
  "buildPresets": [
    { "name": "debug", "configurePreset": "debug" },
    { "name": "release", "configurePreset": "release" },
    { "name": "chip", "configurePreset": "chip" }
  ],
  "testPresets": [
    {
      "name": "debug",
      "configurePreset": "debug",
      "output": { "outputOnFailure": true }
    },
    {
      "name": "release",
      "configurePreset": "release",
      "output": { "outputOnFailure": true }
    }
  ],
  "workflowPresets": [
    {
      "name": "debug",
      "steps": [
        { "type": "configure", "name": "debug" },
        { "type": "build", "name": "debug" },
        { "type": "test", "name": "debug" }
      ]
    }
  ]
}
```

`cortex-m3.cmake`. Only a library is built, so nothing has to be linked:

```cmake file=cortex-m3.cmake
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m3 -mthumb -ffunction-sections -fdata-sections")
```

`.gitignore`:

```text file=gitignore.txt
build/
CMakeUserPresets.json
thermostat.conf
thermostat.log
```

In `control/include/device.h`, the interval has become a setting:

```c file=device.h
#ifndef DEVICE_H
#define DEVICE_H

#include <stdbool.h>
#include "history.h"

/* Minutes between two readings. The build can choose another value. */
#ifndef THERMOSTAT_INTERVAL
#define THERMOSTAT_INTERVAL 10
#endif

_Static_assert(THERMOSTAT_INTERVAL >= 1 && THERMOSTAT_INTERVAL <= 60,
               "THERMOSTAT_INTERVAL must be from 1 to 60");

/* All temperatures are in tenths of a degree. */
enum {
    START_ROOM = 180,
    START_TARGET = 200,
    TARGET_MIN = 50,
    TARGET_MAX = 300,
    FROST_TARGET = 80,
    HYSTERESIS = 5,             /* this much above and below the target */
    WARMING = 2,                /* per minute, with the heating on */
    COOLING = 1,                /* per minute, with the heating off */
    COLDEST = 50,               /* the room never gets colder */
    INTERVAL = THERMOSTAT_INTERVAL
};

enum mode { MODE_AUTO, MODE_FROST, MODE_OFF, MODE_COUNT };

/* What the user has chosen. This part survives a restart. */
struct settings {
    int target;
    enum mode mode;
};

struct thermostat {
    struct settings settings;
    int room;
    int minutes_on;
    int elapsed;                /* minutes since the start */
    bool heating;
    struct history history;
};

/* What can happen in one minute. Several are possible at the same time. */
enum event {
    EVENT_SWITCHED = 1u << 0,
    EVENT_STORED = 1u << 1
};

/* Lets one minute pass. Hands back what has happened, as EVENT_ flags. */
unsigned int thermostat_tick(struct thermostat *t);

/* false if the wish is not from 5 to 30 degrees. Then, *s stays as it is. */
bool settings_set_target(struct settings *s, double degrees);

/* "auto", "frost" or "off". */
const char *mode_name(enum mode mode);

#endif
```

`main.c`, with the version:

```c file=ex1.c with="commands.c report.c journal.c moment.c storage.c device.c history.c" flags="-lm" args="-t '2027-01-15 06:00'" input="wait\n40\nreport\nhistory\nquit\n"
#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commands.h"
#include "device.h"
#include "moment.h"
#include "storage.h"

/* The build system knows the version. Without one, nobody does. */
#ifndef THERMOSTAT_VERSION
#define THERMOSTAT_VERSION "unknown"
#endif

enum { FAILED = 1, WRONG_USE = 2 };

struct options {
    const char *settings;
    const char *journal;
    time_t start;
};

/* A message on stderr, with the name of the program in front. */
__attribute__((format(printf, 1, 2)))
static void complain(const char *format, ...)
{
    va_list args;

    fprintf(stderr, "thermostat: ");
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fprintf(stderr, "\n");
}

/* Changes only what the user has named. false for wrong options. */
static bool read_options(int argc, char *argv[], struct options *o)
{
    for (int i = 1; i < argc; i += 2) {
        if (i + 1 == argc) {
            return false;                       /* the value is missing */
        }
        if (strcmp(argv[i], "-f") == 0) {
            o->settings = argv[i + 1];
        } else if (strcmp(argv[i], "-j") == 0) {
            o->journal = argv[i + 1];
        } else if (strcmp(argv[i], "-t") != 0 || !moment_parse(argv[i + 1], &o->start)) {
            return false;
        }
    }
    return true;
}

/* false if the program should not go on with this file. */
static bool load(const char *name, struct settings *s)
{
    switch (storage_load(name, s)) {
    case STORAGE_OK:
        printf("Settings from %s.\n", name);
        return true;
    case STORAGE_MISSING:
        printf("No settings yet.\n");
        return true;
    case STORAGE_DAMAGED:
        complain("%s is damaged, some start values are used", name);
        return true;
    case STORAGE_NEWER:
        complain("%s belongs to a newer version", name);
        return false;
    case STORAGE_FAILED:
        complain("%s: %s", name, strerror(errno));
        return false;
    }
    return false;
}

int main(int argc, char *argv[])
{
    struct thermostat t = {
        .settings = {.target = START_TARGET, .mode = MODE_AUTO},
        .room = START_ROOM
    };
    const char *from_environment = getenv("THERMOSTAT_FILE");
    struct options o = {
        .settings = "thermostat.conf", .journal = "thermostat.log", .start = time(NULL)
    };

    if (from_environment != NULL && from_environment[0] != '\0') {
        o.settings = from_environment;
    }
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        printf("thermostat %s, a reading every %d min\n", THERMOSTAT_VERSION, INTERVAL);
        return 0;
    }
    if (!read_options(argc, argv, &o)) {
        fprintf(stderr, "Usage: thermostat [-f FILE] [-j FILE] [-t \"YYYY-MM-DD HH:MM\"]\n"
                        "       thermostat --version\n");
        return WRONG_USE;
    }

    struct session session = {
        .thermostat = &t, .settings_file = o.settings, .journal_file = o.journal,
        .start = o.start
    };

    printf("THERMOSTAT 7\n");
    commands_print_time(&session);
    if (!load(o.settings, &t.settings)) {
        return FAILED;
    }
    commands_run(&session);
    printf("Goodbye.\n");
    return 0;
}
```

```output for=ex1.c
THERMOSTAT 7
It is Friday, 15 January 2027, 06:00.
No settings yet.
Type help for a list of commands.
> wait
Minutes (1-600): 40
06:01 heating on at 18.0
06:14 heating off at 20.6
06:26 heating on at 19.4
06:32 heating off at 20.6
Room 19.7, target 20.0, heating off, 19 min in total, mode auto
> report
4 readings from 2027-01-15 06:10 to 2027-01-15 06:40
room     average 20.0, median 19.9, spread 0.25
lowest   19.7 on Fri 2027-01-15 06:40
highest  20.4 on Fri 2027-01-15 06:30
heating  48% of the time, most from 06:00 to 07:00 (19 min)
> history
06:10 20.0 ####################
06:20 19.9 ###################
06:30 20.4 ####################
06:40 19.7 ###################
lowest 19.7, highest 20.4, average 20.0
> quit
Goodbye.
```

```output for=ex1.c args="--version" input=""
thermostat unknown, a reading every 10 min
```

```output for=ex1.c args="--version now" input="" exit=2
Usage: thermostat [-f FILE] [-j FILE] [-t "YYYY-MM-DD HH:MM"]
       thermostat --version
```

```output for=ex1.c args="-j night.log -t '2027-01-15 03:00'" input="report\nhelp\nq\n"
THERMOSTAT 7
It is Friday, 15 January 2027, 03:00.
No settings yet.
Type help for a list of commands.
> report
(2 lines skipped)
8 readings from 2027-01-15 00:10 to 2027-01-15 01:40
room     average 20.2, median 20.1, spread 0.60
lowest   19.5 on Fri 2027-01-15 00:40
highest  21.2 on Fri 2027-01-15 01:10
heating  30% of the time, most from 00:00 to 01:00 (14 min)
> help
status   show the room and the heating
target   choose the temperature
mode     auto, frost or off
wait     let some minutes pass
history  show the last readings
report   statistics from the journal
time     what time is it?
help     show this list
quit     end the program
> q
Goodbye.
```

The journal for the last output above, `night.log`, is the one from version 6, with two damaged lines:

```text file=night.log
1799971800 198 0
1799972400 197 0
1799973000 196 0
1799973600 195 4
1799974200 205 10
17999
1799975400 212 10
1799976000 208 0
1799976600 warm 0
1799977200 206 0
```

The tests. `test-control.c` has the old ones for `history` and `device`, and a new one that must hold for every interval:

```c file=test-control.c with="device.c history.c"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "device.h"
#include "history.h"

static void test_history(void)
{
    struct history h = {0};

    for (int i = 0; i < HISTORY; i++) {
        history_add(&h, 100 + i);
    }
    assert(history_count(&h) == HISTORY && history_get(&h, 0) == 100);
    history_add(&h, 500);                       /* the oldest is overwritten */
    assert(history_count(&h) == HISTORY && history_get(&h, 0) == 101);
    assert(history_summary(&h).highest == 500);
}

static void test_device(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};

    assert(thermostat_tick(&t) == EVENT_SWITCHED && t.heating);
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
        assert(t.room >= START_ROOM && t.room <= START_TARGET + HYSTERESIS + WARMING);
    }
    t.settings.mode = MODE_OFF;
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    assert(t.room == COLDEST && !t.heating);
}

/* Must hold for every THERMOSTAT_INTERVAL, not only for 10. */
static void test_interval(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};
    int stored = 0;

    for (int i = 0; i < 5 * INTERVAL; i++) {
        if (thermostat_tick(&t) & EVENT_STORED) {
            stored++;
            assert(t.elapsed % INTERVAL == 0);
        }
    }
    assert(stored == 5 && history_count(&t.history) == 5);
}

int main(void)
{
    test_history();
    test_device();
    test_interval();
    printf("control: all tests passed\n");
    return 0;
}
```

```output for=test-control.c
control: all tests passed
```

`test-data.c` has the tests of version 6, and those for `storage` from version 5. They had the ten minutes built in at several places, and nobody had noticed it. Only the first build with 5 minutes showed it. Now, `INTERVAL` stands there:

```c file=test-data.c with="report.c journal.c moment.c storage.c device.c history.c" flags="-lm"
#undef NDEBUG
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "device.h"
#include "journal.h"
#include "moment.h"
#include "report.h"
#include "storage.h"

static bool near(double a, double b)
{
    return fabs(a - b) < 1e-9;
}

static time_t at(const char *text)
{
    time_t when = 0;

    assert(moment_parse(text, &when));
    return when;
}

static void test_moment(void)
{
    char text[40] = "";
    time_t when = 7;

    moment_format(text, sizeof text, "%Y-%m-%d %H:%M", at("2028-02-29 23:59"));
    assert(strcmp(text, "2028-02-29 23:59") == 0);
    assert(at("2027-01-01 00:00") - at("2026-12-31 23:50") == 600);
    assert(moment_hour(at("2027-01-15 07:00") - 60) == 6);

    assert(!moment_parse("2027-02-29 10:00", &when));
    assert(!moment_parse("2027-01-15 24:00", &when));
    assert(!moment_parse("2027-01-15", &when));
    assert(!moment_parse("2027-01-15 10:00 or so", &when));
    assert(when == 7);
}

static void test_journal(void)
{
    struct journal j = {0};
    FILE *file = tmpfile();

    assert(file != NULL);
    fprintf(file, "1800000000 200 0\n1800000600 -15 %d\n", INTERVAL);
    fprintf(file, "1800001200 20\nnonsense\n1800001200 200 %d\n", INTERVAL + 1);
    fputs("-5 200 0\n1800001200 200 1 more\n1800001200 201 1", file);
    rewind(file);
    assert(journal_read(file, &j));
    fclose(file);
    assert(j.count == 3 && j.skipped == 5);
    assert(j.list[1].room == -15 && j.list[1].minutes_on == INTERVAL);
    assert(j.list[2].when == 1800001200 && j.list[2].room == 201);
    journal_free(&j);
    assert(j.list == NULL && j.count == 0);
}

static void test_report(void)
{
    /* not in order, neither the times nor the temperatures */
    const struct reading list[] = {
        {at("2027-01-15 07:10"), 230, 5},
        {at("2027-01-15 06:50"), 200, 10},
        {at("2027-01-15 07:00"), 210, 10},
        {at("2027-01-16 07:20"), 200, 0}
    };
    struct report r = {0};

    assert(report_make(list, 4, &r));
    assert(near(r.average, 21.0) && near(r.median, 20.5));
    assert(near(r.spread, sqrt(1.5)));
    assert(r.first == list[1].when && r.last == list[3].when);
    assert(r.lowest.when == list[1].when && r.highest.room == 230);
    assert(near(r.heating, 25.0 / (4.0 * INTERVAL)));
    assert(r.busiest_hour == 6 && r.busiest_minutes == 20);

    assert(report_make(list, 1, &r));
    assert(near(r.median, 23.0) && near(r.spread, 0.0));
    assert(!report_make(list, 0, &r));
}

/* Lets storage_read read this text. */
static enum storage_result read_text(const char *text, struct settings *s)
{
    FILE *file = tmpfile();

    assert(file != NULL);
    fputs(text, file);
    rewind(file);

    enum storage_result result = storage_read(file, s);

    fclose(file);
    return result;
}

static void test_reading(void)
{
    struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};

    assert(read_text("version = 1\ntarget = 21.5\nmode = frost\n", &s) == STORAGE_OK);
    assert(s.target == 215 && s.mode == MODE_FROST);

    /* comments, empty lines, other spaces, a key that nobody knows */
    assert(read_text("# hello\n\nversion=1\nfan = 3\ntarget=18\n", &s) == STORAGE_OK);
    assert(s.target == 180 && s.mode == MODE_FROST);

    /* wrong values change nothing, the good line still counts */
    assert(read_text("version = 1\ntarget = 500\nmode = off\n", &s) == STORAGE_DAMAGED);
    assert(s.target == 180 && s.mode == MODE_OFF);
    assert(read_text("version = 1\ntarget = nan\n", &s) == STORAGE_DAMAGED);
    assert(read_text("version = 1\ntarget = 21,5\n", &s) == STORAGE_DAMAGED);
    assert(read_text("version = 1\nnonsense\n", &s) == STORAGE_DAMAGED);
    assert(read_text("", &s) == STORAGE_DAMAGED);
    assert(s.target == 180);

    /* from the future: hands off */
    assert(read_text("version = 2\ntarget = 25\n", &s) == STORAGE_NEWER);
    assert(s.target == 180);
}

static void test_there_and_back(void)
{
    for (int target = TARGET_MIN; target <= TARGET_MAX; target++) {
        struct settings original = {.target = target, .mode = (enum mode)(target % MODE_COUNT)};
        struct settings back = {.target = START_TARGET};
        FILE *file = tmpfile();

        assert(file != NULL);
        assert(storage_write(file, &original));
        rewind(file);
        assert(storage_read(file, &back) == STORAGE_OK);
        assert(back.target == original.target && back.mode == original.mode);
        fclose(file);
    }
}

int main(void)
{
    test_moment();
    test_journal();
    test_report();
    test_reading();
    test_there_and_back();
    printf("data: all tests passed\n");
    return 0;
}
```

```output for=test-data.c
data: all tests passed
```

All other files are the same as in version 6, apart from a comment or a word: in `history.h` and in the help text, "2 hours" is no longer right if the interval is a setting. They are in `code/11-99-wrap-up/`.

```c file=history.h hidden
#ifndef HISTORY_H
#define HISTORY_H

enum { HISTORY = 12 };          /* so many readings are kept */

/* A ring: the last HISTORY readings. Start with {0}. */
struct history {
    int readings[HISTORY];
    int stored;                 /* all since the start, also the overwritten ones */
};

struct summary {
    int lowest;
    int highest;
    int average;
};

void history_add(struct history *h, int value);
int history_count(const struct history *h);

/* i = 0 is the oldest reading that is still there. */
int history_get(const struct history *h, int i);

/* There must be at least one reading. */
struct summary history_summary(const struct history *h);

#endif
```
```c file=history.c part hidden
#include <assert.h>
#include "history.h"

void history_add(struct history *h, int value)
{
    h->readings[h->stored % HISTORY] = value;
    h->stored++;
}

int history_count(const struct history *h)
{
    return h->stored < HISTORY ? h->stored : HISTORY;
}

int history_get(const struct history *h, int i)
{
    assert(i >= 0 && i < history_count(h));
    return h->readings[(h->stored - history_count(h) + i) % HISTORY];
}

struct summary history_summary(const struct history *h)
{
    int count = history_count(h);
    int total = 0;
    struct summary s = {0};

    assert(count > 0);
    s.lowest = s.highest = history_get(h, 0);
    for (int i = 0; i < count; i++) {
        int value = history_get(h, i);

        s.lowest = value < s.lowest ? value : s.lowest;
        s.highest = value > s.highest ? value : s.highest;
        total += value;
    }
    s.average = (total + count / 2) / count;
    return s;
}
```
```c file=device.c part hidden
#include <assert.h>
#include "device.h"

/* Should the heating be on now? Between the limits, nothing changes. */
static bool decide(int room, int target, bool heating)
{
    if (room < target - HYSTERESIS) {
        return true;
    }
    if (room > target + HYSTERESIS) {
        return false;
    }
    return heating;
}

/* The temperature of the room one minute later. */
static int next_room(int room, bool heating)
{
    int next = heating ? room + WARMING : room - COOLING;

    return next < COLDEST ? COLDEST : next;
}

static bool wants_heat(const struct thermostat *t)
{
    switch (t->settings.mode) {
    case MODE_AUTO:
        return decide(t->room, t->settings.target, t->heating);
    case MODE_FROST:
        return decide(t->room, FROST_TARGET, t->heating);
    case MODE_OFF:
    case MODE_COUNT:
        return false;
    }
    return false;
}

unsigned int thermostat_tick(struct thermostat *t)
{
    unsigned int events = 0;
    bool wanted = wants_heat(t);

    if (wanted != t->heating) {
        t->heating = wanted;
        events |= EVENT_SWITCHED;
    }
    if (t->heating) {
        t->minutes_on++;
    }
    t->room = next_room(t->room, t->heating);
    t->elapsed++;
    if (t->elapsed % INTERVAL == 0) {
        history_add(&t->history, t->room);
        events |= EVENT_STORED;
    }
    return events;
}

bool settings_set_target(struct settings *s, double degrees)
{
    if (!(degrees >= TARGET_MIN / 10.0 && degrees <= TARGET_MAX / 10.0)) {
        return false;                           /* also for NaN */
    }
    s->target = (int)(degrees * 10.0 + 0.5);
    return true;
}

const char *mode_name(enum mode mode)
{
    static const char *const names[MODE_COUNT] = {
        [MODE_AUTO] = "auto",
        [MODE_FROST] = "frost",
        [MODE_OFF] = "off"
    };

    assert(mode < MODE_COUNT);
    return names[mode];
}
```
```c file=storage.h hidden
#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stdio.h>
#include "device.h"

enum storage_result {
    STORAGE_OK,
    STORAGE_MISSING,            /* there is no such file yet */
    STORAGE_DAMAGED,            /* some lines were not usable, the rest was read */
    STORAGE_NEWER,              /* from a newer program: nothing was read */
    STORAGE_FAILED              /* the file could not be read. See errno. */
};

/* Changes *s only where the file has a usable value. */
enum storage_result storage_read(FILE *in, struct settings *s);
enum storage_result storage_load(const char *name, struct settings *s);

/* false if something went wrong. Then, the old file is still there. */
bool storage_write(FILE *out, const struct settings *s);
bool storage_save(const char *name, const struct settings *s);

#endif
```
```c file=storage.c part hidden
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "storage.h"

enum { VERSION = 1, LINE_SIZE = 80, WORD_SIZE = 20, NAME_SIZE = 256 };

static bool set_target(const char *text, struct settings *s)
{
    char *end = NULL;
    double degrees = strtod(text, &end);

    return end != text && *end == '\0' && settings_set_target(s, degrees);
}

static bool set_mode(const char *text, struct settings *s)
{
    for (int i = 0; i < MODE_COUNT; i++) {
        if (strcmp(text, mode_name((enum mode)i)) == 0) {
            s->mode = (enum mode)i;
            return true;
        }
    }
    return false;
}

static bool is_empty(const char *line)
{
    char first = '\0';

    return sscanf(line, " %c", &first) != 1;    /* nothing but spaces */
}

/* Reads "key = value". Both must have room for WORD_SIZE characters. */
static bool split(const char *line, char *key, char *value)
{
    char rest = '\0';

    return sscanf(line, "%19[a-z] = %19s %c", key, value, &rest) == 2;
}

enum storage_result storage_read(FILE *in, struct settings *s)
{
    struct settings result = *s;
    enum storage_result state = STORAGE_OK;
    bool version_seen = false;
    char line[LINE_SIZE] = "";

    while (fgets(line, sizeof line, in) != NULL) {
        char key[WORD_SIZE] = "";
        char value[WORD_SIZE] = "";
        bool good = true;

        if (is_empty(line) || line[0] == '#') {
            continue;
        }
        if (!split(line, key, value)) {
            good = false;
        } else if (strcmp(key, "version") == 0) {
            long version = strtol(value, NULL, 10);

            if (version > VERSION) {
                return STORAGE_NEWER;
            }
            good = version == VERSION;
            version_seen = true;
        } else if (strcmp(key, "target") == 0) {
            good = set_target(value, &result);
        } else if (strcmp(key, "mode") == 0) {
            good = set_mode(value, &result);
        }                                       /* unknown keys are passed over */
        if (!good) {
            state = STORAGE_DAMAGED;
        }
    }
    if (ferror(in)) {
        return STORAGE_FAILED;
    }
    *s = result;
    return version_seen ? state : STORAGE_DAMAGED;
}

enum storage_result storage_load(const char *name, struct settings *s)
{
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return errno == ENOENT ? STORAGE_MISSING : STORAGE_FAILED;
    }

    enum storage_result result = storage_read(file, s);
    int error = errno;

    fclose(file);
    errno = error;                              /* fclose may have changed it */
    return result;
}

bool storage_write(FILE *out, const struct settings *s)
{
    return fprintf(out, "# settings of the thermostat\nversion = %d\n", VERSION) > 0
           && fprintf(out, "target = %d.%d\n", s->target / 10, s->target % 10) > 0
           && fprintf(out, "mode = %s\n", mode_name(s->mode)) > 0;
}

/* Either the new content is there completely, or the old one still is. */
bool storage_save(const char *name, const struct settings *s)
{
    char temporary[NAME_SIZE] = "";
    int length = snprintf(temporary, sizeof temporary, "%s.new", name);

    if (length < 0 || length >= NAME_SIZE) {
        errno = ENAMETOOLONG;
        return false;
    }

    FILE *file = fopen(temporary, "w");

    if (file == NULL) {
        return false;
    }

    bool ok = storage_write(file, s);

    if (fclose(file) != 0) {
        ok = false;
    }
    if (ok && rename(temporary, name) == 0) {
        return true;
    }

    int error = errno;

    remove(temporary);
    errno = error;                              /* the reason, for the caller */
    return false;
}
```
```c file=moment.h hidden
#ifndef MOMENT_H
#define MOMENT_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

/* Reads "2027-01-15 06:00" as local time. false if there is no such moment. */
bool moment_parse(const char *text, time_t *result);

/* Writes a moment as local time, with a format as for strftime. */
void moment_format(char *out, size_t size, const char *format, time_t when);

/* 0 to 23, local time. */
int moment_hour(time_t when);

#endif
```
```c file=moment.c part hidden
#include <stdio.h>
#include "moment.h"

bool moment_parse(const char *text, time_t *result)
{
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    char rest = '\0';

    if (sscanf(text, "%4d-%2d-%2d %2d:%2d%c",
               &year, &month, &day, &hour, &minute, &rest) != 5) {
        return false;
    }

    struct tm date = {
        .tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day,
        .tm_hour = hour, .tm_min = minute, .tm_isdst = -1
    };
    time_t when = mktime(&date);

    if (when == (time_t)-1 || date.tm_mday != day || date.tm_mon != month - 1
        || date.tm_hour != hour || date.tm_min != minute) {
        return false;                   /* mktime had to tidy up */
    }
    *result = when;
    return true;
}

void moment_format(char *out, size_t size, const char *format, time_t when)
{
    const struct tm *local = localtime(&when);

    if (local == NULL || strftime(out, size, format, local) == 0) {
        snprintf(out, size, "?");
    }
}

int moment_hour(time_t when)
{
    const struct tm *local = localtime(&when);

    return local == NULL ? 0 : local->tm_hour;
}
```
```c file=journal.h hidden
#ifndef JOURNAL_H
#define JOURNAL_H

#include <stdbool.h>
#include <stdio.h>
#include <time.h>

/* One line of the journal. */
struct reading {
    time_t when;
    int room;                   /* tenths of a degree */
    int minutes_on;             /* heating, since the reading before */
};

/* Start with {0}. */
struct journal {
    struct reading *list;
    size_t count;
    size_t capacity;
    int skipped;                /* lines that were not usable */
};

/* false if it did not work. See errno. */
bool journal_append(const char *name, const struct reading *r);
bool journal_read(FILE *in, struct journal *j);

/* A file that does not exist yet is an empty journal. */
bool journal_load(const char *name, struct journal *j);

void journal_free(struct journal *j);

#endif
```
```c file=journal.c part hidden
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "journal.h"

enum { LINE_SIZE = 80, FIRST_CAPACITY = 64, ROOM_MIN = -500, ROOM_MAX = 1000 };

static const long long last_moment = 253402300799;      /* end of the year 9999 */

/* Reads one number, and moves *text behind it. */
static bool next_number(const char **text, long long low, long long high,
                        long long *result)
{
    char *end = NULL;

    errno = 0;
    long long n = strtoll(*text, &end, 10);

    if (end == *text || errno == ERANGE || n < low || n > high) {
        return false;
    }
    *text = end;
    *result = n;
    return true;
}

static bool parse_reading(const char *line, struct reading *r)
{
    long long when = 0;
    long long room = 0;
    long long on = 0;

    if (!next_number(&line, 0, last_moment, &when)
        || !next_number(&line, ROOM_MIN, ROOM_MAX, &room)
        || !next_number(&line, 0, INTERVAL, &on)
        || line[strspn(line, " \r\n")] != '\0') {
        return false;
    }
    *r = (struct reading){.when = (time_t)when, .room = (int)room, .minutes_on = (int)on};
    return true;
}

static bool add(struct journal *j, const struct reading *r)
{
    if (j->count == j->capacity) {
        size_t capacity = j->capacity == 0 ? FIRST_CAPACITY : j->capacity * 2;
        struct reading *larger = realloc(j->list, capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        j->list = larger;
        j->capacity = capacity;
    }
    j->list[j->count] = *r;
    j->count++;
    return true;
}

bool journal_append(const char *name, const struct reading *r)
{
    FILE *file = fopen(name, "a");

    if (file == NULL) {
        return false;
    }

    bool ok = fprintf(file, "%lld %d %d\n", (long long)r->when, r->room,
                      r->minutes_on) > 0;

    return fclose(file) == 0 && ok;
}

bool journal_read(FILE *in, struct journal *j)
{
    char line[LINE_SIZE] = "";

    while (fgets(line, sizeof line, in) != NULL) {
        struct reading r = {0};

        if (!parse_reading(line, &r)) {
            j->skipped++;
        } else if (!add(j, &r)) {
            return false;
        }
    }
    return !ferror(in);
}

bool journal_load(const char *name, struct journal *j)
{
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return errno == ENOENT;
    }

    bool ok = journal_read(file, j);
    int error = errno;

    fclose(file);
    errno = error;
    return ok;
}

void journal_free(struct journal *j)
{
    free(j->list);
    *j = (struct journal){0};
}
```
```c file=report.h hidden
#ifndef REPORT_H
#define REPORT_H

#include <stdbool.h>
#include <stddef.h>
#include "journal.h"

/* All temperatures are in degrees here. */
struct report {
    size_t count;
    time_t first;
    time_t last;
    double average;
    double median;
    double spread;              /* standard deviation */
    struct reading lowest;
    struct reading highest;
    double heating;             /* share of the time, 0 to 1 */
    int busiest_hour;           /* 0 to 23. Only if heating is more than 0 */
    int busiest_minutes;
};

/* false if there are no readings, or not enough memory. */
bool report_make(const struct reading *list, size_t count, struct report *r);

void report_print(const struct report *r);

#endif
```
```c file=report.c part hidden
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "device.h"
#include "moment.h"
#include "report.h"

enum { HOURS = 24, TEXT = 40 };

static int compare_doubles(const void *a, const void *b)
{
    const double *x = a;
    const double *y = b;

    return (*x > *y) - (*x < *y);
}

/* Sorts the values. */
static double median_of(double *values, size_t count)
{
    size_t middle = count / 2;

    qsort(values, count, sizeof values[0], compare_doubles);
    if (count % 2 == 1) {
        return values[middle];
    }
    return (values[middle - 1] + values[middle]) / 2.0;
}

static double average_of(const double *values, size_t count)
{
    double total = 0.0;

    for (size_t i = 0; i < count; i++) {
        total += values[i];
    }
    return total / (double)count;
}

static double spread_of(const double *values, size_t count, double average)
{
    double total = 0.0;

    for (size_t i = 0; i < count; i++) {
        double difference = values[i] - average;

        total += difference * difference;
    }
    return sqrt(total / (double)count);
}

static void find_extremes(const struct reading *list, size_t count, struct report *r)
{
    r->first = r->last = list[0].when;
    r->lowest = r->highest = list[0];
    for (size_t i = 1; i < count; i++) {
        const struct reading *x = &list[i];

        r->first = x->when < r->first ? x->when : r->first;
        r->last = x->when > r->last ? x->when : r->last;
        r->lowest = x->room < r->lowest.room ? *x : r->lowest;
        r->highest = x->room > r->highest.room ? *x : r->highest;
    }
}

static void find_heating(const struct reading *list, size_t count, struct report *r)
{
    int minutes[HOURS] = {0};
    double total = 0.0;

    for (size_t i = 0; i < count; i++) {
        /* a reading at 07:00 is about the minutes before it */
        minutes[moment_hour(list[i].when - 60)] += list[i].minutes_on;
        total += list[i].minutes_on;
    }
    r->heating = total / ((double)count * INTERVAL);
    r->busiest_hour = 0;
    for (int hour = 1; hour < HOURS; hour++) {
        if (minutes[hour] > minutes[r->busiest_hour]) {
            r->busiest_hour = hour;
        }
    }
    r->busiest_minutes = minutes[r->busiest_hour];
}

bool report_make(const struct reading *list, size_t count, struct report *r)
{
    double *degrees = count == 0 ? NULL : malloc(count * sizeof *degrees);

    if (degrees == NULL) {
        return false;
    }
    for (size_t i = 0; i < count; i++) {
        degrees[i] = list[i].room / 10.0;
    }
    r->count = count;
    r->average = average_of(degrees, count);
    r->spread = spread_of(degrees, count, r->average);
    r->median = median_of(degrees, count);
    free(degrees);
    find_extremes(list, count, r);
    find_heating(list, count, r);
    return true;
}

static void print_extreme(const char *label, const struct reading *x)
{
    char when[TEXT] = "";

    moment_format(when, sizeof when, "%a %F %H:%M", x->when);
    printf("%-9s%.1f on %s\n", label, x->room / 10.0, when);
}

void report_print(const struct report *r)
{
    char first[TEXT] = "";
    char last[TEXT] = "";

    moment_format(first, sizeof first, "%F %H:%M", r->first);
    moment_format(last, sizeof last, "%F %H:%M", r->last);
    printf("%zu readings from %s to %s\n", r->count, first, last);
    printf("%-9saverage %.1f, median %.1f, spread %.2f\n", "room",
           r->average, r->median, r->spread);
    print_extreme("lowest", &r->lowest);
    print_extreme("highest", &r->highest);
    printf("%-9s%.0f%% of the time", "heating", r->heating * 100.0);
    if (r->busiest_minutes > 0) {
        printf(", most from %02d:00 to %02d:00 (%d min)", r->busiest_hour,
               (r->busiest_hour + 1) % HOURS, r->busiest_minutes);
    }
    printf("\n");
}
```
```c file=commands.h hidden
#ifndef COMMANDS_H
#define COMMANDS_H

#include <stdbool.h>
#include <time.h>
#include "device.h"

/* What every command gets. The last two members begin with 0. */
struct session {
    struct thermostat *thermostat;
    const char *settings_file;
    const char *journal_file;
    time_t start;                       /* when the simulated clock began */
    int minutes_written;                /* minutes of heating in the journal */
    bool journal_failed;                /* the user already knows */
};

void commands_print_time(const struct session *s);

/* Reads commands from stdin until "quit" or the end of the input. */
void commands_run(struct session *s);

#endif
```
```c file=commands.c part hidden
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "commands.h"
#include "journal.h"
#include "moment.h"
#include "report.h"
#include "storage.h"

enum { WORD = 10, MAX_MINUTES = 600, TEXT = 60 };

struct command {
    const char *name;
    const char *help;
    bool (*run)(struct session *s);             /* false: end the program */
};

/* Is start the beginning of text? An empty start does not count. */
static bool shortens(const char *start, const char *text)
{
    if (*start == '\0') {
        return false;
    }
    while (*start != '\0') {
        if (*start != *text) {
            return false;
        }
        start++;
        text++;
    }
    return true;
}

static void print_tenths(const char *label, int tenths)
{
    printf("%s%d.%d", label, tenths / 10, tenths % 10);
}

static void print_status(const struct thermostat *t)
{
    print_tenths("Room ", t->room);
    print_tenths(", target ", t->settings.target);
    printf(", heating %s, %d min in total, mode %s\n",
           t->heating ? "on" : "off", t->minutes_on, mode_name(t->settings.mode));
}

/* What the simulated clock shows after so many minutes. */
static time_t after(const struct session *s, int minutes)
{
    return s->start + (time_t)minutes * 60;
}

static void print_clock(time_t when)
{
    char text[TEXT] = "";

    moment_format(text, sizeof text, "%H:%M", when);
    printf("%s ", text);
}

void commands_print_time(const struct session *s)
{
    char text[TEXT] = "";

    moment_format(text, sizeof text, "%A, %d %B %Y, %H:%M",
                  after(s, s->thermostat->elapsed));
    printf("It is %s.\n", text);
}

static void print_history(const struct session *s)
{
    const struct history *h = &s->thermostat->history;
    int count = history_count(h);

    for (int i = 0; i < count; i++) {
        int number = h->stored - count + i;         /* counted from the start */
        int value = history_get(h, i);

        print_clock(after(s, (number + 1) * INTERVAL));
        print_tenths("", value);
        printf(" ");
        for (int k = 0; k < value / 10; k++) {
            printf("#");
        }
        printf("\n");
    }

    struct summary sum = history_summary(h);

    print_tenths("lowest ", sum.lowest);
    print_tenths(", highest ", sum.highest);
    print_tenths(", average ", sum.average);
    printf("\n");
}

static void save(const struct session *s)
{
    if (storage_save(s->settings_file, &s->thermostat->settings)) {
        printf("Saved.\n");
    } else {
        printf("Not saved: %s\n", strerror(errno));
    }
}

/* Writes the newest reading into the journal. Complains only once. */
static void write_reading(struct session *s)
{
    const struct thermostat *t = s->thermostat;
    struct reading r = {
        .when = after(s, t->elapsed), .room = t->room,
        .minutes_on = t->minutes_on - s->minutes_written
    };

    s->minutes_written = t->minutes_on;
    if (!journal_append(s->journal_file, &r) && !s->journal_failed) {
        printf("Journal not written: %s\n", strerror(errno));
        s->journal_failed = true;
    }
}

/* ---- the commands ---- */

static bool run_help(struct session *s);

static bool run_status(struct session *s)
{
    print_status(s->thermostat);
    return true;
}

static bool run_target(struct session *s)
{
    double wish = 0.0;

    printf("Target (5-30): ");
    if (scanf("%lf", &wish) == 1 && settings_set_target(&s->thermostat->settings, wish)) {
        save(s);
    } else {
        printf("Not possible.\n");
    }
    return true;
}

static bool run_mode(struct session *s)
{
    char word[WORD] = "";

    printf("Mode (auto, frost, off): ");
    if (scanf("%9s", word) == 1) {
        for (int i = 0; i < MODE_COUNT; i++) {
            if (shortens(word, mode_name((enum mode)i))) {
                s->thermostat->settings.mode = (enum mode)i;
                save(s);
                return true;
            }
        }
    }
    printf("Not possible.\n");
    return true;
}

static bool run_wait(struct session *s)
{
    struct thermostat *t = s->thermostat;
    int minutes = 0;

    printf("Minutes (1-%d): ", MAX_MINUTES);
    if (scanf("%d", &minutes) != 1 || minutes < 1 || minutes > MAX_MINUTES) {
        printf("Not possible.\n");
        return true;
    }
    for (int minute = 1; minute <= minutes; minute++) {
        int before = t->room;

        unsigned int events = thermostat_tick(t);

        if (events & EVENT_SWITCHED) {
            print_clock(after(s, t->elapsed));
            printf("heating %s", t->heating ? "on" : "off");
            print_tenths(" at ", before);
            printf("\n");
        }
        if (events & EVENT_STORED) {
            write_reading(s);
        }
    }
    print_status(t);
    return true;
}

static bool run_history(struct session *s)
{
    if (history_count(&s->thermostat->history) == 0) {
        printf("No readings yet.\n");
    } else {
        print_history(s);
    }
    return true;
}

static bool run_time(struct session *s)
{
    commands_print_time(s);
    return true;
}

static bool run_report(struct session *s)
{
    struct journal j = {0};
    struct report r = {0};

    if (!journal_load(s->journal_file, &j)) {
        printf("No report: %s\n", strerror(errno));
    } else {
        if (j.skipped > 0) {
            printf("(%d lines skipped)\n", j.skipped);
        }
        if (j.count == 0) {
            printf("No readings yet.\n");
        } else if (report_make(j.list, j.count, &r)) {
            report_print(&r);
        } else {
            printf("Not enough memory.\n");
        }
    }
    journal_free(&j);
    return true;
}

static bool run_quit(struct session *s)
{
    (void)s;
    return false;
}

static const struct command commands[] = {
    {"status", "show the room and the heating", run_status},
    {"target", "choose the temperature", run_target},
    {"mode", "auto, frost or off", run_mode},
    {"wait", "let some minutes pass", run_wait},
    {"history", "show the last readings", run_history},
    {"report", "statistics from the journal", run_report},
    {"time", "what time is it?", run_time},
    {"help", "show this list", run_help},
    {"quit", "end the program", run_quit}
};

enum { COMMANDS = sizeof commands / sizeof commands[0] };

static bool run_help(struct session *s)
{
    (void)s;
    for (int i = 0; i < COMMANDS; i++) {
        printf("%-8s %s\n", commands[i].name, commands[i].help);
    }
    return true;
}

/* NULL if there is no such command. */
static const struct command *find_command(const char *word)
{
    for (int i = 0; i < COMMANDS; i++) {
        if (shortens(word, commands[i].name)) {
            return &commands[i];
        }
    }
    return NULL;
}

/* ---- the menu ---- */

static void skip_line(void)
{
    int c = getchar();

    while (c != '\n' && c != EOF) {
        c = getchar();
    }
}

void commands_run(struct session *s)
{
    char word[WORD] = "";
    bool running = true;

    printf("Type help for a list of commands.\n");
    while (running) {
        printf("> ");
        if (scanf("%9s", word) != 1) {
            break;
        }

        const struct command *command = find_command(word);

        if (command != NULL) {
            running = command->run(s);
        } else {
            printf("Unknown command.\n");
        }
        skip_line();
    }
}
```


And now everything at once. First the tests, in detail:

```console setup="export CLICOLOR=0; mkdir -p control/include control/src data/include data/src app tests; cp root.cmake CMakeLists.txt; cp presets.json CMakePresets.json; cp control.cmake control/CMakeLists.txt; cp data.cmake data/CMakeLists.txt; cp app.cmake app/CMakeLists.txt; cp tests.cmake tests/CMakeLists.txt; mv device.h history.h control/include; mv device.c history.c control/src; mv storage.h moment.h journal.h report.h data/include; mv storage.c moment.c journal.c report.c data/src; mv ex1.c app/main.c; mv commands.h commands.c app; mv test-control.c test-data.c tests; cmake --preset debug > /dev/null; cmake --build --preset debug > /dev/null" match="Test #1: control \.+ +Passed[\s\S]*Test #4: refuses_wrong_date \.+ +Passed[\s\S]*100% tests passed"
$ ctest --preset debug | grep -E 'Test #|tests passed'
1/4 Test #1: control ..........................   Passed    0.01 sec
2/4 Test #2: data .............................   Passed    0.02 sec
3/4 Test #3: version ..........................   Passed    0.01 sec
4/4 Test #4: refuses_wrong_date ...............   Passed    0.01 sec
100% tests passed, 0 tests failed out of 4
```

With another interval, in a folder of its own. (`-B` replaces the folder of the preset.)

```console setup="export CLICOLOR=0; mkdir -p control/include control/src data/include data/src app tests; cp root.cmake CMakeLists.txt; cp presets.json CMakePresets.json; cp control.cmake control/CMakeLists.txt; cp data.cmake data/CMakeLists.txt; cp app.cmake app/CMakeLists.txt; cp tests.cmake tests/CMakeLists.txt; mv device.h history.h control/include; mv device.c history.c control/src; mv storage.h moment.h journal.h report.h data/include; mv storage.c moment.c journal.c report.c data/src; mv ex1.c app/main.c; mv commands.h commands.c app; mv test-control.c test-data.c tests" match="7\.0\.0, a reading every 5 min[\s\S]*100% tests passed"
$ cmake --preset debug -B build/five -DTHERMOSTAT_INTERVAL=5 > /dev/null
$ cmake --build build/five > /dev/null
$ ./build/five/app/thermostat --version
thermostat 7.0.0, a reading every 5 min
$ ctest --test-dir build/five | grep 'tests passed'
100% tests passed, 0 tests failed out of 4
```

And for the chip:

```console setup="export CLICOLOR=0; mkdir -p control/include control/src data/include data/src app tests; cp root.cmake CMakeLists.txt; cp presets.json CMakePresets.json; cp control.cmake control/CMakeLists.txt; cp data.cmake data/CMakeLists.txt; cp app.cmake app/CMakeLists.txt; cp tests.cmake tests/CMakeLists.txt; mv device.h history.h control/include; mv device.c history.c control/src; mv storage.h moment.h journal.h report.h data/include; mv storage.c moment.c journal.c report.c data/src; mv ex1.c app/main.c; mv commands.h commands.c app; mv test-control.c test-data.c tests" needs="arm-none-eabi-gcc"
$ cmake --preset chip | grep Building
-- Building only the library control for arm
$ cmake --build --preset chip | tail -n 1
[100%] Built target control
$ arm-none-eabi-size -t build/chip/control/libcontrol.a
   text	   data	    bss	    dec	    hex	filename
    261	      0	      0	    261	    105	device.c.obj (ex build/chip/control/libcontrol.a)
    154	      0	      0	    154	     9a	history.c.obj (ex build/chip/control/libcontrol.a)
    415	      0	      0	    415	    19f	(TOTALS)
```

The complete control of the heating, with its history, needs only 415 bytes of machine code. (`-t` adds a line with the total.)
:::
:::

### Is the build reproducible?

Try it. Copy your project into another folder, build the release version in both, and compare the two programs with `cmp`, which prints the first difference, and nothing if there is none:

```console setup="mkdir one; cd one; for f in ../*.*; do cp $f .; done; export CLICOLOR=0; mkdir -p control/include control/src data/include data/src app tests; cp root.cmake CMakeLists.txt; cp presets.json CMakePresets.json; cp control.cmake control/CMakeLists.txt; cp data.cmake data/CMakeLists.txt; cp app.cmake app/CMakeLists.txt; cp tests.cmake tests/CMakeLists.txt; mv device.h history.h control/include; mv device.c history.c control/src; mv storage.h moment.h journal.h report.h data/include; mv storage.c moment.c journal.c report.c data/src; mv ex1.c app/main.c; mv commands.h commands.c app; mv test-control.c test-data.c tests; cd ..; cp -r one two"
$ for d in one two; do (cd $d; cmake --preset release -DCMAKE_BUILD_TYPE=Release > /dev/null; cmake --build --preset release > /dev/null); done
$ cmp one/build/release/app/thermostat two/build/release/app/thermostat && echo equal
equal
```

Equal, byte for byte. Now with the build type of the preset, `RelWithDebInfo`, which also contains the table for the debugger:

```console setup="mkdir one; cd one; for f in ../*.*; do cp $f .; done; export CLICOLOR=0; mkdir -p control/include control/src data/include data/src app tests; cp root.cmake CMakeLists.txt; cp presets.json CMakePresets.json; cp control.cmake control/CMakeLists.txt; cp data.cmake data/CMakeLists.txt; cp app.cmake app/CMakeLists.txt; cp tests.cmake tests/CMakeLists.txt; mv device.h history.h control/include; mv device.c history.c control/src; mv storage.h moment.h journal.h report.h data/include; mv storage.c moment.c journal.c report.c data/src; mv ex1.c app/main.c; mv commands.h commands.c app; mv test-control.c test-data.c tests; cd ..; cp -r one two" match="differ"
$ for d in one two; do (cd $d; cmake --preset release > /dev/null; cmake --build --preset release > /dev/null); done
$ cmp one/build/release/app/thermostat two/build/release/app/thermostat && echo equal
one/build/release/app/thermostat two/build/release/app/thermostat differ: byte 865, line 1
```

This time, they differ. The table for the debugger contains the complete paths of the source files, and the two folders have different names. This is one of the reasons that the people of Debian found. GCC has an option for it: with `-ffile-prefix-map=OLD=NEW`, it writes NEW wherever a path begins with OLD. In CMake, you could write `add_compile_options(-ffile-prefix-map=${CMAKE_SOURCE_DIR}=.)`.

### Was it worth it?

Count what has changed in the C files: about twenty lines. The structure from Parts 9 and 10 was already right. Only nobody could *see* it, and nobody checked it. Now, `#include "journal.h"` in `device.c` does not compile any more, because `control` does not know the folder of `data`. A rule that a machine checks needs no reminders.

Some places deserve a critical look:

- **The setting changes the meaning of the journal.** Each line contains the minutes of heating "since the last reading". If somebody builds a new version with 5 minutes, and goes on with an old journal, the report is wrong: the old lines stand for 10 minutes. A better journal would store the interval in each line, or in a first line, as in [Saving data that travels](09-19-saving-data-that-travels.md).
- **Is an option of the build right at all?** The user of a real thermostat cannot build it anew. A key in the settings file would be friendlier. The build option is right for a value that belongs to the *device*, for example because its battery allows only one reading every half hour.

### Make it yours

- **The version from Git.** The CMake command `execute_process` runs a program, and stores its output in a variable (`cmake --help-command execute_process` explains it). Let it call `git describe --always --dirty`, and hand the text to the program. What should happen if the project was downloaded without its Git folder?
- **An `install` command** for the program, as in the last CMake chapter, so that `cmake --install build/release --prefix ~/.local` puts it into your own `bin`.
- **A second program** that only prints the report of a journal, `thermostat-report FILE`. It needs `data`, and nothing from `app`. If the borders are right, it has about 30 lines.

::: in-firmware The same three layers in a real device
Professional firmware is divided in just this way. The lowest layer calculates, and knows no hardware. It is tested on the PC, with sanitizers, hundreds of times a day. Above it, or beside it, lie the drivers and the storage. Only the topmost layer knows the real board.

The advantage shows itself when the chip is no longer available, and this happens every few years. Then one exchanges the layer with the drivers, and the calculating part stays as it is, with all its tests.
:::

## One more repair [Core]

::: exercise 2 The build doctor
Somebody has written a small program that reads the messages of a build, and finds out what to do. It counts errors and warnings, names the first error, and says who has reported it. For

```
[1/3] Building C object main.c.o
main.c:7:5: warning: unused variable 'x'
[2/3] Building C object pump.c.o
pump.c:12:9: error: 'limit' undeclared
pump.c:14:1: error: expected ';' before '}' token
ninja: build stopped: subcommand failed.
```

it should print:

```
2 errors, 1 warnings
first: pump.c line 12, from the compiler
```

If the *linker* has failed, the lines look different, for example `main.c:(.text+0x1b): undefined reference to 'pump_start'`. Each line with `undefined reference to` counts as an error, too. Then the second line should be `first: 'pump_start' is missing, from the linker`, with the name between the quotes at the end of the message. If there is no error, the second line is `nothing to repair`. The exit status is 0 without errors, and otherwise 1.

There are six mistakes in the program. Save the repaired one as `ex2.c`.

```c file=ex2-starter.c starter input="[1/3] Building C object main.c.o\nmain.c:7:5: warning: unused variable 'x'\n[2/3] Building C object pump.c.o\npump.c:12:9: error: 'limit' undeclared\npump.c:14:1: error: expected ';' before '}' token\nninja: build stopped: subcommand failed.\n"
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[400] = "";
    char first[400];
    int errors = 0;
    int warnings = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (strstr(line, "warning") != NULL) {
            warnings++;
        }
        if (strstr(line, ": error: ") || strstr(line, "undefined reference")) {
            errors++;
            strcpy(first, line);
        }
    }
    printf("%d errors, %d warnings\n", errors, warnings);

    char name[100] = "";
    int row = 0;

    if (sscanf(first, "%s:%d:", name, &row) == 2) {
        printf("first: %s line %d, from the compiler\n", name, row);
    } else {
        sscanf(first, "undefined reference to '%99[^']'", name);
        printf("first: '%s' is missing, from the linker\n", name);
    }
    return errors;
}
```

::: hint
Which error does `first` contain at the end of the loop, the first one or the last one? And what does it contain if there was none at all?
:::

::: hint
`%s` in `sscanf` reads up to the next *space*, so also over the colon. `%99[^:]` stops in front of it.
:::

::: hint
`sscanf` always begins at the start of the text. Where does "undefined reference to" stand in the line? Find this place with `strstr` first.
:::

::: hint
What does the shell see if there are 256 errors?
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion" exit=1 input="[1/3] Building C object main.c.o\nmain.c:7:5: warning: unused variable 'x'\n[2/3] Building C object pump.c.o\npump.c:12:9: error: 'limit' undeclared\npump.c:14:1: error: expected ';' before '}' token\nninja: build stopped: subcommand failed.\n"
#include <stdio.h>
#include <string.h>

static const char missing[] = "undefined reference to ";

static void print_first(const char *line)
{
    char name[100] = "";
    int row = 0;
    const char *place = strstr(line, missing);

    if (place != NULL) {
        sscanf(place + strlen(missing), "'%99[^']'", name);
        printf("first: '%s' is missing, from the linker\n", name);
    } else if (sscanf(line, "%99[^:]:%d:", name, &row) == 2) {
        printf("first: %s line %d, from the compiler\n", name, row);
    } else {
        printf("first: %s", line);
    }
}

int main(void)
{
    char line[400] = "";
    char first[400] = "";
    int errors = 0;
    int warnings = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (strstr(line, ": warning: ") != NULL) {
            warnings++;
        }
        if (strstr(line, ": error: ") != NULL || strstr(line, missing) != NULL) {
            if (errors == 0) {
                strcpy(first, line);
            }
            errors++;
        }
    }
    printf("%d errors, %d warnings\n", errors, warnings);
    if (errors == 0) {
        printf("nothing to repair\n");
        return 0;
    }
    print_first(first);
    return 1;
}
```

```output for=ex2.c
[1/3] Building C object main.c.o
main.c:7:5: warning: unused variable 'x'
[2/3] Building C object pump.c.o
pump.c:12:9: error: 'limit' undeclared
pump.c:14:1: error: expected ';' before '}' token
ninja: build stopped: subcommand failed.
2 errors, 1 warnings
first: pump.c line 12, from the compiler
```

```output for=ex2.c input="/usr/bin/ld: main.c.o: in function 'main':\nmain.c:(.text+0x1b): undefined reference to 'pump_start'\nmain.c:(.text+0x25): undefined reference to 'pump_stop'\n"
/usr/bin/ld: main.c.o: in function 'main':
main.c:(.text+0x1b): undefined reference to 'pump_start'
main.c:(.text+0x25): undefined reference to 'pump_stop'
2 errors, 0 warnings
first: 'pump_start' is missing, from the linker
```

```output for=ex2.c input="[1/1] Linking C executable early-warning\n" exit=0
[1/1] Linking C executable early-warning
0 errors, 0 warnings
nothing to repair
```

The six: each new error overwrote the first one; `first` had no start value, and was read even without any error; `%s` swallowed the colon (and had no limit); the pattern for the linker was looked for at the beginning of the line; the count was handed back as the exit status, so that 256 errors would have been a success; and `"warning"` without the colons also counted a *file* with the name `early-warning`.

The real GCC adds one more line after an error of the linker: `collect2: error: ld returned 1 exit status`. The doctor would count it as well. How would you leave it out?
:::
:::

::: mistake The build that works only on one computer
A project builds on the computer of its author, and nowhere else. The usual reasons:

- a file that exists, but was never committed: `git status` would show it
- a path such as `/home/ada/libs` in `CMakeLists.txt`
- a library that was installed by hand two years ago
- an old file in `build` that is no longer made by any rule

**How to avoid it:** play a stranger. Clone your repository into an empty folder, and build it there:

```
cd my-work/11-99
git clone thermostat /tmp/stranger
cd /tmp/stranger && cmake --workflow --preset debug
```

If this works, it will work for others as well. Large projects let a server do exactly this after each change.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 11.

```quiz
Q: The build ends with `undefined reference to 'report_make'`. The function is in `report.c`, and this file is correct. What do you check first?
- [ ] whether `report.h` is included :: Without it, the compiler would complain, with a line number.
- [ ] whether `-std=c17` is set :: This has no influence on which files are linked.
- [x] whether `report.c` belongs to a target that the program is linked with :: Yes. The linker has never seen the function.
why: Ask first who is speaking.

Q: `int total = 0;` is increased in a loop by values of type `long long`. Which option warns about it?
- [ ] `-Wall` :: This conversion is not in this group.
- [x] `-Wconversion` :: Yes. The sum is calculated as `long long`, and may not fit into the `int`.
- [ ] `-Wshadow` :: It is about two variables with the same name.
why: Some useful warnings are in none of the groups.

Q: A header contains `struct point { int x; int y; };` and is included twice in the same file by a detour. What prevents the error?
- [x] the include guard :: Yes, `#ifndef POINT_H` and its two companions.
- [ ] `static` in front of the structure :: `static` is for functions and variables.
- [ ] `PUBLIC` in CMake :: This decides who finds the header, and not how often it is read.
why: The second time, the preprocessor leaves out the content.

Q: You `free` a list, and then read `list->count`. In your tests, the right number still comes out. What does that mean?
- [ ] `free` has not worked :: It has, but it does not have to delete the content.
- [ ] It is allowed, as long as nobody calls `malloc` in between :: It is undefined behaviour from the first moment.
- [x] Nothing. The behaviour is undefined, and the preset with the sanitizers would report it :: Yes: `heap-use-after-free`.
why: That is why the tests run in a build with sanitizers.

Q: `make` translates only `main.c` after you have changed `list.h`, although `list.c` includes it, too. What is wrong?
- [ ] `list.c` must be translated by hand :: That is what `make` is for.
- [x] The header is missing among the prerequisites of `list.o` :: Yes. With `-MMD -MP`, the compiler writes it down.
- [ ] The time on `list.c` is wrong :: It has not been changed, so its time is right.
why: The two object files now have different ideas of the same header.

Q: What is printed? `const char *p = "chip"; printf("%zu %zu", strlen(p), sizeof "chip");`
- [ ] `4 4` :: `sizeof` also counts the end mark.
- [x] `4 5` :: Yes. `strlen` counts up to the end mark, and `sizeof` measures the whole array.
- [ ] `4 8` :: 8 would be `sizeof p`, the size of the pointer.
why: The literal itself is an array of 5 characters.

Q: A library of yours includes `zlib.h` only in one `.c` file. How do you link it?
- [x] `target_link_libraries(pack PRIVATE z)` :: Yes. Your users never see it.
- [ ] `target_link_libraries(pack PUBLIC z)` :: They would then be able to use something that is none of their business.
- [ ] `target_link_libraries(pack INTERFACE z)` :: Then your own file would not get it.
why: Do my users need it in order to include my header?

Q: A test program ends with `return 0`, and `assert` is its only means of checking. In which build does it find no mistakes, whatever happens?
- [ ] `Debug` :: There, the asserts are active.
- [x] `Release`, if there is no `#undef NDEBUG` :: Yes. All asserts are gone.
- [ ] with `-fsanitize=address` :: This has no influence on `assert`.
why: Let each test fail once, in the build that you use.

Q: You have committed a password, and removed it in the next commit. Is it gone?
- [ ] Yes, `git status` no longer shows it :: `git status` speaks only about the present state.
- [ ] Yes, after a `git push` :: Then it is also on the server.
- [x] No. It is still in the older commit :: Yes. So change the password.
why: Git forgets nothing that was committed.

Q: `x & 0x0F` is 5 for some `x`. What do you know about `x`?
- [ ] `x` is 5 :: It could also be `0x25`.
- [x] Its lowest four bits are `0101` :: Yes. The mask says nothing about the others.
- [ ] `x` is odd, and nothing else is known :: It is odd, but all four lowest bits are known.
why: A mask lets only certain bits through.
```

## Summary [Core]

::: summary
- A build that is written down can be repeated: by others, by a server, and by you in five years.
- Layers become libraries. Each one may use only those below it, and CMake checks it.
- A setting that appears in a header must be `PUBLIC`. Otherwise, two parts of the program calculate with different values.
- The calculating part builds for the PC *and* for the chip.
- Small steps, each one with a commit, and with all tests.
- Play a stranger: clone, build, test.

| Building block | Where it is in the solution |
|---|---|
| layers as libraries | `control`, `data`, `app` |
| setting in a header | `THERMOSTAT_INTERVAL` in `device.h`, `PUBLIC` in `control` |
| version from the build | `project(... VERSION ...)`, `THERMOSTAT_VERSION` |
| test of the finished program | `version` and `refuses_wrong_date` in `tests` |
| only a part for the chip | `if(CMAKE_CROSSCOMPILING)` and `return()` |
:::

You have tools now that build, test and remember. But what do you do when a test fails, and you have no idea why? Up to now, you have looked at the sanitizers, and thought hard. In Part 12, you learn to search with a method: with the debugger, with logs, with real test frameworks, and with programs that attack your own code.
