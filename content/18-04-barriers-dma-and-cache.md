# Barriers, DMA and cache

A thermometer shows its value on a small display. The program writes the text into a buffer, and a [DMA](17-13-dma.md) controller sends the buffer to the display. This is what the developers see:

| Where they look | What it says |
|---|---|
| the program has written | `21.5` |
| the debugger shows the buffer | `21.5` |
| the display shows | `19.0`, the value from before |

They check the driver, the cable and the display. All of them are all right. They put in a `printf` for the search, and suddenly the display is right. They take it out again, and it is wrong.

Nobody is lying here. The program has really written `21.5`, and the debugger has really read `21.5`. And the DMA has really found `19.0` at the same address. How can one address contain two different values at the same time?

You will build this puzzle yourself on the PC in this chapter, and solve it. It is only one of three layers in which "first this, then that" does not hold as you have written it.

::: goals
- Name the three places where the order of your writes can change: compiler, core, cache
- Choose the right barrier: for the compiler, `dmb`, `dsb` or `isb`
- Say why DMA and a cache do not see the same thing, and what helps
- Place a DMA buffer so that its neighbours are safe
- Pass data from a handler to `main` with two buffers
:::

## The compiler changes the order [Core]

We begin with the smallest case, without any DMA. A function calculates a value, stores it, and then sets a flag. A handler looks at the flag, and takes the value if it is set:

```c file=order.c part
#include <stdint.h>

uint32_t message;                       /* not volatile: BROKEN - do not copy */
volatile uint32_t ready;

void send(uint32_t sum, uint32_t count);
void send(uint32_t sum, uint32_t count)
{
    message = sum / count;
    ready = 1;                          /* from now on, the handler may read it */
}
```

Look at what the compiler makes of it:

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -O2 -c order.c
$ arm-none-eabi-objdump -d --no-show-raw-insn order.o | grep -E 'udiv|str|movs'
   0:	movs	r2, #1
   2:	udiv	r0, r0, r1
   8:	str	r2, [r3, #4]
   a:	str	r0, [r3, #0]
```

`r3` holds the address of `message`, and `ready` lies 4 bytes behind it. So `[r3, #0]` is `message`, and `[r3, #4]` is `ready`. `r2` contains the 1, and `r0` the result of the division. The first `str` stores the 1, so **the flag is set first**, and only then does the second `str` store the message. If the handler comes exactly in between, it sees "ready", and takes the *old* message.

Is this a mistake in the compiler? No. The compiler knows that the result of a division takes several cycles. So it prefers to put something in between that does not need this result. `volatile` promises the order only among `volatile` accesses. `message` is not `volatile`. So the compiler may move this write, as long as the result of `send` alone stays the same. It does not think of handlers.

There are three ways to forbid it:

1. **Make both `volatile`.** Then the order is kept. For a buffer with 1000 bytes, this makes everything slower, because each single access has to happen.
2. **A compiler barrier.** This is an empty line of assembly with the note "memory may have changed": `__asm__ volatile ("" : : : "memory");`. No instruction comes out of it. But the compiler may not move any access to the memory across this line, neither down nor up. So the write to `message` stays above it, and the write to `ready` stays below it.
3. **The same in standard C:** `atomic_signal_fence(memory_order_seq_cst);` from `<stdatomic.h>`. (It was made for the signal handlers from [Signals](13-09-signals.md), and it works in the same way for interrupt handlers.)

```c file=ordered.c part
#include <stdint.h>

uint32_t message;
volatile uint32_t ready;

void send(uint32_t sum, uint32_t count);
void send(uint32_t sum, uint32_t count)
{
    message = sum / count;
    __asm__ volatile ("" : : : "memory");       /* everything above comes first */
    ready = 1;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -O2 -c ordered.c
$ arm-none-eabi-objdump -d --no-show-raw-insn ordered.o | grep -E 'udiv|str|movs'
   0:	udiv	r0, r0, r1
   6:	str	r0, [r3, #0]
   8:	movs	r2, #1
   a:	str	r2, [r3, #4]
```

Now `r0` is stored first, and then the 1.

On the receiving side, you need the barrier as well. There, the compiler could read `message` first, and `ready` only afterwards. Then it would have an old message and a new flag:

```c
if (ready) {
    __asm__ volatile ("" : : : "memory");       /* first the flag, then the data */
    use(message);
}
```

 (`critical_begin` and `critical_end` already contain `"memory"`, so inside a critical section everything is all right.)

::: mental-model The assistant who tidies up
You have an assistant who writes your letters and posts them. You say: "Write the letter to Anna. Then put up the red flag, so that the postman comes." The ink on Anna's letter is still wet. So the assistant puts up the flag in the meantime. For you in your office, there is no difference: at the end, both are done. But the postman sees the flag, comes, and there is no letter.

A barrier is the sentence: "Finish everything up to here before you go on." You need it only if somebody *outside* is watching: a handler, a DMA, a device.

**Where this breaks down:** an assistant could be asked whether anybody is watching. The compiler never asks. It assumes that nobody is, unless you say so.
:::

## The core and its instructions [Core]

Now the instructions are in the right order. Does the memory see them in this order? With the Cortex-M3, nearly always. It carries out all instructions one after the other. The exception is that it has a small *write buffer*: a write is handed over to the bus, and the core already goes on while the write is still under way.

Larger cores, such as the Cortex-M7, do more: they may carry out two instructions at once, and accesses to the RAM may overtake each other. For this, there are three instructions:

| Instruction | Name | Meaning |
|---|---|---|
| `dmb` | *data memory barrier* | all accesses before it are seen by others before those after it |
| `dsb` | *data synchronization barrier* | wait here until all accesses before it are really finished |
| `isb` | *instruction synchronization barrier* | throw away instructions that have already been fetched, and fetch them anew |

The difference between the first two: `dmb` only keeps the *order*, and the core may go on. `dsb` really *waits*.

When do you need which one? This table covers nearly everything in practice:

| Situation | Barrier | Why |
|---|---|---|
| buffer is filled, now start the DMA | `dmb` (or `dsb`) | the DMA must find the new data |
| the DMA is finished, now read the buffer | `dmb` | do not read before the flag was seen |
| before `wfi` | `dsb` | finish writing, then sleep |
| after deleting a flag at the end of a handler | `dsb` | the write may still be under way when the handler ends. Then the flag still seems to be set, and the handler comes a second time |
| after switching off an interrupt, or setting its priority | `dsb`, `isb` | from the next line on, it must really be off |
| after changing `BASEPRI` or another special register with `msr` | `isb` | the next instruction must already follow the new rule |
| after moving the vector table, or changing the memory protection (MPU, [later](18-14-mpu-and-risc-v.md)) | `dsb`, `isb` | the same |

We put them into a header, together with the one for the compiler. All of them contain `"memory"`, so each one is also a barrier for the compiler:

```c file=barrier.h
#ifndef BARRIER_H
#define BARRIER_H

/* Only for the compiler. No instruction. */
static inline void barrier_compiler(void)
{
    __asm__ volatile ("" : : : "memory");
}

/* The order: all accesses before it come before all accesses after it. */
static inline void barrier_order(void)
{
    __asm__ volatile ("dmb" : : : "memory");
}

/* Wait until all accesses before it are finished. */
static inline void barrier_finish(void)
{
    __asm__ volatile ("dsb" : : : "memory");
}

/* From the next instruction on, all changes of the core's settings hold. */
static inline void barrier_restart(void)
{
    __asm__ volatile ("dsb\n\tisb" : : : "memory");
}

#endif
```

CMSIS, the common headers of all makers of such chips, has the same under the names `__DMB()`, `__DSB()` and `__ISB()`. In standard C, `atomic_thread_fence` also becomes a `dmb` on this core.

On a Cortex-M3, a program without `dmb` and `dsb` often works all the same. So you cannot find a missing one by trying it out here. But the compiler barrier that is inside them is necessary on *every* chip. And if the code moves to a larger chip some day, the rest becomes necessary as well. A `dmb` costs a few cycles. So write it whenever data are handed over to somebody else.

## The cache: two copies of the truth [Core]

Back to the thermometer. Its chip is larger, with a Cortex-M7 that has a **data cache**. You know what a cache is from [Virtual memory and cache](07-08-virtual-memory-and-cache.md): a small, fast memory between the core and the RAM. The core works with it, and it always holds whole *lines* of 32 bytes.

When the core writes, the new value usually lands only in the cache at first. The line is then called **dirty**: it is newer than the RAM. It is written back some time later, when its place is needed for something else.

And the DMA? It is not behind the cache, but directly at the RAM:

```layers alt="The core works with the data cache. The cache exchanges lines of 32 bytes with the RAM. The DMA works directly with the RAM, and knows nothing about the cache."
**Core** | writes `21.5` | reads `21.5`
**Data cache** | line with `21.5`, dirty
**RAM** | still `19.0`
**DMA** | reads `19.0` | sends it to the display
```

So this is the solution of the puzzle. The core and the debugger look into the cache, and the DMA into the RAM. (With a debugger, this depends on the chip and on the settings. Here, it took the same way as the core.) The `printf` for the search used so much other memory that the line was pushed out of the cache, by chance, and so it was written back.

Think of the picture from Part 7: the cache is the kitchen cupboard, and the RAM is the store. The DMA is the porter from [DMA](17-13-dma.md), who fetches boxes from the store. If the cook puts the fresh jar only into the cupboard, the porter takes the old one out of the store.

### Building it yourself

Our board has no cache. So we imitate one on the PC. This is enough to see all the effects:

```c file=cache.h
#ifndef CACHE_H
#define CACHE_H

#include <stdint.h>

/* A simulated RAM with a data cache in front of it. The core goes through
   the cache, the DMA does not. */

enum { RAM_SIZE = 256, LINE = 32 };

uint8_t core_read(unsigned int address);
void core_write(unsigned int address, uint8_t value);

uint8_t dma_read(unsigned int address);
void dma_write(unsigned int address, uint8_t value);

/* Writes changed lines back into the RAM. */
void cache_clean(unsigned int address, unsigned int size);

/* Forgets lines, without writing them back. */
void cache_invalidate(unsigned int address, unsigned int size);

#endif
```

```c file=cache.c std=gnu17 part
#include <stdbool.h>
#include <string.h>
#include "cache.h"

struct line {
    bool valid;
    bool dirty;                                 /* newer than the RAM */
    uint8_t data[LINE];
};

static uint8_t ram[RAM_SIZE];
static struct line lines[RAM_SIZE / LINE];      /* large enough for everything */

static struct line *load(unsigned int address)
{
    struct line *l = &lines[address / LINE];

    if (!l->valid) {
        memcpy(l->data, ram + address / LINE * LINE, LINE);
        l->valid = true;
        l->dirty = false;
    }
    return l;
}

uint8_t core_read(unsigned int address)
{
    return load(address)->data[address % LINE];
}

void core_write(unsigned int address, uint8_t value)
{
    struct line *l = load(address);

    l->data[address % LINE] = value;
    l->dirty = true;                            /* the RAM does not know yet */
}

uint8_t dma_read(unsigned int address)
{
    return ram[address];
}

void dma_write(unsigned int address, uint8_t value)
{
    ram[address] = value;                       /* the cache does not notice */
}

void cache_clean(unsigned int address, unsigned int size)
{
    for (unsigned int i = address / LINE; i <= (address + size - 1) / LINE; i++) {
        if (lines[i].valid && lines[i].dirty) {
            memcpy(ram + i * LINE, lines[i].data, LINE);
            lines[i].dirty = false;
        }
    }
}

void cache_invalidate(unsigned int address, unsigned int size)
{
    for (unsigned int i = address / LINE; i <= (address + size - 1) / LINE; i++) {
        lines[i].valid = false;
    }
}
```

Now the thermometer in both directions. First it sends, and then it receives a text by DMA:

```c file=display.c std=gnu17 with="cache.c"
#include <stdio.h>
#include "cache.h"

enum { OUT = 0, IN = 64, SIZE = 4 };            /* addresses in the RAM */

static void core_puts(unsigned int address, const char *text)
{
    for (unsigned int i = 0; i < SIZE; i++) {
        core_write(address + i, (uint8_t)text[i]);
    }
}

static void show(const char *who, unsigned int address, uint8_t (*read)(unsigned int))
{
    printf("%-18s", who);
    for (unsigned int i = 0; i < SIZE; i++) {
        putchar(read(address + i));
    }
    putchar('\n');
}

static void dma_receives(unsigned int address, const char *text)
{
    for (unsigned int i = 0; i < SIZE; i++) {
        dma_write(address + i, (uint8_t)text[i]);
    }
}

int main(void)
{
    core_puts(OUT, "19.0");
    cache_clean(OUT, SIZE);
    core_puts(OUT, "21.5");
    show("the core reads", OUT, core_read);
    show("the DMA sends", OUT, dma_read);
    cache_clean(OUT, SIZE);                     /* the cure for sending */
    show("after clean", OUT, dma_read);

    core_puts(IN, "????");                      /* an old message */
    cache_clean(IN, SIZE);                      /* now the line is not dirty */
    dma_receives(IN, "7.25");
    show("the DMA wrote", IN, dma_read);
    show("the core reads", IN, core_read);
    cache_invalidate(IN, SIZE);                 /* the cure for receiving */
    show("after invalidate", IN, core_read);
    return 0;
}
```

```output for=display.c predict
the core reads    21.5
the DMA sends     19.0
after clean       21.5
the DMA wrote     7.25
the core reads    ????
after invalidate  7.25
```

There are two problems, and two cures:

- **Sending:** the new data are only in the cache. So before the DMA starts, write them back into the RAM. This is called **clean**.
- **Receiving:** the new data are only in the RAM, and the core reads an old copy from the cache. So before you read, throw the old copy away. This is called **invalidate**. The next read then fetches the line from the RAM.

With CMSIS, the functions are called `SCB_CleanDCache_by_Addr` and `SCB_InvalidateDCache_by_Addr`. They already contain the necessary barriers.

There is one more trap when receiving. If a line of the buffer is *dirty* while the DMA is running, the cache may write it back at any time, right over the fresh data. So no line of the buffer may be dirty when the DMA starts. In our program, `cache_clean` has taken care of this. Usually, nobody needs the old content any more, and then one invalidates *before* the start as well. The complete recipe:

| | Before starting the DMA | After it is finished |
|---|---|---|
| DMA reads the memory (sending) | clean | nothing |
| DMA writes into the memory (receiving) | invalidate | invalidate again, then read |

(Why again? Some cores fetch lines in advance, just in case somebody needs them. So an old copy can get into the cache while the DMA is still running.)

::: bug-story "DMA is not working"
The company ST makes chips with this kind of core, the family STM32H7. In its forum, there is an article with the title "DMA is not working on STM32H7 devices". So many customers had reported it that the company wrote down the answer once for all.

The DMA was working. The article names two main reasons. These chips have several separate areas of RAM. One of them, called DTCM, is connected directly to the core, and not to the bus. So the usual DMA controllers cannot reach it. In the first case, the buffer was just there. And in many example projects, just this memory was the default place for all variables. The second reason was the one that you have just built: the data cache.

On the smaller chips of the same company, the same program had worked without any change. That is why it was so confusing. What it teaches: when you move to a larger chip, ask two new questions about every DMA buffer. *Can the DMA reach it at all?* And: *is there a cache in between?*
:::

### The neighbours in the line

Clean and invalidate always work on whole lines of 32 bytes. What happens to a variable that lies in the same line as your buffer by chance?

```c file=neighbour.c std=gnu17 with="cache.c"
#include <stdio.h>
#include "cache.h"

enum { BUFFER = 0, SIZE = 20, COUNTER = 24 };   /* the counter is in the same line */

int main(void)
{
    core_write(COUNTER, 41);
    cache_clean(COUNTER, 1);
    core_write(COUNTER, 42);                    /* so far only in the cache */

    dma_write(BUFFER, 'x');                     /* the DMA receives something */
    cache_invalidate(BUFFER, SIZE);             /* BROKEN: hits the neighbour, too */
    printf("buffer: %c, counter: %d\n", core_read(BUFFER), core_read(COUNTER));
    return 0;
}
```

```output for=neighbour.c
buffer: x, counter: 41
```

The counter was 42, and now it is 41 again. Nobody has written to it. The invalidation has thrown away its new value together with the line.

So a DMA buffer needs its lines for itself. It begins at an address that can be divided by 32, and its size is a multiple of 32. The attribute is the one from [Attributes and placement](16-10-attributes-and-placement.md), or `_Alignas` from C11:

```c
enum { LINE = 32 };
#define ROUND_UP(n) (((n) + LINE - 1) / LINE * LINE)

_Alignas(LINE) static uint8_t buffer[ROUND_UP(100)];    /* 128 bytes */
```

Is there an easier way? Yes, there are two. One can tell the chip that a certain area should not go through the cache at all. This is a task for the MPU, see [MPU and RISC-V](18-14-mpu-and-risc-v.md). All DMA buffers are then put into this area with a section in the linker script. Access to them is slower, but nobody can forget anything. Many teams do this. Or one switches the cache off completely, but then one has paid for a fast chip for nothing.

::: tip First look at the core
Cortex-M0, M3 and M4 have no data cache in the core. There, this whole section does not concern you. (Some chips with an M4 have a cache for the *flash*. It does no harm to DMA, because nobody writes there.) With Cortex-M7, and larger ones such as M55 and M85, it concerns you from the first day.
:::

::: mistake Clean and invalidate mixed up
**What you see:** the received data are sometimes right, sometimes old, and sometimes a mixture. Somebody has called `clean` after receiving.

**Why:** `clean` writes the cache into the RAM. If the old copy in the cache is dirty, it is now written over the fresh data. The message is destroyed for good.

**How to avoid it:** ask who has the *newer* data. If it is the core, then they must go down into the RAM: clean. If it is the RAM, then the copy above must go: invalidate.
:::

## Two buffers that take turns [Core]

Whoever hands over data needs to know when the other side has finished with them. A simple idea makes this easy: take two buffers. One side fills the first one, while the other side works with the second one. Then they swap. This is called **double buffering**. (You have already seen a form of it with DMA: one ring with two halves.)

Here, SysTick plays an AD converter that delivers a value each millisecond. The handler fills a block of 8 values, and `main` calculates with the complete block. (In each block, the first value is 0, 100, 200 and so on, and the seven others are 1. So the sums must be 7, 107, 207, and you can check them.)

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

```c file=blocks.c part
#include <stdbool.h>
#include "barrier.h"
#include "say.h"
#include "systick.h"

enum { SIZE = 8, NONE = 2 };

static uint32_t blocks[2][SIZE];
static volatile uint32_t full = NONE;           /* this block belongs to main */
static volatile uint32_t lost;

void systick(void);
void systick(void)
{
    static uint32_t filling;                    /* this block belongs to us */
    static uint32_t count;
    static uint32_t value;

    if (count == 0) {
        blocks[filling][count] = value;
        value += 100;
    } else {
        blocks[filling][count] = 1;
    }
    count++;
    if (count < SIZE) {
        return;
    }
    count = 0;
    if (full != NONE) {
        lost++;                                 /* main has not finished yet */
        return;                                 /* fill the same one again */
    }
    barrier_order();                            /* first the data, then the news */
    full = filling;
    filling = 1 - filling;
}

int main(void)
{
    systick_start(1000);
    for (int i = 0; i < 4; i++) {
        uint32_t sum = 0;

        while (full == NONE) {
            __asm__ volatile ("wfi");
        }
        barrier_order();                        /* first the news, then the data */
        for (int k = 0; k < SIZE; k++) {
            sum += blocks[full][k];
        }
        barrier_order();                        /* finished reading, then give back */
        full = NONE;
        say_number("sum of the block:", sum);
    }
    say_number("lost blocks:", lost);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build blocks.c -o blocks.elf
$ board -kernel blocks.elf
sum of the block: 7
sum of the block: 107
sum of the block: 207
sum of the block: 307
lost blocks: 0
```

The sums are 7, 107, 207 and 307, so each block is complete, and none is missing.

Look at who owns what. `full` is the only variable that both sides change, and yet there is no lock. The handler writes to it only if it is `NONE`, and `main` only if it is *not* `NONE`. So it is always clear whose turn it is. It is like a key that is passed back and forth. And before each handing over, there is a barrier: whoever passes the key on must have finished before.

And if `main` is too slow? Then the handler has to throw something away. Here, it loses the newest block, counts this, and fills the same block again. The most dangerous solution would be to write into the other block all the same, because `main` would then calculate with half old and half new values.

::: fun-fact Pictures that do not flicker
The most famous double buffers are in every graphics card. If a program draws a picture directly on the screen, one sees how it comes into being: first the background, then the figures. It flickers. So the program draws into a second, invisible memory, the *back buffer*. When the picture is finished, the two are swapped, and the best moment is the short pause between two pictures of the screen. If one swaps in the middle of a picture, the upper half shows the old one, and the lower half the new one. Players call this *tearing*.

It is the same mistake as with our sums: somebody reads while somebody else is still changing the data.
:::

::: in-firmware What does the DMA write into?
With two blocks and a DMA, there is even less to do. In the interrupt "transfer complete", you pass on the full block, and give the address of the other one to the DMA. Many controllers have a double buffer mode for this: they have two address registers, and change between them by themselves. The rule stays the same: during your processing time, the block belongs to you, and you have to be finished before the other one is full.
:::

::: wondering
**Is `volatile` for the whole buffer enough in place of a barrier?** For the compiler, yes, if the flag is `volatile` as well. It costs speed, because nothing can be optimised. On a core that reorders accesses itself, or with a cache, it is not enough.

**Do I need barriers between `main` and a handler on the same core?** The one for the compiler, yes. `dmb` not: a core always sees its own writes in the right order. `barrier_order` in `blocks.c` is more than necessary, but it stays right if a DMA takes over the place of the handler.

**Does a peripheral register go through the cache?** No. The area of the peripherals is marked as "device" memory. There, nothing is stored in a cache, and the order is kept.
:::

## What "device memory" means [Deeper]

The Cortex-M divides its addresses into types, and each type has rules:

| Type | Where | May be cached | Order of accesses |
|---|---|---|---|
| *Normal* | flash, RAM | yes | may be changed |
| *Device* | from `0x40000000` on | no | is kept among each other |
| *Strongly-ordered* | core registers from `0xE0000000` on | no | is kept, each one waits for the one before |

So two writes to registers of the same peripheral never overtake each other. But a write to the RAM (*Normal*) and a write to a register (*Device*) may, on a larger core. This is why the `dmb` stands exactly between "buffer filled" and "DMA started".

It also explains why a flag that was deleted at the end of a handler can come back, as in [Register hazards](16-04-register-hazards.md): the write to the peripheral is still under way in the write buffer while the core already leaves the handler. A `dsb` waits until it has arrived. A cheaper trick is reading the same register back, because the read must wait for the write before it.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-04/`. Exercise 1 needs `cache.h` and `cache.c` from this chapter.

::: exercise 1 Who sees what?
What does this program print? Write down for each line what is in the cache and what is in the RAM.

```c file=ex1.c std=gnu17 with="cache.c"
#include <stdio.h>
#include "cache.h"

int main(void)
{
    core_write(0, 1);
    printf("%d %d\n", core_read(0), dma_read(0));
    cache_clean(0, 1);
    dma_write(0, 2);
    printf("%d %d\n", core_read(0), dma_read(0));
    core_write(5, 9);
    cache_clean(5, 1);
    printf("%d %d\n", core_read(0), dma_read(0));
    return 0;
}
```

Then insert one call of a cache function so that the last line of the output becomes `2 2`.

::: hint
Addresses 0 and 5 are in the same line.
:::

::: solution
```output for=ex1.c
1 0
1 2
1 1
```

In the last step, the core changes only address 5. But the whole line becomes dirty by this, and cleaning writes the old 1 back over the 2 from the DMA. `cache_invalidate(0, 1);` before `core_write(5, 9);` helps: the line is then loaded anew, with the 2 in it.
:::
:::

::: exercise 2 Whole lines
Complete `lines_of`. It calculates which lines a buffer touches: the address of the first line, and how many bytes all touched lines have together. This is just what `clean` needs. `size` is at least 1.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

enum { LINE = 32 };

struct range {
    uint32_t begin;
    uint32_t bytes;
};

static struct range lines_of(uint32_t address, uint32_t size)
{
    /* TODO */
    return (struct range){address, size};
}

static void show(uint32_t address, uint32_t size)
{
    struct range r = lines_of(address, size);

    printf("%u %u\n", (unsigned)r.begin, (unsigned)r.bytes);
}

int main(void)
{
    show(0, 32);
    show(0, 33);
    show(40, 4);
    show(60, 8);
    show(100, 100);
    printf("%d\n", LINE);
    return 0;
}
```

::: hint
Round the beginning down to a multiple of 32. Round the end (`address + size`) up. For powers of two, `& ~31u` rounds down.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

enum { LINE = 32 };

struct range {
    uint32_t begin;
    uint32_t bytes;
};

static struct range lines_of(uint32_t address, uint32_t size)
{
    uint32_t begin = address / LINE * LINE;
    uint32_t end = (address + size + LINE - 1) / LINE * LINE;

    return (struct range){begin, end - begin};
}

static void show(uint32_t address, uint32_t size)
{
    struct range r = lines_of(address, size);

    printf("%u %u\n", (unsigned)r.begin, (unsigned)r.bytes);
}

int main(void)
{
    show(0, 32);
    show(0, 33);
    show(40, 4);
    show(60, 8);
    show(100, 100);
    printf("%d\n", LINE);
    return 0;
}
```

```output for=ex2.c
0 32
0 64
32 32
32 64
96 128
32
```

8 bytes from address 60 on touch two lines, so 64 bytes. A frequent mistake is to round only the size. Then the second line is forgotten, and the last four bytes arrive wrongly.
:::
:::

::: exercise 3 Swapped too early
The function `sample` plays a handler, and gets the values 1, 2, 3, ... `main` adds up each complete block of four. The sums should be 10, 26 and 42. But they are wrong. Repair `sample`.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>

enum { SIZE = 4, NONE = 2 };

static int blocks[2][SIZE];
static int full = NONE;

static void sample(int value)
{
    static int filling;
    static int count;

    blocks[filling][count] = value;
    if (count == 0) {
        full = filling;
        filling = 1 - filling;
    }
    count = (count + 1) % SIZE;
}

int main(void)
{
    for (int value = 1; value <= 12; value++) {
        sample(value);
        if (full != NONE) {
            int sum = 0;

            for (int i = 0; i < SIZE; i++) {
                sum += blocks[full][i];
            }
            full = NONE;
            printf("%d\n", sum);
        }
    }
    return 0;
}
```

::: hint
When is a block complete: at the first value, or after the last one?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>

enum { SIZE = 4, NONE = 2 };

static int blocks[2][SIZE];
static int full = NONE;

static void sample(int value)
{
    static int filling;
    static int count;

    blocks[filling][count] = value;
    count++;
    if (count == SIZE) {
        count = 0;
        full = filling;
        filling = 1 - filling;
    }
}

int main(void)
{
    for (int value = 1; value <= 12; value++) {
        sample(value);
        if (full != NONE) {
            int sum = 0;

            for (int i = 0; i < SIZE; i++) {
                sum += blocks[full][i];
            }
            full = NONE;
            printf("%d\n", sum);
        }
    }
    return 0;
}
```

```output for=ex3.c
10
26
42
```

The key was handed over when the block had only its first value. (On a real chip, one more thing is missing here: `volatile` for `full`, the barriers, and the question what happens if `main` is too slow.)
:::
:::

::: exercise 4 Is this buffer safe?
Write `ex4.c`. In standard input, there is one DMA buffer per line: `NAME ADDRESS SIZE`, as in a map file: the address is hexadecimal with `0x`, the size decimal. For each buffer, print whether it has its lines of 32 bytes for itself:

```text
display: safe, 2 lines
radio: 3 lines, 8 foreign bytes in front, 20 behind
```

This is the output for `display 0x20000040 64` and `radio 0x20000088 68`. Foreign bytes are those in the first and the last touched line that do not belong to the buffer. It is safe if there are none. The exit status is 1 if at least one buffer is not safe, otherwise 0.

NAME has at most 15 characters. ADDRESS is from `0x20000000` to `0x2FFFFFFF`, SIZE from 1 to 1,000,000. (Write `line` even if it is only one: `1 line`.) A wrong line: `line N: wrong` on stderr and exit status 2.

::: hint
`sscanf` with `%x` also accepts a number with `0x` in front. In front: `address % 32`. Behind: what is missing up to the next multiple of 32.
:::

::: solution
```c file=ex4.c std=gnu17 input="display 0x20000040 64\nradio 0x20000088 68\nflag 0x20000100 4\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LINE = 32 };

int main(void)
{
    char line[100];
    int number = 0;
    bool all_safe = true;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[16] = "";
        char hex[11] = "";
        char rest[2] = "";
        unsigned int address = 0;
        unsigned int size = 0;

        number++;
        if (sscanf(line, "%15s %10s %u %1s", name, hex, &size, rest) != 3
            || strncmp(hex, "0x", 2) != 0 || sscanf(hex + 2, "%x%1s", &address, rest) != 1
            || address < 0x20000000 || address > 0x2FFFFFFF || size < 1 || size > 1000000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        unsigned int front = address % LINE;
        unsigned int behind = (LINE - (address + size) % LINE) % LINE;
        unsigned int lines = (front + size + behind) / LINE;

        printf("%s: ", name);
        if (front == 0 && behind == 0) {
            printf("safe, %u line%s\n", lines, lines == 1 ? "" : "s");
        } else {
            printf("%u line%s, %u foreign bytes in front, %u behind\n", lines,
                   lines == 1 ? "" : "s", front, behind);
            all_safe = false;
        }
    }
    return all_safe ? 0 : 1;
}
```

```output for=ex4.c stream=stdout
display: safe, 2 lines
radio: 3 lines, 8 foreign bytes in front, 20 behind
flag: 1 line, 0 foreign bytes in front, 28 behind
```

```output for=ex4.c stream=stdout input="a 0x20000000 32\n" exit=0
a: safe, 1 line
```

```output for=ex4.c input="a 20000000 32\n" exit=2
a 20000000 32
line 1: wrong
```

"Not safe" means: with `invalidate`, foreign variables can lose their new values. It does not have to happen, because perhaps nobody is there at the moment. But the next variable that somebody adds to the program can land just there.
:::
:::

::: challenge 5 The examiner for DMA
Write `ex5.c`, which plays a small memory with a cache, and finds out whether anybody reads old data. The memory has 256 bytes and lines of 32. At the beginning, all bytes are 0, and the cache is empty. Standard input contains one command per line:

- `core write A V`, `core read A`: the core, through the cache.
- `dma write A V`, `dma read A`: the DMA, directly in the RAM.
- `clean A N`, `invalidate A N`: for all lines that the N bytes from A on touch.

In addition, the program remembers for each address the value that was written *last*, no matter by whom. This is the truth. For each `read`, print the value, and if it is not the truth: `core reads 0 at 5, but it should be 7`. Otherwise `core reads 7 at 5`. (With the DMA, `dma` in place of `core`.)

At the end, print how many reads were wrong, for example `3 wrong reads`. The exit status is 1 if there were any, otherwise 0. A and V are from 0 to 255, N at least 1, and A + N at most 256. A wrong line: `line N: wrong` on stderr and exit status 2.

You may use `cache.h` and `cache.c`.

::: hint
One more array with 256 bytes is enough for the truth. Every `write` also writes there.
:::

::: solution
```c file=ex5.c std=gnu17 with="cache.c" input="core write 5 7\ndma read 5\nclean 5 1\ndma read 5\ndma write 5 9\ncore read 5\ninvalidate 0 32\ncore read 5\ncore write 6 1\ndma write 5 3\nclean 6 1\ndma read 5\n" exit=1
#include <stdio.h>
#include <string.h>
#include "cache.h"

static uint8_t truth[RAM_SIZE];

int main(void)
{
    char line[100];
    int number = 0;
    int wrong = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char who[12] = "";
        char what[8] = "";
        char rest[2] = "";
        unsigned int a = 0;
        unsigned int n = 0;
        int dma = 0;

        number++;
        if (sscanf(line, "%11s %u %u %1s", who, &a, &n, rest) == 3 && n >= 1 && a < RAM_SIZE
            && n <= RAM_SIZE - a
            && (strcmp(who, "clean") == 0 || strcmp(who, "invalidate") == 0)) {
            (who[0] == 'c' ? cache_clean : cache_invalidate)(a, n);
            continue;
        }

        int parts = sscanf(line, "%11s %7s %u %u %1s", who, what, &a, &n, rest);

        dma = strcmp(who, "dma") == 0;
        if ((!dma && strcmp(who, "core") != 0) || a >= RAM_SIZE) {
            parts = 0;
        }
        if (parts == 4 && strcmp(what, "write") == 0 && n <= 255) {
            (dma ? dma_write : core_write)(a, (uint8_t)n);
            truth[a] = (uint8_t)n;
        } else if (parts == 3 && strcmp(what, "read") == 0) {
            uint8_t value = (dma ? dma_read : core_read)(a);

            printf("%s reads %u at %u", who, (unsigned)value, a);
            if (value != truth[a]) {
                printf(", but it should be %u", (unsigned)truth[a]);
                wrong++;
            }
            printf("\n");
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    printf("%d wrong reads\n", wrong);
    return wrong > 0;
}
```

```output for=ex5.c stream=stdout
dma reads 0 at 5, but it should be 7
dma reads 7 at 5
core reads 7 at 5, but it should be 9
core reads 9 at 5
dma reads 9 at 5, but it should be 3
3 wrong reads
```

```output for=ex5.c stream=stdout input="core write 1 5\nclean 0 32\ndma read 1\n" exit=0
dma reads 5 at 1
0 wrong reads
```

```output for=ex5.c input="clean 250 10\n" exit=2
clean 250 10
line 1: wrong
```

The last wrong read in the first test is the nastiest one. The core has written only to address 6, and the DMA only to address 5. Both did everything right for themselves. But they share a line, and so `clean` destroyed what the DMA had received.
:::
:::

## Quiz [Core]

```quiz
Q: `buffer[0] = 5; ready = 1;` Only `ready` is `volatile`. What may the compiler do?
- [ ] leave out `ready = 1` :: `volatile` forbids this.
- [x] write `ready` first :: Yes. It keeps the order only among `volatile` accesses.
- [ ] nothing, the order of the lines is fixed :: Only what can be seen from inside the function is fixed.
why: Put a barrier in between.

Q: Which barrier belongs in front of `wfi`?
- [x] `dsb` :: Yes. All writes should be finished before the core sleeps.
- [ ] `isb` :: This one fetches the instructions anew.
- [ ] none for the core, `wfi` waits by itself :: It waits for an interrupt, not for your writes.
why: `dmb` keeps the order, `dsb` waits.

Q: The core has filled a buffer, and the DMA should send it. The chip has a data cache. What comes before the start?
- [ ] invalidate :: Then the new data would be thrown away.
- [ ] nothing, the DMA goes through the cache :: It reads directly from the RAM.
- [x] clean :: Yes. The new data have to go down into the RAM.
why: Who has the newer data? Here, the cache.

Q: Why does a DMA buffer begin at a multiple of 32 on such a chip?
- [ ] The DMA cannot read other addresses :: It can, with bytes even any address.
- [ ] It is faster :: Hardly, and this is not the reason.
- [x] so that no foreign variable is in the same line :: Yes. Otherwise it is cleaned or thrown away as well.
why: Clean and invalidate only know whole lines.

Q: With two buffers, `main` is too slow. What should the handler do?
- [ ] write into the buffer that `main` is reading :: Then `main` gets half old and half new values.
- [x] give up a block, and count this :: Yes. A known loss is better than wrong data.
- [ ] wait until `main` is finished :: `main` does not run as long as the handler does.
why: Whoever does not have the key does not write.
```

::: summary
- Three can change the order of your writes: the compiler, the core (with its write buffer), and the cache.
- `volatile` keeps the order only among `volatile` accesses. For everything else: a barrier.
- `dmb`: order. `dsb`: wait until it is finished. `isb`: settings hold from the next instruction on.
- A DMA works past the cache. Before sending: clean. Before and after receiving: invalidate.
- Buffers for DMA begin at a line and fill whole lines.
- Double buffering: at each moment, each buffer belongs to exactly one side. First finish, then barrier, then pass on.

| You see | Think of |
|---|---|
| the display shows the value from before | clean is missing |
| a variable falls back to an old value | it shares a line with a DMA buffer |
| it works with `printf` | order, cache or timing |
| the DMA delivers nothing at all | can it reach this memory? |
| wrong only with `-O2` | the barrier for the compiler |
:::

You now know three ways to get data into a chip: asking, interrupts, and DMA. All three have their price. How does one choose? And how does one build a whole program out of them? This is the topic of [Polling, interrupts or DMA?](18-05-polling-interrupts-or-dma.md).
