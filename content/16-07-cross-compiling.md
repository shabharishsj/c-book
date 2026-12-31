# Cross compiling

You have a finished program for the board, `hello.elf`. It lies in the folder like any other. So why not simply start it?

```console setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -g -ffreestanding -nostdlib -T chip.ld startup.c say.c hello.c -o hello.elf"
$ ./hello.elf
bash: line 3: ./hello.elf: cannot execute binary file: Exec format error
$ file hello.elf | cut -d, -f1-3
hello.elf: ELF 32-bit LSB executable, ARM, EABI5 version 1 (SYSV)
```

"Exec format error." The file is complete, and there is no mistake in it. But the processor in your PC cannot read it. The instructions are in a different language: they are for ARM, and not for your PC. (If your computer has an ARM processor itself, such as a newer Mac, the message is the same. The file is for a different kind of ARM, with 32 bits, and without any operating system.)

The compiler that has written it, on the other hand, runs on your PC without any problem. So it runs on one kind of computer, and writes machine code for another one.

In the last chapters, you have copied a long line with options for this compiler. In this chapter, you get to know each of them, and learn what goes wrong without it. After that, you open the result, and look at what is really inside.

::: goals
- Say what the name `arm-none-eabi-gcc` tells you
- Explain each option of the line with which one builds for the chip
- Recognise the typical messages when something is missing
- Look into an ELF file: sections, addresses, sizes, machine code
- Stop the program on the emulated chip with gdb
:::

## Two machines [Core]

When compiling, there are two roles. Until Part 15, one computer played both:

| Role | Here |
|---|---|
| **host**: on which the compiler runs | your PC |
| **target**: for which it translates | the Cortex-M3 |

If the two are different, it is called **cross-compiling**. The tools for it are called a **toolchain**: compiler, assembler, linker, and programs for looking at the results. Their names begin with the same prefix:

```layers alt="arm: the processor family. none: no operating system. eabi: the rules for calling functions, for embedded systems. gcc: the tool."
**arm** | **none** | **eabi** | **gcc**
processor family | operating system: none | rules for calls and data | the tool
```

The *EABI* (*embedded application binary interface*) lays down, for example, that the first argument travels in `r0`, and how large a `long` is. Only parts that keep to the same rules can be linked together. A compiler for a Raspberry Pi is called `aarch64-linux-gnu-gcc`: a different family, a different system.

## The line, piece by piece [Core]

Our program is a small greeting with three global variables. We will look for them later:

```c file=hello.c part
#include "say.h"

const char greeting[] = "Hello from the chip\n";
int answer = 42;
int counter;

int main(void)
{
    say(greeting);
    counter++;
    say_number("answer", (uint32_t)answer);
    say_number("counter", (uint32_t)counter);
    return 0;
}
```

```c file=startup.c hidden part
#include <stdint.h>

/* The first thing that runs. Explained in chapter 16-08. */
extern uint32_t stack_top, data_begin, data_end, data_source, bss_begin, bss_end;
int main(void);
void fault(void);
void stop(void);

void reset(void)
{
    uint32_t *from = &data_source;

    for (uint32_t *to = &data_begin; to < &data_end; to++) {
        *to = *from;
        from++;
    }
    for (uint32_t *to = &bss_begin; to < &bss_end; to++) {
        *to = 0;
    }
    main();
    stop();                             /* in this chapter, main may end */
}

__attribute__((section(".vectors"), used))
static const void *const vectors[] = {
    &stack_top, (const void *)reset,
    (const void *)fault, (const void *)fault    /* after a wrong access */
};
```

```c file=chip.ld hidden part
/* What goes where. Explained in chapter 16-09. */
MEMORY {
    rom (rx)  : ORIGIN = 0x00000000, LENGTH = 4M
    ram (rwx) : ORIGIN = 0x20000000, LENGTH = 4M
}
ENTRY(reset)
SECTIONS {
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > rom
    .data : { . = ALIGN(4); data_begin = .; *(.data*) . = ALIGN(4); data_end = .; } > ram AT > rom
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { . = ALIGN(4); bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
}
```

```c file=say.h hidden
#ifndef SAY_H
#define SAY_H

#include <stdint.h>

void say(const char *text);
void say_hex(const char *name, uint32_t value);         /* name 0x0000002a */
void say_number(const char *name, uint32_t value);      /* name 42 */

/* Ends the program, and QEMU with it. Only for trying things out. */
void stop(void);

#endif
```

```c file=say.c hidden part
#include "say.h"

#define UART_DATA (*(volatile uint32_t *)0x40004000)
#define UART_STATE (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL (*(volatile uint32_t *)0x40004008)
#define UART_DIVIDER (*(volatile uint32_t *)0x40004010)

enum { SENDER_FULL = 1u << 0, SENDER_ON = 1u << 0 };

void say(const char *text)
{
    UART_DIVIDER = 217;                 /* 25 MHz / 115200 */
    UART_CONTROL = SENDER_ON;
    for (; *text != '\0'; text++) {
        while (UART_STATE & SENDER_FULL) {
            /* wait until there is room */
        }
        UART_DATA = (unsigned char)*text;
    }
}

void say_hex(const char *name, uint32_t value)
{
    char text[] = " 0x00000000\n";

    for (int i = 0; i < 8; i++) {
        text[10 - i] = "0123456789abcdef"[value & 15];
        value >>= 4;
    }
    say(name);
    say(text);
}

void say_number(const char *name, uint32_t value)
{
    char text[13];
    int place = 11;

    text[11] = '\n';
    text[12] = '\0';
    do {
        place--;
        text[place] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0);
    say(name);
    say(" ");
    say(text + place);
}

/* Semihosting: asks the debugger, here QEMU, to end the program. */
void stop(void)
{
    register int operation __asm__("r0") = 0x18;
    register int reason __asm__("r1") = 0x20026;

    __asm__ volatile ("bkpt 0xAB" : "+r" (operation) : "r" (reason) : "memory");
    for (;;) {
        /* without a debugger, we stay here */
    }
}

/* The core comes here after a wrong access. See startup.c. */
void fault(void)
{
    uint32_t reason = *(volatile uint32_t *)0xE000ED28;

    say("bus fault");
    if (reason & 1u << 15) {
        say_hex(" at", *(volatile uint32_t *)0xE000ED38);
    } else {
        say_hex(", reason", reason);
    }
    stop();
}
```

```
arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -g -Wall
    -ffreestanding -nostdlib -T chip.ld startup.c say.c hello.c -o hello.elf
```

`-std=c17`, `-g`, `-Wall` and `-o` are the same as on the PC. These are the new ones:

| Option | Meaning |
|---|---|
| `-mcpu=cortex-m3` | for exactly this core. Otherwise, the compiler assumes a very old one |
| `-mthumb` | use the short instructions (*Thumb*). The Cortex-M understands no others |
| `-Os` | small in place of fast. Flash is scarce |
| `-ffreestanding` | there is no complete C library, and nothing calls `main` automatically |
| `-nostdlib` | link neither the C library nor the files that call `main` on a PC. We bring our own, `startup.c` |
| `-T chip.ld` | take this linker script: what goes where |

::: mistake The wrong core
```console setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -g -ffreestanding -nostdlib -T chip.ld startup.c say.c hello.c -o hello.elf"
$ arm-none-eabi-gcc -std=c17 -O2 -c hello.c -o old.o
$ arm-none-eabi-objdump -d --no-show-raw-insn old.o | sed -n '/<main>:/,/pop/p' | head -4
00000000 <main>:
   0:	push	{r4, lr}
   4:	ldr	r4, [pc, #56]	@ 44 <main+0x44>
   8:	ldr	r0, [pc, #56]	@ 48 <main+0x48>
$ arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -O2 -c hello.c -o new.o
$ arm-none-eabi-size old.o new.o
   text	   data	    bss	    dec	    hex	filename
    125	      4	      4	    133	     85	old.o
     97	      4	      4	    105	     69	new.o
```

**What you see:** without `-mcpu` and `-mthumb`, the code is larger. And on the chip, it crashes at the very first instruction.

**Why:** look at the addresses on the left: 0, 4, 8. Each instruction has 4 bytes. These are the old ARM instructions. The Cortex-M3 only understands Thumb instructions, of which most have 2 bytes.

**How to avoid it:** give the same options for the core to *each* call, also when linking, because there, they decide which version of libgcc is taken. In a Makefile, there is one single variable for them.
:::

### What does "freestanding" mean?

The C standard knows two kinds of environments. On your PC, it is a **hosted** one: there is a complete library, and the program begins with `main`. On the chip, it is a **freestanding** one. There, the standard only guarantees headers that need no library: `<stdint.h>`, `<stddef.h>`, `<stdbool.h>`, `<limits.h>`, `<stdarg.h>`, `<float.h>` and a few more.

So there is no `printf`, no `malloc`, no `strlen`. At first, this is unusual. But many chips do not need them at all. And in [A small C library](16-11-a-small-c-library.md), you will get them back, in a small version.

There is a trap: GCC expects four functions even in a freestanding environment, because it creates calls to them *itself*: `memcpy`, `memmove`, `memset` and `memcmp`. If you initialise a large structure, the linker may suddenly miss `memset`, although you have never written the word. Then write the function yourself, with a simple loop, or link a small C library (`-lc_nano`, see the chapter just mentioned).

## The library that is needed all the same [Core]

This program divides a large number by a small one. Harmless, isn't it?

```c file=divide.c part
#include "say.h"

int main(void)
{
    volatile uint64_t big = 1000000000000;      /* a million millions */

    big = big / 7000000;
    say_number("result", (uint32_t)big);
    return 0;
}
```

```console needs="qemu-system-arm"
$ arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -ffreestanding -nostdlib -T chip.ld startup.c say.c divide.c -o divide.elf 2>&1 | grep -m 1 -o "undefined.*"
undefined reference to `__aeabi_uldivmod'
$ arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -ffreestanding -nostdlib -T chip.ld startup.c say.c divide.c -lgcc -o divide.elf
$ qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -kernel divide.elf
result 142857
```

Nobody has called a function named `__aeabi_uldivmod`. It was the compiler. The Cortex-M3 has an instruction for dividing 32-bit numbers, `udiv`, but none for 64 bits. So GCC calls a finished function. It is in **libgcc**, a small library that belongs to the compiler itself. `-nostdlib` had thrown it out, too. `-lgcc`, *behind* the source files, brings it back.

It is the same with floating point numbers. The Cortex-M3 has no unit for them at all:

| In C | Becomes on the Cortex-M3 |
|---|---|
| `uint32_t` divided | one instruction, `udiv` |
| `uint64_t` divided | a call, `__aeabi_uldivmod` |
| `float` multiplied | a call, `__aeabi_fmul`, some dozens of clock cycles |
| `double` multiplied | a call, `__aeabi_dmul`, still slower |

So look into the list of symbols from time to time (`arm-none-eabi-nm`, see below). If you find names beginning with `__aeabi_d` there, somebody calculates with `double`, perhaps only because of a constant such as `0.5` in place of `0.5f`. This can cost several kilobytes and a lot of time.

```quiz
Q: The linker reports: undefined reference to `memset`. You have never called it. Where does it come from?
- [ ] from `startup.c` :: There, one copies by hand.
- [x] The compiler has inserted the call, for example for a large structure with `= {0}` :: Yes. GCC expects this function, also with `-ffreestanding`.
- [ ] from the linker script :: It calls no functions.
why: Write a `memset` of your own, or link a C library.
```

## Looking into the ELF file [Core]

The result of the linker is a file in the format **ELF** (*Executable and Linkable Format*). Linux uses it, too. It is like a parcel with several compartments and a table of contents. You know the most important compartments, the **sections**, from [Symbols and linking](09-04-symbols-and-linking.md):

```console setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -g -ffreestanding -nostdlib -T chip.ld startup.c say.c hello.c -o hello.elf"
$ arm-none-eabi-size -A hello.elf | grep -E 'section|text|data|bss'
section           size        addr
.text              492           0
.data                4   536870912
.bss                 4   536870916
$ arm-none-eabi-nm -n hello.elf | grep -E ' [TDBR] '
00000010 T reset
00000058 T say
00000078 T say_hex
000000d4 T say_number
00000114 T stop
00000120 T fault
00000154 T main
000001d6 T greeting
20000000 D answer
20000000 D data_begin
20000004 B bss_begin
20000004 B counter
20000004 D data_end
20000008 B bss_end
20400000 B stack_top
```

| Section | Contains | Lies in |
|---|---|---|
| `.text` | machine code and constants | flash, from 0 on |
| `.data` | variables with a starting value | RAM. But the starting values must also be in the flash |
| `.bss` | variables that begin with 0 | RAM. In the file, only the size is noted |

(536870912 is 0x20000000 in decimal, the beginning of the RAM.)

Look for the three names from our program: `greeting` is a constant, and lies in the flash (`T`, like the code, because our linker script puts both together). `answer` has a value, so `.data` (`D`). `counter` has none, so `.bss` (`B`).

And now the question that decides about the price of a chip: how much flash and how much RAM does the program need?

- **Flash** = `.text` + `.data`. The starting values count here.
- **RAM** = `.data` + `.bss` + stack + heap. The stack is in no table. You have to think of it yourself.

```console setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -g -ffreestanding -nostdlib -T chip.ld startup.c say.c hello.c -o hello.elf"
$ arm-none-eabi-size hello.elf
   text	   data	    bss	    dec	    hex	filename
    492	      4	      4	    500	    1f4	hello.elf
```

(`dec` and `hex` are simply the sum of all three.) The debugging information (`-g`) makes the *file* much larger. But it never gets onto the chip. Only the sections with code and data are loaded.

::: mental-model The removal van
An ELF file is a removal van full of boxes. On each box, there is a label: "goes into the kitchen, shelf 3". The table of contents hangs on the door. There are also papers with it, such as the plan of the old flat, which nobody unpacks at the destination (the debugging information).

The program that loads it reads the labels, and brings each box to its place.

**Where this breaks down:** the box `.bss` is empty. On its label, there is only "leave so much room free, and clean the floor". Who does the cleaning is a question for [Startup code](16-08-startup-code.md).
:::

## Tools for looking [Core]

| Tool | Shows |
|---|---|
| `arm-none-eabi-size` | how large |
| `arm-none-eabi-nm -n` | all names with their addresses, sorted |
| `arm-none-eabi-nm -S --size-sort` | the largest functions and variables last |
| `arm-none-eabi-objdump -d` | the machine code |
| `arm-none-eabi-objdump -S` | machine code with the C lines in between (needs `-g`) |
| `arm-none-eabi-readelf -a` | everything |
| `arm-none-eabi-addr2line -e x.elf 0x154` | which line in C belongs to this address? |

The last one is worth gold with a device at a customer's. It crashes, and all that you get is a number: "last address 0x0000015A". With the *same* ELF file from which it was built, you find the line. So keep the ELF file of each version that you give away.

## Stopping the chip [Core]

With a real board, a small device between USB and the chip lets you use gdb. QEMU can do the same without any device. `-S` means "wait at the beginning", and `-gdb` opens a door for the debugger. (`gdb-multiarch` is a gdb that knows many processors: `sudo apt install gdb-multiarch`.)

```console needs="gdb-multiarch" setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -g -ffreestanding -nostdlib -T chip.ld startup.c say.c hello.c -o hello.elf"
$ qemu-system-arm -M mps2-an385 -display none -monitor none -serial null -semihosting -kernel hello.elf -S -gdb tcp:127.0.0.1:47310 2> /dev/null & sleep 0.5
$ gdb-multiarch -q -batch -ex 'target remote :47310' -ex 'break main' -ex 'continue' -ex 'print answer' -ex 'print counter' -ex 'next' -ex 'next' -ex 'next' -ex 'print counter' -ex 'kill' hello.elf 2> /dev/null | grep -E '^\$|^Breakpoint 1,'
Breakpoint 1, main () at hello.c:9
$1 = 42
$2 = 0
$3 = 1
```

(In real life, one takes two terminals: QEMU in the first one, and `gdb-multiarch hello.elf` in the second one, and there one types the commands behind `-ex` one after the other. Here, `&` starts QEMU in the background, and `-batch` lets gdb work off the list and end. 47310 is any free port.)

`target remote` connects gdb with the chip. After that, everything is as in [GDB in depth](12-02-gdb-in-depth.md): breakpoints, `next`, `print`. The program runs on the chip, and the debugger on your PC. The ELF file is the dictionary between the two, because it says which address belongs to which name.

And registers of the hardware can be read as well: `x/1xw 0x40028000` shows the LEDs. (But be careful with registers that change when they are read, such as the data register of a serial port. gdb reads them just like your program.)

::: tip One Makefile for all
Nobody types these lines every day:

```make file=Makefile
CC     = arm-none-eabi-gcc
CORE   = -mcpu=cortex-m3 -mthumb
CFLAGS = -std=c17 $(CORE) -Os -g -Wall -Wextra -ffreestanding
OBJ    = startup.o say.o hello.o

hello.elf: $(OBJ) chip.ld
	$(CC) $(CORE) -nostdlib -T chip.ld $(OBJ) -lgcc -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: hello.elf
	qemu-system-arm -M mps2-an385 -display none -monitor none \
	    -serial stdio -semihosting -kernel hello.elf

clean:
	rm -f *.o *.elf
```

```console needs="qemu-system-arm"
$ make run 2>&1 | tail -3
Hello from the chip
answer 42
counter 1
```

With CMake, one uses a toolchain file for this. You know it from [CMake beyond your computer](11-10-cmake-beyond-your-computer.md).
:::

::: in-firmware Two builds, one source
Professional projects build the same source files twice: with `arm-none-eabi-gcc` for the chip, and with `gcc` for the PC, there with tests and sanitizers. Everything that knows no register runs in both. You have done this with your thermostat since Part 11. The more code lies on this side of the border, the faster you find mistakes.
:::

::: wondering Why does the program begin at an odd address?
If you look at the entry point with `readelf -h`, you find `0x11`, although `nm` says that `reset` lies at `0x10`. All ARM instructions lie at even addresses. So the lowest bit is free, and is used as a sign: 1 means "Thumb instructions are here". On a Cortex-M, it must always be 1. Whoever enters an address by hand and forgets it gets a crash with the first instruction.
:::

## Types are not the same everywhere [Deeper]

The same C code can calculate differently on the chip and on the PC, because some types have a different size or behaviour:

```c file=types.c part
#include <stddef.h>
#include "say.h"

int main(void)
{
    say_number("int      ", sizeof(int));
    say_number("long     ", sizeof(long));
    say_number("pointer  ", sizeof(void *));
    say_number("size_t   ", sizeof(size_t));
    say_number("wchar_t  ", sizeof(wchar_t));
    say(((char)-1 < 0) ? "char is signed\n" : "char is unsigned\n");
    say_number("enum     ", sizeof(enum { SMALL }));
    return 0;
}
```

```console needs="qemu-system-arm"
$ arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -ffreestanding -nostdlib -T chip.ld startup.c say.c types.c -o types.elf
$ qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -kernel types.elf
int       4
long      4
pointer   4
size_t    4
wchar_t   4
char is unsigned
enum      1
```

Two things are surprising for people coming from the PC:

- **`char` is unsigned.** `char c = -1; if (c < 0)` is false here. So for small numbers, always use `int8_t` or `uint8_t`.
- **An `enum` has only the size it needs**, here one byte. With the rules of *arm-none-eabi*, this is normal. If you send an `enum` in a structure to the PC, the two sides do not fit together.

And an overflow happens at different places: `int` has 32 bits on both, but `long` has 64 bits on your PC under Linux, and 32 on the chip. So take the types from `<stdint.h>`.

## What the options cost [Expert]

- **`-ffunction-sections -fdata-sections`** puts each function and each variable into a section of its own. With `-Wl,--gc-sections` when linking, all unused ones are then thrown away. This often saves a third. But the vector table is used by nobody in the C code. It must be marked with `KEEP` in the linker script (see [Linker scripts](16-09-linker-scripts.md)).
- **`-flto`** optimises across file borders. It saves more, and makes debugging harder.
- **`-mfloat-abi`** and `-mfpu`: cores such as the Cortex-M4F have a unit for `float`. Then `hard`, `softfp` and `soft` decide in which registers the arguments travel. All files *and* libraries must be built with the same setting, otherwise the linker complains.
- **`-Wdouble-promotion`** warns if a `float` becomes a `double` without being asked. On chips without a unit for `double`, it is worth a lot.
- **`-fshort-enums` / `-fno-short-enums`** changes the size of `enum`. Whoever mixes the two in one program gets structures that do not fit together, without any message from the compiler. Only the linker sometimes warns.
- **Reproducible builds:** if the same source is to give the same bytes again in five years, keep the version of the toolchain, for example as a container. `__DATE__` and `__TIME__` in the code prevent it.

## Exercises [Core]

The programs of these exercises run on the PC, but deal with files for the chip. For trying them out, build `hello.elf` in the folder `code/16-07-cross-compiling/` with `make`.

::: exercise 1 Where does it go?
A program for a chip contains these definitions. Say for each name whether it needs flash, RAM or both, and how many bytes. (`int` has 4 bytes.) Write down your numbers *before* you look at the program below. It contains the solution, and adds everything up:

```c
const int table[100] = {1, 2, 3};
int limits[10] = {5, 6};
int buffer[256];
static int calls;
void work(void) { int local[8]; ... }
```

```c file=ex1.c std=gnu17
#include <stdio.h>

int main(void)
{
    int text = 100 * 4;                 /* table */
    int data = 10 * 4;                  /* limits */
    int bss = 256 * 4 + 4;              /* buffer and calls */

    printf("flash %d\n", text + data);
    printf("ram %d\n", data + bss);
    return 0;
}
```

What about `local`?

::: hint
Variables with a starting value need room in both: in the flash for the value, and in the RAM for the variable.
:::

::: solution
```output for=ex1.c
flash 440
ram 1068
```

- `table` is constant: 400 bytes of flash, no RAM. Without `const`, it would need 400 bytes of *both*.
- `limits` has starting values: 40 bytes in each of them.
- `buffer` and `calls` begin with 0: 1028 bytes of RAM, no flash.
- `local` lies on the stack. It needs 32 bytes of RAM, but only while the function is running. No tool counts it in the total.

(The machine code itself comes in addition, in the flash.)
:::
:::

::: exercise 2 Is it for our chip?
Each ELF file begins with a header. (All places are counted from 0.) The first four bytes are always 0x7F, `E`, `L`, `F`. Byte 4 says 1 for 32 bits, 2 for 64 bits. Byte 5 says 1 for the small end first, 2 for the large end first. At place 18, there are two bytes with the number of the processor, in this byte order: 40 is ARM with 32 bits, 62 is x86-64, 183 is ARM with 64 bits.

Complete `describe`. It gets the first 20 bytes, and prints one line, for example `32 bits, little, ARM`.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static void describe(const uint8_t h[20])
{
    /* TODO */
    (void)h;
    printf("?\n");
}

int main(void)
{
    const uint8_t chip[20] = {0x7F, 'E', 'L', 'F', 1, 1, [18] = 40, 0};
    const uint8_t pc[20] = {0x7F, 'E', 'L', 'F', 2, 1, [18] = 62, 0};
    const uint8_t big[20] = {0x7F, 'E', 'L', 'F', 1, 2, [18] = 0, 8};
    const uint8_t text[20] = "#include <stdio.h>";

    describe(chip);
    describe(pc);
    describe(big);
    describe(text);
    return 0;
}
```

The names of the processors are `ARM`, `x86-64` and `ARM 64`. For unknown ones, it prints `processor N`, and for other files `not an ELF file`. The third one is `32 bits, big, processor 8`.

::: hint
`memcmp(h, "\x7F" "ELF", 4)`. The two texts are separate, because otherwise, `E` would be taken as a hexadecimal digit.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void describe(const uint8_t h[20])
{
    if (memcmp(h, "\x7F" "ELF", 4) != 0) {
        printf("not an ELF file\n");
        return;
    }

    int processor = h[5] == 1 ? h[18] | h[19] << 8 : h[18] << 8 | h[19];

    printf("%d bits, %s, ", h[4] == 1 ? 32 : 64, h[5] == 1 ? "little" : "big");
    switch (processor) {
    case 40:
        printf("ARM\n");
        break;
    case 62:
        printf("x86-64\n");
        break;
    case 183:
        printf("ARM 64\n");
        break;
    default:
        printf("processor %d\n", processor);
    }
}

int main(void)
{
    const uint8_t chip[20] = {0x7F, 'E', 'L', 'F', 1, 1, [18] = 40, 0};
    const uint8_t pc[20] = {0x7F, 'E', 'L', 'F', 2, 1, [18] = 62, 0};
    const uint8_t big[20] = {0x7F, 'E', 'L', 'F', 1, 2, [18] = 0, 8};
    const uint8_t text[20] = "#include <stdio.h>";

    describe(chip);
    describe(pc);
    describe(big);
    describe(text);
    return 0;
}
```

```output for=ex2.c
32 bits, little, ARM
64 bits, little, x86-64
32 bits, big, processor 8
not an ELF file
```

This is what the kernel does when you type `./hello.elf`. It looks at the number of the processor, and says "Exec format error".
:::
:::

::: exercise 3 Too large for the chip
The program calculates whether a build fits onto a chip with 64 KB of flash and 20 KB of RAM. (1 KB = 1024 bytes.) For the second set of numbers, it says "fits", although this is not true. Two things are calculated wrongly. Repair `fits`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

enum { FLASH = 64 * 1024, RAM = 20 * 1024 };

struct build {
    int text;
    int data;
    int bss;
    int stack;                          /* the largest depth, measured */
};

static bool fits(const struct build *b)
{
    int flash = b->text;
    int ram = b->data + b->bss;

    printf("flash %d of %d, ram %d of %d: ", flash, FLASH, ram, RAM);
    return flash <= FLASH && ram <= RAM;
}

int main(void)
{
    const struct build small = {30000, 500, 9000, 2000};
    const struct build large = {65000, 1200, 17000, 3000};

    printf("%s\n", fits(&small) ? "fits" : "too large");
    printf("%s\n", fits(&large) ? "fits" : "too large");
    return 0;
}
```

::: hint
Where do the starting values of `.data` come from after switching on? And what else needs RAM?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { FLASH = 64 * 1024, RAM = 20 * 1024 };

struct build {
    int text;
    int data;
    int bss;
    int stack;                          /* the largest depth, measured */
};

static bool fits(const struct build *b)
{
    int flash = b->text + b->data;              /* the starting values, too */
    int ram = b->data + b->bss + b->stack;

    printf("flash %d of %d, ram %d of %d: ", flash, FLASH, ram, RAM);
    return flash <= FLASH && ram <= RAM;
}

int main(void)
{
    const struct build small = {30000, 500, 9000, 2000};
    const struct build large = {65000, 1200, 17000, 3000};

    printf("%s\n", fits(&small) ? "fits" : "too large");
    printf("%s\n", fits(&large) ? "fits" : "too large");
    return 0;
}
```

```output for=ex3.c
flash 30500 of 65536, ram 11500 of 20480: fits
flash 66200 of 65536, ram 21200 of 20480: too large
```

If the flash is too small, the linker notices it, and refuses. If the stack is too large, *nobody* notices it: it silently grows into the variables. This is one of the nastiest mistakes on small chips.
:::
:::

::: exercise 4 Who needs the room?
Write `ex4.c`. It reads the output of `nm -S --size-sort` from standard input. Each line has the form `ADDRESS SIZE KIND NAME`, with address and size in hexadecimal. It adds up the sizes: the kinds `T`, `t`, `R`, `r` count as flash, `D`, `d` as both, `B`, `b` as RAM. Everything else, also lines that do not fit, is ignored. Then it prints `flash N`, `ram N`, and the largest symbol: `largest NAME N`, with all sizes in decimal. If several are equally large, the first one. Without any symbol, only the first two lines.

Try it with `arm-none-eabi-nm -S --size-sort hello.elf | ./ex4`.

::: hint
`sscanf(line, "%*x %x %c %99s", &size, &kind, name) == 3`. The star means: read, but do not store.
:::

::: solution
```c file=ex4.c std=gnu17 input="00000010 00000048 T reset\n000001d2 00000015 T greeting\n20000000 00000004 D answer\n20000004 00000400 b buffer\nU printf\n"
#include <stdio.h>
#include <string.h>

enum { NAME = 100, LINE = 300 };

int main(void)
{
    char line[LINE];
    char largest_name[NAME] = "";
    unsigned int largest = 0;
    unsigned int flash = 0;
    unsigned int ram = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[NAME];
        char kind = 0;
        unsigned int size = 0;

        if (sscanf(line, "%*x %x %c %99s", &size, &kind, name) != 3
            || strchr("TtRrDdBb", kind) == NULL) {
            continue;
        }
        if (strchr("TtRrDd", kind) != NULL) {
            flash += size;
        }
        if (strchr("DdBb", kind) != NULL) {
            ram += size;
        }
        if (size > largest) {
            largest = size;
            strcpy(largest_name, name);
        }
    }
    printf("flash %u\nram %u\n", flash, ram);
    if (largest > 0) {
        printf("largest %s %u\n", largest_name, largest);
    }
    return 0;
}
```

```output for=ex4.c
00000010 00000048 T reset
000001d2 00000015 T greeting
20000000 00000004 D answer
20000004 00000400 b buffer
U printf
flash 97
ram 1028
largest buffer 1024
```

```output for=ex4.c input="nothing\n"
nothing
flash 0
ram 0
```

If a program is suddenly 5 KB larger, this list tells you in one second why. Usually, it is a table without `const`, or the first `printf` with `%f`.
:::
:::

::: challenge 5 Your own readelf
Write `ex5.c`. `./ex5 FILE` reads a 32-bit ELF file with the small end first, and prints all sections that are loaded or need room in memory (flag bit 1, `ALLOC`, is set), as `NAME ADDRESS SIZE`: `.text 0x00000000 492`. The structure of the file:

| Place in the header of the file | Contains |
|---|---|
| 32, 4 bytes | where the table of the sections begins |
| 46, 2 bytes | how large one entry is |
| 48, 2 bytes | how many entries there are |
| 50, 2 bytes | which entry describes the section with the names |

| Place in an entry | Contains (4 bytes each) |
|---|---|
| 0 | place of the name in the section with the names |
| 8 | flags |
| 12 | address |
| 16 | place in the file |
| 20 | size |

If it is not such a file: `ex5: FILE: not a 32-bit ELF file` on stderr and 1. If it cannot be read: `ex5: FILE: REASON` and 1. Wrong use: `Usage: ex5 FILE` and 2. A damaged file must not make the program crash: check each place before reading there.

::: hint
Read the whole file into memory. Then write `uint32_t get32(const struct file *f, size_t place)`, which returns 0 if the place is outside.
:::

::: hint
`-fsanitize=address` and a file that you have cut off with `head -c 1000` are a good test.
:::

::: solution
```c file=ex5.c std=gnu17 args="ex5.c" exit=1
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ALLOC = 1u << 1 };

struct file {
    uint8_t *bytes;
    size_t size;
};

/* Outside of the file, everything is 0. */
static uint32_t get8(const struct file *f, size_t place)
{
    return place < f->size ? f->bytes[place] : 0;
}

static uint32_t get16(const struct file *f, size_t place)
{
    return get8(f, place) | get8(f, place + 1) << 8;
}

static uint32_t get32(const struct file *f, size_t place)
{
    return get16(f, place) | get16(f, place + 2) << 16;
}

static bool read_file(const char *name, struct file *f)
{
    FILE *in = fopen(name, "rb");
    size_t room = 0;
    size_t got = 0;

    if (in == NULL) {
        return false;
    }
    do {
        if (f->size == room) {
            room = room == 0 ? 65536 : room * 2;

            uint8_t *bigger = realloc(f->bytes, room);

            if (bigger == NULL) {
                fclose(in);
                return false;
            }
            f->bytes = bigger;
        }
        got = fread(f->bytes + f->size, 1, room - f->size, in);
        f->size += got;
    } while (got > 0);

    bool ok = !ferror(in);

    fclose(in);
    return ok;
}

static void print_name(const struct file *f, size_t place)
{
    for (uint32_t c = get8(f, place); c != 0; c = get8(f, place)) {
        putchar((int)c);
        place++;
    }
}

static void print_sections(const struct file *f)
{
    size_t table = get32(f, 32);
    size_t entry = get16(f, 46);
    uint32_t count = get16(f, 48);
    size_t names = get32(f, table + get16(f, 50) * entry + 16);

    for (uint32_t i = 0; i < count; i++) {
        size_t place = table + i * entry;

        if ((get32(f, place + 8) & ALLOC) == 0) {
            continue;
        }
        print_name(f, names + get32(f, place));
        printf(" 0x%08X %u\n", (unsigned)get32(f, place + 12),
               (unsigned)get32(f, place + 20));
    }
}

int main(int argc, char *argv[])
{
    struct file f = {0};
    int result = 0;

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 FILE\n");
        return 2;
    }
    if (!read_file(argv[1], &f)) {
        fprintf(stderr, "ex5: %s: %s\n", argv[1], strerror(errno));
        result = 1;
    } else if (f.size < 52 || memcmp(f.bytes, "\x7F" "ELF\x01\x01", 6) != 0) {
        fprintf(stderr, "ex5: %s: not a 32-bit ELF file\n", argv[1]);
        result = 1;
    } else {
        print_sections(&f);
    }
    free(f.bytes);
    return result;
}
```

```output for=ex5.c
ex5: ex5.c: not a 32-bit ELF file
```

```output for=ex5.c args="missing.elf" exit=1
ex5: missing.elf: No such file or directory
```

```output for=ex5.c args="" exit=2
Usage: ex5 FILE
```

With a real file, and with a damaged one:

```console setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -g -ffreestanding -nostdlib -T chip.ld startup.c say.c hello.c -o hello.elf; gcc -std=gnu17 -g -fsanitize=address,undefined ex5.c -o ex5"
$ ./ex5 hello.elf
.text 0x00000000 492
.data 0x20000000 4
.bss 0x20000004 4
$ head -c 1000 hello.elf > half.elf; ./ex5 half.elf; echo "result $?"
result 0
```

The cut-off file has a right beginning, but its table is missing. Because of the checks in `get8`, the program finds nothing, and does not crash.
:::
:::

## Quiz [Core]

```quiz
Q: What does the `none` in `arm-none-eabi-gcc` mean?
- [ ] no optimiser :: This is decided by `-O`.
- [x] no operating system on the target :: Yes. The program runs directly on the hardware.
- [ ] no manufacturer known :: It would be possible in this place, but the system is meant.
why: Processor, system, rules for calls.

Q: An array `int filter[500]` never changes, but was defined without `const`. What does this cost?
- [ ] nothing :: The linker takes the starting values seriously.
- [ ] 2000 bytes of flash :: This would be so with `const`.
- [x] 2000 bytes of flash and 2000 bytes of RAM :: Yes. The values are in the flash, and are copied into the RAM at the start.
why: `const` is not only good style on a chip, but saves RAM.

Q: `undefined reference to '__aeabi_dmul'`. What is the reason?
- [x] Somewhere, `double` values are multiplied, and libgcc is not linked :: Yes. `-lgcc` helps. Or perhaps `float` was meant.
- [ ] A header is missing :: This would be reported by the compiler, not by the linker.
- [ ] the wrong linker script :: It would complain about addresses.
why: What the core cannot do, a function from libgcc does.

Q: Why does the debugger need the ELF file, although the program is already on the chip?
- [ ] It loads the program again each time :: It can, but this is not the reason.
- [ ] The chip has no memory for it :: The program is in the flash.
- [x] Only in it is it written which address belongs to which name and which line :: Yes. On the chip, there are only bytes.
why: Keep the ELF file for each version that you have delivered.

Q: On the chip, `char c = 200; if (c > 100)` is true, and on your PC, it is false. Why?
- [ ] The chip calculates with 8 bits :: It calculates with 32 bits.
- [x] `char` is unsigned there and signed here :: Yes. Both are allowed by the standard.
- [ ] a mistake in the compiler :: It is laid down in the rules of the EABI.
why: For numbers, take `int8_t` or `uint8_t`.
```

::: summary
- Host: here, the compiler runs. Target: for this, it writes.
- For the core: `-mcpu=cortex-m3 -mthumb`, in every call. Without a system: `-ffreestanding -nostdlib`, and `-lgcc` for everything that the core cannot do itself.
- An ELF file contains sections with addresses. Flash = text + data. RAM = data + bss + stack.
- `size`, `nm`, `objdump`, `readelf` and `addr2line` show what is in it.
- With `gdb-multiarch` and `target remote`, one debugs on the chip.

| Message | Reason |
|---|---|
| `Exec format error` | started on the wrong machine |
| `undefined reference to '__aeabi_...'` | `-lgcc` is missing |
| `undefined reference to 'memset'` | the compiler needs it. Write it yourself, or link a library |
| `region 'rom' overflowed by ... bytes` | the program is too large for the flash |
| crash at the first instruction | wrong core, or the lowest bit of the address is 0 |
:::

One question was left open twice: the starting values of `.data` are in the flash, but the variables are in the RAM. Who copies them? And who fills `.bss` with zeros? On your PC, both had always been done when `main` began. On the chip, nobody does it, unless you write it yourself. Now we finally open the file that we have used blindly since the first chapter: [Startup code](16-08-startup-code.md).
