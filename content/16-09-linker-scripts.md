# Linker scripts

Some lines of C can be compiled without any mistake, although a name in them exists nowhere:

```c
extern uint32_t data_begin;
extern uint32_t stack_top;
```

These come from our startup file. If you search the whole project for the place at which `stack_top` is defined, you find nothing. No `uint32_t stack_top = ...;`, in no C file. And yet the linker does not complain. And the address of `stack_top` was `0x20400000` in the last chapter, exactly the end of the RAM of our board. How does it know that?

For eight chapters, there has been a file in the folder which we have passed on to the linker with `-T chip.ld`. It contains no C, and it is quite short. But every single address in your program was decided there: where the code begins, where the variables lie, where the stack starts.

If you write no script of your own, the linker takes a built-in one. It is made for your PC. For a chip, it is wrong. So sooner or later, everybody who writes firmware needs to open this file, usually on the day on which the message `region 'ram' overflowed` appears for the first time.

::: goals
- Read a linker script line by line
- Explain why `.data` has two addresses
- Use names from the script correctly in C
- Say what `KEEP` is for
- Let the linker stop the build when the memory gets scarce
:::

## What the linker decides [Core]

The compiler translates each C file on its own. In the resulting `.o` files, there are sections, but no final addresses. The linker makes *one* program out of them. For this, it needs two pieces of information that only you have:

1. **What memory is there?** Where does it begin, and how large is it?
2. **What goes where?** Code into the flash, variables into the RAM.

A linker script has two parts for exactly this. Here is a complete one. It is like our `chip.ld`, only written more spaciously, and for a smaller chip with 64 KB of flash and 20 KB of RAM:

```c file=small.ld part
/* 1. Which memory is there? */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}

ENTRY(reset)

/* 2. What goes where? */
SECTIONS
{
    .text :
    {
        KEEP(*(.vectors))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > flash

    .data :
    {
        data_begin = .;
        *(.data*)
        . = ALIGN(4);
        data_end = .;
    } > ram AT > flash

    data_source = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        bss_begin = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        bss_end = .;
    } > ram

    stack_top = ORIGIN(ram) + LENGTH(ram);

    ASSERT(stack_top - bss_end >= 2K, "less than 2 KB left for the stack")
}
```

Let us go through it.

### MEMORY

One line for each kind of memory: a name of your choice, the permitted uses (`r` read, `w` write, `x` execute), the beginning, and the length. The numbers are in the data sheet. This is the only part that is different from chip to chip. For the next larger model of the same family, one often changes only two numbers.

### ENTRY

`ENTRY(reset)` names the first function. The core does not need this, because it looks into the vector table. But the debugger and the linker want to know where everything begins.

### SECTIONS

Each block describes one section of the finished program. `.text : { ... } > flash` means: "make a section `.text` out of everything in the brackets, and put it into the memory `flash`".

Inside, there are patterns. `*(.text*)` means: from all files (`*`), all sections whose names begin with `.text`. The compiler calls the section for code `.text`, the one for constants `.rodata`, and with certain options, each function gets one of its own, such as `.text.main`. The star at the end catches these, too.

For `.bss`, there are two more words: `(NOLOAD)` means that this section has no content that would have to be stored. And `*(COMMON)` collects variables without a starting value from very old object files.

The order counts. `.vectors` stands first, so it lies at the beginning of the flash. That is where the core looks for it.

### The dot

The dot is the **present address**. It moves forward with everything that is put down. One can read it: `data_begin = .;` creates a name for the present place. And one can move it: `. = ALIGN(4);` moves it to the next address that is divisible by 4.

::: mental-model Filling a shelf
Somebody is filling a long shelf from left to right. The dot is the finger that points to the next free place. "All red books" (`*(.text*)`): they are put down, and the finger moves on behind them. "Stick on a label here" (`data_begin = .`): a small label is stuck to the edge of the shelf. It needs no room. "Go on to the next whole compartment" (`ALIGN(4)`): the finger jumps, and a small gap remains.

**Where this breaks down:** there is one shelf for each memory, and each has its own finger. And with `.data`, the books are put down on *two* shelves at the same time, as you will see now.
:::

## Two addresses for .data [Core]

`} > ram AT > flash`: this is the strangest line. It says that `.data` has two addresses:

- **VMA** (*virtual memory address*): where the section is *when the program is running*. (The word "virtual" has only historical reasons here.) This is `> ram`. All instructions that use `answer` are translated with this address.
- **LMA** (*load memory address*): where its content lies *before the start*. This is `AT > flash`. The starting values are stored there, directly behind the code.

For `.text`, both are the same, because the code runs directly from the flash. For `.data`, they are different, and the startup code has to bridge the gap: it copies from the LMA to the VMA. With `LOADADDR(.data)`, the script tells it the LMA. `data_begin` is the VMA.

Without `AT > flash`, both addresses would be in the RAM. The linker would not complain. A debugger or QEMU would even load the starting values directly into the RAM, and everything would work. But after switching the device off and on, they would be gone.

We look at it with our small program (`answer = 42`, and `counter` without a value), and the startup file from the last chapter:

```c file=startup.c part hidden
#include <stdint.h>

/* Places from the linker script. Only their addresses are interesting. */
extern uint32_t stack_top;
extern uint32_t data_source;                    /* in the flash */
extern uint32_t data_begin;
extern uint32_t data_end;
extern uint32_t bss_begin;
extern uint32_t bss_end;

int main(void);
void stop(void);

/* The first function of all. */
void reset(void)
{
    const uint32_t *from = &data_source;

    for (uint32_t *to = &data_begin; to < &data_end; to++) {
        *to = *from;
        from++;
    }
    for (uint32_t *to = &bss_begin; to < &bss_end; to++) {
        *to = 0;
    }
    main();
    stop();                                     /* only for our experiments */
    for (;;) {
        /* main must not return. If it does, stay here. */
    }
}

/* For everything for which the program has no function of its own. */
void unexpected(void)
{
    for (;;) {
        /* stay here, so that the debugger can find us */
    }
}

/* weak: if the program defines a function with this name, it wins. */
__attribute__((weak, alias("unexpected"))) void nmi(void);
__attribute__((weak, alias("unexpected"))) void fault(void);
__attribute__((weak, alias("unexpected"))) void svc(void);
__attribute__((weak, alias("unexpected"))) void pendsv(void);
__attribute__((weak, alias("unexpected"))) void systick(void);

typedef void (*handler)(void);

__attribute__((section(".vectors"), used))
static const union {
    const void *stack;
    handler function;
} vectors[16] = {
    [0] = {.stack = &stack_top},
    [1] = {.function = reset},
    [2] = {.function = nmi},
    [3] = {.function = fault},                  /* HardFault */
    [4] = {.function = fault},                  /* memory protection */
    [5] = {.function = fault},                  /* bus */
    [6] = {.function = fault},                  /* invalid instruction */
    [11] = {.function = svc},
    [14] = {.function = pendsv},
    [15] = {.function = systick}
};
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

```c file=main.c part hidden
#include "say.h"

int answer = 42;
int counter;

int main(void)
{
    say_number("answer", (uint32_t)answer);
    say_number("counter", (uint32_t)counter);
    return 0;
}
```

```console setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib -T small.ld startup.c say.c main.c -o small.elf"
$ arm-none-eabi-readelf -l -W small.elf | grep -E 'VirtAddr|LOAD' | tr -s ' '
 Type Offset VirtAddr PhysAddr FileSiz MemSiz Flg Align
 LOAD 0x010000 0x00000000 0x00000000 0x001f8 0x001f8 R E 0x10000
 LOAD 0x020000 0x20000000 0x000001f8 0x00004 0x00008 RW 0x10000
```

Look at the columns VirtAddr (VMA) and PhysAddr (LMA). The first line with LOAD is the code: twice 0. The second one contains `.data` and `.bss`: `0x20000000` when running, but `0x000001f8` in the flash. FileSiz is 4, only `answer`. MemSiz, the room in the memory, is 8, because `counter` in `.bss` comes in addition. It needs no room in the file.

```layers alt="Flash from 0: vectors, code, constants, then the starting values of .data. RAM from 0x20000000: .data, .bss, free room, stack from the top."
**Flash** | vectors | code | constants | values of `.data`
**RAM** | `.data` | `.bss` | free | stack, from above
```

```quiz
Q: You leave out `AT > flash` behind `.data`. What happens on a real chip?
- [ ] The linker reports a mistake :: For it, this is a permitted script.
- [ ] nothing :: Then nobody would need these two words.
- [x] After switching on, the starting values are missing :: Yes. They would be stored only for the RAM, and this is empty after switching on.
why: In QEMU or with a debugger, it can even work, because these load directly into the RAM. After pulling the plug, it fails.
```

## Names from the script in C [Core]

The script defines names such as `data_begin`. They are not variables. A name in a linker script is only an **address with a label**. There is no memory cell with a content that belongs to it.

But C only knows variables and functions. So one pretends that there is a variable at this address, and then only uses its *address*:

```c
extern uint32_t data_begin;             /* "something" lies there */

uint32_t *p = &data_begin;              /* right: the address */
uint32_t x = data_begin;                /* wrong: the content at this place */
```

::: mistake The & is missing
Somebody wants to know how large the RAM is, and defines `ram_size = LENGTH(ram);` in the script.

```c
extern uint32_t ram_size;

uint32_t wrong = ram_size;              /* reads the memory at address 20480! */
uint32_t right = (uint32_t)&ram_size;   /* 20480 */
```

**What you see:** a completely senseless number, or a bus fault.

**Why:** the value of the name *is* the address. `ram_size` without `&` goes to the address 20480 and fetches what lies there.

**How to avoid it:** always write `&` in front of names from the script. Many declare them as an array, `extern uint32_t data_begin[];`. Then the name itself is already the address, and one cannot forget anything.
:::

## KEEP, and throwing away what is unused [Core]

Usually, a library contains many functions, and you need three of them. Two options together remove the rest:

- `-ffunction-sections -fdata-sections` when compiling: each function and each variable gets a section of its own.
- `-Wl,--gc-sections` when linking: throw away every section that nobody refers to. (*gc* means *garbage collection*.)

```c file=extra.c part
#include "say.h"

/* Nobody calls these two. */
void never_called(void)
{
    say("this text is never printed, but it needs room in the flash\n");
}

const uint32_t unused_table[200] = {1, 2, 3};
```

```console setup="shopt -s expand_aliases; alias build='arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib'; alias board='timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting'"
$ build -T small.ld startup.c say.c main.c extra.c -o all.elf
$ build -ffunction-sections -fdata-sections -Wl,--gc-sections -T small.ld startup.c say.c main.c extra.c -o used.elf
$ arm-none-eabi-size all.elf used.elf
   text	   data	    bss	    dec	    hex	filename
   1376	      4	      4	   1384	    568	all.elf
    504	      4	      4	    512	    200	used.elf
```

But how does the linker know what is used? It begins at `ENTRY(reset)`, and follows all references from there: `reset` calls `main`, `main` calls `say_number`, and so on. What it does not reach is thrown away.

And who refers to the vector table? *Nobody.* No C function reads it. Only the hardware does. So it would be thrown away, too. **`KEEP`** says: this one remains, no matter what. We try what happens without it. (`sed` makes a copy of the script here, in which the word `KEEP` and its brackets are missing.)

```console needs="qemu-system-arm" setup="shopt -s expand_aliases; alias build='arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib'; alias board='timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting'"
$ sed 's/KEEP(\(.*\))$/\1/' small.ld > nokeep.ld
$ build -ffunction-sections -Wl,--gc-sections -T nokeep.ld startup.c say.c main.c -o nokeep.elf
$ arm-none-eabi-nm nokeep.elf | grep -c vectors
0
$ board -kernel nokeep.elf 2>&1 | head -1
qemu: fatal: Lockup: can't escalate 3 to HardFault (current priority -1)
```

There is no table in the file any more. At address 0, there is now ordinary code. The core takes its first two words for a stack address and a start address, and goes astray at once. (*Lockup* means: while dealing with a fault, there was another one. Then the core gives up.) The compiler, the linker and the C code were all satisfied.

## When it gets tight [Core]

The great advantage of `MEMORY`: the linker calculates along. If something does not fit, it refuses.

```c file=big.c part
char buffer[30000];

int main(void)
{
    buffer[0] = 1;
    return buffer[1];
}
```

```console setup="shopt -s expand_aliases; alias build='arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib'; alias board='timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting'"
$ build -T small.ld startup.c say.c big.c -o big.elf 2>&1 | grep -o 'region.*overflowed.*'
region `ram' overflowed by 9520 bytes
$ sed 's/30000/19000/' big.c > tight.c
$ build -T small.ld startup.c say.c tight.c -o tight.elf 2>&1 | grep -o 'less.*'
less than 2 KB left for the stack
```

The first message comes by itself. The second one is from us. 19,000 bytes would fit into 20 KB, but then there would be less than 2 KB for the stack. The linker cannot know how much stack you need. But with **`ASSERT`**, you tell it your minimum. This one line has saved many nights.

How much is still free is shown by one more option:

```console setup="shopt -s expand_aliases; alias build='arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib'; alias board='timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting'"
$ build -T small.ld -Wl,--print-memory-usage startup.c say.c main.c -o small.elf
Memory region         Used Size  Region Size  %age Used
           flash:         508 B        64 KB      0.78%
             ram:           8 B        20 KB      0.04%
```

And if you want to know *who* needs the room, let the linker write a **map file**: `-Wl,-Map=out.map`. It contains each section of each file with its address and size. When a program suddenly grows, compare the map files of the two versions.

::: tip Begin with the script of the maker
Nobody writes a linker script from an empty file. The makers deliver one for each chip. Take it, and change what you need. But read it once completely. Now you can. If you find words such as `PROVIDE(name = ...)`: this defines a name only if nobody else has done so.
:::

::: in-firmware Several programs in one chip
With a bootloader, the flash is divided: for example, 16 KB for the bootloader, and then the program. So there are two scripts. In that of the program, there is `ORIGIN = 0x00004000, LENGTH = 48K`. If one forgets this, the program overwrites the bootloader when it is flashed, or it runs and jumps to wrong addresses at the first call. Such mistakes are always found last, because the C code is completely right.
:::

::: wondering Why does the PC not need all this?
It does. `gcc hello.c -Wl,--verbose` prints the built-in script, about 250 lines long. But on the PC, the kernel gives each program its own memory, with virtual addresses that it translates by itself. So one script fits all. On a chip, each model has a different memory, and the addresses in the program are the real ones.
:::

## Sections of your own [Deeper]

With `__attribute__((section("name")))`, you can put a variable or a function into a section of your own, and decide in the script where it goes. Three typical uses:

```c file=special.ld part
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
ENTRY(reset)
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash

    /* 1. A table that grows from several files */
    .commands :
    {
        commands_begin = .;
        KEEP(*(.commands))
        commands_end = .;
    } > flash

    .data : { data_begin = .; *(.data*) . = ALIGN(4); data_end = .; } > ram AT > flash
    data_source = LOADADDR(.data);

    /* 2. Survives a reset: outside of .bss, so nobody clears it */
    .noinit (NOLOAD) : { *(.noinit) . = ALIGN(4); } > ram

    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
}
```

```c file=commands.c part
#include "say.h"

struct command {
    const char *name;
    void (*run)(void);
};

/* Puts an entry into the table. Any file can do this. */
#define COMMAND(function) \
    __attribute__((section(".commands"), used)) \
    static const struct command function##_entry = {#function, function}

static void status(void)
{
    say("all is well\n");
}
COMMAND(status);

static void version(void)
{
    say("version 1\n");
}
COMMAND(version);

extern const struct command commands_begin[];
extern const struct command commands_end[];

/* Nobody clears these two. After switching on, they contain anything. */
__attribute__((section(".noinit"))) static uint32_t check;
__attribute__((section(".noinit"))) static uint32_t starts;

enum { CHECK = 0x600D };

int main(void)
{
    if (check != CHECK) {               /* just switched on: begin at 0 */
        check = CHECK;
        starts = 0;
    }
    starts++;                           /* after a reset: goes on counting */
    say_number("start number", starts);
    for (const struct command *c = commands_begin; c < commands_end; c++) {
        say(c->name);
        say(": ");
        c->run();
    }
    return 0;
}
```

```console needs="qemu-system-arm" setup="shopt -s expand_aliases; alias build='arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib'; alias board='timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting'"
$ build -T special.ld startup.c say.c commands.c -o commands.elf
$ board -kernel commands.elf
start number 1
version: version 1
status: all is well
```

Nowhere is there a list of all commands. Each file adds its own, and the linker collects them. (In which order the entries of *one* file appear is decided by the compiler. Here, it has turned them round. So never rely on it. If the order matters, sort them.) So a new file with a new command is enough, and nobody has to change a central table. Linux and Zephyr are full of this technique.

`check` and `starts` show the second use: they lie in `.noinit`, which the startup code does not touch. So they survive a reset, as long as the current stays on.

The third use, functions that run from the RAM, comes in the [next chapter](16-10-attributes-and-placement.md).

## Details [Expert]

- **`NOLOAD`** means: this section has no content in the file. `.bss` is normally recognised by itself. But for `.noinit`, it is necessary, otherwise zeros could be written when flashing.
- **`/DISCARD/ : { *(.comment) }`** throws sections away on purpose. In many scripts, `.ARM.exidx` appears, a table for C++ exceptions. If one forgets it in the script, the linker puts it anywhere, and this can shift other sections. (`--orphan-handling=warn` reports such homeless sections.)
- **`COMMON`:** formerly, GCC put uninitialised global variables there. Since version 10, they go directly into `.bss`. The line remains for old object files.
- **Gaps through `ALIGN`** are filled with zeros in the flash. With `=0xFF` behind a section, one can choose the value that erased flash has anyway. This saves writing.
- **The heap:** a C library with `malloc` asks for memory over `_sbrk`. This function usually begins at a name such as `end` or `_end` from the script, and goes up towards the stack. Both share the free room, and nobody watches the border, unless you do it in `_sbrk`.
- **The location counter in `.data`** counts VMA. If you calculate addresses in the flash by hand, take `LOADADDR(.data) + SIZEOF(.data)`.

## Exercises [Core]

The exercises run on the PC, and imitate what the linker does.

::: exercise 1 Where does what lie?
The linker puts these sections into the RAM from `0x20000000` on, in this order: `a` with 5 bytes, `b` with 4 bytes, `c` with 1 byte, `d` with 8 bytes. Before each section, it moves the dot to the next address divisible by 4. Which addresses do they get, and where is the dot in the end? Write them down first.

```c file=ex1.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static uint32_t align(uint32_t address, uint32_t to)
{
    return (address + to - 1) / to * to;
}

int main(void)
{
    const uint32_t sizes[] = {5, 4, 1, 8};
    uint32_t dot = 0x20000000;

    for (int i = 0; i < 4; i++) {
        dot = align(dot, 4);
        printf("%c 0x%08X\n", 'a' + i, (unsigned)dot);
        dot += sizes[i];
    }
    printf("dot 0x%08X\n", (unsigned)dot);
    return 0;
}
```

How many bytes are lost in gaps? And how many would it be if the sections were sorted by size, the largest one first?

::: hint
After `a`, the dot is at ...05. The next address divisible by 4 is ...08.
:::

::: solution
```output for=ex1.c
a 0x20000000
b 0x20000008
c 0x2000000C
d 0x20000010
dot 0x20000018
```

18 bytes of content, and the dot is at 24. So 6 bytes are lost: 3 behind `a`, and 3 behind `c`. In the order `d`, `a`, `b`, `c`, only 3 would be lost, behind `a`. The option `-Wl,--sort-section=alignment` lets the linker do something similar.
:::
:::

::: exercise 2 Two addresses at the same time
Complete `place`. It puts a section into the memory `ram`, and at the same time its starting values into the memory `flash`, like `> ram AT > flash`. Both dots must be aligned to 4 first. If it does not fit into one of the two memories, it returns `false`, and changes nothing.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct memory {
    uint32_t begin;
    uint32_t length;
    uint32_t dot;                       /* the next free address */
};

struct placed {
    uint32_t vma;
    uint32_t lma;
};

static bool place(struct memory *ram, struct memory *flash, uint32_t size, struct placed *p)
{
    /* TODO */
    (void)ram;
    (void)flash;
    (void)size;
    (void)p;
    return false;
}

int main(void)
{
    struct memory flash = {0, 1024, 501};               /* 501 bytes of code */
    struct memory ram = {0x20000000, 64, 0x20000000};
    const uint32_t sizes[] = {10, 40, 16, 8};

    for (int i = 0; i < 4; i++) {
        struct placed p = {0};

        if (place(&ram, &flash, sizes[i], &p)) {
            printf("%u bytes: vma 0x%08X, lma 0x%08X\n", (unsigned)sizes[i],
                   (unsigned)p.vma, (unsigned)p.lma);
        } else {
            printf("%u bytes: does not fit\n", (unsigned)sizes[i]);
        }
    }
    return 0;
}
```

::: hint
Calculate both new addresses in local variables first. Only when both fit do you change the dots.
:::

::: hint
Fits: `address - begin + size <= length`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct memory {
    uint32_t begin;
    uint32_t length;
    uint32_t dot;                       /* the next free address */
};

struct placed {
    uint32_t vma;
    uint32_t lma;
};

static uint32_t align4(uint32_t address)
{
    return (address + 3) & ~3u;
}

static bool fits(const struct memory *m, uint32_t address, uint32_t size)
{
    return address - m->begin + size <= m->length;
}

static bool place(struct memory *ram, struct memory *flash, uint32_t size, struct placed *p)
{
    uint32_t vma = align4(ram->dot);
    uint32_t lma = align4(flash->dot);

    if (!fits(ram, vma, size) || !fits(flash, lma, size)) {
        return false;
    }
    p->vma = vma;
    p->lma = lma;
    ram->dot = vma + size;
    flash->dot = lma + size;
    return true;
}

int main(void)
{
    struct memory flash = {0, 1024, 501};               /* 501 bytes of code */
    struct memory ram = {0x20000000, 64, 0x20000000};
    const uint32_t sizes[] = {10, 40, 16, 8};

    for (int i = 0; i < 4; i++) {
        struct placed p = {0};

        if (place(&ram, &flash, sizes[i], &p)) {
            printf("%u bytes: vma 0x%08X, lma 0x%08X\n", (unsigned)sizes[i],
                   (unsigned)p.vma, (unsigned)p.lma);
        } else {
            printf("%u bytes: does not fit\n", (unsigned)sizes[i]);
        }
    }
    return 0;
}
```

```output for=ex2.c
10 bytes: vma 0x20000000, lma 0x000001F8
40 bytes: vma 0x2000000C, lma 0x00000204
16 bytes: does not fit
8 bytes: vma 0x20000034, lma 0x0000022C
```

The section with 16 bytes does not fit any more, but the one with 8 bytes still does. So a refused section must not move the dots.
:::
:::

::: exercise 3 The size is four times too small
This program imitates the names from a linker script by addresses in an array. It should print the size of `.data` in *bytes*, and then copy exactly this many bytes. But the last values are missing. Repair it, without changing `main`.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const uint32_t flash[4] = {11, 22, 33, 44};
static uint32_t ram[4];

/* As from the script: places, and no values. */
static const uint32_t *const data_source = flash;
static uint32_t *const data_begin = ram;
static uint32_t *const data_end = ram + 4;

static size_t data_size(void)
{
    return (size_t)(data_end - data_begin);
}

int main(void)
{
    printf("%zu bytes\n", data_size());
    memcpy(data_begin, data_source, data_size());
    for (int i = 0; i < 4; i++) {
        printf("%u ", (unsigned)ram[i]);
    }
    printf("\n");
    return 0;
}
```

::: hint
What does the difference of two pointers count?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const uint32_t flash[4] = {11, 22, 33, 44};
static uint32_t ram[4];

/* As from the script: places, and no values. */
static const uint32_t *const data_source = flash;
static uint32_t *const data_begin = ram;
static uint32_t *const data_end = ram + 4;

static size_t data_size(void)
{
    return (size_t)(data_end - data_begin) * sizeof *data_begin;
}

int main(void)
{
    printf("%zu bytes\n", data_size());
    memcpy(data_begin, data_source, data_size());
    for (int i = 0; i < 4; i++) {
        printf("%u ", (unsigned)ram[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
16 bytes
11 22 33 44
```

The difference of two `uint32_t *` counts elements, and `memcpy` wants bytes. In real startup files, this mistake is nasty: the first quarter of the variables is right, and in a small test program, there are no others.
:::
:::

::: exercise 4 The fuel gauge
Write `ex4.c`. It reads the output of `arm-none-eabi-size` from standard input (a header line, and then one line per file), and prints how full the chip is. The arguments are the sizes of flash and RAM in KB, and the wanted reserve for the stack in bytes:

`arm-none-eabi-size small.elf | ./ex4 64 20 2048`

For each file, one line: `NAME: flash 0%, ram 0%, ok`. The percentages are rounded *up*. Flash is `.text` + `.data`, and RAM is `.data` + `.bss`, without the stack. In place of `ok`, it says `flash full` if it does not fit, or otherwise `stack too small` if less than the reserve is left in the RAM. If at least one file is not `ok`, it returns 1. Wrong use: `Usage: ex4 FLASH_KB RAM_KB STACK` on stderr and 2. All three from 1 to 1,000,000. Lines that do not have this form are skipped.

::: hint
`sscanf(line, "%ld %ld %ld %*d %*x %99s", ...) == 4`. The header line does not begin with a number, so it is skipped by itself.
:::

::: solution
```c file=ex4.c std=gnu17 args="64 20 2048" input="   text\t   data\t    bss\t    dec\t    hex\tfilename\n    504\t      4\t      4\t    512\t    200\tsmall.elf\n  65000\t    800\t   1000\t  66800\t  104f0\tbig.elf\n   9000\t   1000\t  18000\t  28000\t   6d60\ttight.elf\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { LARGEST = 1000000, LINE = 300 };

/* A whole number from 1 to LARGEST, or 0. */
static long parse(const char *text)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= 1 && n <= LARGEST ? n : 0;
}

/* Rounded up. */
static long percent(long used, long all)
{
    return (used * 100 + all - 1) / all;
}

int main(int argc, char *argv[])
{
    long flash = argc == 4 ? parse(argv[1]) * 1024 : 0;
    long ram = argc == 4 ? parse(argv[2]) * 1024 : 0;
    long stack = argc == 4 ? parse(argv[3]) : 0;
    char line[LINE];
    bool all_ok = true;

    if (flash == 0 || ram == 0 || stack == 0) {
        fprintf(stderr, "Usage: ex4 FLASH_KB RAM_KB STACK\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[100];
        long text = 0;
        long data = 0;
        long bss = 0;

        if (sscanf(line, "%ld %ld %ld %*d %*x %99s", &text, &data, &bss, name) != 4) {
            continue;
        }

        long in_flash = text + data;
        long in_ram = data + bss;
        const char *verdict = "ok";

        if (in_flash > flash) {
            verdict = "flash full";
        } else if (in_ram + stack > ram) {
            verdict = "stack too small";
        }
        printf("%s: flash %ld%%, ram %ld%%, %s\n", name, percent(in_flash, flash),
               percent(in_ram, ram), verdict);
        all_ok = all_ok && verdict[0] == 'o';
    }
    return all_ok ? 0 : 1;
}
```

```output for=ex4.c
   text	   data	    bss	    dec	    hex	filename
    504	      4	      4	    512	    200	small.elf
small.elf: flash 1%, ram 1%, ok
  65000	    800	   1000	  66800	  104f0	big.elf
big.elf: flash 101%, ram 9%, flash full
   9000	   1000	  18000	  28000	   6d60	tight.elf
tight.elf: flash 16%, ram 93%, stack too small
```

```output for=ex4.c args="64 0 1" input="" exit=2
Usage: ex4 FLASH_KB RAM_KB STACK
```

Built into the build process, such a small program warns you months before the linker does.
:::
:::

::: challenge 5 A small linker
Write `ex5.c`, which imitates the core of a linker. The memory is that of `small.ld`: 64 KB of flash from 0 on, 20 KB of RAM from `0x20000000` on. Standard input contains one piece per line: `KIND NAME SIZE`, for example `text main 120`. The kinds are `vectors`, `text`, `data` and `bss`. At most 100 pieces, names up to 30 characters, sizes from 1 to 1,000,000.

The program puts them down in this order: first all `vectors`, then all `text`, then `data`, then `bss`, and within a kind in the order of the input. Each piece begins at an address divisible by 4. `data` gets its room in the RAM *and* in the flash. For each piece, it prints `NAME VMA`, and for `data` additionally ` load LMA`. All addresses as `0x%08X`. At the end, `flash N, ram N`: how many bytes of each memory are used, including the gaps.

If a memory overflows, `region flash overflowed by N bytes` or the same with `ram` (first flash, then RAM) follows as an additional last line, and it returns 1. If there is no `vectors` piece, `no vectors`, and 1, without anything else. A wrong line: `line N: wrong` on stderr and 2.

::: hint
Read everything into an array first. Then go through it four times, once for each kind.
:::

::: solution
```c file=ex5.c std=gnu17 input="data answer 4\ntext main 121\nvectors table 64\nbss counter 4\ntext say 30\ndata name 10\n"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 100, NAME = 31, LINE = 200, LARGEST = 1000000 };
enum kind { VECTORS, TEXT, DATA, BSS, KINDS };

struct piece {
    enum kind kind;
    char name[NAME];
    uint32_t size;
};

struct memory {
    const char *name;
    uint32_t begin;
    uint32_t length;
    uint32_t used;
};

/* Aligns, puts it down, and returns the address. */
static uint32_t put_down(struct memory *m, uint32_t size)
{
    uint32_t place = (m->used + 3) & ~3u;

    m->used = place + size;
    return m->begin + place;
}

/* false for a wrong line. */
static bool parse(const char *line, struct piece *p)
{
    static const char *const names[KINDS] = {"vectors", "text", "data", "bss"};
    char kind[NAME] = "";
    char rest[2] = "";
    long size = 0;

    if (sscanf(line, "%30s %30s %ld %1s", kind, p->name, &size, rest) != 3
        || size < 1 || size > LARGEST) {
        return false;
    }
    p->size = (uint32_t)size;
    for (int k = 0; k < KINDS; k++) {
        if (strcmp(kind, names[k]) == 0) {
            p->kind = (enum kind)k;
            return true;
        }
    }
    return false;
}

static void link_all(const struct piece *pieces, int count, struct memory *flash,
                     struct memory *ram)
{
    for (int kind = 0; kind < KINDS; kind++) {
        for (int i = 0; i < count; i++) {
            const struct piece *p = &pieces[i];

            if (p->kind != (enum kind)kind) {
                continue;
            }

            bool in_ram = p->kind == DATA || p->kind == BSS;

            printf("%s 0x%08X", p->name, (unsigned)put_down(in_ram ? ram : flash, p->size));
            if (p->kind == DATA) {
                printf(" load 0x%08X", (unsigned)put_down(flash, p->size));
            }
            printf("\n");
        }
    }
}

static bool check(const struct memory *m)
{
    if (m->used <= m->length) {
        return true;
    }
    printf("region %s overflowed by %u bytes\n", m->name, (unsigned)(m->used - m->length));
    return false;
}

int main(void)
{
    static struct piece pieces[MOST];
    struct memory flash = {"flash", 0, 64 * 1024, 0};
    struct memory ram = {"ram", 0x20000000, 20 * 1024, 0};
    char line[LINE];
    int count = 0;
    bool has_vectors = false;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &pieces[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        has_vectors = has_vectors || pieces[count].kind == VECTORS;
        count++;
    }
    if (!has_vectors) {
        printf("no vectors\n");
        return 1;
    }
    link_all(pieces, count, &flash, &ram);
    printf("flash %u, ram %u\n", (unsigned)flash.used, (unsigned)ram.used);

    bool flash_ok = check(&flash);
    bool ram_ok = check(&ram);

    return flash_ok && ram_ok ? 0 : 1;
}
```

```output for=ex5.c
data answer 4
text main 121
vectors table 64
bss counter 4
text say 30
data name 10
table 0x00000000
main 0x00000040
say 0x000000BC
answer 0x20000000 load 0x000000DC
name 0x20000004 load 0x000000E0
counter 0x20000010
flash 234, ram 20
```

```output for=ex5.c input="vectors table 64\nbss big 30000\n" exit=1
vectors table 64
bss big 30000
table 0x00000000
big 0x20000000
flash 64, ram 30000
region ram overflowed by 9520 bytes
```

```output for=ex5.c input="text main 100\n" exit=1
text main 100
no vectors
```

```output for=ex5.c input="vectors table 64\nheap x 5\n" exit=2
vectors table 64
heap x 5
line 2: wrong
```

What is missing compared with a real linker: it also replaces each name in the machine code by its address. This is the other half of its work, and you know it from [Symbols and linking](09-04-symbols-and-linking.md).
:::
:::

## Quiz [Core]

```quiz
Q: What does the dot mean in a linker script?
- [ ] the end of a section :: This is the closing bracket.
- [x] the present address :: Yes. It moves on with everything that is put down.
- [ ] all files :: This is the star.
why: `name = .;` gives the present place a name.

Q: `.data` has the VMA 0x20000000 and the LMA 0x1F8. What does this mean?
- [ ] It exists twice in the RAM :: Only one of the two addresses is in the RAM.
- [x] When running, it is in the RAM, and its starting values lie in the flash :: Yes. The startup code copies them.
- [ ] The linker has made a mistake :: This is intended, by `> ram AT > flash`.
why: VMA for running, LMA for loading.

Q: In the script, there is `ram_size = LENGTH(ram);`. How do you get the number in C?
- [ ] `extern uint32_t ram_size;` and then `ram_size` :: This reads the memory at this address.
- [ ] `sizeof ram_size` :: This would always be 4.
- [x] `(uint32_t)&ram_size` :: Yes. The value of a name from the script is its address.
why: Names from the script have an address, but no content.

Q: Why does the vector table need `KEEP`?
- [x] No C code refers to it, so `--gc-sections` would throw it away :: Yes. Only the hardware reads it.
- [ ] It must be in the RAM :: It normally lies in the flash.
- [ ] so that it comes first :: This is decided by the order in the script.
why: The linker does not know that the core will look there.

Q: `region 'ram' overflowed by 9520 bytes`. What do you do first?
- [ ] enlarge `LENGTH` in the script :: Then the linker is satisfied, and the program crashes on the chip.
- [ ] `-O3` :: This makes the code larger, and does not change the variables.
- [x] look into the map file for the largest variables, and add missing `const` :: Yes. Tables without `const` are the most frequent reason.
why: The script describes the chip, and the chip does not grow.
```

::: summary
- `MEMORY` says which memory exists, `SECTIONS` what goes where. The dot is the present address.
- `.data > ram AT > flash`: runs in the RAM, is stored in the flash. The startup code copies.
- Names from the script are addresses. In C, always with `&`.
- `KEEP` protects what only the hardware uses, above all the vector table.
- `ASSERT` checks the room for the stack when linking. The map file says who needs how much.

| In the script | Meaning |
|---|---|
| `*(.text*)` | from all files, all sections beginning with `.text` |
| `> flash` | put it into this memory |
| `AT > flash` | store its content there |
| `name = .;` | a name for the present address |
| `. = ALIGN(4);` | go on to the next address divisible by 4 |
| `LOADADDR(.data)` | the address at which it is stored |
| `(NOLOAD)` | no content in the file |
| `ASSERT(condition, "text")` | stop with this message if the condition is not true |
:::

In this chapter and the last one, words in double brackets appeared again and again: `section`, `weak`, `alias`, `used`. They do not belong to standard C, and still, no firmware can do without them. Which ones are there, and which of them can also do harm? This follows in [Attributes and placement](16-10-attributes-and-placement.md).
