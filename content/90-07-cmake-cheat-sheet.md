# CMake cheat sheet

The parts of CMake that you need for nearly every project. Explained from [CMake first steps](11-07-cmake-first-steps.md) to [CMake beyond your computer](11-10-cmake-beyond-your-computer.md).

## On the command line [Core]

| To do this | Write this |
|---|---|
| set up a build folder | `cmake -B build` |
| build | `cmake --build build` |
| build with several processors | `cmake --build build -j` |
| run the tests | `ctest --test-dir build --output-on-failure` |
| only some tests | `ctest --test-dir build -R name` |
| see the real commands | `cmake --build build --verbose` |
| set an option | `cmake -B build -D NAME=VALUE` |
| for finding mistakes, or finished | `-D CMAKE_BUILD_TYPE=Debug`, or `Release`, `RelWithDebInfo`, `MinSizeRel` |
| use Ninja | `cmake -B build -G Ninja` |
| for a chip | `cmake -B build-chip --toolchain cortex-m3.cmake`, always with a new folder |
| begin completely new | `cmake --fresh -B build` (from version 3.24), or delete the folder `build` |
| list the options | `cmake -B build -LH` |
| install | `cmake --install build --prefix folder` |
| with presets | `cmake --preset debug`, `cmake --build --preset debug`, `ctest --preset debug` |
| all steps of a preset | `cmake --workflow --preset name` (from version 3.25) |

## A complete small project [Core]

```cmake file=CMakeLists.txt
cmake_minimum_required(VERSION 3.21)
project(average VERSION 1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)                     # -std=c17 and not gnu17
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)           # for the editor

add_compile_options(-Wall -Wextra -Wpedantic)
option(SANITIZE "Build with sanitizers" OFF)
if(SANITIZE)
    add_compile_options(-fsanitize=address,undefined)
    add_link_options(-fsanitize=address,undefined)
endif()

add_library(stats STATIC stats.c)               # everything except main
target_include_directories(stats PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stats PUBLIC m)           # the library of math.h

add_executable(average main.c)
target_link_libraries(average PRIVATE stats)

enable_testing()
add_executable(test-stats test-stats.c)
target_link_libraries(test-stats PRIVATE stats)
add_test(NAME stats COMMAND test-stats)
```

```c file=stats.h
#ifndef STATS_H
#define STATS_H

/* The average of count values. count must be larger than 0. */
double stats_average(const double *values, int count);

#endif
```

```c file=stats.c part
#include "stats.h"

double stats_average(const double *values, int count)
{
    double sum = 0.0;

    for (int i = 0; i < count; i++) {
        sum += values[i];
    }
    return sum / count;
}
```

```c file=main.c with="stats.c"
#include <stdio.h>

#include "stats.h"

int main(void)
{
    const double values[] = {1.0, 2.0, 6.0};

    printf("average %.1f\n", stats_average(values, 3));
    return 0;
}
```

```output for=main.c
average 3.0
```

```c file=test-stats.c with="stats.c" quiet
#undef NDEBUG
#include <assert.h>

#include "stats.h"

int main(void)
{
    const double values[] = {2.0, 4.0};

    assert(stats_average(values, 2) == 3.0);
    assert(stats_average(values, 1) == 2.0);
    return 0;
}
```

```console setup="export CLICOLOR=0" match="average 3.0[\s\S]*100% tests passed"
$ cmake -B build -D SANITIZE=ON > /dev/null
$ cmake --build build > /dev/null
$ ./build/average
average 3.0
$ ctest --test-dir build | grep passed,
100% tests passed, 0 tests failed out of 1
```

## Commands in CMakeLists.txt [Core]

| Command | Meaning |
|---|---|
| `add_executable(name a.c b.c)` | a program |
| `add_library(name STATIC a.c)` | a library. `SHARED`, `OBJECT`, or `INTERFACE` for headers only |
| `target_link_libraries(name PRIVATE lib)` | needs this library |
| `target_include_directories(name PUBLIC folder)` | headers are here |
| `target_compile_definitions(name PRIVATE DEBUG=1)` | like `-D` |
| `target_compile_options(name PRIVATE -Wshadow)` | other options |
| `target_compile_features(name PUBLIC c_std_17)` | at least this standard |
| `set_target_properties(name PROPERTIES SUFFIX .elf)` | special settings |
| `add_subdirectory(folder)` | go on with the `CMakeLists.txt` there |
| `add_test(NAME n COMMAND name args)` | a test for `ctest` |
| `find_package(Threads REQUIRED)` | look for something that is installed. Then link `Threads::Threads` |
| `option(NAME "text" OFF)` | a switch for the user |
| `set(NAME value)`, `${NAME}` | a variable, and its use |
| `message(STATUS "text")` | print something while setting up |
| `configure_file(version.h.in version.h)` | writes a header into the build folder. `@PROJECT_VERSION@` in it is replaced. Add `${CMAKE_CURRENT_BINARY_DIR}` to the include folders |
| `add_custom_command(TARGET name POST_BUILD COMMAND ...)` | do something after building, for example `objcopy` |

**PRIVATE, PUBLIC, INTERFACE:** only I need it. I need it, and so does everybody who uses me. Only the others need it.

## Conditions and loops [Core]

```cmake
if(CMAKE_CROSSCOMPILING)          # for a chip
elseif(CMAKE_BUILD_TYPE STREQUAL "Debug")
else()
endif()

foreach(name ring alarm command)
    add_executable(test-${name} test-${name}.c)
endforeach()
```

Useful variables: `CMAKE_CURRENT_SOURCE_DIR` (the folder of this file), `CMAKE_CURRENT_BINARY_DIR` (its place in the build folder), `PROJECT_VERSION`, `CMAKE_C_COMPILER_ID` (`GNU`, `Clang`, `MSVC`).

## A toolchain file for a Cortex-M [Core]

```cmake
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m3 -mthumb -ffunction-sections -fdata-sections")
```

This describes only the compiler. The program itself also needs a linker script and startup code:

```cmake
target_link_options(firmware PRIVATE -nostartfiles --specs=nano.specs --specs=nosys.specs
    -T ${CMAKE_CURRENT_SOURCE_DIR}/chip.ld -Wl,--gc-sections)
```

A complete project for the PC *and* the chip, with presets, is in [The finished device](21-01-the-finished-device.md).

## When it does not work [Core]

| Problem | Try |
|---|---|
| an old setting stays | `cmake --fresh -B build` |
| a new file is not built | it is missing in `add_executable` or `add_library` |
| `undefined reference` | `target_link_libraries` is missing |
| a header is not found | `target_include_directories`, with `PUBLIC` at the library |
| `No tests were found!!!` | `enable_testing()` is missing in the topmost file |
| tests always pass in `Release` | `assert` is switched off by `NDEBUG`. Write `#undef NDEBUG` in the tests |
