# CMake beyond your computer

Here is one small project. It is built twice, with the same `CMakeLists.txt`:

```console needs="arm-none-eabi-gcc" setup="export CLICOLOR=0; mkdir include; mv checksum.h include"
$ cmake -S . -B build/pc > /dev/null
$ cmake --build build/pc > /dev/null
$ cmake -S . -B build/chip --toolchain cortex-m3.cmake > /dev/null
$ cmake --build build/chip > /dev/null 2>&1
$ file -b build/pc/sum | cut -d, -f 1-2
ELF 64-bit LSB pie executable, x86-64
$ file -b build/chip/sum | cut -d, -f 1-2
ELF 32-bit LSB executable, ARM
```

The first program runs on the PC, and the second one on an Arm processor, for example in a small device. (`> /dev/null 2>&1` hides the messages, because the small Arm library gives some harmless warnings, as in [11-03](11-03-gcc-linking-and-size.md).) Not a single line of the project was changed for that. The difference is in one file with five lines, `cortex-m3.cmake`.

Until now, your programs have never left the folder in which they were built. This chapter opens three doors. Through the first, a program goes to another processor. Through the second, it goes into the folders of a system, where everybody can use it. And through the third, the work of other people comes into *your* project, by itself, from the internet. The third door needs a lock.

::: goals
- Write a toolchain file, and build for another processor with it
- Install a program and a library, and find them again with `find_package`
- Fetch a library with `FetchContent`, in such a way that you always get the same one
- Read the most common error messages of CMake
:::

## The project [Core]

A checksum is a small number that is calculated from many bytes. If one byte changes on the way, the number is most probably a different one. You know this from [Saving data that travels](09-19-saving-data-that-travels.md). Here, it is simply the sum of all bytes, of which we keep the lowest 8 bits.

```c file=checksum.h
#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <stddef.h>
#include <stdint.h>

/* The lowest 8 bits of the sum of all bytes. */
uint8_t checksum(const uint8_t *bytes, size_t count);

#endif
```

```c file=checksum.c part
#include "checksum.h"

uint8_t checksum(const uint8_t *bytes, size_t count)
{
    unsigned sum = 0;

    for (size_t i = 0; i < count; i++) {
        sum += bytes[i];
    }
    return (uint8_t)(sum & 0xFFu);
}
```

```c file=sum.c with="checksum.c"
#include <stdio.h>

#include "checksum.h"

int main(void)
{
    static const uint8_t message[] = {0x48, 0x65, 0x6C, 0x6C, 0x6F};

    printf("checksum 0x%02X\n", (unsigned)checksum(message, sizeof message));
    return 0;
}
```

```output for=sum.c
checksum 0xF4
```

And the whole description. You know the first half. The second half, from `install` on, is the topic of the second section:

```cmake file=CMakeLists.txt
cmake_minimum_required(VERSION 3.21)
project(checksum VERSION 1.2.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(checksum checksum.c)
add_library(checksum::checksum ALIAS checksum)
target_include_directories(checksum PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)

add_executable(sum sum.c)
target_link_libraries(sum PRIVATE checksum)

install(TARGETS checksum sum EXPORT checksum-targets)
install(DIRECTORY include/ DESTINATION include)
install(EXPORT checksum-targets
    NAMESPACE checksum::
    FILE checksum-config.cmake
    DESTINATION lib/cmake/checksum)
```

(The header lies in the folder `include`, and the two `.c` files beside `CMakeLists.txt`.)

## Door 1: another processor [Core]

You know the options for a Cortex-M3 from [GCC security and target flags](11-04-gcc-security-and-target-flags.md). Where should they stand? Not in `CMakeLists.txt`, because this describes the *project*. The processor is a property of the *build*, just like `Debug` and `Release`. So they get a file of their own, a **toolchain file**. (A *toolchain* is the set of tools that work together: compiler, assembler, linker, libraries.)

```cmake file=cortex-m3.cmake
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m3 -mthumb -ffunction-sections -fdata-sections")
set(CMAKE_EXE_LINKER_FLAGS_INIT "--specs=nano.specs --specs=nosys.specs -Wl,--gc-sections")
```

- **`CMAKE_SYSTEM_NAME Generic`**: for which operating system? `Generic` means: for none. As soon as this variable is set, CMake knows that it is cross-compiling, so building for another computer. Then it does not look for programs that it would have to run here.
- **`CMAKE_SYSTEM_PROCESSOR arm`**: the kind of processor. This is only for information. A project can ask for it with `if`.
- **`CMAKE_C_COMPILER`**: which compiler.
- **`CMAKE_C_FLAGS_INIT`** and **`CMAKE_EXE_LINKER_FLAGS_INIT`**: options for each translation, and for linking each program. `INIT` means that they are the start values. Whatever is chosen elsewhere is added to them.

You name the file in step 1, with `--toolchain`, and only the first time for a new folder. The rest you have seen at the beginning of the chapter. How large has the program become?

```console needs="arm-none-eabi-gcc" setup="export CLICOLOR=0; mkdir include; mv checksum.h include"
$ cmake -S . -B build/chip --toolchain cortex-m3.cmake -DCMAKE_BUILD_TYPE=MinSizeRel > /dev/null
$ cmake --build build/chip > /dev/null 2>&1
$ arm-none-eabi-size build/chip/sum
   text	   data	    bss	    dec	    hex	filename
   7169	    100	    504	   7773	   1e5d	build/chip/sum
$ ./build/chip/sum
bash: line 9: ./build/chip/sum: cannot execute binary file: Exec format error
```

Of course, the PC cannot run this program. It does not understand the instructions of the other processor. From Part 16 on, you will start such programs in QEMU, a program that imitates an Arm board.

### The test program that cannot be linked

In step 1, CMake builds a tiny program, to see whether the compiler works. For a chip, this often fails, because no program can be linked without start code. This happens if you leave out the last line of our toolchain file:

```console needs="arm-none-eabi-gcc" setup="export CLICOLOR=0; mkdir include; mv checksum.h include; grep -v EXE_LINKER cortex-m3.cmake > no-specs.cmake"
$ cmake -S . -B build --toolchain no-specs.cmake 2>&1 | grep -A 5 'CMake Error'
CMake Error at /usr/share/cmake-4.2/Modules/CMakeTestCCompiler.cmake:67 (message):
  The C compiler

    "/usr/bin/arm-none-eabi-gcc"

  is not able to compile a simple test program.
```

"The C compiler is not able to compile a simple test program" sounds as if the compiler were broken. It is not. Further down in the message, you find the real reason, `undefined reference to '_exit'`: the *linking* has failed. For firmware with your own start code, you tell CMake that it should not link its test, but only make a library from it. This line belongs in the toolchain file:

`set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)`

Ours does not need it, because `nosys.specs` provides start code.

You will find this line in very many toolchain files for chips. Now you know why.

```quiz
Q: Why do the options `-mcpu=cortex-m3 -mthumb` not belong in `target_compile_options` in `CMakeLists.txt`?
- [ ] CMake does not allow `-m` options there :: It allows any option.
- [x] They belong to the processor, and not to the project. With them, the project could no longer be built for the PC, for example for tests :: Yes. A toolchain file can be exchanged.
- [ ] They would be too late there :: They would arrive at the compiler.
why: What the project *is* stands in `CMakeLists.txt`. How it is built *this time* stands in presets and toolchain files.
```

## Door 2: install [Core]

The folder `build` is a workshop. Object files, notes and half-finished things lie about there. If somebody else should use your library, they need only three things: the header, the finished library, and a description of how to use it. To put these into the right places is called **installing**.

On Linux, these places are the same everywhere. There is one main folder, the **prefix**. Below it, there are always the same subfolders:

| Folder | What is in it |
|---|---|
| `bin` | programs |
| `include` | headers |
| `lib` | libraries |
| `lib/cmake/NAME` | the description for CMake |

If you do not name a prefix, it is `/usr/local`. This belongs to the administrator. For trying out, take a folder of your own, with `--install-prefix`:

```console setup="export CLICOLOR=0; mkdir include; mv checksum.h include"
$ cmake -S . -B build --install-prefix $PWD/out > /dev/null
$ cmake --build build > /dev/null
$ cmake --install build > /dev/null
$ find out -type f | sort
out/bin/sum
out/include/checksum.h
out/lib/cmake/checksum/checksum-config-noconfig.cmake
out/lib/cmake/checksum/checksum-config.cmake
out/lib/libchecksum.a
$ ./out/bin/sum
checksum 0xF4
```

`cmake --install build` is the third step after configuring and building. What it does stands in the `install` commands of `CMakeLists.txt`:

- **`install(TARGETS checksum sum EXPORT checksum-targets)`**: the library goes to `lib`, and the program to `bin`. CMake knows by itself what belongs where. `EXPORT` also writes down both targets on a list with the name `checksum-targets`. This list exists only inside of CMake for now.
- **`install(DIRECTORY include/ DESTINATION include)`**: the content of the folder `include`. `DESTINATION` is always meant below the prefix. (The slash at the end of `include/` is important: without it, you would get `include/include`.)
- **`install(EXPORT ...)`**: now the list is written into a file with the name `checksum-config.cmake`. In this file stands everything that a user needs to know. (The second file, `checksum-config-noconfig.cmake`, is written by itself. It contains the places of the libraries for one build type. We have chosen none, hence `noconfig`.) `NAMESPACE checksum::` puts these letters in front of each name, so the target is called `checksum::checksum` outside.

There is one more riddle in the file, the two strange lines with `$<...>`. These are *generator expressions*. CMake replaces them only at the very end, when it writes its files, and the result depends on what the file is for. Here, one of the two lines disappears each time. The header lies in a different place *before* and *after* installing. While you build, it is in your project. For the later user, it is in the `include` of the prefix. So one says both: `BUILD_INTERFACE` for the first case, with the full path, and `INSTALL_INTERFACE` for the second, below the prefix.

### The user finds it again

Now the other side. This is a completely different project. It lies in a folder `user`, with a `CMakeLists.txt` of its own and a copy of `sum.c`. It knows only the name of your library:

```cmake file=user.cmake
cmake_minimum_required(VERSION 3.21)
project(user LANGUAGES C)

find_package(checksum REQUIRED)

add_executable(user sum.c)
target_link_libraries(user PRIVATE checksum::checksum)
```

`find_package` looks for a file `checksum-config.cmake` below all the usual prefixes, such as `/usr` and `/usr/local`. Our folder `out` is not one of them. So at first, it does not find anything. (The message is long. Its first words mean: "there is no `Findchecksum.cmake` in your project either". That would be another way to describe a library.) With `CMAKE_PREFIX_PATH`, you name an additional prefix:

```console setup="export CLICOLOR=0; mkdir include user; mv checksum.h include; cp user.cmake user/CMakeLists.txt; cp sum.c user; cmake -S . -B build --install-prefix $PWD/out > /dev/null; cmake --build build > /dev/null; cmake --install build > /dev/null"
$ cmake -S user -B user/build 2>&1 | grep -A 3 'CMake Error'
CMake Error at CMakeLists.txt:4 (find_package):
  By not providing "Findchecksum.cmake" in CMAKE_MODULE_PATH this project has
  asked CMake to find a package configuration file provided by "checksum",
  but CMake did not find one.
$ cmake -S user -B user/build -DCMAKE_PREFIX_PATH=$PWD/out > /dev/null
$ cmake --build user/build > /dev/null
$ ./user/build/user
checksum 0xF4
```

The user needs no `-I`, no `-L` and no `-l`. The include folder, the library and everything that is `PUBLIC` come with the target.

::: mental-model A shelf with a label
Your workshop is full of tools and half-finished pieces. Nobody but you finds anything in it. When a piece is finished, you put it on the shelf in the shop, always at the same place for the same kind of thing. And you attach a label, on which everything stands that a buyer must know.

Installing is the way from the workshop to the shelf. `find_package` is the buyer who reads the label.

**Where this breaks down:** in a shop, the piece is gone when it is sold. Here, everybody gets a copy. And nobody clears the shelf: CMake has no command for removing what was installed. In your build folder, there is only a list of the files, `install_manifest.txt`. If you delete the folder, this list is gone as well.
:::

## Door 3: fetch what others have made [Core]

`find_package` expects that the library is already installed. But on whose computer, and in which version? On the computer of a friend, it is perhaps missing, or it is an old version. Another way is to let your project fetch the source text of the library by itself, and build it together with your own files. The module for that is called **`FetchContent`**:

```cmake file=fetch.cmake
cmake_minimum_required(VERSION 3.21)
project(fetcher LANGUAGES C)

include(FetchContent)
FetchContent_Declare(checksum
    GIT_REPOSITORY https://example.org/checksum.git
    GIT_TAG v1.2.0)
FetchContent_MakeAvailable(checksum)

add_executable(fetcher sum.c)
target_link_libraries(fetcher PRIVATE checksum::checksum)
```

- **`FetchContent_Declare`** says what to fetch, and from where. Nothing is loaded yet. The source text is loaded with Git, the tool from the next chapter. Git keeps all versions of a project in one place, a *repository*. `GIT_REPOSITORY` is its address, and `GIT_TAG` names the version that you want.
- **`FetchContent_MakeAvailable`** loads it into the build folder, and then does the same as `add_subdirectory` with it. From now on, its targets are there.

This file is an example for you to read. `example.org` is an address that is reserved for examples, and there is no library there. To show that it works, a small Git repository was prepared on our own disk before the following commands, with our library as version `v1.2.0`, and the address was replaced by this one. The project lies in the folder `fetcher`:

```console setup="export CLICOLOR=0; mkdir include fetcher archive; mv checksum.h include; cp -r CMakeLists.txt include checksum.c sum.c archive; (cd archive; git init -q -b main; git add .; git -c user.name=Ada -c user.email=ada@example.org commit -qm 'Version 1.2.0'; git tag v1.2.0); sed \"s|https://example.org/checksum.git|file://$PWD/archive|\" fetch.cmake > fetcher/CMakeLists.txt; cp sum.c fetcher" needs="git"
$ cmake -S fetcher -B fetcher/build > /dev/null
$ cmake --build fetcher/build > /dev/null
$ ./fetcher/build/fetcher
checksum 0xF4
$ ls fetcher/build/_deps
checksum-build	checksum-src  checksum-subbuild
```

The source text of the library now lies in `_deps/checksum-src`. Your users need nothing but your project, and a connection to the internet when they configure it for the first time.

It has become very easy to use the work of others. Perhaps too easy. Whatever is in the foreign project gets into your program, and its `CMakeLists.txt` can run any commands on your computer. So look at what you fetch. And there is a second danger, which is less obvious.

### Which version is v1.2.0?

A **tag** in Git is a name for a certain state of the files, such as `v1.2.0`. It looks like something fixed. But the owner of the project can move it to another state at any time, and so can everybody who gets hold of the owner's password. Your `CMakeLists.txt` stays the same, letter by letter, and tomorrow, it fetches something else.

::: bug-story The day on which all versions changed
On the website GitHub, millions of projects are kept. GitHub can also build and test them, on its own computers, whenever something is changed. For this, one writes down the steps, and for many steps, there are ready-made scripts from other people that one only has to name. One of these scripts was called `tj-actions/changed-files`. It found out which files somebody had changed. More than 23,000 projects used it, and most of them named a version by its tag, such as `v44`.

In March 2025, this happened:

1. An attacker got hold of an access key with which one could change this project. How they got it is not known.
2. They did not publish a new version. That would have been noticed. Instead, they took the *old* tags, most of them, and moved them all to a new state of the files. It contained their own code.
3. On 14 March, projects all over the world built their programs as on any other day. Their files said `v44`, as always. But behind this name, there was now the code of the attacker.
4. The code searched the memory of the building computer for secret passwords, and printed them into the log of the build. For public projects, everybody can read this log.

A company noticed it on the same day, because the script suddenly connected to an address that it had never used before. A day later, the project was cleaned.

The files of the 23,000 projects had not changed by a single letter. Only the meaning of the name `v44` had changed.
:::

What helps is a name that nobody can move. Git calculates a long number from the *content* of each state, a **hash**. If one single character changes, it is a different number. If you write the hash in place of the tag, you always get exactly the files that you have looked at:

```
    GIT_TAG 3f1c0f6d0c7f3a3de8a2f1d5c1b7e8f90a1b2c3d  # v1.2.0
```

(This number is invented.) You find the right one on the web page of the project. The comment behind it tells people which version is meant. `FetchContent` can also load a single packed file, with `URL` in place of `GIT_REPOSITORY`. Then `URL_HASH SHA256=...` stands behind it. (SHA-256 is a method for calculating such a hash. The command `sha256sum file` prints it.) CMake compares the number, and refuses the file if it does not fit.

::: tip find_package first, then fetch
Since CMake 3.24, both can be combined: `FetchContent_Declare(checksum ... FIND_PACKAGE_ARGS)`. CMake then first looks for an installed version, and fetches the library only if there is none. The people who package programs for Linux distributions will thank you: their build computers often have no connection to the internet at all.
:::

```quiz
Q: Why is a hash behind `GIT_TAG` safer than `v1.2.0`?
- [ ] It is loaded faster :: The speed plays no role here.
- [x] It belongs to exactly one content. A tag can be moved to another one :: Yes. If somebody changes the files, the hash is a different one.
- [ ] With a hash, CMake checks the code for mistakes :: Nobody checks the content. You only get always the *same* one.
why: So first look at the version, and then pin it down.
```

## The most common errors of CMake [Core]

You have met most of them in the last four chapters. Here they are together, in the order in which one meets them:

| The message contains | It usually means | Do this |
|---|---|---|
| `does not appear to contain CMakeLists.txt` | wrong folder behind `-S` | go to the main folder of the project |
| `CMake 3.25 or higher is required` | your CMake is too old | a newer version, or ask the project for less |
| `Unknown CMake command "ad_executable"` | misspelt, or an `include(...)` is missing (`FetchContent_Declare` needs `include(FetchContent)`) | compare the name with the manual |
| `Parse error` ... `Expected a command name` | a bracket or a quotation mark is not closed, mostly further up | look *above* the line |
| `Cannot find source file` | misspelt, or the path begins in the wrong folder | paths begin beside this `CMakeLists.txt` |
| `Cannot specify link libraries for target "x" which is not built by this project` | the target does not exist (yet) | the name, and the order: first `add_executable`, then `target_...` |
| `No CMAKE_C_COMPILER could be found` | there is no compiler | install GCC, or check the toolchain file |
| `is not able to compile a simple test program` | with a chip: the test could not be *linked* | `CMAKE_TRY_COMPILE_TARGET_TYPE` |
| `Could not find a package configuration file provided by "x"` | the library is not installed, or in an unusual place | install the *development* package (`...-dev`), or set `CMAKE_PREFIX_PATH` |
| `generator : Ninja` ... `Does not match` | the folder was made for another build tool | delete the folder |
| `The source directory ... does not match the source ... used to generate cache` | the project was moved or copied together with `build` | delete the folder |

You see that "delete the folder" stands there twice. In both cases, the build folder remembers something that is no longer true. Nothing in it is worth keeping, so begin anew.

For all others, use this order:

```flow alt="Read the first CMake Error. Does it name a line in your file? Yes: look at that line and the one above. No: is it about something that was not found? Yes: is it installed, is the path right? No: delete the build folder and configure again. Still there? Read CMakeFiles/CMakeConfigureLog.yaml."
Go to the *first* `CMake Error` -> Does it name a line in your file? -no-> Was something not found? -no-> Delete `build`, and configure again
Does it name a line in your file? -yes-> Look at this line, and at the one above
Was something not found? -yes-> Check whether it is installed, and whether the path is right
```

If the test of the compiler fails, the complete output is stored in `build/CMakeFiles/CMakeConfigureLog.yaml`. It is long, but the real message of the compiler or the linker is in there.

::: in-firmware A project for a chip, all in all
A firmware project with CMake usually looks like this:

- a toolchain file for the processor
- one or more libraries that know nothing about the hardware, and can also be built for the PC
- a program for the chip, with start code, drivers and a linker script
- a small additional command after linking. An ELF file also contains names and tables for the debugger. The tool `objcopy` takes out only the bytes that belong into the flash:

```
add_custom_command(TARGET firmware POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:firmware> firmware.bin)
```

`CMAKE_OBJCOPY` is the `objcopy` that belongs to your compiler. `POST_BUILD` means: always after the target was built. `$<TARGET_FILE:firmware>` is the path of the finished program. You will build such a project in Part 16.
:::

## Mistakes everyone makes [Core]

::: mistake The toolchain comes too late
Somebody has already configured the folder `build` for the PC, and then adds the toolchain file:

```console needs="arm-none-eabi-gcc" setup="export CLICOLOR=0; mkdir include; mv checksum.h include; cmake -S . -B build > /dev/null"
$ cmake -S . -B build --toolchain cortex-m3.cmake 2>&1 | grep -A 4 'CMake Warning'
CMake Warning:
  Manually-specified variables were not used by the project:

    CMAKE_TOOLCHAIN_FILE
$ cmake --build build > /dev/null
$ file -b build/sum | cut -d, -f 1-2
ELF 64-bit LSB pie executable, x86-64
```

**What you see:** the program is still one for the PC. CMake only gives a warning that is easily overlooked.

**Why:** the compiler is chosen the *first* time that a folder is configured. After that, it is in the cache, and stays.

**Fixed:** a new folder: `cmake -S . -B build/chip --toolchain cortex-m3.cmake`.

**How to avoid it:** one folder for each processor. In a preset, both can be written down together: `"toolchainFile": "${sourceDir}/cortex-m3.cmake"`.
:::

::: mistake Installing with sudo out of habit
```
sudo cmake --install build
```

**What you see:** it works. The files are now in `/usr/local`, for all users.

**Why this can become a problem:** you have copied files into the system, and the package manager of the system knows nothing about them. It can neither update nor remove them. If a different version of the same library is there as well, some programs suddenly take the wrong one. And a mistake in an `install` command, carried out by the administrator, can overwrite anything.

**Fixed:** `--install-prefix $HOME/.local`, or a folder in the project, as above.

**How to avoid it:** install into the system only with the package manager (`apt`). For your own things, take a folder of your own.
:::

Some shorter ones:

- **`find_package(checksum)` without `REQUIRED`.** Then CMake simply goes on, and you get a strange error later.
- **`GIT_TAG main`.** Every new folder then gets a different version, always the latest one.
- **Forgetting the development package.** The library `libpng16-16` contains only what finished programs need. For building, you need `libpng-dev`, with the headers.
- **`-DCMAKE_C_COMPILER=...` in an existing folder.** The same trap as with the toolchain.
- **Paths of your own computer in `CMakeLists.txt`**, such as `/home/ada/libs`. Nobody else has them. They belong in `CMakeUserPresets.json`.

::: wondering
**Must every project have `install` commands?** No. A program that only you use needs none. They are for libraries and programs that should go to others.

**`find_package`, `FetchContent`, or simply copying the source text into my project?** All three are used. Copying is the simplest way, and it works for ever, but you do not get any corrections. `FetchContent` is convenient for small libraries and for test frameworks. `find_package` is right for everything large that the system already has.

**What about package managers for C, such as Conan and vcpkg?** They load libraries together with everything that these need, and work together with `find_package`. For a project with two or three libraries, you do not need them. In larger teams, they are common.
:::

## Packages with CPack [Deeper]

From the same `install` commands, CMake can also make a finished package. With one more line at the end of `CMakeLists.txt`, `include(CPack)`, there is the tool `cpack`:

```console setup="export CLICOLOR=0; mkdir include; mv checksum.h include; echo 'include(CPack)' >> CMakeLists.txt; cmake -S . -B build > /dev/null; cmake --build build > /dev/null"
$ (cd build && cpack -G TGZ > /dev/null)
$ tar tzf build/checksum-1.2.0-Linux.tar.gz | grep -v '/$' | sort
checksum-1.2.0-Linux/bin/sum
checksum-1.2.0-Linux/include/checksum.h
checksum-1.2.0-Linux/lib/cmake/checksum/checksum-config-noconfig.cmake
checksum-1.2.0-Linux/lib/cmake/checksum/checksum-config.cmake
checksum-1.2.0-Linux/lib/libchecksum.a
```

(The round brackets start a small shell of their own, so that the `cd` holds only for this line. `tar tzf` lists what is in the archive.) `TGZ` is an archive with everything in it. With `-G DEB`, you get a package for Ubuntu and Debian, and there are generators for Windows and macOS, too.

**A version for `find_package`.** If a user writes `find_package(checksum 1.2 REQUIRED)`, CMake looks for a file `checksum-config-version.cmake`. The module `CMakePackageConfigHelpers` writes it, with `write_basic_package_version_file`. You choose there whether a 1.3 also satisfies somebody who asks for 1.2.

**Libraries that need libraries.** If your installed library uses another one with `PUBLIC`, the user must find that one as well. Then you write `checksum-config.cmake` yourself. It contains `find_dependency(units)`, and after that, `include(checksum-targets.cmake)`.

## The exact rules [Expert]

- The toolchain file is read very early, at the command `project`, and several times, also for the test programs. So it should only set variables, and not depend on anything else.
- `CMAKE_FIND_ROOT_PATH` and `CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY` prevent `find_package` from finding libraries of the PC while cross-compiling. For larger targets, such as Linux on Arm, this is important.
- `install(TARGETS ...)` without `DESTINATION` takes the usual folders since CMake 3.14. With `include(GNUInstallDirs)`, one gets variables such as `CMAKE_INSTALL_LIBDIR`. On some distributions, it is `lib64`.
- `DESTDIR=/tmp/pkg cmake --install build` puts a folder in front of all paths. The makers of packages need this.
- `find_package` has two ways. In *module* mode, it looks for `FindX.cmake`, which CMake itself or your project provides. In *config* mode, for `XConfig.cmake` or `x-config.cmake`, which the library brings along.
- If two parts of a project declare the same content with `FetchContent_Declare`, the *first* declaration wins. So the main project can decide the version for all.

## Exercises [Core]

Save your answers in `my-work/11-10/`, and check them from there with
`python3 ../../tools/try.py 11-10 1`.

::: exercise 1 Predict, then change
Version numbers such as `1.2.0` consist of three parts. This program compares two of them as texts. What does it print?

```c file=ex1-start.c
#include <stdio.h>
#include <string.h>

static void compare(const char *a, const char *b)
{
    int result = strcmp(a, b);

    printf("%s is %s than %s\n", a, result < 0 ? "older" : "newer", b);
}

int main(void)
{
    compare("1.2.0", "1.3.0");
    compare("1.9.0", "1.10.0");
    return 0;
}
```

```output for=ex1-start.c predict
1.2.0 is older than 1.3.0
1.9.0 is newer than 1.10.0
```

The second line is wrong: version 1.10 came after 1.9. Save the program as `ex1.c`, and compare the three parts as *numbers*. Equal versions should also be recognised. For the pairs `1.2.0` and `1.3.0`, `1.9.0` and `1.10.0`, `2.0.0` and `1.99.99`, and twice `1.2.0`, it should print:

```
1.2.0 is older than 1.3.0
1.9.0 is older than 1.10.0
2.0.0 is newer than 1.99.99
1.2.0 is the same as 1.2.0
```

::: hint
`sscanf(text, "%d.%d.%d", ...)` reads the three numbers.
:::

::: hint
Go through the three parts in a loop. The first difference decides.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

/* Negative: a is older. 0: equal. Positive: a is newer. */
static int compare_versions(const char *a, const char *b)
{
    int left[3] = {0};
    int right[3] = {0};

    sscanf(a, "%d.%d.%d", &left[0], &left[1], &left[2]);
    sscanf(b, "%d.%d.%d", &right[0], &right[1], &right[2]);
    for (int i = 0; i < 3; i++) {
        if (left[i] != right[i]) {
            return left[i] < right[i] ? -1 : 1;
        }
    }
    return 0;
}

static void compare(const char *a, const char *b)
{
    int result = compare_versions(a, b);

    printf("%s is %s %s\n", a,
           result < 0 ? "older than" : result > 0 ? "newer than" : "the same as",
           b);
}

int main(void)
{
    compare("1.2.0", "1.3.0");
    compare("1.9.0", "1.10.0");
    compare("2.0.0", "1.99.99");
    compare("1.2.0", "1.2.0");
    return 0;
}
```

```output for=ex1.c
1.2.0 is older than 1.3.0
1.9.0 is older than 1.10.0
2.0.0 is newer than 1.99.99
1.2.0 is the same as 1.2.0
```

The result of `sscanf` is not needed here: a missing part, as in `1.2`, stays 0, and that is just right. CMake has its own words for this comparison: `if(A VERSION_LESS B)`.
:::
:::

::: exercise 2 Complete the search for a package
This program shows where `find_package` would look. For each prefix, there are two possible file names: `NAMEConfig.cmake`, and `name-config.cmake` with small letters. Complete the function `show_places`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <ctype.h>
#include <stdio.h>

/* Prints both possible files for one prefix. */
static void show_places(const char *prefix, const char *name)
{
    /* your code here */
}

int main(void)
{
    const char *prefixes[] = {"/home/ada/out", "/usr/local"};

    for (int i = 0; i < 2; i++) {
        show_places(prefixes[i], "Units");
    }
    return 0;
}
```

It should print:

```
/home/ada/out/lib/cmake/Units/UnitsConfig.cmake
/home/ada/out/lib/cmake/Units/units-config.cmake
/usr/local/lib/cmake/Units/UnitsConfig.cmake
/usr/local/lib/cmake/Units/units-config.cmake
```

::: hint
The first line is a single `printf`. In the second one, only the last name is in small letters.
:::

::: hint
Print the small letters one by one, with `putchar(tolower((unsigned char)*p))`.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <ctype.h>
#include <stdio.h>

/* Prints both possible files for one prefix. */
static void show_places(const char *prefix, const char *name)
{
    printf("%s/lib/cmake/%s/%sConfig.cmake\n", prefix, name, name);
    printf("%s/lib/cmake/%s/", prefix, name);
    for (const char *p = name; *p != '\0'; p++) {
        putchar(tolower((unsigned char)*p));
    }
    printf("-config.cmake\n");
}

int main(void)
{
    const char *prefixes[] = {"/home/ada/out", "/usr/local"};

    for (int i = 0; i < 2; i++) {
        show_places(prefixes[i], "Units");
    }
    return 0;
}
```

```output for=ex2.c
/home/ada/out/lib/cmake/Units/UnitsConfig.cmake
/home/ada/out/lib/cmake/Units/units-config.cmake
/usr/local/lib/cmake/Units/UnitsConfig.cmake
/usr/local/lib/cmake/Units/units-config.cmake
```

The real `find_package` tries many more folders. With `cmake --debug-find`, it prints all of them. This helps if a library is installed, and CMake still does not find it.
:::
:::

::: exercise 3 Repair the check of the download
A program checks a loaded file. Its checksum must be the expected one. If it does not fit, the file must be refused. It should print:

```
good file: accepted
changed file: refused
short text: refused
```

There are three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* A text of exactly two hexadecimal digits, such as "7F". */
static bool parse_byte(const char *text, uint8_t *byte)
{
    unsigned value = 0;

    if (sscanf(text, "%2x", &value) != 1) {
        return false;
    }
    *byte = (uint8_t)value;
    return true;
}

static uint8_t checksum(const char *bytes)
{
    uint8_t sum = 0;

    for (size_t i = 0; i < sizeof bytes; i++) {
        sum = (uint8_t)(sum + bytes[i]);
    }
    return sum;
}

static bool accept(const char *content, const char *expected)
{
    uint8_t wanted = 0;

    if (!parse_byte(expected, &wanted)) {
        printf("bad checksum, ");
    }
    return checksum(content) == wanted;
}

static void show(const char *name, const char *content, const char *expected)
{
    printf("%s: %s\n", name, accept(content, expected) ? "accepted" : "refused");
}

int main(void)
{
    show("good file", "library, version 1.2.0", "56");
    show("changed file", "library, version 1.2.1", "56");
    show("short text", "", "0");
    return 0;
}
```

(`56` is the right checksum of the first text, as `checksum` from this chapter calculates it.)

::: hint
`sizeof bytes` is the size of a pointer. So only the first 8 characters are looked at, and they are the same in both files.
:::

::: hint
"Exactly two digits": what does `%2x` do with a text that has only one? And what happens in `accept` if `parse_byte` fails?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* A text of exactly two hexadecimal digits, such as "7F". */
static bool parse_byte(const char *text, uint8_t *byte)
{
    unsigned value = 0;

    if (strlen(text) != 2 || !isxdigit((unsigned char)text[0])
        || !isxdigit((unsigned char)text[1])
        || sscanf(text, "%2x", &value) != 1) {
        return false;
    }
    *byte = (uint8_t)value;
    return true;
}

static uint8_t checksum(const char *bytes)
{
    uint8_t sum = 0;

    for (size_t i = 0; bytes[i] != '\0'; i++) {
        sum = (uint8_t)(sum + (unsigned char)bytes[i]);
    }
    return sum;
}

static bool accept(const char *content, const char *expected)
{
    uint8_t wanted = 0;

    return parse_byte(expected, &wanted) && checksum(content) == wanted;
}

static void show(const char *name, const char *content, const char *expected)
{
    printf("%s: %s\n", name, accept(content, expected) ? "accepted" : "refused");
}

int main(void)
{
    show("good file", "library, version 1.2.0", "56");
    show("changed file", "library, version 1.2.1", "56");
    show("short text", "", "0");
    return 0;
}
```

```output for=ex3.c
good file: accepted
changed file: refused
short text: refused
```

The third mistake is the most dangerous one: after a failed `parse_byte`, the old program went on with `wanted = 0`, and an empty file has exactly this checksum. A check that cannot be carried out must count as *failed*.

A sum of bytes only finds accidents. Somebody who changes the file on purpose can easily adjust another byte so that the sum fits again. That is why one uses SHA-256 for downloads.
:::
:::

::: exercise 4 From an empty file
Write a library that others can install and find.

1. `include/clamp.h` and `clamp.c`: `int clamp(int x, int low, int high)` hands back `x`, but at least `low` and at most `high`.
2. `demo.c`: prints `clamp` of -5, 50 and 500 with the limits 0 and 100, separated by spaces.
3. `CMakeLists.txt`: the library `clamp` with the outside name `clamp::clamp`, the program `demo`, and the `install` commands.
4. In a second folder: a project that finds the library with `find_package`, and uses it.

`demo` prints `0 50 100`. Make both projects in folders of your own. The script can only check the program: for that, copy `demo.c`, `clamp.c` and `clamp.h` into *one* folder, `my-work/11-10/ex4/`.

::: hint
The `CMakeLists.txt` of this chapter fits, if you replace the names. Do not forget the slash in `DIRECTORY include/`.
:::

::: hint
Install with `--install-prefix $PWD/out`. The second project then needs `-DCMAKE_PREFIX_PATH=` with the same folder.
:::

::: solution
`include/clamp.h`:

```c file=ex4-clamp.h
#ifndef CLAMP_H
#define CLAMP_H

/* x, but at least low and at most high. */
int clamp(int x, int low, int high);

#endif
```

`clamp.c`:

```c file=ex4-clamp.c part
#include "ex4-clamp.h"

int clamp(int x, int low, int high)
{
    if (x < low) {
        return low;
    }
    return x > high ? high : x;
}
```

`demo.c`:

```c file=ex4.c with="ex4-clamp.c" flags="-Wshadow -Wconversion"
#include <stdio.h>

#include "ex4-clamp.h"

int main(void)
{
    printf("%d %d %d\n", clamp(-5, 0, 100), clamp(50, 0, 100),
           clamp(500, 0, 100));
    return 0;
}
```

```output for=ex4.c
0 50 100
```

`CMakeLists.txt`:

```cmake file=ex4.cmake
cmake_minimum_required(VERSION 3.21)
project(clamp VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

add_library(clamp ex4-clamp.c)
add_library(clamp::clamp ALIAS clamp)
target_include_directories(clamp PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)

add_executable(demo ex4.c)
target_link_libraries(demo PRIVATE clamp)

install(TARGETS clamp demo EXPORT clamp-targets)
install(DIRECTORY include/ DESTINATION include)
install(EXPORT clamp-targets
    NAMESPACE clamp::
    FILE clamp-config.cmake
    DESTINATION lib/cmake/clamp)
```

The second project:

```cmake file=ex4-user.cmake
cmake_minimum_required(VERSION 3.21)
project(clamp_user LANGUAGES C)

find_package(clamp REQUIRED)

add_executable(clamp_user ex4.c)
target_link_libraries(clamp_user PRIVATE clamp::clamp)
```

```console setup="export CLICOLOR=0; mkdir include user; mv ex4-clamp.h include; cp ex4.cmake CMakeLists.txt; cp ex4-user.cmake user/CMakeLists.txt; cp ex4.c user"
$ cmake -S . -B build --install-prefix $PWD/out > /dev/null
$ cmake --build build > /dev/null && cmake --install build > /dev/null
$ cmake -S user -B user/build -DCMAKE_PREFIX_PATH=$PWD/out > /dev/null
$ cmake --build user/build > /dev/null && ./user/build/clamp_user
0 50 100
```
:::
:::

::: challenge 5 Which version do you get?
A user asks for a version, and several are available. Write `ex5.c`. In the first line of the input stands what is asked for, and in the following lines what there is. The program prints the best one, or `none`:

```
1.2
1.1.9
1.10.3
2.0.0
1.2.7
```

gives `1.10.3`.

These are the rules. (CMake has them as well, under the name `SameMajorVersion`.)

- The first number must be the same. A new first number says that something has changed which does not fit any more.
- The version must not be older than the one asked for.
- Among those that fit, the newest wins. Missing numbers count as 0.
- With an `=` in front, as in `=1.2.7`, only exactly this version is allowed.
- A line that does not begin with a number is ignored. If the first line is not a version, print `bad request` on `stderr`, and hand back 2.

::: hint
Make a structure `version` with three numbers, a function that reads one from a text, and `compare_versions` from exercise 1.
:::

::: hint
Remember the best one so far, and whether there is one at all. For printing, keep the text of the line.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="1.2\n1.1.9\n1.10.3\n2.0.0\n1.2.7\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct version {
    int part[3];
};

static bool parse(const char *text, struct version *v)
{
    *v = (struct version){{0}};
    return sscanf(text, "%d.%d.%d", &v->part[0], &v->part[1], &v->part[2]) >= 1;
}

static int compare(const struct version *a, const struct version *b)
{
    for (int i = 0; i < 3; i++) {
        if (a->part[i] != b->part[i]) {
            return a->part[i] < b->part[i] ? -1 : 1;
        }
    }
    return 0;
}

static bool fits(const struct version *offer, const struct version *wanted,
                 bool exact)
{
    if (exact) {
        return compare(offer, wanted) == 0;
    }
    return offer->part[0] == wanted->part[0] && compare(offer, wanted) >= 0;
}

static bool read_line(char *line, int size)
{
    if (fgets(line, size, stdin) == NULL) {
        return false;
    }
    line[strcspn(line, "\n")] = '\0';
    return true;
}

int main(void)
{
    char line[100] = "";
    char best_text[100] = "none";
    struct version wanted;
    struct version best = {{0}};
    bool found = false;

    if (!read_line(line, sizeof line)) {
        line[0] = '\0';
    }

    bool exact = line[0] == '=';

    if (!parse(exact ? line + 1 : line, &wanted)) {
        fprintf(stderr, "bad request\n");
        return 2;
    }
    while (read_line(line, sizeof line)) {
        struct version offer;

        if (parse(line, &offer) && fits(&offer, &wanted, exact)
            && (!found || compare(&offer, &best) > 0)) {
            best = offer;
            found = true;
            strcpy(best_text, line);
        }
    }
    printf("%s\n", best_text);
    return 0;
}
```

```output for=ex5.c
1.2
1.1.9
1.10.3
2.0.0
1.2.7
1.10.3
```

```output for=ex5.c input="=1.2.7\n1.2.8\n1.2.7\n"
=1.2.7
1.2.8
1.2.7
1.2.7
```

```output for=ex5.c input="3\nabc\n2.9\n"
3
abc
2.9
none
```

```output for=ex5.c input="latest\n" exit=2
latest
bad request
```

The idea behind the three numbers is called *semantic versioning*, and you know it from [Designing modules](09-13-designing-modules.md): the first one changes if something no longer fits, the second one for something new, and the third one for corrections.
:::
:::

## Quiz [Core]

```quiz
Q: What belongs in a toolchain file?
- [ ] The list of source files :: This is the same for all processors, and stands in `CMakeLists.txt`.
- [x] The compiler, the name of the target system, and the options for the processor :: Yes. Everything that depends on the computer for which you build.
- [ ] `Debug` or `Release` :: This is a separate choice: you want both for the chip, too.
why: One project, and one file for each processor.

Q: What does `cmake --install build` do?
- [ ] It builds the project, and then starts it :: It builds nothing. This must have been done before.
- [ ] It installs CMake :: CMake is already there.
- [x] It copies headers, libraries and programs from `build` to their places below the prefix :: Yes, as described in the `install` commands.
why: Configure, build, install: three steps.

Q: `find_package(png REQUIRED)` finds nothing, although programs with PNG pictures run on your computer. What is missing most probably?
- [x] The development package with the headers and the description :: Yes, often with `-dev` at the end of its name.
- [ ] `-lpng` in the command :: `find_package` would create a target that contains this.
- [ ] `FetchContent` :: This would be another way, but not the reason.
why: Running needs only the `.so` file. Building needs more.

Q: Your project fetches a library with `GIT_TAG main`. What is the problem?
- [ ] CMake accepts only version numbers :: It accepts tags, branches and hashes.
- [ ] The library is loaded anew at each build :: Once per build folder.
- [x] Tomorrow, somebody else gets another version than you today :: Yes. `main` always means the latest state.
why: With a hash, everybody gets the same, also in five years.

Q: You add `--toolchain chip.cmake` to an existing build folder, and nothing changes. Why?
- [ ] The path is wrong :: Then CMake would report an error.
- [x] The compiler was chosen at the first configuring, and is in the cache :: Yes. Take a new folder.
- [ ] Toolchain files work only with Ninja :: They work with `make` as well.
why: One folder for each processor.
```

## Summary [Core]

::: summary
- `CMakeLists.txt` describes the project. A toolchain file describes the processor and the compiler. Name it when a folder is configured for the first time.
- `cmake --install` copies the finished things below a prefix: `bin`, `include`, `lib`.
- With `install(EXPORT ...)`, others find your library with `find_package`.
- `FetchContent` loads source text, and builds it with yours. Pin the version with a hash.
- Whatever you fetch runs with your rights. Look at it first.
- Read the first `CMake Error`. If it speaks about the cache, delete the folder.

| To do this | Write this |
|---|---|
| build for a chip | `cmake -S . -B build/chip --toolchain chip.cmake` |
| install into your own folder | `--install-prefix $PWD/out`, then `cmake --install build` |
| find a library | `find_package(checksum REQUIRED)` |
| ... in an unusual place | `-DCMAKE_PREFIX_PATH=/home/ada/out` |
| fetch a library | `FetchContent_Declare`, then `FetchContent_MakeAvailable` |
| where does it look? | `cmake --debug-find -S . -B build` |
| an additional command | `add_custom_command(TARGET x POST_BUILD COMMAND ...)` |
| a package | `include(CPack)`, then `cpack -G TGZ` |
:::

Several times, the word Git has come up now: for versions, for hashes, and for files that do not belong into it. It is time to get to know this tool. It is the only one in this part that does not build anything. It remembers.
