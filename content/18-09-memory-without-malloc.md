# Memory without malloc

You met this case briefly in [Scope and lifetime](04-03-scope-and-lifetime.md): in 2007, a car of the maker Toyota had an accident in the USA. According to the driver, it had sped up by itself. In the trial in 2013, experts examined the program that controls the engine. One of them, Michael Barr, talked about the stack, among other things.

The control unit had a fixed area of RAM for it, 4096 bytes. The company had calculated how much of it was used in the worst case, and had given the result to the authorities: 41 percent. So more than half was free. Nobody had to worry.

Barr's team calculated again. They came to 94 percent. How can two calculations about the same program be so far apart?

| What had been left out, according to the experts | Why it is easily forgotten |
|---|---|
| calls through function pointers | in the text, one does not see which function is meant |
| functions from libraries and in assembly, about 350 of them | the compiler, which can list the need of each function, does not see them |
| what the operating system needs when it changes tasks | it is not in one's own program |

In addition, there was recursion in the program, a function that calls itself. Its depth was not in the calculation at all. And directly beside the stack were important data of the operating system. An overflow would have hit them without any message.

Whether this caused the accident was never proved, and Toyota has always denied it. But the lesson does not depend on this. The most dangerous number in a memory plan is one that looks reassuring, and that nobody has *measured*.

This chapter is about the memory plan of a small device: which data get their place when, how to live without `malloc`, and how to find out how much stack you really need.

::: goals
- Explain why many devices do not use `malloc`
- Give all data their place at build time, and let the linker check whether it fits
- Decide for each array how large it must be, and what happens when it is full
- Calculate *and* measure the need for stack
- Arrange the memory so that an overflow is noticed
:::

## What is wrong with malloc? [Core]

On the PC, `malloc` is normal. On a small chip, there are three things that speak against it:

1. **It can fail at any time, even after months.** And what does a pump control do then?
2. **Nobody knows how long it takes.** It searches a list, sometimes a short one, sometimes a long one. Nobody can plan the [latency](18-02-fast-and-safe-handlers.md) of a device with this.
3. **The memory falls into pieces.** This is the nastiest point, because no test on a single afternoon shows it.

Here is the third point as a small experiment. This is a heap of 40 places. A letter is a used place, a dot a free one. The search always takes the first gap that is large enough, as a simple `malloc` does:

```c file=pieces.c std=gnu17
#include <stdio.h>
#include <string.h>

enum { SIZE = 40 };

static char heap[SIZE + 1];

/* Takes the first gap with so many places. Returns -1 if there is none. */
static int take(char name, int count)
{
    int free_places = 0;

    for (int i = 0; i < SIZE; i++) {
        free_places = heap[i] == '.' ? free_places + 1 : 0;
        if (free_places == count) {
            memset(heap + i - count + 1, name, (size_t)count);
            return i - count + 1;
        }
    }
    return -1;
}

static void give_back(char name)
{
    for (int i = 0; i < SIZE; i++) {
        if (heap[i] == name) {
            heap[i] = '.';
        }
    }
}

int main(void)
{
    int free_places = 0;

    memset(heap, '.', SIZE);
    for (char name = 'A'; name <= 'J'; name++) {
        take(name, 4);
    }
    printf("%s\n", heap);
    for (char name = 'A'; name <= 'J'; name += 2) {
        give_back(name);
    }
    printf("%s\n", heap);
    for (int i = 0; i < SIZE; i++) {
        free_places += heap[i] == '.';
    }
    printf("%d are free. 5 in a row? %s\n", free_places, take('X', 5) == -1 ? "no" : "yes");
    return 0;
}
```

```output for=pieces.c predict
AAAABBBBCCCCDDDDEEEEFFFFGGGGHHHHIIIIJJJJ
....BBBB....DDDD....FFFF....HHHH....JJJJ
20 are free. 5 in a row? no
```

Half of the memory is free, and yet there is no room for five places in a row. This is called **fragmentation**. One cannot push the pieces together, because somewhere in the program there are pointers to them. On a PC with gigabytes, this hardly matters. In 20 kilobytes, it can happen after weeks, depending on the order in which things were requested and given back.

::: mental-model The car park and the seat reservation
`malloc` is a car park without marked places. Whoever comes parks where there is room. In the evening, there are many gaps, each one a little too small for a bus. Whether the bus finds a place depends on who has parked where during the day.

Static memory is a theatre with reserved seats. Before the doors open, it is clear who sits where. Perhaps some seats remain empty, and this is a waste. But nobody stands at the door during the performance and is sent away.

**Where this breaks down:** a theatre sells a ticket only as long as there are seats. In C, nobody stops you from writing behind the end of an array. The number of seats has to be checked by your program.
:::

That is why the usual rule in firmware is: **no `malloc`**. Or in a weaker form: `malloc` only at the start, before the main loop, and never `free`. Then fragmentation is impossible, and if it fails, it fails on your desk, and not at the customer's. MISRA C, a set of rules for safe programs (see Part 19), also forbids it.

### How do I make sure that nobody uses it?

A library may call `malloc` without your knowing it. So check the finished program, and let the compiler refuse the name in your own files:

```c file=no-heap.h
#ifndef NO_HEAP_H
#define NO_HEAP_H

#include <stdlib.h>

/* From here on, these names are an error. Include this header last, because
   other headers may still have to mention them. */
#pragma GCC poison malloc calloc realloc free

#endif
```

```c file=forgot.c std=gnu17 should-fail
#include "no-heap.h"

int main(void)
{
    char *buffer = malloc(100);

    return buffer == 0;
}
```

```output for=forgot.c tool=compiler
forgot.c: In function ‘main’:
forgot.c:5:20: error: attempt to use poisoned ‘malloc’
    5 |     char *buffer = malloc(100);
      |                    ^
In file included from forgot.c:1:
no-heap.h:8:20: note: poisoned here
    8 | #pragma GCC poison malloc calloc realloc free
      |                    ^~~~~~
```

For libraries, look into the finished file: `arm-none-eabi-nm thermostat.elf | grep malloc`. If nothing is found, nobody can call it.

## Everything gets its place at build time [Core]

A variable outside of all functions, or with `static`, gets its address from the linker. This is called **static allocation**. It has one great advantage: the sum is known *before* the program runs even once.

```c file=device.c part
#include <stdint.h>

enum { READINGS = 500, LINE = 80 };

/* volatile, so that the compiler keeps both in this small example */
static volatile uint16_t readings[READINGS];
static volatile char line[LINE];

int main(void);
int main(void)
{
    readings[0] = 1;
    line[0] = 'a';
    return readings[line[0] % READINGS];
}
```

```c file=placement.ld hidden part
/* As small.ld from chapter 16-09, plus .ramfunc and the two names for the flash. */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
ENTRY(reset)
flash_begin = ORIGIN(flash);
flash_end = ORIGIN(flash) + LENGTH(flash);
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash
    .data :
    {
        data_begin = .;
        *(.data*)
        . = ALIGN(4);
        *(.ramfunc*)
        . = ALIGN(4);
        data_end = .;
    } > ram AT > flash
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
}
```

```c file=startup.c hidden part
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

/* The peripherals of our board, in the order of its manual. */
__attribute__((weak, alias("unexpected"))) void uart0_receive(void);
__attribute__((weak, alias("unexpected"))) void uart0_send(void);
__attribute__((weak, alias("unexpected"))) void timer0(void);
__attribute__((weak, alias("unexpected"))) void timer1(void);
__attribute__((weak, alias("unexpected"))) void dualtimer(void);

typedef void (*handler)(void);

__attribute__((section(".vectors"), used))
static const union {
    const void *stack;
    handler function;
} vectors[16 + 32] = {
    [0] = {.stack = &stack_top},
    [1] = {.function = reset},
    [2] = {.function = nmi},
    [3] = {.function = fault},                  /* HardFault */
    [4] = {.function = fault},                  /* memory protection */
    [5] = {.function = fault},                  /* bus */
    [6] = {.function = fault},                  /* invalid instruction */
    [11] = {.function = svc},
    [14] = {.function = pendsv},
    [15] = {.function = systick},
    [16 + 0] = {.function = uart0_receive},
    [16 + 1] = {.function = uart0_send},
    [16 + 8] = {.function = timer0},
    [16 + 9] = {.function = timer1},
    [16 + 10] = {.function = dualtimer}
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

/* The core comes here after a fault. See startup.c. */
void fault(void)
{
    uint32_t reason = *(volatile uint32_t *)0xE000ED28;

    say("fault");
    if (reason & 1u << 15) {
        say_hex(" at", *(volatile uint32_t *)0xE000ED38);
    } else {
        say_hex(", reason", reason);
    }
    stop();
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build -Wl,--print-memory-usage device.c -o device.elf
Memory region         Used Size  Region Size  %age Used
           flash:         600 B        64 KB      0.92%
             ram:        1080 B        20 KB      5.27%
$ sed 's/READINGS = 500/READINGS = 12000/' device.c > greedy.c
$ build greedy.c -o greedy.elf 2>&1 | grep -o 'region.*bytes'
region `ram' overflowed by 3600 bytes
```

In the first case, the linker says exactly how much is used: 500 values with 2 bytes each, and 80 characters. In the second one, it refuses: 12,000 values with 2 bytes each do not fit into 20 kilobytes. This error costs you a minute. With `malloc`, it would have been a `NULL` at some point, perhaps in the field.

(`--print-memory-usage` does not know about the stack. More about this below. In your own linker script, you can also demand a minimum for it with `ASSERT`, as in [Linker scripts](16-09-linker-scripts.md).)

### The two questions for each array

Without `malloc`, you have to decide on each size beforehand. This is not a disadvantage. The question was always there, only nobody had to answer it. For each array, write down two answers:

1. **How many at most, and why?** "64 characters, because the longest command has 40, and two can arrive while `main` is drawing the display."
2. **What happens with one more?** Refuse it, overwrite the oldest one, or stop with an error. All three can be right. Only "I don't know" is wrong.

If objects come and go, take a **pool**: an array of equal blocks, as in [Memory pools](08-10-memory-pools.md). Since all of them have the same size, each gap fits each new one. So there is no fragmentation. And taking one always lasts the same short time.

| Situation | Pattern |
|---|---|
| exists always, once | one `static` variable |
| several of a kind, always the same number | `static` array |
| objects come and go, all of the same kind | pool with a maximum number |
| the size is known only at the start (from settings) | one large array, cut up once, never given back (*arena*) |
| data in order, first in, first out | ring buffer |
| short text for one function | local array, with a limit |

::: mistake The local array that is too large
**What you see:** a function works for years. Then somebody increases a buffer from 100 to 1000 bytes, and another, completely innocent part of the device behaves strangely.

**Why:** `char report[1000];` inside a function lies on the stack. The linker does not know about it, so it does not complain. With a stack of 1024 bytes, this one line has used up nearly everything, and the next call writes into the variables below.

**How to avoid it:** large arrays are `static`. Then they appear in the sum. (But then the function is no longer reentrant, so it must not be called from handlers.) And let the compiler watch: `-Wstack-usage=256` warns about each function that needs more.
:::

## How much stack? Calculate and measure [Core]

The stack is the one part of the RAM that nobody can see at build time. So you need two ways, and each of them overlooks something.

### Calculating

GCC writes down for each function how much it needs, with `-fstack-usage`. (You know this from [The stack up close](07-05-the-stack-up-close.md).) Then one looks for the deepest path of calls:

```c file=calls.c part
#include "say.h"

__attribute__((noinline)) static uint32_t checksum(const uint8_t *data, uint32_t size)
{
    uint32_t sum = 0;

    for (uint32_t i = 0; i < size; i++) {
        sum = sum * 31 + data[i];
    }
    return sum;
}

__attribute__((noinline)) static uint32_t pack(uint32_t value)
{
    volatile uint8_t packet[64];

    for (uint32_t i = 0; i < sizeof packet; i++) {
        packet[i] = (uint8_t)(value + i);
    }
    return checksum((const uint8_t *)packet, sizeof packet);
}

__attribute__((noinline)) static uint32_t report(void)
{
    volatile uint32_t values[8];

    for (uint32_t i = 0; i < 8; i++) {
        values[i] = pack(i);
    }
    return values[7];
}

int main(void)
{
    say(report() != 0 ? "sent\n" : "empty\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build -fstack-usage calls.c -o calls.elf
$ cat calls.elf-calls.su | cut -d: -f4
checksum.constprop	0	static
pack	72	static
report	40	static
main	8	static
```

(`cut` leaves out the file name and the line numbers. First comes the name of the function, sometimes with an addition such as `.constprop`, which means that the compiler has made a special version of it. Then comes the size in bytes. `checksum` needs nothing on the stack, because the registers are enough for it.) For this path, one adds up the numbers of `main`, `report`, `pack` and `checksum`. That is 120 bytes. Then come the interrupts: 32 bytes for each frame, plus the largest handler of each priority, as in [The interrupt controller](18-01-the-interrupt-controller.md). With one handler that needs 200 bytes, it is 120 + 32 + 200 = 352 bytes.

What this way overlooks is the list from the beginning of the chapter: function pointers, libraries without a table, recursion, and everything that you forget.

### Measuring

For the second way, you paint the free stack at the start with a pattern. Later, you look at how much of the paint is still there. This is called the **high-water mark**, like the line that a flood leaves on a wall:

```c file=stack.h
#ifndef STACK_H
#define STACK_H

#include <stdint.h>

/* Call it once, first of all in main. */
void stack_paint(void);

/* The bytes that were never used since then. */
uint32_t stack_never_used(void);

#endif
```

```c file=stack.c std=gnu17 part
#include "stack.h"

extern uint32_t bss_end;                        /* from the linker script */

enum { DISTANCE = 64 };                         /* do not paint ourselves */
static const uint32_t PAINT = 0xC5C5C5C5;

void stack_paint(void)
{
    uintptr_t here = (uintptr_t)__builtin_frame_address(0);

    for (volatile uint32_t *p = &bss_end; (uintptr_t)p < here - DISTANCE; p++) {
        *p = PAINT;
    }
}

uint32_t stack_never_used(void)
{
    uintptr_t here = (uintptr_t)__builtin_frame_address(0);
    const volatile uint32_t *p = &bss_end;

    while ((uintptr_t)p < here && *p == PAINT) {
        p++;
    }
    return (uint32_t)((uintptr_t)p - (uintptr_t)&bss_end);
}
```

```c file=systick.h hidden
#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

#define SYSTICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD    (*(volatile uint32_t *)0xE000E014)
#define SYSTICK_VALUE   (*(volatile uint32_t *)0xE000E018)

enum { CLOCK = 25000000 };              /* cycles per second on our board */

/* From now on, systick() is called so many times per second. At least 2. */
static inline void systick_start(uint32_t per_second)
{
    SYSTICK_LOAD = CLOCK / per_second - 1;
    SYSTICK_VALUE = 0;                  /* begin with a full round */
    SYSTICK_CONTROL = 7;                /* on, interrupt, clock of the core */
}

#endif
```

```c file=mark.c part
#include "say.h"
#include "stack.h"
#include "systick.h"

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    volatile uint32_t room[50];                 /* a handler that needs a lot */

    room[0] = ticks;
    ticks = room[0] + 1;
}

__attribute__((noinline)) static void rare_command(void)
{
    volatile uint8_t text[600];

    text[0] = 1;
    (void)text[0];
}

static void show(const char *when, uint32_t before)
{
    say(when);
    say_number(" used", (before - stack_never_used()) / 100 * 100);
}

int main(void)
{
    uint32_t before = 0;

    stack_paint();
    before = stack_never_used();
    show("at the start:", before);
    systick_start(1000);
    while (ticks < 20) {
        /* some interrupts come */
    }
    show("with interrupts:", before);
    rare_command();
    show("after a rare command:", before);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build mark.c stack.c -o mark.elf
$ board -kernel mark.elf
at the start: used 0
with interrupts: used 100
after a rare command: used 500
```

(The numbers are rounded down to hundreds, because the exact ones depend on the compiler. And they only show what was used *in addition* to `main` itself and the 64 bytes that `stack_paint` leaves out in front of it. This is why the handler with its 200 bytes appears as 100 here. `__builtin_frame_address(0)` is an extension of GCC, and gives the address at which the stack is at the moment.)

Look at the last two lines. As long as nobody had used the rare command, the measurement showed a little more than 100 bytes. This is what *this* way overlooks: **it only sees what has really happened.** The deepest path may come only when an error message has to be printed during a nested interrupt.

So use both. If the calculation is *below* the measurement, something is missing in it: In the story at the beginning, a measurement of more than 41 percent would have shown at once that the calculation could not be right. If the calculation is far above the measurement, your tests have not reached the deepest path yet. Then add a reserve. Many teams demand that at least a quarter of the stack was never used, after the longest test.

::: tip Let the device tell you
Put `stack_never_used()` into the status command of your device, and write it into the log once per day. So you learn it from devices that run in real use, and not only from the one on your desk. This costs a few lines.
:::

## Let it crash loudly [Core]

What happens if it overflows all the same? In the usual arrangement, the stack is at the top of the RAM, and grows down towards the variables. When it reaches them, it overwrites them, and nothing is reported. The program goes on with wrong data.

There is a simple trick: turn it round. Put the stack at the very *beginning* of the RAM, and the variables above it:

```memory-map key top="end of the RAM" alt="The new arrangement from top to bottom: free, variables, and the stack at the lowest addresses. Below the RAM there is nothing."
free | free
static | .data and .bss | variables
stack grows | Stack | 1024 bytes, from 0x20000000 on
free | nothing | below 0x20000000 there is no memory
```

Now an overflow runs out of the RAM. There is no memory there, so the core reports a fault. An error that could have cost weeks of searching becomes a crash at the exact place. In the linker script, a section for the stack comes in front of `.data`, and `stack_top` is now the end of this section:

```c file=low.ld part
/* As placement.ld, but the stack is at the beginning of the RAM. */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
ENTRY(reset)
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash
    .stack (NOLOAD) : { stack_begin = .; . += 1K; stack_top = .; } > ram
    .data :
    {
        data_begin = .;
        *(.data*)
        . = ALIGN(4);
        data_end = .;
    } > ram AT > flash
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
}
```

The fault handler needs a stack itself. So it first sets the stack pointer back to the top, and only then calls a normal function. It passes on the old value. If this is below the RAM, or so close to its beginning that not even a frame of 32 bytes has room any more, it was an overflow:

```c file=loud.c part
#include "say.h"

__attribute__((used)) static void report(uint32_t old)
{
    say(old < 0x20000000 + 32 ? "stack overflow!\n" : "another fault\n");
    stop();
}

/* Takes the place of the fault handler from say.c. */
__attribute__((naked)) void loud_fault(void);
__attribute__((naked)) void loud_fault(void)
{
    __asm__ volatile ("mrs r0, msp\n\t"
                      "ldr r1, =stack_top\n\t"
                      "msr msp, r1\n\t"
                      "b report");
}

__attribute__((noinline)) static uint32_t deep(uint32_t n)
{
    volatile uint32_t room[16];

    room[0] = n;
    return n == 0 ? 0 : deep(n - 1) + room[0];
}

int main(void)
{
    volatile uint32_t depth = 5;

    say_number("sum with depth 5:", deep(depth));
    depth = 50;
    say_number("sum with depth 50:", deep(depth));      /* needs over 3000 bytes */
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }; build_low() { sed -i 's/= fault}/= loud_fault}/; s/^int main(void);/int main(void); void loud_fault(void);/' startup.c; arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T low.ld startup.c say.c $@ -lgcc; "}
$ build_low loud.c -o loud.elf
$ board -kernel loud.elf
sum with depth 5: 15
stack overflow!
```

(`build_low` is our `build` with the other linker script, and with `loud_fault` in the vector table.)

The price: you have to decide on a fixed size for the stack. But you should do that anyway. (If you want to paint the stack in this arrangement, begin at `stack_begin` in place of `bss_end`.) Chips with a newer core (Cortex-M33 and others) have registers for the lowest permitted address of the stack, `MSPLIM` and `PSPLIM`, and report an overflow themselves. And with the MPU, one can forbid a small strip below the stack, see [MPU and RISC-V](18-14-mpu-and-risc-v.md).

::: in-firmware A budget for the memory
Treat RAM like money. Write one table for the project: which module has how much, and who may spend the rest. Then let the build check it, for example with `_Static_assert(sizeof(struct app) <= 1024, "app is over budget");`. If somebody needs more, there has to be a talk about it. Without a budget, the first modules take what they like, and the last one gets what is left.
:::

::: wondering
**Isn't it a waste to reserve the maximum for everything?** Sometimes. But the maximum can really occur, otherwise it would not be the maximum. If all of them occur at the same time, `malloc` would need just as much. If two things can never happen together, they can share an area with a `union`. Then write clearly beside it why this is so.

**Is `printf` allowed without a heap?** It depends on the library. The one from newlib gets a buffer from `malloc` if you do not give it one with `setvbuf`. A small `print` of your own, as in the thermostat, needs none.

**Must I forbid recursion?** If you can prove how deep it goes, no. For a tree with at most 8 levels, one can calculate it. But then the program must also *refuse* a tree with 9 levels. MISRA C forbids recursion because this proof is usually missing.
:::

## An arena: cut up once [Deeper]

Sometimes the sizes are only known when the device starts: the settings say how many sensors are connected. Then you can use one large array, and cut pieces off it. There is no giving back:

```c file=arena.c std=gnu17
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum { ARENA = 256 };

alignas(max_align_t) static unsigned char arena[ARENA];
static size_t used;

/* NULL if it does not fit. The piece fits every type. */
static void *cut(size_t size)
{
    const size_t unit = alignof(max_align_t);
    size_t rounded = (size + unit - 1) / unit * unit;

    if (size > ARENA || rounded > ARENA - used) {
        return NULL;
    }
    used += rounded;
    return arena + used - rounded;
}

int main(void)
{
    uint16_t *readings = cut(50 * sizeof *readings);
    double *factors = cut(5 * sizeof *factors);

    printf("both: %s, one more with 200: %s\n",
           readings != NULL && factors != NULL ? "yes" : "no", cut(200) != NULL ? "yes" : "no");
    return 0;
}
```

```output for=arena.c
both: yes, one more with 200: no
```

After the start, one calls `cut` no more. (To make sure, set a flag, and let `cut` stop the program after that.) FreeRTOS offers a memory management of just this kind under the name `heap_1`. It is the smallest one there, and the one with the fewest surprises.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-09/`.

::: exercise 1 Does it fit?
This is the heap from the beginning, with another story. What does the program print?

```c file=ex1.c std=gnu17
#include <stdio.h>
#include <string.h>

enum { SIZE = 12 };

static char heap[SIZE + 1];

static int take(char name, int count)
{
    int free_places = 0;

    for (int i = 0; i < SIZE; i++) {
        free_places = heap[i] == '.' ? free_places + 1 : 0;
        if (free_places == count) {
            memset(heap + i - count + 1, name, (size_t)count);
            return i - count + 1;
        }
    }
    return -1;
}

static void give_back(char name)
{
    for (int i = 0; i < SIZE; i++) {
        heap[i] = heap[i] == name ? '.' : heap[i];
    }
}

int main(void)
{
    memset(heap, '.', SIZE);
    take('A', 3);
    take('B', 5);
    take('C', 3);
    give_back('A');
    give_back('C');
    printf("%s\n", heap);
    printf("%d\n", take('D', 2));
    printf("%d\n", take('E', 4));
    printf("%d\n", take('F', 3));
    printf("%s\n", heap);
    return 0;
}
```

Then change the order of the three last calls of `take` so that all three succeed, if possible. If it is not possible, say why.

::: hint
After giving back, the free places are 0 to 2, and 8 to 11.
:::

::: solution
```output for=ex1.c
...BBBBB....
0
8
-1
DD.BBBBBEEEE
```

All three together need 9 places, and only 7 are free. So no order helps. But the request for 3 fails although 1 place is still free in front, and none at the end: `E` has used up the four at the end. In the order `F`, `E`, two of the three also succeed.
:::
:::

::: exercise 2 A pool for messages
Complete `message_take` and `message_give_back`. There are at most 3 messages at the same time. If all are used, `message_take` returns `NULL`. A pointer that does not belong to the pool must do no harm in `message_give_back`.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

enum { MESSAGES = 3 };

struct message {
    bool used;
    char text[20];
};

static struct message pool[MESSAGES];

static struct message *message_take(void)
{
    /* TODO */
    return NULL;
}

static void message_give_back(struct message *m)
{
    /* TODO */
    (void)m;
}

int main(void)
{
    struct message *all[4];
    struct message foreign = {.used = true};

    for (int i = 0; i < 4; i++) {
        all[i] = message_take();
        printf("%d ", all[i] != NULL);
    }
    message_give_back(all[1]);
    message_give_back(NULL);
    message_give_back(&foreign);
    printf("%d %d ", message_take() == &pool[1], message_take() == NULL);
    printf("%d\n", foreign.used);
    return 0;
}
```

::: hint
Go through the array and compare addresses with `==`. With it, you may compare any pointers, also foreign ones and `NULL`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

enum { MESSAGES = 3 };

struct message {
    bool used;
    char text[20];
};

static struct message pool[MESSAGES];

static struct message *message_take(void)
{
    for (int i = 0; i < MESSAGES; i++) {
        if (!pool[i].used) {
            pool[i].used = true;
            return &pool[i];
        }
    }
    return NULL;
}

static void message_give_back(struct message *m)
{
    for (int i = 0; i < MESSAGES; i++) {
        if (m == &pool[i]) {
            pool[i].used = false;
        }
    }
}

int main(void)
{
    struct message *all[4];
    struct message foreign = {.used = true};

    for (int i = 0; i < 4; i++) {
        all[i] = message_take();
        printf("%d ", all[i] != NULL);
    }
    message_give_back(all[1]);
    message_give_back(NULL);
    message_give_back(&foreign);
    printf("%d %d ", message_take() == &pool[1], message_take() == NULL);
    printf("%d\n", foreign.used);
    return 0;
}
```

```output for=ex2.c
1 1 1 0 0 0 1
```

With 3 places, the search in a loop is fast enough, and its longest time is known. For large pools, take a free list, as in [Memory pools](08-10-memory-pools.md).
:::
:::

::: exercise 3 The number that was too good
`never_used` should count how many words at the lower end of the stack still have the paint. In this simulation, the stack has 16 words, and it grows from the top (15) down to 0. The deepest place that was written is word 5. So 5 words were never used. But the function says something else. Repair it.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

enum { WORDS = 16 };

static const uint32_t PAINT = 0xC5C5C5C5;

static int never_used(const uint32_t *stack)
{
    int count = 0;

    for (int i = 0; i < WORDS; i++) {
        if (stack[i] == PAINT) {
            count++;
        }
    }
    return count;
}

int main(void)
{
    uint32_t stack[WORDS];

    for (int i = 0; i < WORDS; i++) {
        stack[i] = PAINT;
    }
    stack[15] = 1;
    stack[14] = 2;
    stack[11] = 3;                              /* an array, only partly filled */
    stack[5] = 4;
    printf("%d words were never used\n", never_used(stack));
    return 0;
}
```

::: hint
Paint *above* the deepest place does not count. It lies in an array of which only a part was written.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

enum { WORDS = 16 };

static const uint32_t PAINT = 0xC5C5C5C5;

static int never_used(const uint32_t *stack)
{
    int count = 0;

    while (count < WORDS && stack[count] == PAINT) {
        count++;
    }
    return count;
}

int main(void)
{
    uint32_t stack[WORDS];

    for (int i = 0; i < WORDS; i++) {
        stack[i] = PAINT;
    }
    stack[15] = 1;
    stack[14] = 2;
    stack[11] = 3;                              /* an array, only partly filled */
    stack[5] = 4;
    printf("%d words were never used\n", never_used(stack));
    return 0;
}
```

```output for=ex3.c
5 words were never used
```

The first version says 12, so it claims much more free room than there is. The right one can also be wrong a little, in the same direction: if a function reserves an array at its deepest place and never writes to it, the paint remains. This is another reason for a reserve.
:::
:::

::: exercise 4 The memory plan
Write `ex4.c`. `./ex4 RAM` checks a memory plan. Each line of standard input is one of these:

- `static NAME BYTES`: a module with fixed data
- `stack NAME SIZE USED`: a stack, its size, and how much of it was used in the longest test

For each stack, print how much of it was never used, in percent (rounded down). If this is less than 25: ` TOO TIGHT` behind it. Then the sum of everything (for a stack, its SIZE counts), and what is left. For `./ex4 8192` and the lines `static readings 3000`, `stack main 1024 700`, `stack radio 512 420`:

```text
stack main: 31% never used
stack radio: 17% never used TOO TIGHT
used 4536 of 8192, 3656 left
```

If the sum is larger than RAM, the last line is `used 9000 of 8192, 808 TOO MUCH`. The exit status is 1 if a stack is too tight or the RAM is not enough, otherwise 0.

RAM and SIZE from 1 to 10,000,000, BYTES from 0 to 10,000,000. USED from 0 to SIZE. NAME has at most 15 characters. Wrong use: `Usage: ex4 RAM` on stderr and exit status 2. A wrong line: `line N: wrong` on stderr and 2.

::: hint
Percent, rounded down: `(size - used) * 100 / size` with `long long`.
:::

::: solution
```c file=ex4.c std=gnu17 args="8192" input="static readings 3000\nstack main 1024 700\nstack radio 512 420\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 10000000, RESERVE = 25 };

int main(int argc, char *argv[])
{
    char *end = NULL;
    long ram = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    char line[100];
    int number = 0;
    long long total = 0;
    bool ok = true;

    if (argc != 2 || end == argv[1] || *end != '\0' || ram < 1 || ram > MOST) {
        fprintf(stderr, "Usage: ex4 RAM\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[16] = "";
        char rest[2] = "";
        long size = 0;
        long used = 0;

        number++;
        if (sscanf(line, "static %15s %ld %1s", name, &size, rest) == 2 && size >= 0
            && size <= MOST) {
            total += size;
        } else if (sscanf(line, "stack %15s %ld %ld %1s", name, &size, &used, rest) == 3
                   && size >= 1 && size <= MOST && used >= 0 && used <= size) {
            long long percent = (long long)(size - used) * 100 / size;

            printf("stack %s: %lld%% never used%s\n", name, percent,
                   percent < RESERVE ? " TOO TIGHT" : "");
            ok = ok && percent >= RESERVE;
            total += size;
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    if (total <= ram) {
        printf("used %lld of %ld, %lld left\n", total, ram, ram - total);
    } else {
        printf("used %lld of %ld, %lld TOO MUCH\n", total, ram, total - ram);
        ok = false;
    }
    return ok ? 0 : 1;
}
```

```output for=ex4.c stream=stdout
stack main: 31% never used
stack radio: 17% never used TOO TIGHT
used 4536 of 8192, 3656 left
```

```output for=ex4.c stream=stdout args="1000" input="static a 1200\n" exit=1
used 1200 of 1000, 200 TOO MUCH
```

```output for=ex4.c stream=stdout args="1000" input="stack a 1000 750\n" exit=0
stack a: 25% never used
used 1000 of 1000, 0 left
```

```output for=ex4.c args="1000" input="stack a 100 101\n" exit=2
stack a 100 101
line 1: wrong
```

With such a program in the build, nobody can "just quickly" add a large array any more without everybody seeing it.
:::
:::

::: challenge 5 The heap after a long time
Write `ex5.c`, a simulation of a heap that shows how it falls to pieces. `./ex5 SIZE` creates a heap with SIZE bytes (1 to 100,000). Standard input contains one command per line:

- `take NAME BYTES`: takes the first gap from the front that is large enough. Print the place: `radio at 100`. If there is none: `radio: no room (300 free, largest gap 120)`.
- `free NAME`: gives it back. Print nothing.
- `show`: prints `used 700, free 300 in 4 gaps, largest 120`. Neighbouring free areas are *one* gap. If nothing is free: `used 1000, free 0 in 0 gaps, largest 0`.

NAME has at most 15 characters. BYTES is from 1 to 100,000. At most 100 blocks at the same time. An unknown command, a `take` with a name that is in use at the moment, a `free` with a name that is not, or too many blocks: `line N: wrong` on stderr and exit status 2. Wrong use: `Usage: ex5 SIZE` on stderr and 2.

::: hint
Keep the used blocks in an array that is sorted by their place. A gap is then the room between the end of one block and the beginning of the next one. Do not forget the gap behind the last one.
:::

::: hint
Write one function that goes through all gaps, and calculates their number, the sum and the largest one. `show` and the message "no room" both need it.
:::

::: solution
```c file=ex5.c std=gnu17 args="1000" input="take a 400\ntake b 100\ntake c 400\nshow\nfree a\nfree c\nshow\ntake d 550\nfree b\nshow\ntake d 550\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BLOCKS = 100, NAME = 16, MOST = 100000 };

struct block {
    char name[NAME];
    int begin;
    int size;
};

struct heap {
    struct block blocks[BLOCKS];                /* sorted by begin */
    int count;
    int size;
};

struct gaps {
    int count;
    int total;
    int largest;
};

/* The gap in front of block i. For i == count, the one at the end. */
static int gap_begin(const struct heap *h, int i)
{
    return i == 0 ? 0 : h->blocks[i - 1].begin + h->blocks[i - 1].size;
}

static int gap_size(const struct heap *h, int i)
{
    int end = i == h->count ? h->size : h->blocks[i].begin;

    return end - gap_begin(h, i);
}

static struct gaps examine(const struct heap *h)
{
    struct gaps g = {0};

    for (int i = 0; i <= h->count; i++) {
        int size = gap_size(h, i);

        g.count += size > 0;
        g.total += size;
        g.largest = size > g.largest ? size : g.largest;
    }
    return g;
}

static int find(const struct heap *h, const char *name)
{
    for (int i = 0; i < h->count; i++) {
        if (strcmp(h->blocks[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void take(struct heap *h, const char *name, int size)
{
    for (int i = 0; i <= h->count; i++) {
        if (gap_size(h, i) >= size) {
            struct block b = {.begin = gap_begin(h, i), .size = size};

            strcpy(b.name, name);
            memmove(&h->blocks[i + 1], &h->blocks[i],
                    (size_t)(h->count - i) * sizeof h->blocks[0]);
            h->blocks[i] = b;
            h->count++;
            printf("%s at %d\n", name, b.begin);
            return;
        }
    }

    struct gaps g = examine(h);

    printf("%s: no room (%d free, largest gap %d)\n", name, g.total, g.largest);
}

static void give_back(struct heap *h, int i)
{
    h->count--;
    memmove(&h->blocks[i], &h->blocks[i + 1], (size_t)(h->count - i) * sizeof h->blocks[0]);
}

int main(int argc, char *argv[])
{
    static struct heap h;
    char *end = NULL;
    long size = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    char line[100];
    int number = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || size < 1 || size > MOST) {
        fprintf(stderr, "Usage: ex5 SIZE\n");
        return 2;
    }
    h.size = (int)size;
    while (fgets(line, sizeof line, stdin) != NULL) {
        char command[8] = "";
        char name[NAME] = "";
        char rest[2] = "";
        int bytes = 0;
        int parts = sscanf(line, "%7s %15s %d %1s", command, name, &bytes, rest);
        int place = parts >= 2 ? find(&h, name) : -1;

        number++;
        if (parts == 3 && strcmp(command, "take") == 0 && bytes >= 1 && bytes <= MOST
            && place == -1 && h.count < BLOCKS) {
            take(&h, name, bytes);
        } else if (parts == 2 && strcmp(command, "free") == 0 && place != -1) {
            give_back(&h, place);
        } else if (parts == 1 && strcmp(command, "show") == 0) {
            struct gaps g = examine(&h);

            printf("used %d, free %d in %d gaps, largest %d\n", h.size - g.total, g.total,
                   g.count, g.largest);
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
a at 0
b at 400
c at 500
used 900, free 100 in 1 gaps, largest 100
used 100, free 900 in 2 gaps, largest 500
d: no room (900 free, largest gap 500)
used 0, free 1000 in 1 gaps, largest 1000
d at 0
```

```output for=ex5.c stream=stdout args="10" input="take a 10\nshow\n" exit=0
a at 0
used 10, free 0 in 0 gaps, largest 0
```

```output for=ex5.c args="10" input="free a\n" exit=2
free a
line 1: wrong
```

In the first test, 900 of 1000 bytes are free, and still a block of 550 finds no room. The small block `b` sits exactly in the middle. It is typical of real devices: many large blocks that come and go, and one tiny one that was requested at a bad moment and lives for ever.
:::
:::

## Quiz [Core]

```quiz
Q: 8 KB of the heap are free, and `malloc(1000)` returns `NULL`. How can this be?
- [ ] This is impossible :: It is even typical after a long running time.
- [x] The free memory consists of many small pieces :: Yes. This is fragmentation.
- [ ] `malloc` always needs double the size :: It needs only a few extra bytes for its own notes.
why: Free, but not in one piece.

Q: Why can a pool of equal blocks not fragment?
- [ ] It moves the blocks together :: Nobody may move them, because there are pointers to them.
- [ ] It uses faster memory :: This has nothing to do with it.
- [x] Each gap has exactly the size that is needed :: Yes. So each gap can be used again.
why: All seats are the same.

Q: The painted stack shows that 60 percent were never used. What does this prove?
- [x] that the tests so far have not used more :: Yes, and nothing more than this.
- [ ] that 60 percent can be saved :: A path that was not tested could need more.
- [ ] that there is no recursion :: One cannot see this from it.
why: Measuring sees only what has happened. Calculate as well.

Q: What can you not see in the output of `--print-memory-usage`?
- [ ] arrays outside of functions :: They are in it.
- [ ] variables with the value 0 at the start :: They count for the RAM.
- [x] how much stack is needed :: Yes. The linker does not know the calls.
why: The stack is the invisible part of the plan.

Q: Why does one put the stack at the lower end of the RAM?
- [ ] There, the RAM is faster :: It is equally fast everywhere.
- [x] An overflow then leaves the RAM, and leads to a fault instead of destroying variables :: Yes.
- [ ] so that it can grow upwards :: It still grows downwards.
why: A loud crash is better than a silent mistake.
```

::: summary
- `malloc` on a small chip: can fail late, takes an unknown time, and fragments the memory.
- Static allocation: the linker knows the sum, and says so at build time.
- For each array: how many at most, and what happens with one more?
- Objects that come and go: a pool. Sizes known only at the start: an arena.
- Stack: calculate (`-fstack-usage` plus interrupts) *and* measure (paint). Keep a reserve of a quarter.
- With the stack at the lower end of the RAM, an overflow becomes a fault.

| Tool | Says |
|---|---|
| `--print-memory-usage`, `size` | static data |
| `-fstack-usage`, `-Wstack-usage=N` | need of each function |
| painting | what was really used |
| `nm ... \| grep malloc` | whether anybody uses the heap |
| `#pragma GCC poison` | forbids names in your own files |
:::

RAM is not the only thing that is scarce on a small chip. Many have no circuit for numbers with a decimal point, and calculate them slowly in software. There is an old art of doing without. It has even moved monsters through dark corridors: [Fixed point](18-10-fixed-point.md).
