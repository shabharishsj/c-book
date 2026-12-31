# Startup code

This program contains two global variables and one line for each of them:

```c file=main.c part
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

What does it print? 42 and 0, of course. Every C book says so, this one as well. A global variable has its starting value when `main` begins, and if none was given, it is 0.

Now we run it on the chip, but with a startup file that does as little as possible: it only calls `main`.

```c file=start-lazy.c part
#include <stdint.h>

extern uint32_t stack_top;
extern uint32_t data_begin;
extern uint32_t bss_end;
int main(void);
void stop(void);

void reset(void)
{
    /* The RAM of a real chip contains random numbers after switching on.
       In QEMU, it contains zeros. So we write some nonsense ourselves. */
    for (volatile uint32_t *p = &data_begin; p < &bss_end; p++) {
        *p = 0xA5A5A5A5;
    }
    main();
    stop();
}

__attribute__((section(".vectors"), used))
static const void *const vectors[] = {&stack_top, (const void *)reset};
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

```console needs="qemu-system-arm" setup="shopt -s expand_aliases; alias build='arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib -T chip.ld'; alias board='qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting'"
$ build start-lazy.c say.c main.c -o lazy.elf
$ board -kernel lazy.elf
answer 2779096485
counter 2779096485
```

(`build` and `board` are abbreviations here for the two long lines from the last chapter.)

Neither 42 nor 0. (2779096485 is `0xA5A5A5A5` in decimal, the nonsense that was in the RAM before.) The compiler is right, and `main.c` is right. The promise in the C book is kept by somebody who is not in any book for beginners, because on the PC, this work has always been done before `main` begins. On a chip, *you* are this somebody.

::: goals
- Say what the core does in the first microsecond after switching on
- Read and write a vector table
- Write a startup file that makes C work: `.data`, `.bss`, `main`
- Give every interrupt a safe default function
- Follow the way from the power switch to `main`, also with a bootloader
:::

## Two numbers at the beginning [Core]

When the current comes, the core knows nothing. It has no program in the RAM, no stack, and there is no operating system that it could ask. But it follows one fixed rule. A Cortex-M reads two numbers from the very beginning of the memory:

| Address | Contains | The core puts it into |
|---|---|---|
| `0x00000000` | the initial stack address | `sp`, the stack pointer |
| `0x00000004` | the address of the first function | `pc`, the program counter |

Then it begins to execute instructions there. That is all. There is no more magic than this.

We can look at these two numbers in our program. `objcopy` takes the pure content out of the ELF file, exactly as it will lie in the flash:

```console setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib -T chip.ld startup.c say.c main.c -o hello.elf"
$ arm-none-eabi-objcopy -O binary hello.elf hello.bin
$ xxd -R never -e -g 4 -l 16 hello.bin
00000000: 20400000 00000043 00000041 00000151  ..@ C...A...Q...
$ arm-none-eabi-nm hello.elf | grep -E 'stack_top|reset|fault'
00000150 T fault
00000042 T reset
20400000 B stack_top
```

The first number is `0x20400000`, the upper end of the RAM. The stack grows downwards from there. The second one is the address of `reset`, plus 1. (The other two belong to the table that follows in a moment.) (The 1 stands for Thumb instructions, as you saw in [Cross compiling](16-07-cross-compiling.md).)

So a Cortex-M is ready for C from the first instruction on: there is a stack, so one can call functions. With many older processors, one had to write the first lines in assembly.

### The vector table

After these two numbers, further addresses follow. For each event that can interrupt the core, there is one place with the address of the function that should be called then. This is the **vector table**:

| Place | Event |
|---|---|
| 0 | (the stack address) |
| 1 | reset |
| 2 | NMI: an interrupt that comes even if interrupts are locked with `cpsid i` |
| 3 | HardFault: something is seriously wrong |
| 4, 5, 6 | more exact faults: memory protection, bus, invalid instruction |
| 7 to 10 | reserved: these events do not exist |
| 11 | SVC: a call to an operating system |
| 12, 13 | debugger, reserved |
| 14 | PendSV: for changing tasks |
| 15 | SysTick: the timer of the core |
| from 16 on | the interrupts of the peripherals, in the order of the manual of the chip. (Our program permits none of them, so our table ends at 15) |

In C, this is an array of addresses. `__attribute__((section(".vectors")))` puts it into a section of its own, and the linker script takes care that this one comes first of all. `used` tells the compiler not to throw the array away, although nobody in the C code reads it.

::: mental-model The emergency plan at the door
In a new building, the caretaker hangs a plan at the entrance. Line 1: "Begin here in the morning." Line 2: "In case of fire, go to room 12." Line 3: "If the lift gets stuck, room 7." The caretaker does not have to know what is done in these rooms. The plan only has to hang in the agreed place, and the numbers of the rooms must be right.

**Where this breaks down:** if there is a wrong room number in a human plan, somebody notices it. The core goes to every address that is there, even if it leads into the middle of a table of numbers, and executes what it finds.
:::

## What the startup code has to do [Core]

Two promises of C must be kept before `main` begins:

**1. Variables with a starting value have it.** `answer` lies in the RAM, at `0x20000000`. After switching on, there is anything. The 42 is in the flash, because only this keeps its content. So somebody has to copy *all* starting values from the flash to the RAM.

**2. All other global and static variables are 0.** So somebody has to fill this area with zeros.

```memory-diagram title="From the flash into the RAM"
# After switching on: the RAM contains anything
[flash]
code | 0x0000 | say, main, ...
values of .data | 0x01EC | 42
[RAM]
answer (.data) | 0x20000000 | ?
counter (.bss) | 0x20000004 | ?
# After copying .data
[flash]
code | 0x0000 | say, main, ...
values of .data | 0x01EC | 42
[RAM]
answer (.data) | 0x20000000 | 42
counter (.bss) | 0x20000004 | ?
# After clearing .bss: now main may begin
[flash]
code | 0x0000 | say, main, ...
values of .data | 0x01EC | 42
[RAM]
answer (.data) | 0x20000000 | 42
counter (.bss) | 0x20000004 | 0
```

And where do these areas begin and end? Only the linker knows. The linker script gives names to these places, and in C, one can use them. How this works in detail is the subject of the [next chapter](16-09-linker-scripts.md). For now: `&data_begin` is the address at which `.data` begins.

Here is the complete startup file. You have been using it since the first chapter of this part:

```c file=startup.c part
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

```console needs="qemu-system-arm" setup="shopt -s expand_aliases; alias build='arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib -T chip.ld'; alias board='qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting'"
$ build startup.c say.c main.c -o hello.elf
$ board -kernel hello.elf
answer 42
counter 0
```

42 and 0. The book was right after all, with the help of the two loops in `reset`.

Look at the details of `reset`:

- **No global variable may be used before both loops are finished.** Not even indirectly, in a function that is called here. This is the most frequent mistake when somebody extends this function.
- **The loops copy whole words.** For this, all these places must be divisible by 4. The linker script takes care of it with `ALIGN(4)`.
- **The table is a `union`**, because the first entry is an address in memory, and all others are functions. Strictly speaking, C does not allow a simple cast between the two. Many startup files use such a cast all the same, as did our `start-lazy.c`, and GCC accepts it.

```quiz
Q: In `reset`, somebody inserts the line `boot_count++;` at the very beginning. `boot_count` is a global variable without a starting value. What happens?
- [ ] It counts the starts of the device :: Then it would have to survive a reset, and nobody may set it to 0.
- [x] The change is lost, because `.bss` is cleared afterwards :: Yes. Before that, it even contained anything.
- [ ] a compiler error :: The code is correct C.
why: Before the two loops, global variables have no meaning yet.
```

## A safe default for everything [Core]

What happens if an interrupt comes for which nobody has written a function? If there is a 0 in the table, the core jumps to address 0, or directly into the next fault. The device then does something incomprehensible.

That is why every place for an event that can happen gets an address. **`weak`** and **`alias`** make this comfortable. `alias("unexpected")` means: `systick` is only another name for the function `unexpected`. And `weak` means: if there is another function with the same name in any other file, the linker takes that one. So your program only has to define `void systick(void)`, and it is in the table. If it does not, there is the endless loop.

Let us test it. This program accesses an address where nobody lives:

```c file=crash.c part
#include "say.h"

int main(void)
{
    say("before\n");
    *(volatile uint32_t *)0x60000000 = 1;
    say("after\n");
    return 0;
}
```

In our helper file `say.c`, there is a function `fault` that prints the address, and ends the program. So it replaces the weak one, and stands in the table:

```console needs="qemu-system-arm" setup="shopt -s expand_aliases; alias build='arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib -T chip.ld'; alias board='qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting'"
$ build startup.c say.c crash.c -o crash.elf
$ board -kernel crash.elf
before
bus fault at 0x60000000
$ arm-none-eabi-nm crash.elf | grep -E ' (fault|nmi|systick|unexpected)$'
00000150 T fault
00000040 W nmi
00000040 W systick
00000040 T unexpected
```

`T` means a normal (strong) function, and `W` a weak name. `fault` is strong now, because the one from `say.c` has won. `nmi` and `systick` are still weak, and have the same address as `unexpected`.

::: mistake The name is wrong by one letter
**What you see:** you use the startup file of a chip maker, and write `void SysTick_handler(void)`. It is never called. Instead, the program stands still as soon as the timer is switched on.

**Why:** in the table of the maker, the name is `SysTick_Handler`, with a capital H. Your function is a completely normal one that nobody calls. The weak one has remained in the table, and it is an endless loop. There is no error message, because for C, both are right.

**How to avoid it:** copy the names out of the startup file, never type them. And if a program stands still for no reason, first stop it with the debugger, and look at where it is. If it is in the endless loop for unexpected events (called `unexpected` here, and `Default_Handler` in the files of the makers), you know the kind of the mistake at once.
:::

## From the switch to main [Core]

On a real chip, there are some more steps. This is the whole way, from the current to your first line:

```flow alt="Current on, the voltage rises, the chip releases the reset, the core reads stack and start address from the table. If this is a bootloader, it checks the real program and starts it over its own table. Otherwise reset sets the clock, copies .data, clears .bss, and calls main."
Current on: the voltage rises -> The chip releases the reset -> The core reads `sp` and `pc` from the table -> Is this a bootloader?
Is this a bootloader? -yes-> it checks the real program, and starts it over *its* table
Is this a bootloader? -no-> `reset`: set the clock -> copy `.data`, clear `.bss` -> `main` [good]
```

- **The voltage rises slowly.** A circuit in the chip (*power-on reset*) holds everything until it is high enough. Without it, the core would begin to calculate at half voltage.
- **The boot program of the maker.** Many chips have a small fixed program in a ROM. With certain pins (*boot pins*), one can choose at the start that this one runs instead of yours. Then it receives a new program over the serial port. This is the way back if your own program has locked everything.
- **Your own bootloader.** It lies at the beginning of the flash, and your program behind it, for example at `0x4000`. So your program has a vector table of its own there. The bootloader checks whether it is complete, and sets the register `VTOR` (*vector table offset*, `0xE000ED08`) to the new table. Then it does what the core has done at the beginning: it loads `sp` from the first word (with one line of assembly, `msr msp, r0`), and jumps to the second one. More about this in Part 19.
- **The clock** is often set at the very beginning of `reset`, in the files of the makers with a function `SystemInit`. Then copying is faster. But this function must not use any global variables, because it runs *before* `.data` is copied.

::: tip Stand still, but visibly
If a device stands still at the start, one sees nothing, because neither the serial port nor the display is ready. So experienced people switch on an LED (or a free pin) as the *very first* action in `reset`, and a second one directly before `main`. With a measuring device, or simply by looking, one then knows how far the program got.
:::

::: in-firmware Variables that survive a reset
After a reset without loss of power, the content of the RAM is still there. Only the startup code destroys it. If one creates a section of its own that `reset` does *not* touch (often called `.noinit`), a variable in it survives. This is where devices store the reason for their last crash. But after switching on, there is chance in it. So one adds a check number, and believes the content only if it is right.
:::

::: wondering Who does all this on my PC?
The kernel and the C library. The kernel maps `.data` from the file, and fills `.bss` with zeros. (It has to anyway, so that nobody sees foreign data.) Then it jumps to `_start`, a small function in the file `crt1.o`, which prepares the library, and calls `main` with `argc` and `argv`. After that, it calls `exit` with the return value. You have already met `_start` in [Loading a program](09-05-loading-a-program.md).
:::

## How much stack is really used? [Deeper]

The stack begins at the upper end of the RAM, and grows towards the variables. Nobody stops it. But how close does it come to them? There is an old trick for this: **painting the stack**. At the beginning, one fills the free area with a pattern, here `0xC5C5C5C5`. Later, one looks from below how much of the paint is still untouched:

```c file=paint.c part
#include "say.h"

extern uint32_t bss_end;
extern uint32_t stack_top;

#define PATTERN 0xC5C5C5C5u

/* Paints from the end of the variables up to a little below ourselves. */
static void paint(void)
{
    /* where the stack is at the moment, minus some distance */
    uintptr_t limit = (uintptr_t)__builtin_frame_address(0) - 64;

    for (volatile uint32_t *p = &bss_end; (uintptr_t)p < limit; p++) {
        *p = PATTERN;
    }
}

/* The largest number of bytes that the stack has ever used. */
static uint32_t deepest(void)
{
    const uint32_t *p = &bss_end;

    while (p < &stack_top && *p == PATTERN) {
        p++;
    }
    return (uint32_t)((uintptr_t)&stack_top - (uintptr_t)p);
}

static uint32_t deep(uint32_t n)
{
    volatile uint32_t room[8];

    room[0] = n;
    return n == 0 ? 0 : deep(n - 1) + room[0];
}

int main(void)
{
    paint();
    say(deepest() < 200 ? "little stack so far\n" : "much stack\n");
    deep(20);
    say(deepest() > 800 ? "20 levels need more than 800 bytes\n" : "less than expected\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="shopt -s expand_aliases; alias build='arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib -T chip.ld'; alias board='qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting'"
$ build startup.c say.c paint.c -o paint.elf
$ board -kernel paint.elf
little stack so far
20 levels need more than 800 bytes
```

This measures only what has really happened. The one case in which three interrupts come during the deepest call has perhaps not occurred yet. So keep a reserve, usually at least a quarter.

## Constructors, FPU, and speed [Expert]

- **Functions before `main`:** GCC puts the addresses of functions with `__attribute__((constructor))`, and the constructors of global C++ objects, into a table, `.init_array`. A startup file for C++ has to go through it after both loops, and call each of them. With newlib, `__libc_init_array()` does this.
- **`memcpy` in `reset`:** at `-O2`, GCC recognises copy loops, and replaces them by a call of `memcpy`. This is all right, as long as it exists and itself needs no global variables. With `-fno-tree-loop-distribute-patterns`, one switches it off.
- **Cores with a unit for floating point numbers** (Cortex-M4F) have it switched off after a reset. The first `float` instruction leads to a fault, unless `reset` permits it beforehand in the register `CPACR`.
- **Large `.bss`:** with external memory of some megabytes, clearing takes a noticeable time. If the watchdog is already running then, it may strike before `main` begins.
- **The place of the table:** the start address in `VTOR` must be divisible by a power of two that is at least as large as the table, and at least by 128. For 16 + 60 entries of 4 bytes each, this is 512.
- **ECC memory:** some chips store check bits for the RAM. There, *all* of the RAM must be written once before anybody reads it, not only `.bss`. Otherwise, there is a fault.

## Exercises [Core]

The exercises run on the PC. Flash and RAM are two arrays there.

::: exercise 1 What do the variables contain?
The RAM contains only the number 9 after switching on. The startup code has a mistake. Which four numbers does the program print?

```c file=ex1.c std=gnu17
#include <stdint.h>
#include <stdio.h>

enum { DATA = 2, BSS = 2 };

static const uint32_t flash[DATA] = {42, 7};    /* the starting values */
static uint32_t ram[DATA + BSS] = {9, 9, 9, 9};

static void reset(void)
{
    for (int i = 0; i < DATA + BSS; i++) {
        ram[i] = 0;
    }
    for (int i = 0; i < DATA - 1; i++) {
        ram[i] = flash[i];
    }
}

int main(void)
{
    reset();
    for (int i = 0; i < DATA + BSS; i++) {
        printf("%u\n", (unsigned)ram[i]);
    }
    return 0;
}
```

What would happen if the two loops were exchanged?

::: hint
The first loop clears more than it should. Is this bad?
:::

::: solution
```output for=ex1.c
42
0
0
0
```

Clearing too much does no harm here, because the values are copied afterwards. But the second loop ends one too early, so the 7 is missing.

If they were exchanged, the zeros would delete the 42 again. Then all four would be 0. The order does not matter only if each loop stays within its own area.
:::
:::

::: exercise 2 Do it yourself
Complete `reset`. It gets the places as pointers, as from the linker script. Without any numbers and without `memcpy`.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static uint32_t flash[8] = {0xAA, 0xBB, 10, 20, 30, 0xCC, 0xDD, 0xEE};
static uint32_t ram[8] = {9, 9, 9, 9, 9, 9, 9, 9};

static void reset(const uint32_t *data_source, uint32_t *data_begin, uint32_t *data_end,
                  uint32_t *bss_begin, uint32_t *bss_end)
{
    /* TODO */
    (void)data_source;
    (void)data_begin;
    (void)data_end;
    (void)bss_begin;
    (void)bss_end;
}

int main(void)
{
    /* .data: 3 words from place 1 on. .bss: 2 words behind it. */
    reset(&flash[2], &ram[1], &ram[4], &ram[4], &ram[6]);
    for (int i = 0; i < 8; i++) {
        printf("%u ", (unsigned)ram[i]);
    }
    printf("\n");
    reset(&flash[0], &ram[0], &ram[0], &ram[7], &ram[7]);       /* both empty */
    printf("%u %u\n", (unsigned)ram[0], (unsigned)ram[7]);
    return 0;
}
```

::: hint
`_end` is the first address *behind* the area. So `<`, and not `<=`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static uint32_t flash[8] = {0xAA, 0xBB, 10, 20, 30, 0xCC, 0xDD, 0xEE};
static uint32_t ram[8] = {9, 9, 9, 9, 9, 9, 9, 9};

static void reset(const uint32_t *data_source, uint32_t *data_begin, uint32_t *data_end,
                  uint32_t *bss_begin, uint32_t *bss_end)
{
    for (uint32_t *to = data_begin; to < data_end; to++) {
        *to = *data_source;
        data_source++;
    }
    for (uint32_t *to = bss_begin; to < bss_end; to++) {
        *to = 0;
    }
}

int main(void)
{
    /* .data: 3 words from place 1 on. .bss: 2 words behind it. */
    reset(&flash[2], &ram[1], &ram[4], &ram[4], &ram[6]);
    for (int i = 0; i < 8; i++) {
        printf("%u ", (unsigned)ram[i]);
    }
    printf("\n");
    reset(&flash[0], &ram[0], &ram[0], &ram[7], &ram[7]);       /* both empty */
    printf("%u %u\n", (unsigned)ram[0], (unsigned)ram[7]);
    return 0;
}
```

```output for=ex2.c
9 10 20 30 0 0 9 9
9 9
```

The nines around the areas are still there. A `do ... while` loop would have failed in the second test: it always copies at least one word.
:::
:::

::: exercise 3 The interrupt that nobody expects
This table has four events. An event without a function of its own should print `unexpected N`. But event 2 crashes the program. Repair `core`, so that an empty entry never leads to a crash, also if somebody adds events to the `enum` later.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>

enum event { RESET, TIMER, SERIAL, BUTTON, EVENTS };

typedef void (*handler)(void);

static void on_reset(void)
{
    printf("reset\n");
}

static void on_timer(void)
{
    printf("timer\n");
}

static void on_button(void)
{
    printf("button\n");
}

static const handler vectors[EVENTS] = {
    [RESET] = on_reset, [TIMER] = on_timer, [BUTTON] = on_button
};

static void core(enum event e)
{
    vectors[e]();
}

int main(void)
{
    for (int e = 0; e < EVENTS; e++) {
        core((enum event)e);
        fflush(stdout);
    }
    return 0;
}
```

::: hint
What is in a place of the array that was not mentioned?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>

enum event { RESET, TIMER, SERIAL, BUTTON, EVENTS };

typedef void (*handler)(void);

static void on_reset(void)
{
    printf("reset\n");
}

static void on_timer(void)
{
    printf("timer\n");
}

static void on_button(void)
{
    printf("button\n");
}

static const handler vectors[EVENTS] = {
    [RESET] = on_reset, [TIMER] = on_timer, [BUTTON] = on_button
};

static void core(enum event e)
{
    if (vectors[e] == NULL) {
        printf("unexpected %d\n", (int)e);
        return;
    }
    vectors[e]();
}

int main(void)
{
    for (int e = 0; e < EVENTS; e++) {
        core((enum event)e);
        fflush(stdout);
    }
    return 0;
}
```

```output for=ex3.c
reset
timer
unexpected 2
button
```

On a real chip, the hardware itself does what `core` does here, and it does not check anything. That is why the startup file fills all places with weak names. With GCC, there is also `[0 ... EVENTS - 1] = unexpected` as an extension: first fill all of them, and then overwrite single ones.
:::
:::

::: exercise 4 Is this a program at all?
Before a bootloader jumps into a program, it checks the first two words of it. Write `ex4.c`. `./ex4 STACK RESET` gets both as hexadecimal numbers (with or without `0x`). The chip has 128 KB of flash from `0x00000000` on, and 20 KB of RAM from `0x20000000` on. Print the *first* thing that is wrong, and return 1:

1. `empty flash`: both are `0xFFFFFFFF` (this is how erased flash reads)
2. `stack not in ram`: it must be larger than the beginning of the RAM, and at most its end. (The end itself is right, because the stack first goes down.)
3. `stack not aligned`: not divisible by 8
4. `reset not in flash`
5. `not thumb`: the lowest bit of the address is 0

Otherwise, `ok` and 0. Wrong use: `Usage: ex4 STACK RESET` on stderr and 2.

::: hint
`strtoul(text, &end, 16)` understands both forms. The flash ends at `0x1FFFF`.
:::

::: solution
```c file=ex4.c std=gnu17 args="0x20005000 0x000000ED"
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define FLASH_SIZE  (128u * 1024)
#define RAM_BEGIN   0x20000000u
#define RAM_SIZE    (20u * 1024)
#define ERASED      0xFFFFFFFFu

static bool parse(const char *text, uint32_t *value)
{
    char *end = NULL;

    errno = 0;

    unsigned long n = strtoul(text, &end, 16);

    if (end == text || *end != '\0' || text[0] == '-' || errno != 0 || n > UINT32_MAX) {
        return false;
    }
    *value = (uint32_t)n;
    return true;
}

/* NULL if everything is fine. */
static const char *what_is_wrong(uint32_t stack, uint32_t reset)
{
    if (stack == ERASED && reset == ERASED) {
        return "empty flash";
    }
    if (stack <= RAM_BEGIN || stack > RAM_BEGIN + RAM_SIZE) {
        return "stack not in ram";
    }
    if (stack % 8 != 0) {
        return "stack not aligned";
    }
    if (reset >= FLASH_SIZE) {
        return "reset not in flash";
    }
    if ((reset & 1u) == 0) {
        return "not thumb";
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    uint32_t stack = 0;
    uint32_t reset = 0;

    if (argc != 3 || !parse(argv[1], &stack) || !parse(argv[2], &reset)) {
        fprintf(stderr, "Usage: ex4 STACK RESET\n");
        return 2;
    }

    const char *wrong = what_is_wrong(stack, reset);

    printf("%s\n", wrong == NULL ? "ok" : wrong);
    return wrong == NULL ? 0 : 1;
}
```

```output for=ex4.c
ok
```

```output for=ex4.c args="FFFFFFFF FFFFFFFF" exit=1
empty flash
```

```output for=ex4.c args="20004FFC ED" exit=1
stack not aligned
```

```output for=ex4.c args="20005000 EC" exit=1
not thumb
```

```output for=ex4.c args="0x20005000" exit=2
Usage: ex4 STACK RESET
```

This check costs a few bytes, and prevents a bootloader from jumping into empty memory after an interrupted update. It does not replace a checksum over the whole program.
:::
:::

::: challenge 5 The bootloader decides
Write `ex5.c`, the decision of a bootloader. There are two places for programs, A and B. For each of them, the bootloader has read: the version, whether the checksum is right, how many times it was started without having reported success ("tries"), and whether it has ever reported success ("good").

Each argument describes a place: `VERSION:CHECKSUM:TRIES:GOOD`, for example `7:1:0:1`. The first one is A, the second one B. An empty place is `-`.

The rules:

- A program is out of the question if the place is empty or its checksum is wrong (0).
- A new program (GOOD is 0) may be tried at most 3 times. With 3 or more tries, it is out of the question.
- Of the remaining ones, the one with the higher version is started. With equal versions, A.
- Print `start A` or `start B`. If the chosen program is not yet good, `start B, try N` with the number of this try (TRIES + 1).
- If nothing is left, `stay in bootloader`, and 1.

(In the real device, the bootloader increases TRIES in the flash before each start. The program itself sets GOOD to 1 when it has run without problems for a while. And if it crashes, the watchdog starts the device anew.)

Wrong use: `Usage: ex5 A B` on stderr and 2. Versions from 1 to 999999, TRIES from 0 to 99, the other two 0 or 1.

Think through the case of an update: A is `7:1:0:1` and works. B gets the new version 8, but it crashes at each start. What happens at the first, second, third and fourth start?

::: hint
`sscanf(text, "%d:%d:%d:%d%c", ...) == 4`.
:::

::: solution
```c file=ex5.c std=gnu17 args="7:1:0:1 8:1:0:0"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST_TRIES = 3 };

struct slot {
    bool used;
    int version;
    int checksum_ok;
    int tries;
    int good;
};

static bool parse(const char *text, struct slot *s)
{
    char rest = 0;

    if (strcmp(text, "-") == 0) {
        return true;                            /* empty */
    }
    s->used = true;
    return sscanf(text, "%d:%d:%d:%d%c", &s->version, &s->checksum_ok, &s->tries,
                  &s->good, &rest) == 4
           && s->version >= 1 && s->version <= 999999
           && (s->checksum_ok == 0 || s->checksum_ok == 1)
           && s->tries >= 0 && s->tries <= 99 && (s->good == 0 || s->good == 1);
}

static bool can_start(const struct slot *s)
{
    return s->used && s->checksum_ok && (s->good || s->tries < MOST_TRIES);
}

int main(int argc, char *argv[])
{
    struct slot slots[2] = {0};
    int chosen = -1;

    if (argc != 3 || !parse(argv[1], &slots[0]) || !parse(argv[2], &slots[1])) {
        fprintf(stderr, "Usage: ex5 A B\n");
        return 2;
    }
    for (int i = 0; i < 2; i++) {
        if (can_start(&slots[i])
            && (chosen == -1 || slots[i].version > slots[chosen].version)) {
            chosen = i;
        }
    }
    if (chosen == -1) {
        printf("stay in bootloader\n");
        return 1;
    }
    printf("start %c", 'A' + chosen);
    if (!slots[chosen].good) {
        printf(", try %d", slots[chosen].tries + 1);
    }
    printf("\n");
    return 0;
}
```

```output for=ex5.c
start B, try 1
```

```output for=ex5.c args="7:1:0:1 8:1:3:0" exit=0
start A
```

```output for=ex5.c args="- 8:0:0:1" exit=1
stay in bootloader
```

```output for=ex5.c args="7:1:0:1" exit=2
Usage: ex5 A B
```

With the broken version 8, the device tries it three times. At the fourth start, it goes back to version 7 by itself. The user notices nothing except that the start took a little longer. Without this rule, an update with a mistake would make 10,000 devices useless in one night. The real thing follows in Part 19.
:::
:::

## Quiz [Core]

```quiz
Q: What does a Cortex-M do first after a reset?
- [ ] It calls `main` :: It does not know this name.
- [ ] It copies `.data` into the RAM :: This is done by your startup code.
- [x] It loads the stack pointer from the first word and jumps to the address in the second one :: Yes. Everything else is software.
why: Two numbers at the beginning of the flash.

Q: Why must `.data` be copied, but `.text` not?
- [x] The variables change, so they must be in the RAM, and the code can stay in the flash :: Yes. But after switching on, their starting values are only in the flash.
- [ ] `.data` is larger :: The size does not matter.
- [ ] The flash is too slow for code :: Code usually runs directly from there.
why: What changes needs RAM. What must survive needs flash. `.data` needs both.

Q: In the startup file, there is `__attribute__((weak, alias("unexpected"))) void systick(void);`. You write a function `systick` of your own. What happens?
- [ ] The linker reports a name that is defined twice :: This would be so with two strong ones.
- [x] Your function stands in the table :: Yes. A strong name wins over a weak one.
- [ ] Both are called one after the other :: Each place in the table contains one address.
why: Weak means: only if nobody else wants to.

Q: The device stands still. The debugger shows that it is in the endless loop of `unexpected`. What does this tell you?
- [ ] `main` has returned :: This would be a different loop.
- [ ] The watchdog has struck :: Then the device would start anew.
- [x] An interrupt or a fault has come for which there is no function :: Yes. Often, a name has a typing mistake.
why: So look at which event it was, for example in the register `ICSR`.

Q: Why must `reset` not use any global variables before the two loops?
- [ ] There is no stack yet :: The stack is already there, thanks to the first word.
- [x] They contain anything, and will be overwritten :: Yes. Only after both loops does C hold what it promises.
- [ ] The compiler forbids it :: It does not notice it.
why: Local variables are allowed. They lie on the stack or in registers.
```

::: summary
- A Cortex-M reads two words after the reset: the stack address and the address of the first function.
- The vector table contains one address for each event. No event that can happen may have an empty place. Weak names point to an endless loop.
- The startup code copies `.data` from the flash into the RAM, fills `.bss` with zeros, and then calls `main`. Before that, no global variables.
- A bootloader first checks the real program, and then starts it as the core would: stack address, then jump.
- With paint, one finds out how deep the stack has ever been.

| Symptom | Reason |
|---|---|
| variables with a starting value contain nonsense | `.data` was not copied |
| `static int x;` is not 0 | `.bss` was not cleared |
| crash at the first instruction | table in the wrong place, or the lowest bit is 0 |
| interrupt function is never called | the name differs from the one in the table |
| stands still in `unexpected` | event without a function |
| works in the debugger, not after switching on | relies on the old content of the RAM |
:::

In all this code, there were strange variables: `data_begin`, `stack_top`, `bss_end`. Nowhere in the C code are they defined, and still, the linker does not complain. They come from the file that we have been using blindly for the longest time: `chip.ld`. It decides about every single address in the program. Now it is its turn: [Linker scripts](16-09-linker-scripts.md).
