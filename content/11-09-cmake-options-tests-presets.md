# CMake options, tests and presets

A friend wants to try your program. You send the project, and add this note:

`cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DTANK_LIMIT=80 -DTANK_GALLONS=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`

"And then `cmake --build build/debug`, and to test it, start `./build/debug/test_level`. For the release, take `build/release`, and `Release` for the type. Oh, and don't forget ..."

How many mistakes will your friend make? And you yourself, in half a year?

At the end of this chapter, the note says: `cmake --workflow --preset debug`. One command configures the project, builds it, and runs all tests, with exactly the settings that belong to it. Everything else is written down in the project itself.

::: goals
- Offer settings that people can choose when they build your project
- Register tests with CMake, and run them all with one command
- Write down complete configurations as presets
- Tell editors and other tools how your files are translated
:::

## The example [Core]

A water tank fills up. The program decides whether the pump may run. The library `level` does the calculating, and `tank` is the program:

```c file=level.h
#ifndef LEVEL_H
#define LEVEL_H

#include <stdbool.h>

/* The level in percent, 0 to 100. Wrong arguments give -1. */
int level_percent(int litres, int size);

/* May the pump go on filling? */
bool pump_may_run(int percent, int limit);

#endif
```

```c file=level.c part
#include "level.h"

int level_percent(int litres, int size)
{
    if (size <= 0 || litres < 0 || litres > size) {
        return -1;
    }
    return (int)((long long)litres * 100 / size);
}

bool pump_may_run(int percent, int limit)
{
    return percent >= 0 && percent < limit;
}
```

```c file=tank.c with="level.c"
#include <stdio.h>

#include "level.h"

#ifndef TANK_LIMIT
#define TANK_LIMIT 90
#endif

int main(void)
{
    int litres = 1700;
    int percent = level_percent(litres, 2000);

#ifdef TANK_GALLONS
    printf("%.0f gallons, ", litres * 0.264172);
#else
    printf("%d litres, ", litres);
#endif
    printf("%d percent, limit %d: pump %s\n", percent, TANK_LIMIT,
           pump_may_run(percent, TANK_LIMIT) ? "on" : "off");
    return 0;
}
```

```output for=tank.c
1700 litres, 85 percent, limit 90: pump on
```

## Options: let the builder choose [Core]

Two things in this program can be chosen from outside: the limit and the unit. With GCC alone, you would write `-DTANK_LIMIT=80`. In CMake, you do it in two steps. First, you make the setting known:

```cmake file=CMakeLists.txt
cmake_minimum_required(VERSION 3.25)
project(tank LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(TANK_GALLONS "Print US gallons in place of litres" OFF)
set(TANK_LIMIT 90 CACHE STRING "Stop the pump at this level (percent)")

add_library(level level.c)
target_include_directories(level PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(tank tank.c)
target_link_libraries(tank PRIVATE level)
target_compile_definitions(tank PRIVATE TANK_LIMIT=${TANK_LIMIT})
if(TANK_GALLONS)
    target_compile_definitions(tank PRIVATE TANK_GALLONS)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(test_level test_level.c)
    target_link_libraries(test_level PRIVATE level)
    add_test(NAME level COMMAND test_level)
    add_test(NAME tank_prints COMMAND tank)
    set_tests_properties(tank_prints PROPERTIES
        PASS_REGULAR_EXPRESSION "85 percent")
endif()
```

(You do not know the last part yet, from `include(CTest)` on. If you follow along, leave it out for now. It belongs to the next section, together with the file `test_level.c`.)

- **`option(NAME "description" OFF)`** is for settings with yes or no. The last word is the value that holds if nobody chooses.
- **`set(NAME value CACHE STRING "description")`** is for all others. The words `CACHE STRING` are important. With them, the value goes into the memory of CMake, `CMakeCache.txt`, and can be changed from outside.

This only creates *variables of CMake*. Your C program does not know them. In the second step, you hand them over, as macros:

- **`target_compile_definitions(tank PRIVATE TANK_LIMIT=${TANK_LIMIT})`**: `${NAME}` is the value of a variable. So GCC gets `-DTANK_LIMIT=90`.
- **`if(TANK_GALLONS)` ... `endif()`**: only if the option is on, the macro is defined.

Now everybody can choose when they configure:

```console setup="export CLICOLOR=0"
$ cmake -S . -B build > /dev/null
$ cmake --build build > /dev/null && ./build/tank
1700 litres, 85 percent, limit 90: pump on
$ cmake -S . -B build -DTANK_LIMIT=80 -DTANK_GALLONS=ON > /dev/null
$ cmake --build build > /dev/null && ./build/tank
449 gallons, 85 percent, limit 80: pump off
$ cmake -S . -B build > /dev/null
$ cmake --build build > /dev/null && ./build/tank
449 gallons, 85 percent, limit 80: pump off
```

Look at the last two commands. This time, no option was given, and all the same, the output is in gallons. The settings are still in the cache of this folder. To change them back, you name them again, `-DTANK_GALLONS=OFF`, or you delete the folder.

There is a trap in this memory. If you now change the 90 in `CMakeLists.txt` to 95, nothing happens in your old folder. The value in the file is only the *first* one, for a new folder. After that, the cache wins.

How do people find out what can be chosen? Your descriptions are printed by `cmake -LH`. (From here on, each block of commands begins with a fresh folder, so the start values are back. If you use the same folder, delete `build` before.)

```console setup="export CLICOLOR=0"
$ cmake -S . -B build -LH | grep -B 1 TANK
// Print US gallons in place of litres
TANK_GALLONS:BOOL=OFF
--
// Stop the pump at this level (percent)
TANK_LIMIT:STRING=90
```

::: tip Give your options a surname
All options of a project begin with the same word, here `TANK_`. If your project becomes a part of a larger one some day, its settings do not get mixed up with those of the others. And in the list, they stand together.
:::

::: bug-story A setting with two meanings
Knight Capital was a large trading company in New York. In 2012, the stock exchange announced a new service, and Knight changed its trading program so that it could take part. The program ran on eight servers. An order for the new service carried a mark: a flag set to "yes".

This flag was not new. Years before, it had switched on a function with the name "Power Peg", which had not been used since 2003. But the old function was still in the program. In the new version, it was deleted, and the flag, which was now free, switched on the new service. Then this happened:

1. A few days before the start, a technician copied the new program to the servers. They forgot one. Seven servers had the new program, and the eighth still had the old one.
2. Nobody noticed. There was no written procedure that required a second person to check it.
3. On the morning of 1 August 2012, the exchange opened. The orders with the flag were spread over all eight servers. Seven did the right thing.
4. For the eighth, the same flag had its *old* meaning: "switch on Power Peg". This function splits a large order, for example "buy 10,000 shares", into many small ones, and sends them until all 10,000 are bought. But the part that counted how many had already been bought had been moved elsewhere in 2005. Nobody had tested Power Peg after that. So it never stopped sending.
5. The people at Knight looked for the mistake, and suspected the new program. So they took it off the seven good servers, and put the old version back. Now the flag meant "Power Peg" on all eight of them, and all eight sent without end.

After about 45 minutes, the program had bought and sold 397 million shares that nobody had wanted. The company had to get rid of them again at worse prices. Knight lost about 460 million dollars, and a year later, it was no longer an independent company.

There had even been a warning. Before the opening, the trading program itself had sent 97 e-mails to employees, with the error message "Power Peg disabled". So a function that nobody had used for nine years was trying to do something. But these e-mails were not meant as an alarm, and so nobody looked at them.

What does this have to do with your options? Three things. Never use an old name for a new meaning: take a new one, and delete what is no longer needed, together with its option. Test the whole program, not only what is new. And do not leave the steps of a build to somebody's memory. Write them down so that the computer carries them out.
:::

## Tests that run by themselves [Core]

You write tests for your functions with `assert`, since [Small functions and assert](04-04-small-functions-and-assert.md). CMake brings a program along that starts all tests of a project, and collects the results: **CTest**. For CTest, a test is simply *a program*. If it ends with exit status 0, the test has passed. Anything else is a failure, also a crash.

```c file=test_level.c with="level.c"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>

#include "level.h"

int main(void)
{
    assert(level_percent(0, 2000) == 0);
    assert(level_percent(2000, 2000) == 100);
    assert(level_percent(1999, 2000) == 99);
    assert(level_percent(2100, 2000) == -1);
    assert(level_percent(5, 0) == -1);

    assert(pump_may_run(89, 90));
    assert(!pump_may_run(90, 90));
    assert(!pump_may_run(-1, 90));

    printf("level: all tests passed\n");
    return 0;
}
```

```output for=test_level.c
level: all tests passed
```

The first line is new, and important. You know from [CMake first steps](11-07-cmake-first-steps.md) that three of the four build types define `NDEBUG`. Then all `assert` lines disappear, and the test always "passes", without having tested anything. `#undef NDEBUG` in front of `#include <assert.h>` switches them on again for this file.

These are the lines in `CMakeLists.txt`:

- **`include(CTest)`** switches testing on. It also creates an option, `BUILD_TESTING`, which is `ON` at first. Somebody who only wants the program can write `-DBUILD_TESTING=OFF`. Hence the `if`.
- The test program is an ordinary program, linked with the library `level`. Here you see the advantage of the library: the test and the real program use exactly the same code.
- **`add_test(NAME level COMMAND test_level)`** registers it. `level` is the name of the test, and `test_level` the target that is started.

The second test is of another kind. It starts the finished program `tank`, and looks at its *output*:

- **`set_tests_properties(... PASS_REGULAR_EXPRESSION "85 percent")`**: this test has passed if the text appears in the output. (It is a pattern, as for `grep`. For such a test, only the text decides, and no longer the exit status.)

After building, `ctest` runs everything:

```console setup="export CLICOLOR=0; cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug > /dev/null; cmake --build build > /dev/null" match="Test #1: level \.+ +Passed[\s\S]*100% tests passed"
$ ctest --test-dir build
Test project ~/11-09-cmake-options-tests-presets/build
    Start 1: level
1/2 Test #1: level ............................   Passed    0.00 sec
    Start 2: tank_prints
2/2 Test #2: tank_prints ......................   Passed    0.00 sec

100% tests passed, 0 tests failed out of 2

Total Test time (real) =   0.00 sec
```

See each new test fail once. Otherwise, you do not know whether it tests anything at all. So now we put a mistake into the library on purpose: `--output-on-failure` also shows what the failed test has printed.

```console setup="export CLICOLOR=0; cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug > /dev/null; cmake --build build > /dev/null" match="Assertion .level_percent\(2000, 2000\) == 100. failed[\s\S]*50% tests passed, 1 tests failed"
$ sed -i 's/litres > size/litres >= size/' level.c
$ cmake --build build > /dev/null
$ ctest --test-dir build --output-on-failure 2>&1 | grep -E 'Test #|Assertion|tests passed'
1/2 Test #1: level ............................Subprocess aborted***Exception:   0.00 sec
test_level: ~/11-09-cmake-options-tests-presets/test_level.c:10: main: Assertion `level_percent(2000, 2000) == 100' failed.
2/2 Test #2: tank_prints ......................   Passed    0.00 sec
50% tests passed, 1 tests failed out of 2
```

(`Subprocess aborted` means that the test program was ended by `abort`, so by an `assert`.) A full tank was suddenly a "wrong argument". The test names the line, and the exit status of `ctest` is not 0. So a script, or a computer that builds your project each night, notices it as well. Now undo the mistake in `level.c` again.

You must build before you test. `ctest` does not do that by itself. If you forget it, you test the old program. This is the same trap as with the forgotten object file.

```quiz
Q: A test program calls three functions, and prints `wrong result!` for one of them. Then it ends with `return 0`. What does CTest say?
- [ ] Failed, because of the text :: CTest does not read the text, unless you ask for it with `PASS_REGULAR_EXPRESSION` or `FAIL_REGULAR_EXPRESSION`.
- [x] Passed :: Yes. Only the exit status counts, and it is 0.
- [ ] It asks what the text means :: A tool that asks questions would be of no use at night.
why: A test must *say* that it has failed: with `assert`, or with an exit status other than 0.
```

## Presets: the note that the computer reads [Core]

Back to the long command from the beginning. All of it can be written into a file with the name `CMakePresets.json`, beside `CMakeLists.txt`. A **preset** is a complete set of settings with a name:

```json file=CMakePresets.json
{
  "version": 6,
  "configurePresets": [
    {
      "name": "debug",
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/build/debug",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug",
        "CMAKE_C_FLAGS": "-Wall -Wextra -fsanitize=address,undefined",
        "CMAKE_EXPORT_COMPILE_COMMANDS": "ON"
      }
    },
    {
      "name": "release",
      "inherits": "debug",
      "binaryDir": "${sourceDir}/build/release",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Release",
        "CMAKE_C_FLAGS": "-Wall -Wextra",
        "TANK_LIMIT": "95"
      }
    }
  ],
  "buildPresets": [
    { "name": "debug", "configurePreset": "debug" },
    { "name": "release", "configurePreset": "release" }
  ],
  "testPresets": [
    {
      "name": "debug",
      "configurePreset": "debug",
      "output": { "outputOnFailure": true }
    },
    { "name": "release", "configurePreset": "release" }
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

The format is called *JSON*. Many programs use it for settings. Curly brackets hold pairs of a name and a value, square brackets hold lists, and all texts stand in double quotes. Between two entries stands a comma, but *not* after the last one.

Read it from the outside to the inside:

- **`configurePresets`** are for step 1. You know everything in there: `generator` is `-G`, `binaryDir` is `-B`, and each line in `cacheVariables` is a `-D`. (`${sourceDir}` is the main folder of the project. `CMAKE_C_FLAGS` are additional options for GCC. In `CMakeLists.txt`, one should not set them. Here, it is right, because they belong to *this* way of building, and not to the project.)
- `"inherits": "debug"`: `release` takes over everything from `debug`, and changes only what is written here.
- **`buildPresets`** and **`testPresets`** say which configuration belongs to steps 2 and 3. `outputOnFailure` is the `--output-on-failure` from above.
- `"version": 6` is the version of the *format*. It needs CMake 3.25 or newer.
- **`workflowPresets`** put several steps in a row.

Now the commands are short, and the same for everybody:

```console setup="export CLICOLOR=0 CMAKE_BUILD_PARALLEL_LEVEL=1 ASAN_OPTIONS=detect_leaks=0" match="\"debug\"[\s\S]*\"release\"[\s\S]*100% tests passed"
$ cmake --list-presets
Available configure presets:

  "debug"
  "release"
$ cmake --preset debug > /dev/null
$ cmake --build --preset debug
[1/6] Building C object CMakeFiles/level.dir/level.c.o
[2/6] Linking C static library liblevel.a
[3/6] Building C object CMakeFiles/tank.dir/tank.c.o
[4/6] Building C object CMakeFiles/test_level.dir/test_level.c.o
[5/6] Linking C executable tank
[6/6] Linking C executable test_level
$ ctest --preset debug | tail -n 4

100% tests passed, 0 tests failed out of 2

Total Test time (real) =   0.01 sec
```

And even shorter, all three steps with one command:

```console continue match="100% tests passed"
$ cmake --workflow --preset debug | grep 'tests passed'
100% tests passed, 0 tests failed out of 2
```

```flow alt="CMakePresets.json contains the settings. cmake --preset debug configures. cmake --build --preset debug builds. ctest --preset debug tests. The workflow does all three. If one step fails, the workflow stops."
`cmake --workflow --preset debug` -> Configure: `cmake --preset debug` -> Build: `cmake --build --preset debug` -> Test: `ctest --preset debug` -> Everything passed? -yes-> Done [good]
Everything passed? -no-> The exit status is not 0 [bad]
```

`CMakePresets.json` belongs to the project, and goes into Git with it. For settings that concern only your own computer, there is a second file, `CMakeUserPresets.json`. It has the same format, and does *not* go into Git.

::: mental-model The settings of a sewing machine
A good sewing machine has buttons for jeans, for silk and for buttonholes. Behind each button, there are several settings at once: the length of the stitch, the tension of the thread, the speed. You could set all of them by hand each time. But whoever knows the right values has stored them once, and now everybody can sew jeans.

**Where this breaks down:** you can still turn a wheel after pressing the button, and the machine forgets it when it is switched off. CMake does not forget. If you type `cmake --preset debug -DTANK_LIMIT=50`, the 50 stays in the cache of this folder. (At the next `cmake --preset debug`, the values that are *in the preset* are set again. But `TANK_LIMIT` is not in the preset `debug`, so your 50 stays.)
:::

## Telling others how you translate [Core]

Your editor underlines `#include "level.h"` in red, and says that it cannot find the file. But the program builds! The reason is simple: the editor does not know your `-I` options. It has never read your `CMakeLists.txt`.

There is a common language for this, the file **`compile_commands.json`**. It contains, for each source file, the complete command. CMake writes it into the build folder if you set `CMAKE_EXPORT_COMPILE_COMMANDS` to `ON`. In our preset, this is already done:

```console setup="export CLICOLOR=0; cmake --preset debug > /dev/null"
$ grep -A 1 'command' build/debug/compile_commands.json | head -n 2 | cut -c 1-150
  "command": "/usr/bin/cc -I~/11-09-cmake-options-tests-presets -Wall -Wextra -fsanitize=address,undefined -g -std=c17 -o CM
  "file": "~/11-09-cmake-options-tests-presets/level.c",
```

Who reads this file?

- **Editors.** The program behind many editors is `clangd`. It understands C, and finds mistakes while you are typing. It looks for this file in the main folder and in a folder `build`. If yours is somewhere else, make a second name for it in the main folder: `ln -s build/debug/compile_commands.json .` (This is a *symbolic link*: a small file that only points to another one.)
- **Tools that examine your code**, such as `clang-tidy`. You will use it in [Static analysis](12-07-static-analysis.md).
- The CMake extension of VS Code gets this information directly from CMake, and also knows your presets. You then choose `debug` or `release` in the status bar at the bottom.

This file only works with `make` and Ninja. With Visual Studio as a generator, CMake does not write it.

::: in-firmware One project, several boards
In firmware, the same program often runs on several boards, with other pins and another memory size. A preset for each board is a good solution: `board-a`, `board-b`, and in addition `host` for the tests on the PC. Each one names its toolchain file ([11-10](11-10-cmake-beyond-your-computer.md)) and its settings. "Which options did we use for board B again?" is then no longer a question that only one colleague can answer.

The tests are built only in the preset `host`. The others contain `"BUILD_TESTING": "OFF"`. A computer that builds everything after each change (*continuous integration*) then calls all presets, one after the other.
:::

## Mistakes everyone makes [Core]

::: mistake The option is set, and the program does not know it
```cmake file=forgotten.cmake
cmake_minimum_required(VERSION 3.25)
project(tank LANGUAGES C)

option(TANK_GALLONS "Print US gallons in place of litres" OFF)

add_executable(tank tank.c level.c)
```

```console setup="export CLICOLOR=0; cp forgotten.cmake CMakeLists.txt"
$ cmake -S . -B build -DTANK_GALLONS=ON > /dev/null
$ cmake --build build > /dev/null && ./build/tank
1700 litres, 85 percent, limit 90: pump on
```

**What you see:** litres, although the option is `ON`. There is no message.

**Why:** `option` creates a variable of CMake. The preprocessor of C is another world. Nobody has handed the value over.

**Fixed:** `if(TANK_GALLONS)`, and in it `target_compile_definitions(tank PRIVATE TANK_GALLONS)`.

**How to avoid it:** two steps belong to each option: make it known, and hand it over. Then try it once with both values.
:::

::: mistake A misspelt -D
```console setup="export CLICOLOR=0"
$ cmake -S . -B build -DTANK_LIMTI=80 2>&1 | grep -A 4 'CMake Warning'
CMake Warning:
  Manually-specified variables were not used by the project:

    TANK_LIMTI
$ cmake --build build > /dev/null && ./build/tank
1700 litres, 85 percent, limit 90: pump on
```

**What you see:** the limit is still 90. But CMake has given a warning: "Manually-specified variables were not used by the project". It is easily overlooked, because it stands at the very end, after many harmless lines.

**Why:** for CMake, every name is allowed. It could be a variable that is only used under certain conditions. So it does not stop, but only tells you that nobody has asked for this name.

**Fixed:** `-DTANK_LIMIT=80`

**How to avoid it:** use presets. What is written down and works once does not get misspelt again.
:::

Some shorter ones:

- **`assert` in a test that is built as `Release`.** It tests nothing. `#undef NDEBUG` at the top of the test file.
- **`ctest` in the main folder.** `No tests were found!!!`. It must know the build folder: `--test-dir build`, or a preset.
- **`add_test` without `include(CTest)`.** Then the tests are not registered. The command must stand in the *main* `CMakeLists.txt`, before the tests.
- **A comma after the last entry** in the JSON file. CMake reports a "JSON Parse Error" with a line number.
- **`if(${TANK_GALLONS})`.** Write `if(TANK_GALLONS)`. `if` looks up the variable by itself. With `${...}`, `if` gets the *value*, and may take it for the name of yet another variable.

::: wondering
**Should a setting be an option of the build, or an option of the program (`--limit 80`)?** If the *user* should choose it: an option of the program, or a settings file. If it decides *which code* is in the program at all, such as support for a certain display: an option of the build. When in doubt, let the program decide while it is running. Each yes-or-no option of the build doubles the number of programs that you would have to test: with three of them, there are already eight.

**Do I need a special library for tests?** Not at the beginning. `assert` and CTest go a long way. In [Unit testing](12-05-unit-testing.md), you will learn what a test framework adds.

**Can I use presets with an older CMake?** They exist since 3.19, for building and testing since 3.20, and workflows since 3.25. The number behind `"version"` belongs to that: 6 means 3.25.
:::

## More about tests [Deeper]

**Choosing tests.** `ctest -R level` runs only the tests whose name contains `level`, and `ctest -E slow` all except those with `slow`. `ctest -N` only lists them. With `ctest --rerun-failed`, you repeat those that have failed the last time. This is the one that you will use most often.

**In parallel.** `ctest -j 8` runs up to eight tests at the same time. Then two tests must not write into the same file.

**Properties.** Besides the pattern for the output, there are others:

```
set_tests_properties(refuses_text PROPERTIES WILL_FAIL ON)
set_tests_properties(level PROPERTIES TIMEOUT 5)
```

(`refuses_text` stands for a test of yours.) `WILL_FAIL` turns the result around. It is for tests that check whether the program refuses something. `TIMEOUT` ends a test after so many seconds, in case it hangs. Without it, CTest waits 25 minutes.

**Arguments.** `COMMAND` can also contain arguments. If `tank` had an option `--size`, you could write: `add_test(NAME twice COMMAND tank --size 4000)`.

**Settings in a header.** With many settings, the commands become long. Then one lets CMake write a header file. You write a template, `config.h.in`, with lines such as `#define TANK_LIMIT @TANK_LIMIT@` and `#cmakedefine TANK_GALLONS`. The command `configure_file(config.h.in config.h)` puts in the values, and writes the result into the build folder. This has a second advantage: if you change a setting, only the files that include this header are translated again.

## The exact rules [Expert]

- `option` does nothing if a normal variable with this name exists already (policy CMP0077, since 3.13). So a project that contains yours can set its options with `set`.
- For `set(... CACHE ...)`, the value in the file is used only if the entry is not in the cache yet. With `FORCE` at the end, it overwrites it each time, and then nobody can choose any more.
- `-DNAME=value` without a type creates an entry of the type `UNINITIALIZED`. Its type is added when `option` or `set(... CACHE TYPE ...)` is reached.
- For `if(X)`, these values count as false: `0`, `OFF`, `NO`, `FALSE`, `N`, `IGNORE`, `NOTFOUND`, an empty text, and everything that ends in `-NOTFOUND`.
- `target_compile_definitions(t PRIVATE $<$<CONFIG:Debug>:TRACE>)` is a *generator expression*. It is evaluated only when the build files are written, and holds here only for `Debug`. It also works with Visual Studio, where one folder contains all build types.
- `enable_testing()` is a part of `include(CTest)`. By itself, it is enough if you do not need the option `BUILD_TESTING`.

## Exercises [Core]

Save your answers in `my-work/11-09/`, and check them from there with
`python3 ../../tools/try.py 11-09 1`.

::: exercise 1 Predict, then change
This program decides like `if()` in CMake whether a value counts as true. What does it print?

```c file=ex1-start.c
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static bool is_true(const char *value)
{
    static const char *const no[] = {"0", "OFF", "NO", "FALSE", "N", ""};

    for (size_t i = 0; i < sizeof no / sizeof no[0]; i++) {
        if (strcmp(value, no[i]) == 0) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    const char *values[] = {"ON", "OFF", "off", "2"};

    for (int i = 0; i < 4; i++) {
        printf("%s: %s\n", values[i], is_true(values[i]) ? "true" : "false");
    }
    return 0;
}
```

```output for=ex1-start.c predict
ON: true
OFF: false
off: true
2: true
```

In the real CMake, capital and small letters make no difference here: `off` is false, too. In addition, everything that ends in `-NOTFOUND` is false. Save the program as `ex1.c`, and add both. (The ending may be checked with capital letters only.) In `main`, replace the four values by `ON`, `off`, `No` and `png-NOTFOUND`. Then it should print:

```
ON: true
off: false
No: false
png-NOTFOUND: false
```

::: hint
Write a function `same_word` that compares two texts character by character with `toupper`. Do not forget the `(unsigned char)`.
:::

::: hint
For the ending: `text + length - end_length` points to the last characters. Compare them with `strcmp`, but only if the text is long enough.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* Compares without regard to capital and small letters. */
static bool same_word(const char *a, const char *b)
{
    while (*a != '\0' && toupper((unsigned char)*a) == toupper((unsigned char)*b)) {
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static bool ends_with(const char *text, const char *end)
{
    size_t length = strlen(text);
    size_t end_length = strlen(end);

    return length >= end_length
        && strcmp(text + length - end_length, end) == 0;
}

static bool is_true(const char *value)
{
    static const char *const no[] = {"0", "OFF", "NO", "FALSE", "N", ""};

    for (size_t i = 0; i < sizeof no / sizeof no[0]; i++) {
        if (same_word(value, no[i])) {
            return false;
        }
    }
    return !ends_with(value, "-NOTFOUND");
}

int main(void)
{
    const char *values[] = {"ON", "off", "No", "png-NOTFOUND"};

    for (int i = 0; i < 4; i++) {
        printf("%s: %s\n", values[i], is_true(values[i]) ? "true" : "false");
    }
    return 0;
}
```

```output for=ex1.c
ON: true
off: false
No: false
png-NOTFOUND: false
```

The ending `-NOTFOUND` comes from commands that look for something, such as `find_library`. If they find nothing, they store `NAME-NOTFOUND`, and `if(NAME)` is then false.
:::
:::

::: exercise 2 Complete the test runner
This program does what CTest does, only with functions in place of programs. A test hands back 0 if it has passed. Complete `run_all`. For each test, it prints its number, its name and the result. At the end, it prints a line with the total, and hands back the number of failures. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>
#include <string.h>

struct test {
    const char *name;
    int (*run)(void);
};

static int test_length(void)
{
    return strlen("four") == 4 ? 0 : 1;
}

static int test_order(void)
{
    return strcmp("Zebra", "apple") > 0 ? 0 : 1;    /* wrong on purpose */
}

static int test_search(void)
{
    return strchr("tank", 'x') == NULL ? 0 : 1;
}

static int run_all(const struct test *tests, int count)
{
    /* your code here */
    return 0;
}

int main(void)
{
    static const struct test tests[] = {
        {"length", test_length},
        {"order", test_order},
        {"search", test_search},
    };
    int failures = run_all(tests, 3);

    printf("exit status %d\n", failures == 0 ? 0 : 8);
    return 0;
}
```

It should print:

```
1/3 length: Passed
2/3 order: Failed
3/3 search: Passed
66% tests passed, 1 tests failed out of 3
exit status 8
```

::: hint
`tests[i].run()` calls the function behind the pointer.
:::

::: hint
The percentage is a whole number, rounded down: `passed * 100 / count`.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

struct test {
    const char *name;
    int (*run)(void);
};

static int test_length(void)
{
    return strlen("four") == 4 ? 0 : 1;
}

static int test_order(void)
{
    return strcmp("Zebra", "apple") > 0 ? 0 : 1;    /* wrong on purpose */
}

static int test_search(void)
{
    return strchr("tank", 'x') == NULL ? 0 : 1;
}

static int run_all(const struct test *tests, int count)
{
    int failures = 0;

    for (int i = 0; i < count; i++) {
        int result = tests[i].run();

        printf("%d/%d %s: %s\n", i + 1, count, tests[i].name,
               result == 0 ? "Passed" : "Failed");
        if (result != 0) {
            failures++;
        }
    }
    if (count > 0) {
        printf("%d%% tests passed, %d tests failed out of %d\n",
               (count - failures) * 100 / count, failures, count);
    }
    return failures;
}

int main(void)
{
    static const struct test tests[] = {
        {"length", test_length},
        {"order", test_order},
        {"search", test_search},
    };
    int failures = run_all(tests, 3);

    printf("exit status %d\n", failures == 0 ? 0 : 8);
    return 0;
}
```

```output for=ex2.c
1/3 length: Passed
2/3 order: Failed
3/3 search: Passed
66% tests passed, 1 tests failed out of 3
exit status 8
```

The real CTest also ends with 8 if a test has failed. It starts each test as a *program of its own*. So a crash in one test does not stop the others, which is a great advantage over our version.
:::
:::

::: exercise 3 A test that never fails
This test program is meant to check `clamp`, which limits a value to the range from 0 to 100. The function contains a mistake. But CTest reports `Passed`. The script translates it with `-DNDEBUG`, as in a release build. Repair the *test* first, so that it really tests. Then it will show you the mistake in the function. Repair that as well. Save it as `ex3.c`. In the end, it should print:

```
testing clamp
5 checks passed
```

```c file=ex3-starter.c starter flags="-DNDEBUG"
#include <assert.h>
#include <stdio.h>

static int clamp(int x)
{
    if (x < 0) {
        return 0;
    }
    if (x > 100) {
        return x;
    }
    return x;
}

int main(void)
{
    int checks = 0;

    printf("testing clamp\n");
    assert(clamp(-5) == 0 && ++checks);
    assert(clamp(0) == 0 && ++checks);
    assert(clamp(50) == 50 && ++checks);
    assert(clamp(100) == 100 && ++checks);
    assert(clamp(101) == 100 && ++checks);
    printf("%d checks passed\n", checks);
    return 0;
}
```

::: hint
The program prints `0 checks passed`. So where have the lines with `assert` gone?
:::

::: hint
Put `#undef NDEBUG` in front of `#include <assert.h>`. The counting works then. But it would disappear again if somebody removed this line. So better count outside of the `assert`, for example with a table of cases and a loop.
:::

::: solution
```c file=ex3.c flags="-DNDEBUG -Wshadow -Wconversion"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>

static int clamp(int x)
{
    if (x < 0) {
        return 0;
    }
    if (x > 100) {
        return 100;
    }
    return x;
}

int main(void)
{
    static const struct {
        int input;
        int expected;
    } cases[] = {{-5, 0}, {0, 0}, {50, 50}, {100, 100}, {101, 100}};
    int count = (int)(sizeof cases / sizeof cases[0]);

    printf("testing clamp\n");
    for (int i = 0; i < count; i++) {
        assert(clamp(cases[i].input) == cases[i].expected);
    }
    printf("%d checks passed\n", count);
    return 0;
}
```

```output for=ex3.c
testing clamp
5 checks passed
```

A test that cannot fail is worse than none, because one relies on it. So whenever you write a new test, see it fail once: put a mistake into the function on purpose, and start the test. Then take the mistake out again.
:::
:::

::: exercise 4 From an empty file
Write a program with a setting, a test and a preset. The program prints a bar for a value from 0 to 100. Its width is a setting of the build, `BAR_WIDTH`, normally 20.

1. `bar.h` and `bar.c`: `void make_bar(char *out, int width, int percent)` writes exactly `width` characters into `out`, `#` for the filled part, rounded down, and `.` for the rest, and then the end mark. Values below 0 count as 0, and above 100 as 100. `out` must have room for `width + 1` characters.
2. `main.c`: prints the bars for 0, 33 and 100 percent, each between square brackets.
3. `test_bar.c`: a test with `assert`.
4. `CMakeLists.txt` with a setting `BAR_WIDTH` in the cache, and with the test.
5. `CMakePresets.json` with one preset `debug`, for configuring, building and testing.

```
[....................]
[######..............]
[####################]
```

Make the project in a folder of its own. For the script, copy `main.c`, `bar.c` and `bar.h` into `my-work/11-09/ex4/`.

::: hint
How many characters are filled? `width * percent / 100`.
:::

::: hint
Take `CMakeLists.txt` and `CMakePresets.json` of this chapter, and remove everything that you do not need. A workflow is not asked for.
:::

::: solution
`bar.h`:

```c file=ex4-bar.h
#ifndef BAR_H
#define BAR_H

/* Writes width characters and the end mark into out. */
void make_bar(char *out, int width, int percent);

#endif
```

`bar.c`:

```c file=ex4-bar.c part
#include "ex4-bar.h"

void make_bar(char *out, int width, int percent)
{
    if (percent < 0) {
        percent = 0;
    } else if (percent > 100) {
        percent = 100;
    }

    int filled = width * percent / 100;

    for (int i = 0; i < width; i++) {
        out[i] = i < filled ? '#' : '.';
    }
    out[width] = '\0';
}
```

`main.c`:

```c file=ex4.c with="ex4-bar.c" flags="-Wshadow -Wconversion"
#include <stdio.h>

#include "ex4-bar.h"

#ifndef BAR_WIDTH
#define BAR_WIDTH 20
#endif

int main(void)
{
    const int values[] = {0, 33, 100};
    char bar[BAR_WIDTH + 1] = "";

    for (int i = 0; i < 3; i++) {
        make_bar(bar, BAR_WIDTH, values[i]);
        printf("[%s]\n", bar);
    }
    return 0;
}
```

```output for=ex4.c
[....................]
[######..............]
[####################]
```

`test_bar.c`:

```c file=ex4-test.c with="ex4-bar.c" quiet
#undef NDEBUG
#include <assert.h>
#include <string.h>

#include "ex4-bar.h"

int main(void)
{
    char bar[11] = "";

    make_bar(bar, 10, 0);
    assert(strcmp(bar, "..........") == 0);
    make_bar(bar, 10, 39);
    assert(strcmp(bar, "###.......") == 0);
    make_bar(bar, 10, 250);
    assert(strcmp(bar, "##########") == 0);
    make_bar(bar, 10, -3);
    assert(strcmp(bar, "..........") == 0);
    return 0;
}
```

`CMakeLists.txt`:

```cmake file=ex4.cmake
cmake_minimum_required(VERSION 3.25)
project(bar LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

set(BAR_WIDTH 20 CACHE STRING "Width of the bar in characters")

add_library(bar ex4-bar.c)
target_include_directories(bar PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(ex4 ex4.c)
target_link_libraries(ex4 PRIVATE bar)
target_compile_definitions(ex4 PRIVATE BAR_WIDTH=${BAR_WIDTH})

include(CTest)
if(BUILD_TESTING)
    add_executable(test_bar ex4-test.c)
    target_link_libraries(test_bar PRIVATE bar)
    add_test(NAME bar COMMAND test_bar)
endif()
```

`CMakePresets.json`:

```json file=ex4.json
{
  "version": 6,
  "configurePresets": [
    {
      "name": "debug",
      "binaryDir": "${sourceDir}/build/debug",
      "cacheVariables": { "CMAKE_BUILD_TYPE": "Debug" }
    }
  ],
  "buildPresets": [ { "name": "debug", "configurePreset": "debug" } ],
  "testPresets": [ { "name": "debug", "configurePreset": "debug" } ]
}
```

```console setup="export CLICOLOR=0; cp ex4.cmake CMakeLists.txt; cp ex4.json CMakePresets.json"
$ cmake --preset debug -DBAR_WIDTH=8 > /dev/null
$ cmake --build --preset debug > /dev/null && ./build/debug/ex4
[........]
[##......]
[########]
$ ctest --preset debug | grep 'tests passed'
100% tests passed, 0 tests failed out of 1
```
:::
:::

::: challenge 5 Your own configure_file
Many projects let CMake write a header with all settings. Write `ex5.c`, which does this work. It reads from the standard input: first the settings, then a line with `---`, and then the template:

```
TANK_LIMIT=80
TANK_GALLONS=OFF
TANK_NAME=garden
---
#define LIMIT @TANK_LIMIT@
#define TITLE "tank @TANK_NAME@, limit @TANK_LIMIT@"
#cmakedefine TANK_GALLONS
#cmakedefine TANK_LIMIT
mail: me@example
```

The output:

```
#define LIMIT 80
#define TITLE "tank garden, limit 80"
/* #undef TANK_GALLONS */
#define TANK_LIMIT
mail: me@example
```

- `@NAME@` is replaced by the value. For an unknown name, nothing is put in its place. A name consists of letters, digits and `_`. If an `@` is not the beginning of `@NAME@`, it stays as it is.
- A line `#cmakedefine NAME` becomes `#define NAME`, or `/* #undef NAME */` if the value is false. The values from exercise 1 count as false (written exactly like that), and so does an unknown name.
- At most 50 settings. Names have at most 39 characters, values at most 99, and lines at most 299.

::: hint
A structure with a name and a value, and a function `find(name)` that hands back the value or `NULL`.
:::

::: hint
At an `@`: `strspn` with all allowed characters measures the name behind it. Is the length at least 1, and is the next character an `@`? Then replace, and go on behind it.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="TANK_LIMIT=80\nTANK_GALLONS=OFF\nTANK_NAME=garden\n---\n#define LIMIT @TANK_LIMIT@\n#define TITLE \"tank @TANK_NAME@, limit @TANK_LIMIT@\"\n#cmakedefine TANK_GALLONS\n#cmakedefine TANK_LIMIT\nmail: me@example\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_SETTINGS 50

struct setting {
    char name[40];
    char value[100];
};

static struct setting settings[MAX_SETTINGS];
static int setting_count = 0;

/* The value of the name with this length, or NULL. */
static const char *find(const char *name, size_t length)
{
    for (int i = 0; i < setting_count; i++) {
        if (strlen(settings[i].name) == length
            && strncmp(settings[i].name, name, length) == 0) {
            return settings[i].value;
        }
    }
    return NULL;
}

static bool is_true(const char *value)
{
    static const char *const no[] = {"0", "OFF", "NO", "FALSE", "N", ""};

    if (value == NULL) {
        return false;
    }
    for (size_t i = 0; i < sizeof no / sizeof no[0]; i++) {
        if (strcmp(value, no[i]) == 0) {
            return false;
        }
    }
    return true;
}

static void read_settings(void)
{
    char line[300] = "";

    while (fgets(line, sizeof line, stdin) != NULL
           && strcmp(line, "---\n") != 0) {
        struct setting new_one = {"", ""};

        /* An empty value gives 1, and value stays empty. */
        if (sscanf(line, "%39[^=]=%99[^\n]", new_one.name, new_one.value) >= 1
            && strchr(line, '=') != NULL && setting_count < MAX_SETTINGS) {
            settings[setting_count] = new_one;
            setting_count++;
        }
    }
}

static void fill_in(const char *line)
{
    static const char allowed[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                  "abcdefghijklmnopqrstuvwxyz0123456789_";

    while (*line != '\0') {
        if (*line == '@') {
            size_t length = strspn(line + 1, allowed);

            if (length > 0 && line[1 + length] == '@') {
                const char *value = find(line + 1, length);

                printf("%s", value == NULL ? "" : value);
                line += length + 2;
                continue;
            }
        }
        putchar(*line);
        line++;
    }
}

int main(void)
{
    char line[300] = "";

    read_settings();
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[40] = "";

        if (sscanf(line, "#cmakedefine %39s", name) == 1) {
            if (is_true(find(name, strlen(name)))) {
                printf("#define %s\n", name);
            } else {
                printf("/* #undef %s */\n", name);
            }
        } else {
            fill_in(line);
        }
    }
    return 0;
}
```

```output for=ex5.c
TANK_LIMIT=80
TANK_GALLONS=OFF
TANK_NAME=garden
---
#define LIMIT @TANK_LIMIT@
#define LIMIT 80
#define TITLE "tank @TANK_NAME@, limit @TANK_LIMIT@"
#define TITLE "tank garden, limit 80"
#cmakedefine TANK_GALLONS
/* #undef TANK_GALLONS */
#cmakedefine TANK_LIMIT
#define TANK_LIMIT
mail: me@example
mail: me@example
```

```output for=ex5.c input="EMPTY=\n---\n[@EMPTY@][@NOBODY@] @@ @a b@\n#cmakedefine EMPTY\n"
EMPTY=
---
[@EMPTY@][@NOBODY@] @@ @a b@
[][] @@ @a b@
#cmakedefine EMPTY
/* #undef EMPTY */
```

The line `/* #undef NAME */` has a purpose: whoever reads the finished header sees that there is such a setting, and that it is switched off.
:::
:::

## Quiz [Core]

```quiz
Q: `option(WITH_SOUND "Play sounds" ON)` stands in `CMakeLists.txt`. In your C file, `#ifdef WITH_SOUND` is always false. Why?
- [ ] `option` works only with `OFF` :: Both values are possible.
- [x] The value was not handed over with `target_compile_definitions` :: Yes. A variable of CMake is not a macro of C.
- [ ] `#ifdef` does not work together with CMake :: It works as always, if the macro arrives.
why: Make it known, and hand it over: two steps.

Q: How does CTest recognise that a test has passed?
- [x] By the exit status 0 :: Yes. Or by a pattern in the output, if you ask for it.
- [ ] By the word "passed" in the output :: CTest does not look for this.
- [ ] By the fact that the program was built :: Then only the compiler would be tested.
why: An `assert` that fails ends the program with a signal, and this is not 0.

Q: You change the start value of `set(TANK_LIMIT 90 CACHE STRING "...")` to 95. In your old build folder, the limit stays at 90. Why?
- [ ] You must first delete the object files :: The macro comes from CMake, and it still gives 90.
- [ ] `CACHE` values can never be changed :: They can, with `-DTANK_LIMIT=95`.
- [x] The old value is in `CMakeCache.txt`, and it wins over the file :: Yes. The value in the file counts only for a new folder.
why: Set it with `-D`, or delete the folder.

Q: What is `compile_commands.json` for?
- [ ] CMake reads it at the next build :: CMake writes it.
- [x] Editors and tools find out from it how each file is translated :: Yes: with which folders, macros and which version of C.
- [ ] It contains the presets :: These are in `CMakePresets.json`.
why: Without it, an editor often marks correct `#include` lines as wrong.

Q: Which file should *not* go into Git?
- [ ] `CMakePresets.json` :: This one is for everybody.
- [ ] `CMakeLists.txt` :: Without it, nobody can build the project.
- [x] `CMakeUserPresets.json` :: Yes. It is for the settings of your own computer.
why: And of course not the folder `build` either.
```

## Summary [Core]

::: summary
- `option` and `set(... CACHE ...)` make a setting known. `target_compile_definitions` hands it over to C.
- The cache remembers. A changed start value has no effect in an old folder.
- For CTest, a test is a program, and 0 means passed. `#undef NDEBUG` at the top of each test with `assert`.
- See each new test fail once.
- Presets are complete configurations with a name, in a file of the project.
- `compile_commands.json` tells editors and tools how your files are translated.

| To do this | Write this |
|---|---|
| yes or no | `option(TANK_GALLONS "Print gallons" OFF)` |
| a value | `set(TANK_LIMIT 90 CACHE STRING "Limit")` |
| which settings are there? | `cmake -S . -B build -LH` |
| register a test | `include(CTest)`, then `add_test(NAME x COMMAND y)` |
| run tests | `ctest --test-dir build --output-on-failure` |
| only those that failed | `ctest --test-dir build --rerun-failed` |
| with presets | `cmake --preset debug`, `cmake --build --preset debug`, `ctest --preset debug` |
| all at once | `cmake --workflow --preset debug` |
| for editors | `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` |
:::

Up to now, your program has never left its build folder, and has only been built for the computer on which you are sitting. In the next chapter, it goes out into the world: onto a chip, into the system folders, and into the projects of other people.
