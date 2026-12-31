# Build a tiny scheduler

This program has two functions. Each of them contains a loop, and neither of them calls the other one:

```c
static void task_a(void)
{
    uint32_t rounds = 0;

    while (ticks < 100) {
        rounds++;                       /* knows nothing of B */
    }
    ...
}

static void task_b(void)
{
    for (;;) {
        rounds_of_b++;                  /* knows nothing of A */
    }
}
```

(`ticks` counts the milliseconds, as always, and the three dots stand for a few lines that print the result.) On a PC, two threads could do this, because the operating system helps. But a chip without an operating system has only `main`. There, only one of the two can run. If `task_b` begins, it never ends, and `task_a` never gets a turn. If `task_a` begins, `task_b` has to wait until it is finished.

But this is what our chip says after 100 milliseconds:

```text
A has counted
B has counted
```

Both have counted to more than 10,000, on a processor with a single core. There is no operating system on this chip. The part that makes this possible has about 60 lines, and in this chapter, you write it. At the end, it is a small scheduler with priorities, and it runs the three jobs from the [last chapter](19-01-what-real-time-means.md): valve, buttons and display.

::: goals
- Say what belongs to a task, and what has to be saved when tasks change
- Explain a context switch with PendSV step by step
- Let a timer interrupt take the processor away from a task
- Build a scheduler with priorities and sleeping tasks
- Recognise a task that lets the others starve
:::

## What is a task made of? [Core]

Think of the chess master who plays at many boards. When the master comes back to a board, every piece must stand where it stood before. What are the "pieces" of a program that is stopped in the middle?

- **The registers of the core.** The program calculates with them. `r0` to `r12` contain values, `lr` the return address, and `pc` the place where the program is at the moment. There is also `xpsr`, which contains the results of the last comparison.
- **The stack.** There are the local variables that found no room in a register, and the return addresses of all functions that are not finished yet.

The flash and the global variables belong to all tasks together. Nothing has to be saved there.

There is only one set of registers. So when the tasks change, all registers of the old task must be written to memory, and those of the new task must be loaded. This is called a **context switch**. (The *context* is everything in which a task is just working.)

And the stack? It could be copied, but this would take far too long. It is simpler to give each task a stack of its own. Then nothing has to be copied, and only the *stack pointer* changes. The price is RAM. So the best place for the saved registers is the stack of the task itself. In the end, one single number is left over for each task: the stack pointer. With it, everything else can be found.

### The core does half of the work

You know from [Interrupt basics](16-13-interrupt-basics.md) that the core saves eight registers when an interrupt begins, and loads them again when it ends. In [Privilege and two stacks](18-08-privilege-and-two-stacks.md), you saw where: on the stack of the interrupted program. With PSP, this is the stack of the task.

So if we change the tasks in an interrupt handler, half of the work is already done. We save the other eight, `r4` to `r11`, by hand. This is what the stack of a waiting task looks like:

```layers alt="The stack of a waiting task, from high to low addresses: first what the task itself has stored, then eight registers saved by the core, then eight registers saved by us. The saved stack pointer points to the lowest one."
What the task has stored itself | local variables, return addresses
Saved by the core | xpsr, pc, lr, r12, r3, r2, r1, r0
Saved by us | r11, r10, r9, r8, r7, r6, r5, r4
The saved stack pointer points here | the address of r4
```

The highest address is at the top. The stack grows downwards, so what was saved last is at the bottom.

And now the trick on which everything is based. If a handler puts a *different* address into PSP before it ends, the core takes the eight registers from there. It does not notice that they belong to somebody else. With them comes a different `pc`, so a different program goes on. The interrupt began in task A, and it ends in task B.

## Two tasks that take turns [Core]

We begin as small as possible: exactly two tasks, and each one says itself when it is the turn of the other.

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

```c file=critical.h hidden
#ifndef CRITICAL_H
#define CRITICAL_H

#include <stdint.h>

/* Locks interrupts, and returns how it was before. */
static inline uint32_t critical_begin(void)
{
    uint32_t before;                    /* PRIMASK: 1 if they are locked */

    __asm__ volatile ("mrs %0, primask\n\tcpsid i" : "=r" (before) : : "memory");
    return before;
}

/* Restores the state that critical_begin has returned. */
static inline void critical_end(uint32_t before)
{
    __asm__ volatile ("msr primask, %0" : : "r" (before) : "memory");
}

#endif
```

```c file=deadline.h hidden
#ifndef DEADLINE_H
#define DEADLINE_H

#include <stdint.h>

/* Watches one job. Set limit, and leave the others at 0. */
struct deadline {
    uint32_t limit;                     /* longest response time allowed */
    uint32_t worst;                     /* longest one so far */
    uint32_t late;                      /* so many times too late */
};

/* Call it when the job is finished. due: when it was due. */
static inline void deadline_done(struct deadline *d, uint32_t due, uint32_t now)
{
    uint32_t response = now - due;      /* also right after an overflow */

    if (response > d->worst) {
        d->worst = response;
    }
    if (response > d->limit) {
        d->late++;
    }
}

#endif
```

```c file=switch.h
#ifndef SWITCH_H
#define SWITCH_H

#include <stdint.h>

/* Two tasks that take turns. */
void prepare(int number, void (*function)(void), uint32_t *stack, uint32_t words);
void start(void);                       /* begins with task 0, never returns */
void change(void);                      /* now it is the turn of the other one */

#endif
```

```c file=switch.c part
#include "say.h"
#include "switch.h"

#define ICSR (*(volatile uint32_t *)0xE000ED04)
#define PENDSV_PRIORITY (*(volatile uint8_t *)0xE000ED22)

enum { PENDSV_SET = 1u << 28, THUMB = 1u << 24 };

static uint32_t *saved[2];              /* where the registers of each task are */
static int current = -1;                /* nobody is running yet */

/* The function of a task must never end. If it does, we come here. */
static void ended(void)
{
    say("a task has ended\n");
    stop();
}

void prepare(int number, void (*function)(void), uint32_t *stack, uint32_t words)
{
    uint32_t *sp = stack + words;               /* a stack begins at its upper end */

    *--sp = THUMB;                              /* xpsr */
    *--sp = (uint32_t)function;                 /* pc: here it goes on */
    *--sp = (uint32_t)ended;                    /* lr */
    for (int i = 0; i < 13; i++) {
        *--sp = 0;                              /* r12, r3 to r0, r11 to r4 */
    }
    saved[number] = sp;
}

/* Is called by pendsv. Notes the old stack pointer, and returns the new one. */
__attribute__((used)) static uint32_t *next_stack(uint32_t *old)
{
    if (current >= 0) {
        saved[current] = old;
    }
    current = current == 0 ? 1 : 0;
    return saved[current];
}

void pendsv(void);
__attribute__((naked)) void pendsv(void)
{
    __asm__ volatile ("mrs r0, psp\n\t"
                      "stmdb r0!, {r4-r11}\n\t"     /* store the other eight */
                      "bl next_stack\n\t"
                      "ldmia r0!, {r4-r11}\n\t"     /* load those of the new task */
                      "msr psp, r0\n\t"
                      "mvn lr, #2\n\t"              /* 0xFFFFFFFD: thread mode, PSP */
                      "bx lr");
}

void change(void)
{
    ICSR = PENDSV_SET;
    __asm__ volatile ("dsb\n\tisb");
}

void start(void)
{
    /* The very first time, there is no old task. pendsv stores eight
       registers all the same, so give it a place for them. */
    static uint32_t nowhere[8];

    PENDSV_PRIORITY = 255;
    __asm__ volatile ("msr psp, %0" : : "r" (nowhere + 8));
    change();
}
```

This is the most difficult program of this chapter. We go through it in the order in which it happens.

### 1. prepare: a frame by hand

The words that are saved on the stack at an interrupt are called a **frame**. A task that has never run has no frame yet. But the handler wants to load one. So `prepare` writes all 16 words onto the empty stack, as if the task had been interrupted just before its first instruction:

- `xpsr` contains only bit 24. It says that the core reads its instructions in the Thumb format. On a Cortex-M, it must always be 1.
- `pc` is the address of the function. There, the task "goes on".
- `lr` is the return address. If the function of the task ever ends, it returns to `ended`, and we get a message.
- The other 13 may contain anything. We take 0.

`*--sp = x` first makes the pointer smaller by one word, and then stores. This is the way in which the core itself fills a stack.

### 2. pendsv: change the stack

`pendsv` is `naked`, so the compiler adds nothing. Here are the seven instructions:

| Instruction | What it does |
|---|---|
| `mrs r0, psp` | get the stack pointer of the old task. The core has already saved its eight registers there |
| `stmdb r0!, {r4-r11}` | store the other eight below them ("store multiple, decrement before"). The `!` means that `r0` moves along, and points to the last word afterwards |
| `bl next_stack` | call our C function. `r0` is its parameter, and its result is in `r0` again |
| `ldmia r0!, {r4-r11}` | load the eight registers of the *new* task from its stack ("load multiple, increment after") |
| `msr psp, r0` | what remains is the frame of the new task. The core will find it here |
| `mvn lr, #2` | `lr` becomes 0xFFFFFFFD: "back to a task, with PSP". `mvn` flips all bits of the number: 2 is `...0010`, and it becomes `...1101` |
| `bx lr` | end of the interrupt. The core loads the last eight registers, and the new task goes on |

`next_stack` is normal C. It notes the old stack pointer, chooses the other task, and returns its stack pointer. `used` tells the compiler that somebody calls this function, although it cannot see it: the call is hidden in the assembly text.

Why do we write `lr` ourselves? At the beginning of a handler, the core has put a suitable value there. But `bl next_stack` has overwritten it with its own return address. And at the very first change, the value would have been wrong anyway: it would have led back to `main`.

### 3. change and start

`change` triggers PendSV, by writing bit 28 of the register `ICSR`, as in chapter 18-08. `PENDSV_PRIORITY` is the byte with its priority. With 255, the least important one, it waits until no other handler is running. If a *task* calls `change`, no handler is running, so PendSV comes at once. The two instructions `dsb` and `isb` make sure that this happens before the next line of the task.

The first change is special, because there is no old task. `main` is running, and it uses the main stack, MSP. So the core saves its eight registers there. But our `pendsv` always stores the other eight where PSP points to. At this moment, PSP contains nothing useful. So `start` lets it point to the end of a small array, `nowhere`. It has eight places, exactly enough, and nobody ever looks at it again. `main` is not a task. It is left behind here, and never comes back.

### Does it work?

```c file=two.c part
#include "say.h"
#include "switch.h"

enum { WORDS = 128 };

__attribute__((aligned(8))) static uint32_t stack_a[WORDS];
__attribute__((aligned(8))) static uint32_t stack_b[WORDS];

static void task_a(void)
{
    for (uint32_t i = 1; i <= 3; i++) {
        say_number("A", i);
        change();
    }
    stop();
}

static void task_b(void)
{
    for (uint32_t i = 100;; i += 100) {
        say_number("  B", i);
        change();
    }
}

int main(void)
{
    prepare(0, task_a, stack_a, WORDS);
    prepare(1, task_b, stack_b, WORDS);
    start();
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build two.c switch.c -o two.elf
$ board -kernel two.elf
A 1
  B 100
A 2
  B 200
A 3
  B 300
```

Look at `i` in both tasks. Each task has its own `i`, and it is a normal local variable. Task A counts 1, 2, 3, and B counts 100, 200, 300. While B is running, the `i` of A is waiting in a saved register or on the stack of A.

And look at how the tasks are written: each has its own loop, from top to bottom. In a super loop, both would have to be state machines with `static` variables. This is the great advantage of tasks.

```timeline alt="Task A runs from 0 to 2, then pendsv changes, task B runs from 3 to 5, pendsv changes, and task A goes on from 6 to 8."
unit: steps
task A | 0-2 prints 1, 6-8 prints 2
pendsv | 2-3 A to B, 5-6 B to A, 8-9 A to B
task B | 3-5 prints 100, 9-11 prints 200
```

## Take the processor away [Core]

The two tasks above were polite. They called `change` themselves. This is a **cooperative** scheduler. If one of them forgets it, the other one never runs again.

For a **preemptive** one, only one thing is missing: somebody who calls `change` without asking the task. SysTick interrupts the program every millisecond anyway:

```c file=slices.c part
#include "say.h"
#include "switch.h"
#include "systick.h"

enum { WORDS = 128 };

__attribute__((aligned(8))) static uint32_t stack_a[WORDS];
__attribute__((aligned(8))) static uint32_t stack_b[WORDS];
static volatile uint32_t ticks;
static volatile uint32_t rounds_of_b;

void systick(void);
void systick(void)
{
    ticks++;
    change();                           /* pendsv follows directly after this */
}

static void task_a(void)
{
    uint32_t rounds = 0;

    while (ticks < 100) {
        rounds++;                       /* knows nothing of B */
    }
    say(rounds > 10000 ? "A has counted\n" : "A has hardly counted\n");
    say(rounds_of_b > 10000 ? "B has counted\n" : "B has hardly counted\n");
    stop();
}

static void task_b(void)
{
    for (;;) {
        rounds_of_b++;                  /* knows nothing of A */
    }
}

int main(void)
{
    prepare(0, task_a, stack_a, WORDS);
    prepare(1, task_b, stack_b, WORDS);
    systick_start(1000);
    start();
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build slices.c switch.c -o slices.elf
$ board -kernel slices.elf
A has counted
B has counted
```

This is the program from the beginning of the chapter. Neither of the two tasks contains a call of `change`. In every millisecond, SysTick interrupts the task that is running. The handler asks for PendSV, and PendSV changes to the other task. This regular interrupt is called the **tick** of the system. The piece of time that a task gets until the next tick is called a **time slice**. If equal tasks get one slice after the other, this is called **round robin**.

Why does SysTick not change the tasks itself? In this program, it has priority 0, as after every reset. So it could have interrupted another, less important handler. Then the last frame would belong to this handler, not to a task, and going on with a task would leave the handler half finished. PendSV comes last, when all other handlers are finished. Then it is certain that a task was interrupted.

::: fun-fact AAAABBBB
In 1991, a student in Helsinki, Linus Torvalds, had a new computer with an Intel 386 processor. This processor could switch between tasks in hardware, and he wanted to find out how this works. So he wrote a program with two tasks. One of them printed the letter A again and again, the other one the letter B. A timer interrupt switched between them.

On the screen, there were rows of A and B in turn. For anybody else, it would have been boring. He was proud of it, as he wrote later, because the letters proved that the switching worked.

He then changed the two tasks: one of them read from the modem and wrote to the screen, the other one read from the keyboard and wrote to the modem. So he could reach the computer of his university. Step by step, more was added, first a driver for the disk, then a file system. A few months later, the program had a name: Linux.

You have just written the same beginning.
:::

## A scheduler with priorities [Core]

Two equal tasks are not yet useful. For our device, we need three more things:

1. more than two tasks,
2. a priority for each one,
3. a possibility to say: "I have nothing to do until time 200".

The third point is the most important one. A task that waits should not use any time. It is marked as asleep, and the scheduler does not choose it any more until its time has come.

```c file=mini.h
#ifndef MINI_H
#define MINI_H

#include <stdbool.h>
#include <stdint.h>

struct task {
    uint32_t *sp;                       /* where its registers are, while it waits */
    uint32_t priority;                  /* a larger number is more important */
    uint32_t wake;                      /* until when it sleeps */
    bool asleep;
};

/* The stack must be aligned to 8 bytes. priority: 1 or more. Call it before
   tasks_start. false: too many tasks. */
bool task_create(struct task *t, void (*function)(void), uint32_t *stack, uint32_t words,
                 uint32_t priority);

/* Starts SysTick and the most important task. Never returns. */
void tasks_start(void);

uint32_t ticks_now(void);               /* milliseconds since the start */

/* Only for tasks: sleep until this time, or for so long. */
void task_sleep_until(uint32_t wake);
void task_sleep(uint32_t ms);

#endif
```

```c file=mini.c part
#include "critical.h"
#include "mini.h"
#include "say.h"
#include "systick.h"

#define ICSR (*(volatile uint32_t *)0xE000ED04)
#define PENDSV_PRIORITY (*(volatile uint8_t *)0xE000ED22)
#define SYSTICK_PRIORITY (*(volatile uint8_t *)0xE000ED23)

enum { MOST = 8, IDLE_WORDS = 64, PENDSV_SET = 1u << 28, THUMB = 1u << 24 };

static struct task *tasks[MOST];
static uint32_t count;
static uint32_t current;                /* index in tasks */
static bool running;                    /* false until the first task runs */
static volatile uint32_t ticks;

static struct task idle_task;
__attribute__((aligned(8))) static uint32_t idle_stack[IDLE_WORDS];

static void ended(void)
{
    say("a task has ended\n");
    stop();
}

static void idle(void)
{
    for (;;) {
        __asm__ volatile ("wfi");       /* sleep until the next interrupt */
    }
}

static void add(struct task *t, void (*function)(void), uint32_t *stack, uint32_t words,
                uint32_t priority)
{
    uint32_t *sp = stack + words;

    *--sp = THUMB;                              /* xpsr */
    *--sp = (uint32_t)function;                 /* pc */
    *--sp = (uint32_t)ended;                    /* lr */
    for (int i = 0; i < 13; i++) {
        *--sp = 0;
    }
    t->sp = sp;
    t->priority = priority;
    t->asleep = false;
    tasks[count] = t;
    count++;
}

bool task_create(struct task *t, void (*function)(void), uint32_t *stack, uint32_t words,
                 uint32_t priority)
{
    if (count == 0) {                           /* place 0 is for the idle task */
        add(&idle_task, idle, idle_stack, IDLE_WORDS, 0);
    }
    if (count == MOST) {
        return false;
    }
    add(t, function, stack, words, priority);
    return true;
}

/* The most important task that is awake. With equal priorities, take turns:
   the search begins behind the current one. */
static uint32_t choose(void)
{
    uint32_t best = 0;                          /* the idle task, always awake */

    for (uint32_t i = 1; i <= count; i++) {
        uint32_t k = (current + i) % count;

        if (!tasks[k]->asleep && tasks[k]->priority > tasks[best]->priority) {
            best = k;
        }
    }
    return best;
}

__attribute__((used)) static uint32_t *next_stack(uint32_t *old)
{
    uint32_t state = critical_begin();

    if (running) {
        tasks[current]->sp = old;
    }
    running = true;
    current = choose();
    critical_end(state);
    return tasks[current]->sp;
}

void pendsv(void);
__attribute__((naked)) void pendsv(void)
{
    __asm__ volatile ("mrs r0, psp\n\t"
                      "stmdb r0!, {r4-r11}\n\t"
                      "bl next_stack\n\t"
                      "ldmia r0!, {r4-r11}\n\t"
                      "msr psp, r0\n\t"
                      "mvn lr, #2\n\t"
                      "bx lr");
}

void systick(void);
void systick(void)
{
    ticks++;
    for (uint32_t i = 0; i < count; i++) {
        if (tasks[i]->asleep && ticks - tasks[i]->wake < 0x80000000u) {
            tasks[i]->asleep = false;
        }
    }
    ICSR = PENDSV_SET;                          /* perhaps somebody else's turn */
}

uint32_t ticks_now(void)
{
    return ticks;
}

void task_sleep_until(uint32_t wake)
{
    uint32_t state = critical_begin();

    if (ticks - wake >= 0x80000000u) {          /* still in the future */
        tasks[current]->wake = wake;
        tasks[current]->asleep = true;
        ICSR = PENDSV_SET;
    }
    critical_end(state);                        /* here, pendsv takes over */
    __asm__ volatile ("isb");
}

void task_sleep(uint32_t ms)
{
    task_sleep_until(ticks + ms);
}

void tasks_start(void)
{
    static uint32_t nowhere[8];

    PENDSV_PRIORITY = 255;
    SYSTICK_PRIORITY = 255;
    __asm__ volatile ("msr psp, %0" : : "r" (nowhere + 8));
    systick_start(1000);
    ICSR = PENDSV_SET;
    for (;;) {
        /* never reached again after the first change */
    }
}
```

The switching itself has not changed. `pendsv` is the same as before. New are only the decisions around it. (SysTick now also has the priority 255, so that our scheduler never makes another handler wait. And `next_stack` locks the interrupts for a moment. At present, this would not be necessary. But as soon as any other handler wakes a task, it must not happen in the middle of the search.) Three functions work together:

- **`task_sleep_until`** notes the time and sets `asleep`. Then it asks for PendSV. While the interrupts are locked, PendSV has to wait. At `critical_end`, it comes, and another task goes on. For the sleeping task, the function simply takes a long time. When it returns, the time has come.
- **`systick`** looks through all tasks in every millisecond, and wakes those whose time has come. The comparison is the same as in the last chapter: smaller than half of all numbers means "already past".
- **`choose`** takes the task with the largest priority that is not asleep. It begins its search *behind* the current task. So if two tasks have the same priority, the other one is found first, and they take turns.

What if all tasks are asleep? The processor cannot run "nothing". Therefore, there is one more task that nobody has asked for: the **idle task** in place 0, with priority 0. It is never asleep, and it only executes `wfi`, which stops the core until the next interrupt. This saves power. Every RTOS has such a task.

```flow alt="How choose decides. Is a task asleep? Then skip it. Is its priority larger than that of the best one so far? Then it is the new best one. At the end, the best one runs. If nobody was awake, it is the idle task."
Begin with the idle task as the best one -> Is the next task asleep?
Is the next task asleep? -yes-> Skip it
Is the next task asleep? -no-> Is its priority larger than the best?
Is its priority larger than the best? -yes-> It is the new best one [good]
Is its priority larger than the best? -no-> Keep the old best one
```

::: mental-model The master and the assistant
The chess master (the processor) does not decide where to go next. An assistant (the scheduler) stands beside the master. A clock rings every millisecond, and the assistant looks at the list: who is waiting for a move, and which of them is the most important opponent? If it is another board, the assistant writes down where the hand of the master was, and leads the master to the other board.

An opponent who needs time to think says: "come back at 200". The assistant writes this down, and does not go there before.

**Where this breaks down:** the assistant needs time, too. In our program, the *same* processor does the work of the assistant. In every millisecond, it stops playing for a moment.
:::

### The valve, the buttons and the display

Now we take the three jobs from the last chapter. There, the display made the valve late, first in a simulation, and then on the chip. This time, each job is a task. The display works for 30 milliseconds in one piece:

```c file=three.c part
#include "deadline.h"
#include "mini.h"
#include "say.h"

enum { WORDS = 128 };

__attribute__((aligned(8))) static uint32_t valve_stack[WORDS];
__attribute__((aligned(8))) static uint32_t buttons_stack[WORDS];
__attribute__((aligned(8))) static uint32_t display_stack[WORDS];
static struct task valve_task;
static struct task buttons_task;
static struct task display_task;

static struct deadline valve = {.limit = 5};
static struct deadline buttons = {.limit = 50};
static struct deadline display = {.limit = 200};

/* Busy for about so many milliseconds of its own time. Measured in QEMU. */
static void work(uint32_t ms)
{
    for (volatile uint32_t i = 0; i < ms * 4600; i++) {
        /* busy */
    }
}

static void run_valve(void)
{
    for (uint32_t due = 10;; due += 10) {
        task_sleep_until(due);
        work(1);
        deadline_done(&valve, due, ticks_now());
    }
}

static void run_buttons(void)
{
    for (uint32_t due = 50;; due += 50) {
        task_sleep_until(due);
        work(2);
        deadline_done(&buttons, due, ticks_now());
    }
}

static void run_display(void)
{
    for (uint32_t due = 200; due <= 1000; due += 200) {
        task_sleep_until(due);
        work(30);                            /* in one piece */
        deadline_done(&display, due, ticks_now());
    }
    say_number("valve: worst", valve.worst);
    say_number("       late", valve.late);
    say_number("buttons: worst", buttons.worst);
    say_number("         late", buttons.late);
    say_number("display: worst", display.worst);
    say_number("         late", display.late);
    stop();
}

int main(void)
{
    if (!task_create(&valve_task, run_valve, valve_stack, WORDS, 3)
        || !task_create(&buttons_task, run_buttons, buttons_stack, WORDS, 2)
        || !task_create(&display_task, run_display, display_stack, WORDS, 1)) {
        say("too many tasks\n");
        return 1;
    }
    tasks_start();
    return 0;
}
```

(`work` counts in a loop. In the emulator, 4600 rounds take about one millisecond. On a real chip, one would have to measure this number again.)

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build three.c mini.c -o three.elf
$ board -kernel three.elf
valve: worst 1
       late 0
buttons: worst 3
         late 0
display: worst 37
         late 0
```

Compare this with the last chapter:

| | Simulation: loop | Simulation: tasks | Our scheduler on the chip |
|---|---|---|---|
| valve | 24 ms | 1 ms | 1 ms |
| buttons | 3 ms | 3 ms | 3 ms |
| display | 33 ms | 36 ms | 37 ms |

The simulation was right, nearly to the millisecond. (The display needs one more, because the scheduler itself also takes a little time in every millisecond.) The valve is never late, although the display does not know anything about it, and was not cut into pieces.

Look at `due` in the loops of the tasks. Each task calculates its next time from the *last planned* time, not from the present one. With `task_sleep(10)` at the end of the loop, the period would be 10 milliseconds *plus* the time for the work, and the valve would become later and later.

### What does it cost?

The whole program, with the scheduler and three tasks, needs about 1.6 KB of flash. The RAM is more expensive: each of the three stacks has 128 words, so 512 bytes. Together with the 256 bytes of the idle task, these are 1792 bytes for stacks alone. The size was only a guess. How to find the right size is a chapter of its own later in this part.

A change stores 16 words and loads 16 others, and in between, `choose` runs. On a real Cortex-M3, this takes roughly 100 to 200 cycles, a few microseconds at 25 MHz. (This is an estimate. QEMU does not count cycles.) With 1000 ticks per second, these are at most 200,000 of 25 million cycles, so less than one percent of the time.

## Common mistakes [Core]

::: mistake The important task that never sleeps
A task waits for a value from the sensor. The author has thought: "this is important, so it gets a high priority".

```c file=starve.c part
#include "mini.h"
#include "say.h"

enum { WORDS = 128 };

__attribute__((aligned(8))) static uint32_t waiter_stack[WORDS];
__attribute__((aligned(8))) static uint32_t sensor_stack[WORDS];
static struct task waiter_task;
static struct task sensor_task;
static volatile bool ready;

/* BROKEN - do not copy: waits without sleeping. */
static void run_waiter(void)
{
    uint32_t start = ticks_now();

    while (!ready && ticks_now() - start < 500) {
        /* look again and again */
    }
    say(ready ? "waiter: here it is\n" : "waiter: nothing after 500 ms\n");
    stop();
}

static void run_sensor(void)
{
    task_sleep(10);
    ready = true;
    task_sleep(1000);
}

int main(void)
{
    if (!task_create(&waiter_task, run_waiter, waiter_stack, WORDS, 2)
        || !task_create(&sensor_task, run_sensor, sensor_stack, WORDS, 1)) {
        return 1;
    }
    tasks_start();
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build starve.c mini.c -o starve.elf
$ board -kernel starve.elf
waiter: nothing after 500 ms
```

**What you see:** the value never comes, although `run_sensor` is correct.

**Why:** the waiting loop is never asleep. So the scheduler always finds a task with priority 2 that is awake, and it never chooses the sensor with priority 1. One says that the sensor **starves**. The waiter is waiting for something that can only happen if it stops waiting.

It is cured by a single line. The task sleeps between two looks:

```c file=patient.c part
#include "mini.h"
#include "say.h"

enum { WORDS = 128 };

__attribute__((aligned(8))) static uint32_t waiter_stack[WORDS];
__attribute__((aligned(8))) static uint32_t sensor_stack[WORDS];
static struct task waiter_task;
static struct task sensor_task;
static volatile bool ready;

/* Between two looks, others may run. */
static void run_waiter(void)
{
    uint32_t start = ticks_now();

    while (!ready && ticks_now() - start < 500) {
        task_sleep(1);
    }
    say(ready ? "waiter: here it is\n" : "waiter: nothing after 500 ms\n");
    stop();
}

static void run_sensor(void)
{
    task_sleep(10);
    ready = true;
    task_sleep(1000);
}

int main(void)
{
    if (!task_create(&waiter_task, run_waiter, waiter_stack, WORDS, 2)
        || !task_create(&sensor_task, run_sensor, sensor_stack, WORDS, 1)) {
        return 1;
    }
    tasks_start();
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build patient.c mini.c -o patient.elf
$ board -kernel patient.elf
waiter: here it is
```

(`run_sensor` contains no endless loop, only because the waiter ends the whole program before. Normally, this would be the next mistake.)

**How to avoid it:** every task must sleep or wait for something again and again, through the scheduler. The more important it is, the shorter it should work. Even better than looking every millisecond is to be woken up exactly when the value is there. For this, an RTOS has queues and other tools. They come in the next chapters.
:::

::: mistake The function of a task ends
In C, it is normal that a function ends. But who has called the function of a task? Nobody. There is no caller to which it could return.

**What you see:** with our `prepare`, the message "a task has ended". Without this precaution, `lr` would contain 0 or some old number. The core jumps there, and usually, a HardFault follows.

**Why:** at its end, every function jumps to its return address. For a normal function, `bl` has put it into `lr` when the function was called. For the function of a task, nobody has done this. `lr` contains only what `prepare` has written there.

**How to avoid it:** the function of a task has the form `for (;;) { ... }`. If a task has really finished its work, an RTOS offers a function to delete it.
:::

More mistakes, in one line each:

- The stack of the task is a local variable of `main`. `main` is left behind at the start, and handlers use the same memory. Task stacks are `static`.
- The array for the stack is not aligned to 8 bytes. The calling convention promises this alignment to every function, and some of them rely on it, for example when they read a `double` from the stack.
- PendSV has a more important priority than other handlers. Then it changes the tasks in the middle of a handler.
- Two tasks write to the same serial port. The scheduler can change in the middle of a word, and the texts are mixed. See [Locks and priority inversion](19-06-locks-and-priority-inversion.md).

::: tip Look at it with the debugger
If you want to see a change with your own eyes, let GDB stop in `next_stack`, as in [chapter 16-12](16-12-images-and-flashing.md), and look at the 16 words with `x/16xw` at the address in `r0`. The 15th word is the `pc` of the task that has just been stopped. `info symbol` tells you in which function this is.
:::

::: in-firmware Should I use my own scheduler?
For learning, yes. For a product, rather not. What is missing here is all that a real RTOS has: queues, locks, checks for the stack, deleting tasks, and above all many years in which other people have found the mistakes. But you now know what happens inside. When a debugger shows you `pendsv` and a strange stack pointer, you know what you are looking at.
:::

::: wondering
**Why are only 8 registers saved by the core, and not all 16?** The other ones are only needed by few handlers. A C function that uses `r4` to `r11` saves them itself, as the calling convention demands. For a normal interrupt, this is enough and faster. Only the change of a task needs all of them.

**What happens to a task that is interrupted in the middle of `x = x + 1`?** It goes on in the middle, and does not notice. But if another task has changed the same `x` in the meantime, this change is lost. It is the same danger as with interrupts, and the same remedies help.

**Does the tick not interrupt an important task without need?** Yes, for a moment. SysTick and PendSV run, and `choose` finds the same task again. PendSV then stores and loads the same registers. A larger RTOS asks for PendSV only if another task is really to run.
:::

## The floating-point unit makes it larger [Deeper]

A Cortex-M4F or M7 with a floating-point unit has 32 more registers, `s0` to `s31`. If a task calculates with `float`, they belong to its context. The core saves 16 of them itself (or only reserves the place, see lazy stacking in [chapter 18-02](18-02-fast-and-safe-handlers.md)), and the scheduler must save the other 16.

But not every task uses them. The value of `lr` at the beginning of the handler shows it: if its bit 4 is 0, the task has used floating-point numbers. So the scheduler checks this bit, and saves `s16` to `s31` only if necessary. And it must save `lr` for each task, too, so that it knows later what it has to load. Our fixed `mvn lr, #2` would no longer be enough.

A practical consequence: a single `float` in a task costs it up to 136 bytes more of its stack: 32 registers with 4 bytes each, one status word, and one empty word for the alignment.

## Tasks without a tick [Expert]

In our scheduler, SysTick rings 1000 times per second, even if all tasks sleep for an hour. For a device with a battery, this is bad, because the core must wake up each time.

So many RTOS have a *tickless* mode. When only the idle task is left, the scheduler looks for the earliest `wake` of all tasks, sets a timer to this moment, and switches SysTick off. After waking up, it asks another clock how much time has passed, and adds it to `ticks`. You have calculated how much this saves in [Staying alive](18-12-staying-alive.md).

There are also systems that do without a tick completely. Each call of a function such as `task_sleep_until` programs the timer for the next event. Then the times can be finer than a millisecond.

## Exercises [Core]

The exercises run on the PC, without a chip. Save your answers in `my-work/19-02/`.

::: exercise 1 Who gets the next turn?
This is `choose` from our scheduler, with a small list. All tasks are awake. What does the program print?

```c file=ex1.c std=gnu17
#include <stdio.h>

struct task {
    const char *name;
    int priority;
};

enum { COUNT = 4 };

static const struct task tasks[COUNT] = {
    {"idle", 0}, {"net", 2}, {"log", 1}, {"disk", 2}
};

static int choose(int current)
{
    int best = 0;

    for (int i = 1; i <= COUNT; i++) {
        int k = (current + i) % COUNT;

        if (tasks[k].priority > tasks[best].priority) {
            best = k;
        }
    }
    return best;
}

int main(void)
{
    int current = 0;

    for (int tick = 0; tick < 5; tick++) {
        current = choose(current);
        printf("%s\n", tasks[current].name);
    }
    return 0;
}
```

Then change one number, so that all three tasks except `idle` take turns.

::: hint
The search begins behind the current task. A task with the *same* priority as the best one so far does not replace it.
:::

::: solution
```output for=ex1.c
net
disk
net
disk
net
```

`net` and `disk` have the same priority and take turns. After `net` (place 1), the search goes through 2, 3, 0, 1. `log` is found first, but `disk` is larger. Then comes `net` at the very end, but it is only equal to `disk`. After `disk`, the search begins with 0 and finds `net` first.

`log` never gets a turn, as long as the other two are awake. If its priority is also 2, the order is `net`, `log`, `disk`, `net`, `log`.
:::
:::

::: exercise 2 The first frame
Complete `prepare`. It fills the upper end of the stack with 16 words, as in this chapter, and returns the index of the lowest one. The three important words are at the very top: `xpsr` (0x01000000) highest, then `pc`, then `lr`. The other 13 are 0.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

enum { WORDS = 20, THUMB = 1u << 24 };

/* Returns the index of the saved stack pointer. */
static uint32_t prepare(uint32_t stack[], uint32_t words, uint32_t pc, uint32_t lr)
{
    /* TODO */
    (void)stack;
    (void)pc;
    (void)lr;
    return words;
}

int main(void)
{
    uint32_t stack[WORDS];

    for (uint32_t i = 0; i < WORDS; i++) {
        stack[i] = 0xAAAAAAAA;                  /* so that we see what is written */
    }

    uint32_t sp = prepare(stack, WORDS, 0x1234, 0x5678);

    printf("sp is %u\n", (unsigned int)sp);
    for (uint32_t i = 0; i < WORDS; i++) {
        printf("%2u: %08x\n", (unsigned int)i, (unsigned int)stack[i]);
    }
    return 0;
}
```

::: hint
Begin with `sp = words`. For each word, first make `sp` smaller by 1, and then store: `stack[--sp] = ...`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

enum { WORDS = 20, THUMB = 1u << 24 };

/* Returns the index of the saved stack pointer. */
static uint32_t prepare(uint32_t stack[], uint32_t words, uint32_t pc, uint32_t lr)
{
    uint32_t sp = words;

    stack[--sp] = THUMB;
    stack[--sp] = pc;
    stack[--sp] = lr;
    for (int i = 0; i < 13; i++) {
        stack[--sp] = 0;
    }
    return sp;
}

int main(void)
{
    uint32_t stack[WORDS];

    for (uint32_t i = 0; i < WORDS; i++) {
        stack[i] = 0xAAAAAAAA;                  /* so that we see what is written */
    }

    uint32_t sp = prepare(stack, WORDS, 0x1234, 0x5678);

    printf("sp is %u\n", (unsigned int)sp);
    for (uint32_t i = 0; i < WORDS; i++) {
        printf("%2u: %08x\n", (unsigned int)i, (unsigned int)stack[i]);
    }
    return 0;
}
```

```output for=ex2.c
sp is 4
 0: aaaaaaaa
 1: aaaaaaaa
 2: aaaaaaaa
 3: aaaaaaaa
 4: 00000000
 5: 00000000
 6: 00000000
 7: 00000000
 8: 00000000
 9: 00000000
10: 00000000
11: 00000000
12: 00000000
13: 00000000
14: 00000000
15: 00000000
16: 00000000
17: 00005678
18: 00001234
19: 01000000
```

The four words with `aaaaaaaa` are still free. This is where the stack of the task will grow.
:::
:::

::: exercise 3 After 49.7 days
A colleague has written a scheduler, too, but compares the times in a different way than ours. The device runs well for weeks. But shortly before 49.7 days have passed, tasks no longer sleep at all, although they ask for it. The counter of milliseconds has 32 bits, and starts again at 0. Correct `is_over`. Do not change `main`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Has the time wake been reached? */
static bool is_over(uint32_t now, uint32_t wake)
{
    return now >= wake;
}

int main(void)
{
    const uint32_t start = UINT32_MAX - 3;      /* shortly before the overflow */
    const uint32_t wake = start + 6;            /* a small number again */

    for (uint32_t i = 0; i < 8; i++) {
        printf("after %u ms: %s\n", (unsigned int)i, is_over(start + i, wake) ? "awake" : "asleep");
    }
    return 0;
}
```

It should be asleep after 0 to 5 milliseconds, and awake after 6 and 7.

::: hint
Look at the difference `now - wake`, as in `systick` of our scheduler.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Has the time wake been reached? */
static bool is_over(uint32_t now, uint32_t wake)
{
    return now - wake < 0x80000000u;
}

int main(void)
{
    const uint32_t start = UINT32_MAX - 3;      /* shortly before the overflow */
    const uint32_t wake = start + 6;            /* a small number again */

    for (uint32_t i = 0; i < 8; i++) {
        printf("after %u ms: %s\n", (unsigned int)i, is_over(start + i, wake) ? "awake" : "asleep");
    }
    return 0;
}
```

```output for=ex3.c
after 0 ms: asleep
after 1 ms: asleep
after 2 ms: asleep
after 3 ms: asleep
after 4 ms: asleep
after 5 ms: asleep
after 6 ms: awake
after 7 ms: awake
```

`wake` is 2, because the counter has started again. The wrong version compares 4294967292 with 2, and thinks that the time has long been reached. The difference is right in both cases. The price: a task can sleep at most for half of the range, about 24.8 days.
:::
:::

::: exercise 4 The scheduler on paper
Write `ex4.c`, a simulation of our scheduler. `./ex4 TICKS` reads one task per line from standard input: `LETTER PRIORITY RUN SLEEP`. Such a task works for RUN ticks, then sleeps for SLEEP ticks, then works again, and so on. The program prints one line with TICKS characters: for each tick the letter of the task that runs, or `-` if nobody runs. For `./ex4 20` and the lines

```text
v 3 1 4
d 1 6 2
```

it prints

```text
vddddvdd--vddddvdd--
```

The rules for each tick, in this order:

1. All tasks whose sleeping time is over wake up.
2. The awake task with the largest priority is chosen. The search begins behind the task that ran last. (A tick with `-` does not count for this.) At the very beginning, it begins with the first task.
3. The chosen task works for this tick. If its RUN ticks are finished with this, it sleeps for the next SLEEP ticks.

LETTER is one character. PRIORITY is from 1 to 100, RUN from 1 to 1000, SLEEP from 0 to 1000, TICKS from 1 to 200. There are at most 10 tasks. Without any task, only `-` is printed. A wrong line, or an 11th task: `line N: wrong` on stderr and exit status 2. A wrong TICKS: `Usage: ex4 TICKS` on stderr and 2.

::: hint
Each task needs: `left`, the ticks that it still has to work, and `wake`, the tick from which on it may run again.
:::

::: hint
If a task finishes in tick `now`, then `wake = now + 1 + sleep`, and `left` is set to `run` again.
:::

::: solution
```c file=ex4.c std=gnu17 args="20" input="v 3 1 4\nd 1 6 2\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 10 };

struct task {
    char letter;
    int priority;
    int run;
    int sleep;
    int left;
    int wake;                           /* from this tick on, it may run */
};

static bool parse(const char *line, struct task *t)
{
    char rest[2] = "";

    if (sscanf(line, " %c %d %d %d %1s", &t->letter, &t->priority, &t->run, &t->sleep, rest) != 4) {
        return false;
    }
    t->left = t->run;
    t->wake = 0;
    return t->priority >= 1 && t->priority <= 100 && t->run >= 1 && t->run <= 1000
           && t->sleep >= 0 && t->sleep <= 1000;
}

/* The index of the task that runs in this tick, or -1. */
static int choose(const struct task tasks[], int count, int last, int now)
{
    int best = -1;

    for (int i = 1; i <= count; i++) {
        int k = (last + i) % count;

        if (tasks[k].wake <= now && (best < 0 || tasks[k].priority > tasks[best].priority)) {
            best = k;
        }
    }
    return best;
}

int main(int argc, char *argv[])
{
    struct task tasks[MOST];
    char line[100];
    char *end = NULL;
    long ticks = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || ticks < 1 || ticks > 200) {
        fprintf(stderr, "Usage: ex4 TICKS\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &tasks[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }

    int last = count - 1;                       /* so the search begins with 0 */

    for (int now = 0; now < ticks; now++) {
        int k = choose(tasks, count, last, now);

        if (k < 0) {
            putchar('-');
            continue;
        }
        putchar(tasks[k].letter);
        last = k;
        tasks[k].left--;
        if (tasks[k].left == 0) {
            tasks[k].left = tasks[k].run;
            tasks[k].wake = now + 1 + tasks[k].sleep;
        }
    }
    putchar('\n');
    return 0;
}
```

```output for=ex4.c stream=stdout
vddddvdd--vddddvdd--
```

```output for=ex4.c stream=stdout args="12" input="a 1 2 0\nb 1 5 0\nc 1 1 3\n" exit=0
abcababcabab
```

```output for=ex4.c stream=stdout args="5" input="" exit=0
-----
```

```output for=ex4.c args="5" input="v 3 1 4\nd 0 6 2\n" exit=2
v 3 1 4
d 0 6 2
line 2: wrong
```

```output for=ex4.c args="0" input="" exit=2
Usage: ex4 TICKS
```

In the second example, all three have the same priority. So they change in every tick, even if a task has not finished its work. This is round robin.
:::
:::

::: challenge 5 Real tasks on the PC
The C library of Linux can change stacks, too. Its header `<ucontext.h>` offers a type `ucontext_t`, which holds the saved registers of one task, and four functions:

| Function | What it does |
|---|---|
| `getcontext(&c)` | fills `c` with useful starting values. 0 if it worked |
| `makecontext(&c, function, 0)` | prepares `c`, so that it begins with `function`. This is our `prepare` |
| `swapcontext(&old, &new)` | saves the registers in `old`, and goes on with `new`. This is our `pendsv` |
| `setcontext(&c)` | goes on with `c`, without saving anything |

Between `getcontext` and `makecontext`, three members of `c` have to be set: `c.uc_stack.ss_sp` (the beginning of the stack, for example from `malloc`), `c.uc_stack.ss_size` (its size in bytes, take 65536), and `c.uc_link` (a pointer to the context that goes on when `function` ends).

Write `ex5.c`, a cooperative scheduler for up to 9 tasks. `./ex5 3 1 2` starts three tasks: the first one counts to 3, the second one to 1, the third one to 2. After each number, the task gives the processor back, and the next one that is not finished yet goes on. When a task has counted to its end, it prints `ends` itself, the next time it is its turn:

```text
task 1: 1
task 2: 1
task 3: 1
task 1: 2
task 2 ends
task 3: 2
task 1: 3
task 3 ends
task 1 ends
```

All tasks run the *same* function with a normal `for` loop and a local variable. The counts are from 1 to 1000. For anything else, print `Usage: ex5 COUNT...` on stderr, and end with 2.

::: hint
Have one `ucontext_t` for the scheduler (in `main`) and one per task. A task calls `swapcontext(&my_own, &scheduler)`. The scheduler calls `swapcontext(&scheduler, &the_task)`.
:::

::: hint
The function has no parameter. So that it knows which task it is, let it read a global variable `current` at its beginning, and keep the pointer to its task in a local variable.
:::

::: solution
```c file=ex5.c std=gnu17 args="3 1 2" sanitize-off="AddressSanitizer does not understand programs that change their stack"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>

enum { MOST = 9, STACK = 64 * 1024 };

struct task {
    ucontext_t saved;
    char *stack;
    int number;
    int last;
    bool finished;
};

static struct task tasks[MOST];
static ucontext_t scheduler;
static int current;

static void yield(void)
{
    swapcontext(&tasks[current].saved, &scheduler);
}

static void count(void)
{
    struct task *t = &tasks[current];

    for (int i = 1; i <= t->last; i++) {
        printf("task %d: %d\n", t->number, i);
        yield();
    }
    printf("task %d ends\n", t->number);
    t->finished = true;
}

static bool prepare(struct task *t, int number, int last)
{
    t->stack = malloc(STACK);
    if (t->stack == NULL || getcontext(&t->saved) != 0) {
        return false;
    }
    t->number = number;
    t->last = last;
    t->saved.uc_stack.ss_sp = t->stack;
    t->saved.uc_stack.ss_size = STACK;
    t->saved.uc_link = &scheduler;              /* go there when the function ends */
    makecontext(&t->saved, count, 0);
    return true;
}

int main(int argc, char *argv[])
{
    int n = argc - 1;
    int left = n;

    if (n < 1 || n > MOST) {
        fprintf(stderr, "Usage: ex5 COUNT...\n");
        return 2;
    }
    for (int i = 0; i < n; i++) {
        char *end = NULL;
        long last = strtol(argv[i + 1], &end, 10);

        if (end == argv[i + 1] || *end != '\0' || last < 1 || last > 1000) {
            fprintf(stderr, "Usage: ex5 COUNT...\n");
            return 2;
        }
        if (!prepare(&tasks[i], i + 1, (int)last)) {
            fprintf(stderr, "no memory\n");
            return 1;
        }
    }
    while (left > 0) {
        for (current = 0; current < n; current++) {
            if (!tasks[current].finished) {
                swapcontext(&scheduler, &tasks[current].saved);
                left -= tasks[current].finished;
            }
        }
    }
    for (int i = 0; i < n; i++) {
        free(tasks[i].stack);
    }
    return 0;
}
```

```output for=ex5.c
task 1: 1
task 2: 1
task 3: 1
task 1: 2
task 2 ends
task 3: 2
task 1: 3
task 3 ends
task 1 ends
```

```output for=ex5.c args="1" exit=0
task 1: 1
task 1 ends
```

```output for=ex5.c args="2 x" exit=2
Usage: ex5 COUNT...
```

```output for=ex5.c args="" exit=2
Usage: ex5 COUNT...
```

Why is `current` not used directly after `yield`? When the task goes on, `current` is right again, because the scheduler sets it before each change. But a local copy cannot be wrong in the first place.

Libraries for thousands of network connections in one process use this trick, under names such as "coroutines" or "fibers". There, the change happens only at places that the program has chosen itself, so no locks are needed.
:::
:::

## Quiz [Core]

```quiz
Q: What must be saved when the scheduler changes from task A to task B?
- [ ] all global variables :: They belong to all tasks together, and stay where they are.
- [ ] the whole stack of A :: It stays in its place. Only the stack pointer changes.
- [x] the registers of the core, and the stack pointer of A :: Yes. Everything else can be found with the stack pointer.
why: There is only one set of registers, but each task has its own stack.

Q: Why does the change happen in PendSV, and not directly in SysTick?
- [x] PendSV comes when all other handlers are finished, so a task was interrupted for certain :: Yes. SysTick may have interrupted another handler.
- [ ] SysTick is too slow :: Its speed does not matter here.
- [ ] Only PendSV can use PSP :: Every handler can read and write it.
why: Changing the stack in the middle of a nested handler would destroy its frame.

Q: What does the scheduler write to a new stack in the place for `pc`?
- [ ] 0 :: Then the task would begin at the vector table.
- [ ] the address of `main` :: `main` has been left behind.
- [x] the address of the function of the task :: Yes. So the core "returns" to a function that has never run.
why: The frame looks as if the task had been interrupted before its first instruction.

Q: Two tasks have the same priority, and neither of them ever sleeps. A third one has a lower priority. What happens?
- [ ] All three take turns. :: The third one is less important, and is not chosen as long as another one is awake.
- [x] The two take turns, and the third one never runs. :: Yes. It starves.
- [ ] Only the first one runs. :: With equal priorities, the search begins behind the current one.
why: Important tasks must sleep again and again.

Q: What runs when all tasks are asleep?
- [ ] nothing, the processor is switched off :: It must always have something to execute, and be it `wfi`.
- [ ] `main` :: It has been left behind at the start.
- [x] the idle task :: Yes. It has the lowest priority and is always ready.
why: In the idle task, the chip can save power.
```

::: summary
- Context of a task: the registers and its own stack. In the end, one number is enough: the stack pointer.
- In an interrupt, the core saves 8 registers. PendSV saves the other 8, exchanges PSP, and loads the 8 of the new task.
- A new task gets a frame made by hand, with its function as `pc`.
- Cooperative: the task calls the change. Preemptive: the tick does it.
- The scheduler chooses the most important task that is awake. Equal ones take turns.
- The idle task runs when nobody else wants to.
- Every task must sleep or wait through the scheduler again and again.

| Name | Meaning |
|---|---|
| tick | regular interrupt of the scheduler, often 1 ms |
| time slice | the time until the next tick |
| round robin | equal tasks, one after the other |
| starve | ready, but never chosen |
:::

Your scheduler can run tasks and let them sleep. But the tasks cannot talk to each other yet, and nobody has looked for its mistakes for twenty years. So in the next chapter, we take one that is used in billions of devices. You will recognise nearly everything.
