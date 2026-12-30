# GCC linking and size

This program does nothing. It only hands back the number 42 as its exit status:

```c file=tiny.c exit=42
int main(void)
{
    return 42;
}
```

```console
$ gcc -std=c17 tiny.c -o tiny
$ ./tiny; echo "exit status $?"
exit status 42
$ wc -c tiny
15768 tiny
```

Thousands of bytes, to say "42". Brian Raiter saw the same on his computer many years ago, and wondered how small a program for Linux can be. With his GCC of that time, the first version had 3998 bytes. Then he began to throw things out:

| Step | Bytes |
|---|---|
| straight from GCC | 3998 |
| without the names of functions (`-s`) | 2632 |
| with his own start code, and without the standard library | 372 |
| the file written by hand, byte for byte | 91 |
| the machine code hidden in the first bytes of the file, which describe the file itself (its *file header*) | 52 |
| the last seven bytes left out: they are zeros, and Linux fills up a file that is too short with zeros | 45 |

The program with 45 bytes still ran, and still handed back 42. Raiter himself writes that half of the values in this file break the rules of the file format. Nobody should build programs like that. But his way shows something useful: a program contains more than your code, and sometimes much more. Somebody has put it there.

This chapter is about this somebody, the linker. You learn to look into a finished program, to find out why something is in it, and to throw out what nobody needs. On a computer with a large disk, this is interesting. On a chip with 32 kilobytes, it is daily work.

::: goals
- List what is in a program, sorted by size, with `size`, `nm` and `objdump`
- Let the linker remove unused functions and tables
- Read a map file, and answer the question "why is this in here?"
- Say what `-flto` can do that `-O2` alone cannot, and what it costs
- Know when `-fPIC` is needed, and why
:::

## An inventory of the program [Core]

A small weather station shall be our example. It consists of a main program and a file with tools. Only *one* of the tools is used: `celsius`.

```c file=tools.h
#ifndef TOOLS_H
#define TOOLS_H

int celsius(int fahrenheit);
int rain_on_day(int day);
const char *help_text(void);

#endif
```

```c file=tools.c part
#include "tools.h"

static const int rain[2000] = {4, 0, 7, 12};    /* the rest is 0 */

int celsius(int fahrenheit)
{
    return (fahrenheit - 32) * 5 / 9;
}

int rain_on_day(int day)
{
    return rain[day];
}

const char *help_text(void)
{
    return "a long help text that nobody ever asks for";
}
```

```c file=station.c with="tools.c"
#include <stdio.h>

#include "tools.h"

int main(void)
{
    printf("%d degrees\n", celsius(86));
    return 0;
}
```

```output for=station.c
30 degrees
```

Three tools tell you what is in the finished program. The first one gives the overview:

```console
$ gcc -std=c17 -Os station.c tools.c -o station
$ size station
   text	   data	    bss	    dec	    hex	filename
   9601	    600	      8	  10209	   27e1	station
```

From [How memory behaves](07-01-how-memory-behaves.md), you know these columns. `text` is machine code and constants, `data` are variables with start values, `bss` are variables that begin with 0. (`dec` is the sum of the three, and `hex` is the same sum in hexadecimal.) On a chip, you can calculate from them what you need:

- **flash memory** = `text` + `data`. The start values must be stored somewhere while the power is off.
- **RAM** = `data` + `bss`, plus the stack and the heap, which `size` does not know.

9,600 bytes of `text` are a lot for such a small program. What needs so much room? `nm` lists all names. With `-S`, it also shows the size, and with `--size-sort`, the largest comes last:

```console continue
$ nm -S --size-sort station | tail -n 3
0000000000003f80 000000000000004c r __GNU_EH_FRAME_HDR
0000000000005dc8 00000000000001f0 d _DYNAMIC
0000000000002040 0000000000001f40 r rain
```

The four columns are: address, size, kind, name. Address and size are hexadecimal. `rain` has 0x1f40 bytes, so 8000. That is the table with 2000 values of 4 bytes each. (`r` means read-only data. The other two names belong to the start code and the loader.)

So most of our program is a table that *nobody ever looks at*. `rain_on_day` is never called.

The third tool, `objdump -h`, shows the **sections**. A section is a labelled piece of an object file. (`objdump -h` prints a lot. The part with `awk` shows only two of the columns, the name and the size.)

```console continue
$ gcc -std=c17 -Os -c tools.c
$ objdump -h tools.o | awk '$1 ~ /^[0-9]+$/ {print $2, $3}'
.text 00000031
.data 00000000
.bss 00000000
.rodata.str1.1 0000002b
.rodata 00001f40
.comment 00000027
.note.GNU-stack 00000000
.note.gnu.property 00000020
.eh_frame 00000058
```

The sizes are hexadecimal again. Look at `.text`: all three functions lie in *one* section, 0x31 bytes in total. And `.rodata` holds the table with its 0x1f40 bytes. (`.rodata.str1.1` holds the help text. The last ones are notes for tools, and you can ignore them.) This explains our problem, as you will see now.

```quiz
Q: `size` says: text 20000, data 1000, bss 6000. How much flash memory does this program need on a chip?
- [ ] 20000 bytes :: The start values of the variables in `data` must be stored in the flash, too.
- [x] 21000 bytes :: Yes, `text` + `data`. The 6000 bytes of `bss` begin with zeros, and need not be stored.
- [ ] 27000 bytes :: This is the sum of everything. But zeros are not stored. They are written at the start.
why: Flash is `text` + `data`. RAM is `data` + `bss` + stack + heap.
```

## Throwing out what nobody needs [Core]

Why does the linker not leave out the table, if nobody needs it? Because it works with *whole sections*. It takes a section, or it does not. In `tools.o`, all functions lie in the same section `.text`. `celsius` is needed, so the whole section comes along, with `rain_on_day` in it. And `rain_on_day` needs the table.

::: mental-model Moving boxes
You are moving into a small flat, and may take only what you need. But your things are packed in boxes, and the boxes are closed. The movers do not open them. If you need *one* cup from the box "kitchen", the whole box comes along, with twenty plates.

If you had packed each thing into a box of its own, the movers could leave behind everything that nobody has asked for.

- A box is a section. The movers are the linker.
- One box for each thing: `-ffunction-sections` and `-fdata-sections`.
- "Leave behind what nobody asks for": `--gc-sections`.

**Where this breaks down:** things do not ask for each other. In a program, they do. If a function comes along, everything that *it* needs must also come along, and so on.
:::

So we need two things. The compiler must pack differently, and the linker must be allowed to leave boxes behind:

- **`-ffunction-sections`** gives every function a section of its own, such as `.text.celsius`.
- **`-fdata-sections`** does the same for each global or static variable.
- **`-Wl,--gc-sections`** goes to the linker. "gc" is short for *garbage collection*: collecting the rubbish. (`-Wl,` hands an option on to the linker, as you know from [Loading a program](09-05-loading-a-program.md).)

```console
$ gcc -std=c17 -Os -ffunction-sections -fdata-sections -c tools.c
$ objdump -h tools.o | awk '$1 ~ /^[0-9]+$/ {print $2, $3}'
.text 00000000
.data 00000000
.bss 00000000
.text.celsius 00000013
.text.rain_on_day 00000012
.rodata.help_text.str1.1 0000002b
.text.help_text 0000000c
.rodata.rain 00001f40
.comment 00000027
.note.GNU-stack 00000000
.note.gnu.property 00000020
.eh_frame 00000058
```

Now there is `.text.celsius`, `.text.rain_on_day` and `.rodata.rain`, each by itself. The old `.text` is still there, but it is empty. And now the whole program:

```console
$ gcc -std=c17 -Os -ffunction-sections -fdata-sections -Wl,--gc-sections station.c tools.c -o small
$ size small
   text	   data	    bss	    dec	    hex	filename
   1463	    592	      8	   2063	    80f	small
```

Over 8000 bytes less. What is left, about 1500 bytes, is mostly the start code and information for the loader. How does the linker decide what is needed? It begins at the start of the program, `_start`, and follows every use:

```flow alt="Mark _start. Does a marked section use one without a mark? Yes: mark that one as well, and ask again. No: throw out all sections without a mark."
Put a mark on `_start` -> Does a marked section use one that has no mark yet? -yes-> Mark that one as well -> Does a marked section use one that has no mark yet?
Does a marked section use one that has no mark yet? -no-> Throw out everything without a mark [good]
```

In our program, `_start` uses `main`, and `main` uses `celsius`. These get a mark, and stay. Nobody with a mark uses `rain_on_day` or `help_text`, so they go. And with `rain_on_day`, the table goes as well: it *is* used, but only by somebody who is thrown out. You can let the linker print what it leaves out, with `--print-gc-sections`. (After `-Wl,`, you can list several options for the linker, with commas between them.)

```console match="removing unused section '\.text\.rain_on_day"
$ gcc -std=c17 -Os -ffunction-sections -fdata-sections -Wl,--gc-sections,--print-gc-sections station.c tools.c -o small 2>&1 | grep -oE "removing unused section '\.(text|rodata)\.[a-z_0-9.]+'"
removing unused section '.rodata.cst4'
removing unused section '.text.rain_on_day'
removing unused section '.rodata.help_text.str1.1'
removing unused section '.text.help_text'
removing unused section '.rodata.rain'
```

All three options are needed together. This is what happens if one part is missing:

(The first line of this block defines a small helper in the shell with the name `build`. It translates our two files with the options that you write behind `build`, and prints only the `text` size.)

```console
$ build() { gcc -std=c17 -Os "$@" station.c tools.c -o test && size test | awk 'NR == 2 {print $1}'; }
$ build
9601
$ build -Wl,--gc-sections
9601
$ build -ffunction-sections -fdata-sections
9601
$ build -ffunction-sections -fdata-sections -Wl,--gc-sections
1463
```

If the boxes are small, but the movers take everything, nothing is gained. If the movers are strict, but there is only one large box, nothing is gained either.

## Why is this in here? The map file [Core]

Sometimes, you find something in your program, and do not know who has brought it along. The linker keeps a record of its work if you ask for it, the **map file**:

```console
$ gcc -std=c17 -Os -ffunction-sections -fdata-sections -Wl,--gc-sections,-Map=station.map station.c tools.c -o small
$ wc -l station.map
555 station.map
$ grep -E '^[A-Z][a-z]+ [a-z]+ ' station.map
Merging object attributes
Merging program properties
Discarded input sections
Linker script and memory map
```

Do not be afraid of hundreds of lines. Nobody reads a map file from top to bottom. The last command shows its headings, and you go straight to the one that answers your question:

| Heading | Answers |
|---|---|
| `Archive member included ...` (only if there are static libraries) | who has brought this file of a library along? |
| `Discarded input sections` | what was thrown out? |
| `Linker script and memory map` | what lies where, from which file, and how large is it? |

For example, where did `celsius` end up?

```console match="\.text\.celsius\s+0x[0-9a-f]+\s+0x[0-9a-f]+ .*\.o" continue
$ grep -A 1 '^ .text.celsius' station.map
 .text.celsius  0x0000000000001179       0x13 /tmp/ccgXEe0E.o
                0x0000000000001179                celsius
```

The two hexadecimal numbers are the address and the size. After them comes the object file. (Its name is strange, because GCC has made this file in the folder `/tmp`, and deletes it afterwards. In a real project, where you make `tools.o` yourself with `-c`, you would see the name `tools.o` here.)

### Who has asked for it?

The first heading in the table answers the most useful question of all: who has brought this along? To see it, we build a library from two files. One function needs another, in another file:

```c file=alarm.c part
#include <stdio.h>

void log_line(const char *text);

void alarm_bell(void)
{
    log_line("alarm");
}
```

```c file=log.c part
#include <stdio.h>

void log_line(const char *text)
{
    static char history[4000];
    static size_t used = 0;

    used += (size_t)snprintf(history + used, sizeof history - used, "%s\n", text);
    if (used >= sizeof history) {
        used = 0;
    }
    puts(text);
}
```

```c file=house.c part
void alarm_bell(void);

int main(void)
{
    alarm_bell();
    return 0;
}
```

You wrote `house.c`, and only wanted a bell. A bell needs no memory of its own. But `size` shows over 4000 bytes in `bss`. Where do they come from?

```console
$ gcc -std=c17 -Os -c alarm.c log.c
$ ar rcs libhouse.a alarm.o log.o
$ gcc -std=c17 -Os house.c -o house -L . -lhouse -Wl,-Map=house.map
$ size house
   text	   data	    bss	    dec	    hex	filename
   1678	    608	   4040	   6326	   18b6	house
$ grep -A 5 '^Archive member' house.map
Archive member included to satisfy reference by file (symbol)

./libhouse.a(alarm.o)         /tmp/cc7HKwnZ.o (alarm_bell)
./libhouse.a(log.o)           ./libhouse.a(alarm.o) (log_line)

Merging object attributes
```

On the left stands what was included, and on the right, who has asked for it, and for which name. The first line says: `alarm.o` was included, because the object file of `house.c` (with a strange name again) needs `alarm_bell`. The second one says: `log.o` was included, because `alarm.o` needs `log_line`. So the bell has brought the log along, and the log has brought its history. Now you know where to begin: you could make `history` smaller, or change `alarm_bell` so that it does not need the log. (`--gc-sections` would not help here. Everything is really used.)

::: tip Look at the size regularly
Write down the numbers of `size` after each larger change. If the program suddenly grows by 10 kilobytes, you still know what you did yesterday. After three months, you search for days. In many firmware projects, a script does this after each build, and complains if a limit is crossed.
:::

## -Wl, and other options for the linker [Core]

These are the options that you will meet most often. You know some of them already:

| Option | Meaning |
|---|---|
| `-l`, `-L` | which library, and in which folder ([11-02](11-02-gcc-for-everyday-work.md)) |
| `-static` | copy the code of *all* libraries into the program, also the C library |
| `-shared` | make a shared library, not a program |
| `-s` | leave out all names, like `strip` afterwards |
| `-Wl,--gc-sections` | throw out unused sections |
| `-Wl,-Map=name.map` | write a map file |
| `-Wl,-rpath,...` | where the loader finds the libraries ([09-05](09-05-loading-a-program.md)) |
| `-T file.ld` | use your own plan for the memory (for chips, [16-09](16-09-linker-scripts.md)) |

What does `-static` cost? Look at our first program again, first in the normal way:

```console
$ gcc -std=c17 -Os tiny.c -o tiny
$ size tiny
   text	   data	    bss	    dec	    hex	filename
   1217	    544	      8	   1769	    6e9	tiny
$ gcc -std=c17 -Os -static tiny.c -o tiny-static
$ size tiny-static
   text	   data	    bss	    dec	    hex	filename
 698899	  22824	  22592	 744315	  b5b7b	tiny-static
```

Hundreds of kilobytes for returning 42! The C library for large computers was not made to be small. Its start code alone needs a lot of other parts. For chips, there are other libraries, as you will see in the firmware box.

## -flto: one look at everything [Core]

You know from [How the build works](09-03-how-the-build-works.md) that the compiler sees only one file at a time. When it translates `station.c`, it does not know what `celsius` does. So it must create a call. But the result is always the same: 86 degrees Fahrenheit are 30 degrees Celsius. Somebody who saw both files at once could write the 30 there directly.

This is what **link-time optimisation** does. With `-flto`, the compiler does not only write machine code into the object files, but also its own inner description of your program. When linking, it is called once more, and now it sees *all* files at once:

```console
$ gcc -std=c17 -O2 station.c tools.c -o apart
$ objdump -d --no-show-raw-insn apart | sed -n '/<main>:/,/ret/p' | grep -E 'call|0x1e,'
    106d:	call   1180 <celsius>
    1082:	call   1050 <__printf_chk@plt>
$ gcc -std=c17 -O2 -flto station.c tools.c -o together
$ objdump -d --no-show-raw-insn together | sed -n '/<main>:/,/ret/p' | grep -E 'call|0x1e,'
    1068:	mov    $0x1e,%edx
    107b:	call   1050 <__printf_chk@plt>
```

(You need not learn the long command. It shows the machine code of `main`, but only the calls, and lines with `0x1e`. This is 30 in hexadecimal.) Without `-flto`, there are two calls, `celsius` and `printf`. (`__printf_chk` is a more careful variant of `printf`, which Ubuntu takes with `-O2`.) With `-flto`, the call of `celsius` has disappeared. The finished 30 is put in directly.

There is a second gift. Since the compiler sees everything, it also notices if two files contradict each other. You know this trap from [Symbols and linking](09-04-symbols-and-linking.md): the linker compares only names.

```c file=sensor.c part
int sensor_value = 21;
```

```c file=display.c part
#include <stdio.h>

extern double sensor_value;

int main(void)
{
    printf("%.1f\n", sensor_value);
    return 0;
}
```

```console
$ gcc -std=c17 -Wall -Wextra -O2 sensor.c display.c -o display
$ gcc -std=c17 -Wall -Wextra -O2 -flto sensor.c display.c -o display
display.c:3:15: warning: type of ‘sensor_value’ does not match original declaration [-Wlto-type-mismatch]
    3 | extern double sensor_value;
      |               ^
sensor.c:1:5: note: type ‘int’ should match type ‘double’
    1 | int sensor_value = 21;
      |     ^
sensor.c:1:5: note: ‘sensor_value’ was previously declared here
sensor.c:1:5: note: code may be misoptimized unless ‘-fno-strict-aliasing’ is used
```

Without `-flto`, not a word, although the program reads an `int` as if it were a `double`. With `-flto`, GCC names both places: here you say `double`, and there `int`. (It cannot know which one is right. The real cure is a shared header, of course.)

The price of `-flto`:

- Linking takes longer, in large programs *much* longer. And if one file changes, the whole program is optimised again.
- It must be in *every* command, when translating and when linking, just like the sanitizers.
- Functions disappear into each other. The debugger and the lists of calls become harder to read.
- Undefined behaviour that was harmless until now, because the compiler could not see over the border of a file, can suddenly have consequences.

So it is an option for the release build, the version for the users, and one that you should test well.

```quiz
Q: What can `-flto` do that `-O2` alone cannot?
- [ ] Remove a variable that is not used inside a function :: `-O2` does this as well. It needs to see only one file for it.
- [x] Put a function from `b.c` directly into a function in `a.c` :: Yes. For this, somebody must see both files at once.
- [ ] Find the library `libm` by itself :: No, `-lm` is still needed.
why: The border between translation units is what `-flto` takes away.
```

## -fPIC: code that works anywhere [Core]

In [Making libraries](09-14-making-libraries.md), you used `-fPIC` for shared libraries. Now you can see what happens without it. This little file counts:

```c file=counter.c part
int counter;

int next(void)
{
    counter++;
    return counter;
}
```

(In the first command, `-fno-pic` says: "make code that need not work at any address". On Ubuntu, one has to ask for this, because `-fPIE` is the default there. More about it below.)

```console
$ gcc -std=c17 -O2 -fno-pic -c counter.c
$ gcc -shared counter.o -o libcounter.so 2>&1 | grep -o 'relocation R.*'
relocation R_X86_64_PC32 against symbol `counter' can not be used when making a shared object; recompile with -fPIC
$ gcc -std=c17 -O2 -fPIC -c counter.c
$ gcc -shared counter.o -o libcounter.so && echo built
built
```

What is the problem? The *machine code* of a shared library lies in memory only once, and all programs use it together. But each program has its own `counter`, and it can lie at a different address in each one. So the common machine code must not contain "the counter is *there*". This is what the message complains about.

With `-fPIC` (*position-independent code*), the code takes a small detour. Each program gets a table of its own, in which the addresses are written that are right for *this* program. The loader fills in the table at the start. The machine code then only says: "look into the table, third entry, to see where the counter is." This sentence is the same for all programs. Only the tables differ. The price is one additional access to memory.

There are several options with similar names. PIC stands for code of a library, and PIE (*position-independent executable*) for a program:

| Option | For | |
|---|---|---|
| `-fPIC` | shared libraries | you have to write it yourself |
| `-fPIE` (compiler) and `-pie` (linker) | programs that may be loaded at any address | on Ubuntu, this is the default. It makes attacks harder, see the [next chapter](11-04-gcc-security-and-target-flags.md). |
| `-fno-pie`, `-no-pie` | programs with a fixed address | rarely needed on a PC |

Remember the rule: **for a shared library, every file needs `-fPIC`. For everything else, leave it out.**

::: in-firmware What does printf cost?
On a chip, all of this is daily work. There is no shared library: everything that you use is copied into the flash. Here is our weather station, translated for a small Arm processor. This compiler brings along a C library that was made to be small, called *newlib-nano*. (You will get to know the special options at the beginning of the command in the next chapter.)

```console needs="arm-none-eabi-gcc"
$ ARM="arm-none-eabi-gcc -std=c17 -Os -mcpu=cortex-m3 -mthumb --specs=nano.specs --specs=nosys.specs"
$ $ARM station.c tools.c -o all.elf > /dev/null 2>&1
$ $ARM -ffunction-sections -fdata-sections -Wl,--gc-sections station.c tools.c -o small.elf > /dev/null 2>&1
$ $ARM -ffunction-sections -fdata-sections -Wl,--gc-sections tiny.c -o none.elf > /dev/null 2>&1
$ arm-none-eabi-size all.elf small.elf none.elf
   text	   data	    bss	    dec	    hex	filename
  15496	    108	    504	  16108	   3eec	all.elf
   7145	    100	    504	   7749	   1e45	small.elf
    992	      8	    488	   1488	    5d0	none.elf
```

(`> /dev/null 2>&1` throws away some warnings. This library knows no screen and no files, and says so.) The first line is with everything, the second without the unused parts. The third is `tiny.c`, a program without `printf`. The difference between the second and the third is nearly all `printf` and what it needs. You pay this price once: a second and a third `printf` cost only a few bytes more. For a chip with 64 kilobytes, it is acceptable. For one with 8 kilobytes, it is out of the question, and people write a tiny function of their own.

These three options stand in the build of practically every firmware: `-ffunction-sections -fdata-sections -Wl,--gc-sections`.
:::

## Mistakes everyone makes [Core]

::: mistake The linker throws out something important
A company wants each program to contain its version number, so that one can find it in the file later. Nobody in the program uses it:

```c file=version.c part
const char firmware_version[] = "VERSION 2.7";
```

```console
$ gcc -std=c17 -fdata-sections station.c tools.c version.c -o with
$ grep -c 'VERSION 2.7' with
1
$ gcc -std=c17 -fdata-sections -Wl,--gc-sections station.c tools.c version.c -o without
$ grep -c 'VERSION 2.7' without
0
```

(`grep -c` counts. 1 means that the text is in the file, and 0 that it is not.)

**What you see:** with `--gc-sections`, the version number has disappeared.

**Why:** the linker follows the uses, and nobody uses this variable. It cannot know that a *human* is interested in it. On a chip, the same can happen to a table that says which function belongs to which button or timer: only the hardware reads it, and no line of C mentions it. (This is the *vector table*, a topic of Part 16.)

**Fixed:** tell the linker that somebody needs the name, with `-Wl,--undefined=firmware_version`. (The name of the option is confusing. It means: "act as if somebody were using this name, and still looking for its definition.")

```console continue
$ gcc -std=c17 -fdata-sections -Wl,--gc-sections,--undefined=firmware_version station.c tools.c version.c -o with
$ grep -c 'VERSION 2.7' with
1
```

In a linker script, the word for this is `KEEP`. You will see it in Part 16.

**How to avoid it:** ask of everything that is read from *outside* the program: does the linker know about it?
:::

::: mistake Measuring the size of the file
Somebody wants to know whether `-g` makes the firmware too large, and compares the files with `ls -l`.

**What you see:** the file is several times larger with `-g`. So the option is removed, and from now on, nobody can use the debugger properly.

**Why:** the file also contains things that never get into the memory: names, line numbers, tables for tools. `ls` counts them as well.

**Fixed:** `size program` shows only what is really loaded.

**How to avoid it:** `ls` answers "how much room on the disk?", and `size` answers "how much memory?".
:::

Some shorter ones:

- **`--gc-sections` without `-Wl,`.** `gcc` does not know this option, and says so. It must be handed on to the linker.
- **A space inside of `-Wl,-Map=x.map`.** The shell would then cut the option into two. Write everything from `-Wl` to the end without a space.
- **`-flto` only when translating.** Write it into the link command as well, together with the same `-O`. Otherwise, the result may not be optimised as you expect.
- **Sorting `nm` without `-S`.** Then you see addresses, and not sizes.
- **Saving 200 bytes in your own code, while the library uses 20,000.** First look at the list, then begin with the largest.

::: wondering
**Why are the three options not switched on by default?** They are not free. With a section for each function, the compiler can place some things less closely together, and the linker has more work. And there is the danger from above: something is thrown out that is only used from outside.

**Can I see which *file* of my project is the largest?** Yes: `size *.o` prints one line for each object file.

**Is a smaller program also faster?** Not necessarily. `-Os` leaves out things that would cost room and save time. But code that nobody calls does not cost any time either.
:::

## Reading more in the map, and smaller tables [Deeper]

**The C library in the map.** If you link with `-static`, or for a chip, the section `Archive member included` becomes long. Each entry is one step on the way from your code to a part of the library. If you wonder why a function for floating-point numbers is in your firmware, search for its file, see who has asked for it, then who has asked for *that* one, and so on. At the end stands one of your own files, and the reason is often a `printf` with `%f`, or a `double` that you had not noticed.

**`-Wl,--print-memory-usage`** is another option for the linker. If the memory of a chip is described in a linker script, it prints how many percent of it are in use. You will use it in Part 16.

**Common text.** The linker also joins equal string constants from different files, if they are not changed anywhere. That is why two pointers to `"error"` in two files *can* be equal. Whether they are is unspecified, so never compare strings with `==`.

**`-Wl,--as-needed`** leaves out shared libraries that you have named, but do not use. On Ubuntu, this is the default. That is also a reason why `-l` must come after the files that need the library: at the beginning, nobody has asked for anything yet.

## The exact rules [Expert]

- The C standard knows neither sections nor a map file. All of this belongs to the file format (ELF on Linux and on most chips) and to the tools.
- With `-ffunction-sections`, the name is `.text.` and the name of the function. For variables, it is `.data.`, `.bss.` or `.rodata.` and the name.
- `--gc-sections` begins with the entry point (`-e`), and with everything that is marked with `KEEP` or `--undefined`. In shared libraries, all public names count as used.
- GCC 11 and later know the attribute `__attribute__((retain))` for a variable or function that must not be thrown out. It works only together with a new enough linker. `__attribute__((used))` alone stops only the *compiler* from leaving something out, not the linker.
- An object file made with `-flto` normally contains only the inner description, in a format that belongs to exactly this version of GCC. With `-ffat-lto-objects`, it also contains normal machine code. Do not hand on libraries made with `-flto` to people with other compilers.
- On some processors, there is also `-fpic` with small letters. Its table is limited in size, and accesses are faster. On x86-64, there is no difference.

## Exercises [Core]

Save your answers in `my-work/11-03/`, and check them from there with
`python3 ../../tools/try.py 11-03 1`.

::: exercise 1 Predict, then change
This program calculates from the numbers of `size` what a chip needs. What does it print?

```c file=ex1-start.c
#include <stdio.h>

struct sizes {
    long text;
    long data;
    long bss;
};

int main(void)
{
    const struct sizes program = {12000, 500, 3000};
    long flash = program.text + program.data;
    long ram = program.data + program.bss;

    printf("flash %ld, ram %ld\n", flash, ram);
    return 0;
}
```

```output for=ex1-start.c predict
flash 12500, ram 3500
```

Save it as `ex1.c`. The chip has 16384 bytes of flash and 4096 bytes of RAM. In place of the old line, print one line for each kind of memory: how many percent are in use, rounded down, and how much is left. If the rounded number is larger than 80, add the word ` careful`:

```
flash 12500 of 16384 (76%), 3884 free
ram 3500 of 4096 (85%), 596 free careful
```

::: hint
Write a function `report(name, used, available)`, and call it twice.
:::

::: hint
`used * 100 / available` calculates with whole numbers, and rounds down.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

struct sizes {
    long text;
    long data;
    long bss;
};

static void report(const char *name, long used, long available)
{
    long percent = used * 100 / available;

    printf("%s %ld of %ld (%ld%%), %ld free%s\n", name, used, available,
           percent, available - used, percent > 80 ? " careful" : "");
}

int main(void)
{
    const struct sizes program = {12000, 500, 3000};

    report("flash", program.text + program.data, 16384);
    report("ram", program.data + program.bss, 4096);
    return 0;
}
```

```output for=ex1.c
flash 12500 of 16384 (76%), 3884 free
ram 3500 of 4096 (85%), 596 free careful
```

`data` counts twice: its start values lie in the flash, and the variables themselves in the RAM. For the RAM, 80 percent is really a reason to be careful, because the stack must fit into the rest.
:::
:::

::: exercise 2 Complete the garbage collection
This program plays the linker. Each section has a size, and a list of the sections that it uses, by their index. The list ends with -1. Complete the function `keep`: it marks a section as kept, and then everything that this section uses. Two sections can also use each other. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>

#define COUNT 6

struct section {
    const char *name;
    int size;
    int uses[4];                /* ends with -1 */
    bool kept;
};

/* Marks this section, and everything that it needs. */
static void keep(struct section *all, int index)
{
    /* your code here */
}

int main(void)
{
    struct section all[COUNT] = {
        {"main", 40, {1, 2, -1}, false},
        {"celsius", 19, {-1}, false},
        {"print", 300, {5, -1}, false},
        {"rain_on_day", 18, {4, -1}, false},
        {"rain", 8000, {-1}, false},
        {"buffer", 64, {2, -1}, false},
    };
    int total = 0;

    keep(all, 0);
    for (int i = 0; i < COUNT; i++) {
        if (all[i].kept) {
            total += all[i].size;
        } else {
            printf("removing %s\n", all[i].name);
        }
    }
    printf("%d bytes kept\n", total);
    return 0;
}
```

It should print:

```
removing rain_on_day
removing rain
423 bytes kept
```

::: hint
"Everything that it uses, and everything that these use, and so on": this is a job for a function that calls itself.
:::

::: hint
`print` uses `buffer`, and `buffer` uses `print`. How do you avoid going round in circles? If a section is already kept, there is nothing left to do.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

#define COUNT 6

struct section {
    const char *name;
    int size;
    int uses[4];                /* ends with -1 */
    bool kept;
};

/* Marks this section, and everything that it needs. */
static void keep(struct section *all, int index)
{
    if (all[index].kept) {
        return;
    }
    all[index].kept = true;
    for (int i = 0; all[index].uses[i] != -1; i++) {
        keep(all, all[index].uses[i]);
    }
}

int main(void)
{
    struct section all[COUNT] = {
        {"main", 40, {1, 2, -1}, false},
        {"celsius", 19, {-1}, false},
        {"print", 300, {5, -1}, false},
        {"rain_on_day", 18, {4, -1}, false},
        {"rain", 8000, {-1}, false},
        {"buffer", 64, {2, -1}, false},
    };
    int total = 0;

    keep(all, 0);
    for (int i = 0; i < COUNT; i++) {
        if (all[i].kept) {
            total += all[i].size;
        } else {
            printf("removing %s\n", all[i].name);
        }
    }
    printf("%d bytes kept\n", total);
    return 0;
}
```

```output for=ex2.c
removing rain_on_day
removing rain
423 bytes kept
```

It is important to set the mark *before* looking at the uses. Otherwise, `print` and `buffer` would call each other without end. The table `rain` *is* used, by `rain_on_day`. But nobody reaches `rain_on_day`, so both go.
:::
:::

::: exercise 3 Repair the size list
This program reads lines in the format of `nm -S`: address, size, kind and name. It should add up the sizes, and name the largest entry. For

```
00001149 00000013 T celsius
00002040 00001f40 r rain
0000115c 00000040 T main
```

it should print

```
3 symbols, 8083 bytes
largest: rain with 8000 bytes
```

It has three mistakes. Save it as `ex3.c`. (To try it, type the three lines and then Ctrl+D, or put them into a file: `./ex3 < list.txt`.)

```c file=ex3-starter.c starter input="00001149 00000013 T celsius\n00002040 00001f40 r rain\n0000115c 00000040 T main\n"
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[300] = "";
    char largest[100] = "";
    unsigned long most = 0;
    unsigned long total = 0;
    int count = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        unsigned long size = 0;
        char name[100] = "";

        if (sscanf(line, "%*s %lu %*s %99s", &size, name) != 2) {
            continue;
        }
        count++;
        total += size;
        if (size < most) {
            most = size;
        }
        strcpy(largest, name);
    }
    printf("%d symbols, %lu bytes\n", count, total);
    printf("largest: %s with %lu bytes\n", largest, most);
    return 0;
}
```

::: hint
How does `nm` write its numbers? `0x13` is 19.
:::

::: hint
The other two mistakes are in the lines with `most` and `largest`. When should the name be remembered?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion" input="00001149 00000013 T celsius\n00002040 00001f40 r rain\n0000115c 00000040 T main\n"
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[300] = "";
    char largest[100] = "";
    unsigned long most = 0;
    unsigned long total = 0;
    int count = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        unsigned long size = 0;
        char name[100] = "";

        if (sscanf(line, "%*s %lx %*s %99s", &size, name) != 2) {
            continue;
        }
        count++;
        total += size;
        if (size > most) {
            most = size;
            strcpy(largest, name);
        }
    }
    printf("%d symbols, %lu bytes\n", count, total);
    printf("largest: %s with %lu bytes\n", largest, most);
    return 0;
}
```

```output for=ex3.c
00001149 00000013 T celsius
00002040 00001f40 r rain
0000115c 00000040 T main
3 symbols, 8083 bytes
largest: rain with 8000 bytes
```

`%lx` reads hexadecimal digits into an `unsigned long`. The star in `%*s` means "read, but do not store", so these fields do not count in the result of `sscanf`. Try it with a real program: `nm -S station | ./ex3`. There, some lines have no size, such as `00004020 b buffer`. Then `%lx` takes the `b` for a hexadecimal number! But after that, only *one* word is left for the last two fields, so `sscanf` hands back 1, and the line is skipped. That is why the kind is read as a whole word with `%*s`, and not as a single character with `%*c`.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`. It reads lines in the same format as in exercise 3, and adds up the sizes for each *kind* of memory:

- `T`, `t`, `R` and `r` count as `text`
- `D` and `d` count as `data`
- `B` and `b` count as `bss`
- All other letters count as `other`.

Then it prints what the program needs on a chip. For

```
00001149 00000013 T celsius
00002040 00001f40 r rain
00004010 00000004 D limit
00004020 00000400 b buffer
00004420 00000008 V odd
```

it prints

```
text 8019
data 4
bss 1024
other 8
flash 8023, ram 1028
```

Lines that do not fit are ignored. The last line contains only `text`, `data` and `bss`, and not `other`.

::: hint
An `enum` for the four kinds, with a fifth name at the end, such as `KIND_COUNT`. Its value is 4, just right as the size of an array with four totals.
:::

::: hint
Read the kind as a short word with `%7s`, and take its first character. (With `%c`, a line such as `00004020 b short`, which has no size, would be read wrongly. Try it: `b` is also a hexadecimal number.)
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="00001149 00000013 T celsius\n00002040 00001f40 r rain\n00004010 00000004 D limit\n00004020 00000400 b buffer\n00004420 00000008 V odd\n"
#include <stdio.h>

enum kind { KIND_TEXT, KIND_DATA, KIND_BSS, KIND_OTHER, KIND_COUNT };

static enum kind kind_of(char letter)
{
    switch (letter) {
    case 'T':
    case 't':
    case 'R':
    case 'r':
        return KIND_TEXT;
    case 'D':
    case 'd':
        return KIND_DATA;
    case 'B':
    case 'b':
        return KIND_BSS;
    default:
        return KIND_OTHER;
    }
}

int main(void)
{
    static const char *const names[KIND_COUNT] = {
        [KIND_TEXT] = "text",
        [KIND_DATA] = "data",
        [KIND_BSS] = "bss",
        [KIND_OTHER] = "other",
    };
    unsigned long totals[KIND_COUNT] = {0};
    char line[300] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        unsigned long size = 0;
        char kind[8] = "";
        char name[100] = "";

        if (sscanf(line, "%*s %lx %7s %99s", &size, kind, name) == 3) {
            totals[kind_of(kind[0])] += size;
        }
    }
    for (int i = 0; i < KIND_COUNT; i++) {
        printf("%s %lu\n", names[i], totals[i]);
    }
    printf("flash %lu, ram %lu\n", totals[KIND_TEXT] + totals[KIND_DATA],
           totals[KIND_DATA] + totals[KIND_BSS]);
    return 0;
}
```

```output for=ex4.c
00001149 00000013 T celsius
00002040 00001f40 r rain
00004010 00000004 D limit
00004020 00000400 b buffer
00004420 00000008 V odd
text 8019
data 4
bss 1024
other 8
flash 8023, ram 1028
```

```output for=ex4.c input="nothing here\n00004020 b short\n                 U printf\n"
nothing here
00004020 b short
                 U printf
text 0
data 0
bss 0
other 0
flash 0, ram 0
```

Compare it with `size` for a real program: `nm -S station | ./ex4`. The numbers of `size` are a little larger, because not everything in a program has a name.
:::
:::

::: challenge 5 What has grown?
Yesterday, the program was smaller. Write `ex5.c`, which compares two lists. The input contains the old list, a line with only `---`, and the new list. Each line consists of a name and a decimal size. The program prints every difference, first in the order of the new list, and then what has disappeared:

```
main 120
rain 8000
bell 30
---
main 150
bell 30
log 4096
```

gives

```
main +30
log new 4096
rain gone 8000
total -3874
```

Entries that have not changed are not printed. The total is the sum of the new list minus the sum of the old one, always with a sign. If the two lists are equal, print only `no change`. At most 200 entries per list are needed. Ignore more than that.

::: hint
A structure with a name and a size, and a structure `list` with an array and a count. One function reads until `---` or the end. You can call it twice.
:::

::: hint
`%+ld` always prints a sign. Write a function `find(list, name)`, which looks for a name in a list. Something is "gone" if it is in the old list, and not in the new one.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="main 120\nrain 8000\nbell 30\n---\nmain 150\nbell 30\nlog 4096\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_ENTRIES 200

struct entry {
    char name[64];
    long size;
};

struct list {
    struct entry entries[MAX_ENTRIES];
    int count;
};

/* Reads up to a line with ---, or to the end. */
static void read_list(struct list *list)
{
    char line[200] = "";

    list->count = 0;
    while (fgets(line, sizeof line, stdin) != NULL) {
        struct entry entry = {"", 0};

        if (strcmp(line, "---\n") == 0) {
            return;
        }
        if (sscanf(line, "%63s %ld", entry.name, &entry.size) == 2
            && list->count < MAX_ENTRIES) {
            list->entries[list->count] = entry;
            list->count++;
        }
    }
}

static const struct entry *find(const struct list *list, const char *name)
{
    for (int i = 0; i < list->count; i++) {
        if (strcmp(list->entries[i].name, name) == 0) {
            return &list->entries[i];
        }
    }
    return NULL;
}

int main(void)
{
    static struct list before;
    static struct list after;
    long total = 0;
    bool changed = false;

    read_list(&before);
    read_list(&after);
    for (int i = 0; i < after.count; i++) {
        const struct entry *new_one = &after.entries[i];
        const struct entry *old_one = find(&before, new_one->name);

        if (old_one == NULL) {
            printf("%s new %ld\n", new_one->name, new_one->size);
            total += new_one->size;
            changed = true;
        } else if (old_one->size != new_one->size) {
            printf("%s %+ld\n", new_one->name, new_one->size - old_one->size);
            total += new_one->size - old_one->size;
            changed = true;
        }
    }
    for (int i = 0; i < before.count; i++) {
        const struct entry *old_one = &before.entries[i];

        if (find(&after, old_one->name) == NULL) {
            printf("%s gone %ld\n", old_one->name, old_one->size);
            total -= old_one->size;
            changed = true;
        }
    }
    if (changed) {
        printf("total %+ld\n", total);
    } else {
        printf("no change\n");
    }
    return 0;
}
```

```output for=ex5.c
main 120
rain 8000
bell 30
---
main 150
bell 30
log 4096
main +30
log new 4096
rain gone 8000
total -3874
```

```output for=ex5.c input="a 1\nb 2\n---\nb 2\na 1\n"
a 1
b 2
---
b 2
a 1
no change
```

```output for=ex5.c input="a 5\n"
a 5
a gone 5
total -5
```

The two lists are `static`, because together they need almost 30 kilobytes, a lot for the stack. A real tool of this kind is `bloaty`. It compares two finished programs directly.
:::
:::

## Quiz [Core]

```quiz
Q: You translate with `-ffunction-sections -fdata-sections`, but the program does not become smaller. What is missing?
- [ ] `-Os` :: This makes the functions smaller, but does not remove unused ones from other files.
- [x] `-Wl,--gc-sections` :: Yes. The boxes are small now, but the linker still takes all of them.
- [ ] `-s` :: This removes names from the file, and not code from the memory.
why: The compiler packs, and the linker throws out. You need both.

Q: You find a function `log_line` in your firmware, and have never called it. Where do you find out who needs it?
- [ ] In the output of `size` :: It shows only totals.
- [ ] With `objdump -h` :: It shows sections and their sizes, and no reasons.
- [x] In the map file, under "Archive member included" :: Yes. It says what was included, and who has asked for it.
why: `-Wl,-Map=name.map` writes this file.

Q: What does `size` show for `static char buffer[5000];` without start values?
- [x] 5000 more in `bss` :: Yes. It needs RAM, but no room in the flash.
- [ ] 5000 more in `text` :: Machine code and constants are there.
- [ ] 5000 more in `data` :: Only if at least one start value is not 0.
why: Zeros need not be stored. `bss` is only a number: "so many bytes must be 0 at the start".

Q: Which files must be translated with `-fPIC`?
- [ ] All files of every program :: For a program, the default of the system is right.
- [x] All files that go into a shared library :: Yes. The library lies at another address in each program.
- [ ] Only the file with `main` :: A shared library normally has no `main` at all.
why: Without it, the linker says "recompile with -fPIC".

Q: A program worked for years. With `-flto`, it suddenly gives wrong results. What is most likely?
- [ ] `-flto` is meant only for C++ :: It works for C just as well.
- [ ] The libraries were named in the wrong order :: Then you would get a message from the linker, and no program.
- [x] It contains undefined behaviour that was hidden until now :: Yes. The compiler now sees over the borders of the files, and can draw more conclusions.
why: Look at the warnings with `-flto`, for example `-Wlto-type-mismatch`, and use the sanitizers.
```

## Summary [Core]

::: summary
- `size` for the overview, `nm -S --size-sort` for the largest pieces, `objdump -h` for the sections.
- Flash = `text` + `data`. RAM = `data` + `bss` + stack + heap.
- The linker takes whole sections. Small sections and `--gc-sections` together remove what nobody reaches.
- The map file says what lies where, and who has asked for it.
- `-flto` optimises over the borders of files, and finds contradictions between them. It is needed in every step.
- `-fPIC` for all files of a shared library.

| To do this | Write this |
|---|---|
| the ten largest names | `nm -S --size-sort program \| tail` |
| throw out unused things | `-ffunction-sections -fdata-sections -Wl,--gc-sections` |
| what was thrown out? | `-Wl,--print-gc-sections` |
| map file | `-Wl,-Map=program.map` |
| keep a name all the same | `-Wl,--undefined=name` |
| optimise everything together | `-O2 -flto` |
| shared library | `gcc -fPIC -shared a.c -o liba.so` |
:::

In the firmware box, there was a line with strange options: `-mcpu=cortex-m3 -mthumb --specs=nano.specs`. They tell GCC which processor the program is for. The next chapter explains them, together with a few options that make life hard for attackers. And at its end, there are four ready-made sets of options that you can copy into your projects.
