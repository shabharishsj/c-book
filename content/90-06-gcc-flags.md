# GCC flags

The options that this book uses, sorted by purpose. The explanations are in [GCC stages and warnings](11-01-gcc-stages-and-warnings.md) to [GCC security and target flags](11-04-gcc-security-and-target-flags.md).

## Four sets to copy [Core]

```text
Learning:   gcc -std=c17 -Wall -Wextra -Wpedantic -g program.c -o program
Searching:  gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined program.c -o program
Finished:   gcc -std=c17 -Wall -Wextra -O2 -D_FORTIFY_SOURCE=3 -fstack-protector-strong program.c -o program
Chip:       arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -g -ffunction-sections -fdata-sections -Wl,--gc-sections -T chip.ld ...
```

## What should come out? [Core]

| Option | Result |
|---|---|
| `-o name` | the name of the result. Without it: `a.out` |
| `-c` | only an object file `.o`, without linking |
| `-S` | assembly, `.s` |
| `-E` | only the preprocessor |
| `-fsyntax-only` | only check, write nothing |
| `--save-temps` | keep all files in between |
| `-v`, `-###` | show the commands that GCC calls (the second one does not run them) |

## Which language? [Core]

| Option | Meaning |
|---|---|
| `-std=c17` | the standard of 2017/2018, without extensions |
| `-std=gnu17` | the same with the extensions of GNU, and POSIX functions |
| `-std=c23` | C23 (GCC 14 and newer. Before that: `-std=c2x`) |
| `-Wpedantic` | warn about extensions that the standard does not know. It does not find every one |
| `-ffreestanding` | no operating system, no complete library |
| `-x c` | treat the file as C, whatever its name is |

## Warnings [Core]

| Option | Warns about |
|---|---|
| `-Wall` | the most important things. Not really "all" |
| `-Wextra` | more of them |
| `-Wconversion`, `-Wsign-conversion` | conversions that can change a value |
| `-Wshadow` | a name hides another one |
| `-Wformat=2` | formats, more strictly |
| `-Wdouble-promotion` | `float` silently becomes `double` (expensive on a chip) |
| `-Wundef` | an unknown name in `#if` |
| `-Wstrict-prototypes` | `f()` in place of `f(void)` |
| `-Wmissing-prototypes` | a global function without a declaration |
| `-Wcast-align=strict`, `-Wcast-qual` | casts to a type with stricter alignment, casts that remove a `const` |
| `-Wframe-larger-than=N`, `-Wstack-usage=N` | a function needs too much stack |
| `-Werror` | treat warnings as errors. Good in the CI, bad in a public project |
| `-Wno-NAME` | switch one warning off |
| `-fanalyzer` | thinks further, across functions. Slow |

## Faster or smaller [Core]

| Option | Meaning |
|---|---|
| `-O0` | no optimisation. The default |
| `-Og` | a little, good for debugging |
| `-O2` | the usual choice for finished programs |
| `-O3` | more, not always faster |
| `-Os` | small. The usual choice for chips |
| `-flto` | also optimise across files. Use it for compiling *and* linking |
| `-march=native` | for exactly this processor. Then it may not run on others |
| `-fno-inline`, `-fno-builtin` | for measuring and testing |
| `-ffunction-sections -fdata-sections` with `-Wl,--gc-sections` | leave out what nobody uses |
| `-fprofile-generate`, `-fprofile-use` | learn from a real run |

## Finding mistakes [Core]

| Option | Meaning |
|---|---|
| `-g`, `-g3` | names and lines for the debugger (`-g3`: also macros) |
| `-fsanitize=address` | bounds, use after free, leaks |
| `-fsanitize=undefined` | overflow, shifts, alignment, `NULL` |
| `-fsanitize=thread` | data races. Not together with `address` |
| `-fno-sanitize-recover=all` | stop at the first report |
| `-fno-omit-frame-pointer` | better backtraces |
| `--coverage` | count which lines were run, for `gcov` |
| `-fstack-usage` | writes the stack of each function into a `.su` file |
| `-pg` | for `gprof` |

## Security [Core]

| Option | Meaning |
|---|---|
| `-D_FORTIFY_SOURCE=3` | checks sizes in `memcpy`, `sprintf` and others. Needs `-O1` or more |
| `-fstack-protector-strong` | notices overruns of local arrays |
| `-fPIE -pie` | the program gets a different address each time |
| `-Wl,-z,relro -Wl,-z,now` | protects the tables of the linker |
| `-ftrivial-auto-var-init=zero` | variables without a value become 0 |
| `-fhardened` | most of these together (GCC 14 and newer) |

## Folders, names, libraries [Core]

| Option | Meaning |
|---|---|
| `-I folder` | look for headers here, too |
| `-isystem folder` | the same, but without warnings from there |
| `-D NAME`, `-D NAME=5` | define a macro |
| `-U NAME` | remove a macro |
| `-l name` | link with `libname`. Behind the source files! |
| `-pthread` | for programs with threads |
| `-L folder` | look for libraries here |
| `-shared`, `-fPIC` | build a shared library |
| `-static` | put all libraries into the program |
| `-MMD -MP` | write the dependencies for `make` |

## For the linker and the chip [Core]

| Option | Meaning |
|---|---|
| `-Wl,OPTION` | hands an option to the linker |
| `-Wl,-Map=file.map` | writes the map: what is where? |
| `-Wl,--print-memory-usage` | how full are flash and RAM? |
| `-Wl,--wrap=name` | redirects calls, for tests |
| `-T file.ld` | the linker script |
| `-nostdlib`, `-nostartfiles` | without the library, without its startup code |
| `--specs=nano.specs` | the small library newlib-nano |
| `--specs=nosys.specs` | empty functions for the missing operating system |
| `-mcpu=cortex-m3 -mthumb` | which core |
| `-mfpu=...`, `-mfloat-abi=hard` | use the hardware for `float`. Only if the chip has one: many Cortex-M4 and M7 do, the M3 does not |

## Are they all real? [Core]

This builds the same small program with many of these options. GCC would stop at the first one that it does not know:

```c file=tiny.c
#include <stdio.h>

int main(void)
{
    printf("built\n");
    return 0;
}
```

```output for=tiny.c
built
```

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wformat=2 \
>     -Wdouble-promotion -Wundef -Wstrict-prototypes -Wmissing-prototypes -Wcast-align=strict \
>     -Wcast-qual -Wframe-larger-than=1000 -Wstack-usage=1000 -Werror -Wno-unused -fanalyzer \
>     -g3 -Og -fno-inline -fno-builtin -fno-omit-frame-pointer -ffunction-sections \
>     -fdata-sections -fstack-usage -fsanitize=address,undefined -fno-sanitize-recover=all \
>     -Wl,--gc-sections -Wl,-Map=tiny.map tiny.c -o tiny && ./tiny
built
$ gcc -std=c23 -O2 -flto -march=native -D_FORTIFY_SOURCE=3 -fstack-protector-strong -fPIE -pie \
>     -Wl,-z,relro -Wl,-z,now -ftrivial-auto-var-init=zero -MMD -MP tiny.c -o tiny && ./tiny
built
$ gcc -std=c17 -O2 -fhardened tiny.c -o tiny && ./tiny
cc1: warning: ‘_FORTIFY_SOURCE’ is not enabled by ‘-fhardened’ because it was specified in ‘-D’ or ‘-U’ [-Whardened]
built
$ gcc -std=gnu17 -O3 -pthread -fsanitize=thread -Wl,--print-memory-usage tiny.c -o tiny && ./tiny
Memory region         Used Size  Region Size  %age Used
built
$ gcc -std=c17 --coverage -pg tiny.c -o tiny && ./tiny
built
$ gcc -std=c17 -static -Os tiny.c -o tiny && ./tiny
built
$ ls tiny*.*
tiny.c	tiny.d	tiny.gcda  tiny.gcno  tiny.map	tiny.su
```

(The warning about `-fhardened` appears on Ubuntu, because its GCC sets `_FORTIFY_SOURCE` by itself already. `tiny.d` contains the dependencies for `make`, `tiny.su` the stack usage, and `tiny.map` the map of the linker.)
