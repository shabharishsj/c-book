# Privilege and two stacks

What prevents a mistake in the code for the *display* from stopping the *motor control*? The two were written by different people, in different files, with clean [layers](18-07-driver-layers.md) in between. Here is the experiment. `ticks` stands for the motor control: it has to run all the time. And the function `display` contains a wrong pointer:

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

```c file=wild.c part
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

/* Waits for a while, without needing the ticks. */
static void pause(void)
{
    for (volatile uint32_t i = 0; i < 100000; i++) {
        /* only time passes */
    }
}

static void display(uint32_t *place)
{
    *place = 0;                         /* the new content of the screen */
}

int main(void)
{
    uint32_t before = 0;

    systick_start(1000);
    pause();
    say(ticks > 0 ? "the motor control is running\n" : "it stands still\n");
    display((uint32_t *)0xE000E010);    /* BROKEN: a wrong address */
    before = ticks;
    pause();
    say(ticks > before ? "the motor control is running\n" : "it stands still\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build wild.c -o wild.elf
$ board -kernel wild.elf
the motor control is running
it stands still
```

The wrong address happened to be the control register of SysTick. The display has switched off the clock of the whole device, and nobody has reported anything. So the honest answer to the question is: nothing prevents it.

But the Cortex-M3 can do something about it. It knows two kinds of code: one that may do everything, and one that may not. You only have to switch it on. This chapter shows you how, and also the door through which the restricted code can still ask for something.

::: goals
- Say what code without privileges may not do
- Take away the privileges from a part of the program
- Build a system call with `svc`, and check what comes in
- Explain why there are two stack pointers, and use both
- Say what PendSV is there for
:::

## Two kinds of code [Core]

After a reset, your program is **privileged**: it may do everything. By writing a single bit, it can become **unprivileged**. From then on, the core refuses certain things:

| | Privileged | Unprivileged |
|---|---|---|
| calculate, use RAM and flash | yes | yes |
| registers of the core (NVIC, SysTick, reset), from `0xE000E000` on | yes | **no: fault** |
| `cpsid i`, `msr basepri` and others | yes | **ignored, without a message** |
| peripherals from `0x40000000` on | yes | yes, unless the memory protection forbids it |
| become privileged again | - | **no** (only a handler can write the bit back) |

An interrupt handler is always privileged. This has nothing to do with whom it has interrupted. The core speaks of two *modes* here: in **handler mode**, a handler is running, always with privileges. In **thread mode**, everything else is running, such as `main`, with or without.

The bit is in the register `CONTROL` of the core. You reach it with `mrs` and `msr`, as you did with `BASEPRI`:

| Bit | If it is 0 | If it is 1 |
|---|---|---|
| bit 0 | thread mode is privileged | thread mode is unprivileged |
| bit 1 | thread mode uses the main stack | it uses the second stack (more about this below) |

So writing the number 1 takes away the privileges, 2 switches to the second stack, and 3 does both.

We take the privileges away from the display, and repeat the experiment. The first line in `main` switches on more exact messages for faults. (Otherwise, every fault is reported as a HardFault. More about this in [Decoding a HardFault](18-13-decoding-a-hardfault.md).) Our `fault` from `say.c` then prints the address:

```c file=guarded.c part
#include "say.h"
#include "systick.h"

#define FAULT_SWITCHES (*(volatile uint32_t *)0xE000ED24)

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

static void give_up_privileges(void)
{
    __asm__ volatile ("msr control, %0\n\tisb" : : "r" (1) : "memory");
}

static void display(uint32_t *place)
{
    *place = 0;
}

int main(void)
{
    uint32_t start = 0;

    FAULT_SWITCHES |= 7u << 16;         /* bus, memory and usage faults separately */
    systick_start(1000);
    give_up_privileges();
    __asm__ volatile ("cpsid i");       /* ignored now */
    start = ticks;
    while (ticks - start < 10) {
        /* if the interrupts were locked, we would wait here for ever */
    }
    say("still ticking\n");
    display((uint32_t *)0xE000E010);    /* BROKEN: a wrong address */
    say("nobody gets here\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build guarded.c -o guarded.elf
$ board -kernel guarded.elf
still ticking
fault at 0xe000e010
```

The clock was not switched off. The core has refused the write, and jumped into the fault handler. There, one knows the exact address. In a real device, this handler could now write the address into a log, and restart the device. A mistake that could have cost weeks of searching has turned into a line with an address.

Notice also the line with `cpsid i`. It did *nothing*, and without any message. This is a trap: a critical section with `PRIMASK` no longer protects anything in unprivileged code.

::: mental-model Staff and guests in a hotel
A guest may use the room, the corridor and the breakfast room. The room with the fuses and switches for the whole house is behind a door that only the staff can open. A guest who wants something from this room goes to the reception and asks. The person at the reception checks whether this guest may have it, and then goes in there *themselves*. The guest does not get the key, not even for a moment.

`msr control` turns a member of staff into a guest. From then on, the only way is over the reception. It is called `svc`.

**Where this breaks down:** a guest who tries a locked door only finds it locked. In a program, the attempt ends in the fault handler, and the program does not simply go on.
:::

## The reception: SVC [Core]

Unprivileged code cannot give itself its privileges back. If it could, they would be worth nothing. But sometimes it needs something that only privileged code can do. For this, there is an instruction with the name `svc` (*supervisor call*). It triggers an interrupt on purpose, and the handler `svc` in place 11 of the vector table runs with privileges.

This is called a **system call**. The pattern is the same as in Linux, where `write` finally ends in such an instruction. (See [System calls and file descriptors](15-01-system-calls-and-file-descriptors.md).)

`svc` contains a number, for example `svc 2`. The core itself does nothing with it. It is a message for the handler: "I want service number 2." How does the handler get at the number, and at the parameters?

1. The parameters are in `r0` to `r3`, as with every function call on Arm.
2. The core puts eight registers on the stack before the handler starts. So the parameters are there, in a fixed order: `r0`, `r1`, `r2`, `r3`, `r12`, `lr`, the return address, the status.
3. The return address points *behind* the `svc` instruction. This instruction has 2 bytes, and the number is in the lower one. So it is 2 bytes in front of the return address.

```layers alt="The frame on the stack, from the lowest address: r0, r1, r2, r3, r12, lr, return address, status. frame[0] is r0, frame[6] is the return address."
**frame[0]** | `r0` | first parameter, and later the result
**frame[1] to [3]** | `r1`, `r2`, `r3` | more parameters
**frame[4], [5]** | `r12`, `lr`
**frame[6]** | return address | 2 bytes in front of it: the number of the service
**frame[7]** | status register
```

The handler can also *change* the frame. If it writes to `frame[0]`, the core loads this value into `r0` at the end. This is how a service returns a result.

One difficulty is left. A C function does not know where the frame is, because the compiler has already moved the stack pointer at its beginning. So we need a few instructions of assembly in front of it. The attribute `naked` tells the compiler: "add nothing of your own to this function":

```c file=services.h
#ifndef SERVICES_H
#define SERVICES_H

#include <stdint.h>

/* What unprivileged code may ask for. */

static inline uint32_t service_ticks(void)
{
    register uint32_t result __asm__("r0");

    __asm__ volatile ("svc 1" : "=r" (result) : : "memory");
    return result;
}

/* Lets the lamps shine. false if there is no such pattern. */
static inline uint32_t service_leds(uint32_t pattern)
{
    register uint32_t value __asm__("r0") = pattern;

    __asm__ volatile ("svc 2" : "+r" (value) : : "memory");
    return value;
}

#endif
```

(`register ... __asm__("r0")` is an extension of GCC: this variable has to be in exactly this register.)

```c file=services.c part
#include "say.h"
#include "services.h"

#define LEDS (*(volatile uint32_t *)0x40028000)

extern volatile uint32_t ticks;

/* frame: the eight registers that the core has saved. */
__attribute__((used)) static void serve(uint32_t *frame)
{
    const uint8_t *behind = (const uint8_t *)frame[6];
    uint8_t number = behind[-2];                /* the number in the svc instruction */

    switch (number) {
    case 1:
        frame[0] = ticks;                       /* this becomes r0 */
        break;
    case 2:
        if (frame[0] <= 3) {                    /* the board has two lamps */
            LEDS = frame[0];
            frame[0] = 1;
        } else {
            frame[0] = 0;
        }
        break;
    default:
        say_number("no such service:", number);
        stop();
    }
}

/* Finds out which stack was used, and passes on the address of the frame. */
__attribute__((naked)) void svc(void);
__attribute__((naked)) void svc(void)
{
    __asm__ volatile ("tst lr, #4\n\t"          /* bit 2: the second stack? */
                      "ite eq\n\t"
                      "mrseq r0, msp\n\t"
                      "mrsne r0, psp\n\t"
                      "b serve");               /* a jump, not a call */
}
```

```c file=guest.c part
#include "say.h"
#include "services.h"
#include "systick.h"

volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

int main(void)
{
    uint32_t start = 0;

    systick_start(1000);
    __asm__ volatile ("msr control, %0\n\tisb" : : "r" (1) : "memory");
    start = service_ticks();
    while (service_ticks() - start < 5) {
        /* wait 5 ms */
    }
    say("5 ticks later\n");
    say_number("pattern 3:", service_leds(3));
    say_number("pattern 9:", service_leds(9));
    __asm__ volatile ("svc 77");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build guest.c services.c -o guest.elf
$ board -kernel guest.elf
5 ticks later
pattern 3: 1
pattern 9: 0
no such service: 77
```

What do the lines of assembly do? In a handler, `lr` contains a special value (`EXC_RETURN`), and bit 2 in it says which stack the interrupted code has used. Bit 2 has the value 4.

1. `tst lr, #4` calculates `lr & 4`, and remembers only whether the result was 0.
2. `ite eq` means "if equal to zero, then, else". It belongs to the next two instructions.
3. `mrseq` is `mrs`, carried out only if the result was 0: `r0` becomes the MSP. `mrsne` is the opposite ("not equal"): `r0` becomes the PSP.
4. `b serve` jumps to `serve`. `r0` is its first parameter, so `frame` is right. Since this is a jump and not a call, `lr` still contains the special value. When `serve` returns, it returns with it, and so ends the handler.

You could ask here why the lamps need a service at all. After all, unprivileged code may write to a peripheral on this board. That is true. The service is only an example with a parameter that must be checked. With memory protection, it becomes really necessary.

::: mistake The service that believes everything
**What you see:** the privileges are cleanly separated. All the same, a mistake in the display destroys data of the motor control.

**Why:** there is a service "write the time to this address". The display passes a wrong address, and the handler writes there, with *all* privileges:

```c
case 3:
    *(uint32_t *)frame[0] = ticks;      /* BROKEN - do not copy */
    break;
```

The person at the reception has gone into the locked room for the guest without asking what for.

**How to avoid it:** each service checks everything that it gets: numbers against their limits, and addresses against the memory area that belongs to the caller. Better still, do not take any addresses, and return values in `r0`. The same mistake in operating systems for PCs is one of the most frequent security holes of all.
:::

## Two stacks [Core]

In the frame example, there was the question of which stack was used. The core has two registers for a stack pointer:

- **MSP**, the *main stack pointer*. After a reset, everything uses it. Handlers *always* use it.
- **PSP**, the *process stack pointer*. Thread mode can use it, if bit 1 in `CONTROL` is set.

Both are called `sp` in the program. Which of them is meant depends on the mode and on the bit.

What is this good for? Think of three tasks, each with its own stack, as in an RTOS. An interrupt can come during each of them. Without a second stack pointer, the handler uses the stack of the task that is running at the moment. So *each* of the three stacks would have to be large enough for all handlers that interrupt each other. With two pointers, an interrupt puts only the eight registers onto the stack of the task. Everything that the handler itself needs, and everything of further handlers that interrupt it, goes onto the main stack. And this one exists only once. Here is the picture for two tasks:

```memory-map key top="end of the RAM" bottom="0x20000000" alt="The RAM from top to bottom: the main stack for handlers, a free area, the stack of task A, the stack of task B, and the global variables."
stack grows | Main stack | handlers, and `main` at the beginning | MSP
free | free
stack | Stack of task A | the variables of A, plus 32 bytes when it is interrupted | PSP while A is running
stack | Stack of task B | the same
static | .data and .bss | global variables
```

And there is a second advantage. If a task uses up its stack, the handlers still have theirs. So the fault handler can still run, and report what has happened. With a single stack, it would have no room itself.

This is how one gets there:

```c file=two.c part
#include "say.h"

#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)
#define NVIC_ISPR (*(volatile uint32_t *)0xE000E200)

enum { WORDS = 128 };

/* The stack pointer must be divisible by 8. */
__attribute__((aligned(8))) static uint32_t task_stack[WORDS];

static void show_stack(const char *who)
{
    uint32_t here = (uint32_t)__builtin_frame_address(0);
    uint32_t begin = (uint32_t)task_stack;

    say(who);
    say(here >= begin && here < begin + sizeof task_stack ? "stack of the task\n"
                                                          : "main stack\n");
}

void timer0(void);
void timer0(void)
{
    show_stack("  handler: ");
}

__attribute__((noinline)) static void task(void)
{
    show_stack("task:      ");
    NVIC_ISPR = 1u << 8;                /* an interrupt comes */
    __asm__ volatile ("dsb\n\tisb");
    show_stack("task:      ");
}

__attribute__((naked, noinline)) static void run_with(uint32_t *top, void (*function)(void))
{
    /* As always, the first parameter (top) is in r0, and the second one (function)
       in r1. A stack begins at its upper end. */
    __asm__ volatile ("msr psp, r0\n\t"
                      "movs r0, #2\n\t"
                      "msr control, r0\n\t"     /* from here on, sp means PSP */
                      "isb\n\t"
                      "push {r4, lr}\n\t"
                      "blx r1\n\t"              /* call the function */
                      "pop {r4, lr}\n\t"
                      "movs r0, #0\n\t"
                      "msr control, r0\n\t"     /* back to the main stack */
                      "isb\n\t"
                      "bx lr");
    (void)top;                          /* only so that the compiler does not warn */
    (void)function;
}

int main(void)
{
    NVIC_ISER = 1u << 8;
    show_stack("main:      ");
    run_with(task_stack + WORDS, task);
    show_stack("main:      ");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build two.c -o two.elf
$ board -kernel two.elf
main:      main stack
task:      stack of the task
  handler: main stack
task:      stack of the task
main:      main stack
```

`__builtin_frame_address(0)` is an extension of GCC. It gives the address of the stack frame of the present function. So one can see where one is.

The function that changes the stack must be `naked`, and written in assembly completely. If the compiler had stored something on the old stack, it would look for it on the new one afterwards.

Do you need all of this in a program without an operating system? Rarely. If you write a super loop, leave both bits at 0. But every RTOS uses it, and when you look into a fault, you have to know on which of the two stacks the frame is.

## PendSV: later, please [Core]

There is one more interrupt that no hardware triggers: **PendSV**, in place 14 of the vector table. The program triggers it itself, by writing bit 28 in the register `ICSR` (*interrupt control and state register*, `0xE000ED04`). It is made for work that should come *after all handlers*. So one gives it the least important priority, 255. (The byte for it is at `0xE000ED22`, just in front of the one for SysTick.)

You know the pattern from [Fast and safe handlers](18-02-fast-and-safe-handlers.md): the upper half fetches the data, and the lower half calculates. There, we borrowed the number of a timer. PendSV is the interrupt that is reserved for this:

```c file=pend.c part
#include "say.h"

#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)
#define NVIC_ISPR (*(volatile uint32_t *)0xE000E200)
#define ICSR (*(volatile uint32_t *)0xE000ED04)
#define PENDSV_PRIORITY (*(volatile uint8_t *)0xE000ED22)

enum { PENDSV_SET = 1u << 28 };

void timer0(void);
void timer0(void)
{
    say("timer0 begins\n");
    ICSR = PENDSV_SET;                  /* "later, please" */
    NVIC_ISPR = 1u << 9;                /* another interrupt reports meanwhile */
    say("timer0 ends\n");
}

void timer1(void);
void timer1(void)
{
    say("timer1\n");
}

void pendsv(void);
void pendsv(void)
{
    say("pendsv: all others are finished\n");
}

int main(void)
{
    PENDSV_PRIORITY = 255;
    NVIC_ISER = 3u << 8;
    NVIC_ISPR = 1u << 8;
    __asm__ volatile ("dsb\n\tisb");
    say("main\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build pend.c -o pend.elf
$ board -kernel pend.elf
timer0 begins
timer0 ends
timer1
pendsv: all others are finished
main
```

`timer0` and `timer1` both have priority 0 here, so `timer1` has to wait until `timer0` ends. And although `timer0` asked for PendSV *first*, `timer1` came before it. PendSV waits until no other handler has anything to do, and then runs just before `main` goes on.

An RTOS uses this moment for its most important job: changing from one task to another. It puts the registers of the old task on its stack, changes the PSP to the stack of the new one, and takes the registers of the new one from there. If this happened in the middle of a nested handler, it would be chaos. At the very end, it is safe. In Part 19, you will write this yourself, in about 20 lines.

So the three parts belong together:

| Part | Task in an RTOS |
|---|---|
| unprivileged thread mode | here, the tasks run |
| `svc` | a task wants something from the system |
| PSP | each task has its own stack |
| PendSV | change the task when all handlers are finished |

::: fun-fact Instructions that were not there
In 1962, the University of Manchester and the company Ferranti put a computer with the name Atlas into operation. It was one of the fastest in the world, and several programs should share it. So they needed a program that watched over all the others. They called it the *supervisor*. From this comes the S in `svc` until today.

The programmers of the Atlas had a list of instructions, and some of them did amazing things: calculate a sine, or read from a tape. But the machine had no such circuits. If the processor met such an *extracode*, it jumped to a small program in a protected memory, which did the work and then returned. For the programmer, it looked like a normal instruction.

This is exactly a system call: one instruction in the program, and behind it a program that may do more than the one that asks.
:::

::: tip Start small
You need not divide up your whole program at once. A useful first step: initialise everything with privileges, and then give them up in `main` just before the super loop. Everything that has to touch the NVIC or SysTick after that shows itself with a fault. Often it is only two or three places, such as the restart, and these become services.
:::

::: in-firmware Who really does this?
Many small devices never use the unprivileged mode, and run well. It becomes important if code that you do not trust completely runs on the chip: a large library for the network, plug-ins, or parts from another company. For devices that must be certified for safety, such as medical ones, one has to prove that an unimportant part cannot disturb an important one. Then privileges together with the memory protection (see [MPU and RISC-V](18-14-mpu-and-risc-v.md)) are the usual way.
:::

::: wondering
**Why does the display still get at the peripherals?** The core protects only its own registers by itself. For everything else, it needs to be told what is forbidden. This is what the MPU is for. Without it, privileges are only half of the protection.

**Can I call `svc` in a handler?** Only if the SVC interrupt is more important than this handler. Otherwise, the core cannot start it, and since `svc` cannot wait, a HardFault results. This is a well-known trap: in handlers, no system calls.

**Is a system call slow?** About as slow as an interrupt: some 30 cycles more than a normal call. So nobody makes one for each single pin.
:::

## The value in lr [Deeper]

When a handler begins, the core puts a special number into `lr`. If the handler "returns" to this number, the core knows how it has to go back:

| EXC_RETURN | Back to | Stack with the frame |
|---|---|---|
| `0xFFFFFFF1` | handler mode (another handler was interrupted) | MSP |
| `0xFFFFFFF9` | thread mode | MSP |
| `0xFFFFFFFD` | thread mode | PSP |

On chips with a floating-point unit, there are three more, with an `E` in place of the `F` in front of the last digit (`0xFFFFFFE1`, `0xFFFFFFE9`, `0xFFFFFFED`). They mean that the frame also contains the floating-point registers.

An RTOS starts its first task with this trick: it builds a frame *by hand* on the stack of the new task, with the address of the task's function as the return address. Then it returns from the `svc` handler with `0xFFFFFFFD`. The core loads the invented registers, and "returns" to a function that has never been called.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-08/`.

::: exercise 1 Who may do it?
This program imitates the core. What does it print?

```c file=ex1.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

static bool handler_mode;
static bool unprivileged;                       /* bit 0 of CONTROL */

static bool may(void)
{
    return handler_mode || !unprivileged;
}

static void set_control(bool bit)
{
    if (may()) {
        unprivileged = bit;
    }
}

static void core_register(const char *who)
{
    printf("%s: %s\n", who, may() ? "ok" : "fault");
}

int main(void)
{
    core_register("start");
    set_control(true);
    core_register("guest");
    set_control(false);
    core_register("guest again");
    handler_mode = true;
    core_register("handler");
    set_control(false);
    handler_mode = false;
    core_register("after the handler");
    return 0;
}
```

::: hint
The second `set_control` comes from unprivileged code.
:::

::: solution
```output for=ex1.c
start: ok
guest: fault
guest again: fault
handler: ok
after the handler: ok
```

An unprivileged program cannot free itself. But a handler can do it for it, by changing the bit in `CONTROL`. This is one more reason why a service must check carefully what it does for whom.
:::
:::

::: exercise 2 The reception
Complete `serve`. It gets the frame, and the number of the service. Service 1 adds `r0` and `r1`. Service 2 returns the larger of the two. Service 3 puts `r1` into `r0` if it is at most 100, and otherwise 0. The result always goes into the place of `r0`. For any other number, `r0` becomes `0xFFFFFFFF`.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

struct frame {
    uint32_t r0;
    uint32_t r1;
    uint32_t r2;
    uint32_t r3;
    uint32_t r12;
    uint32_t lr;
    uint32_t return_address;
    uint32_t status;
};

static void serve(struct frame *f, unsigned int number)
{
    /* TODO */
    (void)f;
    (void)number;
}

static void call(unsigned int number, uint32_t a, uint32_t b)
{
    struct frame f = {.r0 = a, .r1 = b};

    serve(&f, number);
    printf("%u\n", (unsigned)f.r0);
}

int main(void)
{
    call(1, 20, 22);
    call(2, 7, 9);
    call(3, 1, 100);
    call(3, 1, 101);
    call(4, 1, 1);
    return 0;
}
```

::: hint
A `switch` over the number. Do not forget the `default`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

struct frame {
    uint32_t r0;
    uint32_t r1;
    uint32_t r2;
    uint32_t r3;
    uint32_t r12;
    uint32_t lr;
    uint32_t return_address;
    uint32_t status;
};

static void serve(struct frame *f, unsigned int number)
{
    switch (number) {
    case 1:
        f->r0 += f->r1;
        break;
    case 2:
        f->r0 = f->r0 > f->r1 ? f->r0 : f->r1;
        break;
    case 3:
        f->r0 = f->r1 <= 100 ? f->r1 : 0;
        break;
    default:
        f->r0 = 0xFFFFFFFF;                     /* no such service */
        break;
    }
}

static void call(unsigned int number, uint32_t a, uint32_t b)
{
    struct frame f = {.r0 = a, .r1 = b};

    serve(&f, number);
    printf("%u\n", (unsigned)f.r0);
}

int main(void)
{
    call(1, 20, 22);
    call(2, 7, 9);
    call(3, 1, 100);
    call(3, 1, 101);
    call(4, 1, 1);
    return 0;
}
```

```output for=ex2.c
42
9
100
0
4294967295
```

A structure with names is easier to read than `frame[6]`. On the chip, this is just the same memory. If `serve` does not know a number, it must not simply do nothing: then the caller would take its own first parameter for the result.
:::
:::

::: exercise 3 The wrong number
`code` contains a few instructions of an Arm program, as they lie in the flash. An `svc` instruction consists of the bytes NUMBER and `0xDF`. `number_of` should find the number from the return address, but it returns nonsense. Repair it. It should return -1 if there is no `svc` in front of the address.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

/* movs r0, #5 / svc 2 / movs r0, #7 / svc 200 / nop */
static const uint8_t code[] = {0x05, 0x20, 0x02, 0xDF, 0x07, 0x20, 0xC8, 0xDF, 0x00, 0xBF};

/* place: where the program goes on after the svc. */
static int number_of(unsigned int place)
{
    return code[place - 1];
}

int main(void)
{
    printf("%d\n", number_of(4));
    printf("%d\n", number_of(8));
    printf("%d\n", number_of(2));
    printf("%d\n", number_of(0));
    return 0;
}
```

::: hint
Arm stores the lower byte first. And what is in front of place 0?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

/* movs r0, #5 / svc 2 / movs r0, #7 / svc 200 / nop */
static const uint8_t code[] = {0x05, 0x20, 0x02, 0xDF, 0x07, 0x20, 0xC8, 0xDF, 0x00, 0xBF};

/* place: where the program goes on after the svc. */
static int number_of(unsigned int place)
{
    if (place < 2 || place > sizeof code || code[place - 1] != 0xDF) {
        return -1;
    }
    return code[place - 2];
}

int main(void)
{
    printf("%d\n", number_of(4));
    printf("%d\n", number_of(8));
    printf("%d\n", number_of(2));
    printf("%d\n", number_of(0));
    return 0;
}
```

```output for=ex3.c
2
200
-1
-1
```

`place - 1` gives the second byte of the instruction, always `0xDF`, so 223. On the chip, the handler can rely on there being an `svc`, because nothing else leads there.
:::
:::

::: exercise 4 Where does it go back to?
Somebody sends you values from the debugger: `lr` in a handler, and the register `CONTROL`. Write `ex4.c`. Each line of standard input contains both, as hexadecimal numbers without `0x`: `FFFFFFFD 3`. Print where the handler returns to:

- `handler, main stack, privileged` for `FFFFFFF1`
- `thread, main stack, ` for `FFFFFFF9`, and `thread, process stack, ` for `FFFFFFFD`. After that, `privileged` or `unprivileged`, depending on bit 0 in `CONTROL`.
- For `FFFFFFE1`, `FFFFFFE9` and `FFFFFFED`, the same as for `FFFFFFF1`, `FFFFFFF9` and `FFFFFFFD`, with `, floating point` at the end.
- For every other first number: `not an EXC_RETURN`.

`CONTROL` is from 0 to 7. A line that does not consist of two such numbers: `line N: wrong` on stderr and exit status 2.

::: hint
Bit 4 says whether there is an `F` (1) or an `E` (0). So `value | 0x10` turns the second group into the first.
:::

::: solution
```c file=ex4.c std=gnu17 input="FFFFFFF1 0\nFFFFFFF9 1\nFFFFFFFD 3\nFFFFFFED 2\n08001234 0\n"
#include <stdio.h>

int main(void)
{
    char line[100];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char rest[2] = "";
        unsigned int value = 0;
        unsigned int control = 0;
        const char *privilege = NULL;
        const char *extra = NULL;

        number++;
        if (sscanf(line, "%8x %x %1s", &value, &control, rest) != 2 || control > 7) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        privilege = control & 1u ? "unprivileged" : "privileged";
        extra = value & 0x10u ? "" : ", floating point";
        switch (value | 0x10u) {
        case 0xFFFFFFF1:
            printf("handler, main stack, privileged%s\n", extra);
            break;
        case 0xFFFFFFF9:
            printf("thread, main stack, %s%s\n", privilege, extra);
            break;
        case 0xFFFFFFFD:
            printf("thread, process stack, %s%s\n", privilege, extra);
            break;
        default:
            printf("not an EXC_RETURN\n");
            break;
        }
    }
    return 0;
}
```

```output for=ex4.c
FFFFFFF1 0
handler, main stack, privileged
FFFFFFF9 1
thread, main stack, unprivileged
FFFFFFFD 3
thread, process stack, unprivileged
FFFFFFED 2
thread, process stack, privileged, floating point
08001234 0
not an EXC_RETURN
```

```output for=ex4.c input="FFFFFFF9\n" exit=2
FFFFFFF9
line 1: wrong
```

The last value in the first test is a normal address. If you find something like this in `lr`, you are not at the beginning of a handler, but in a function that was called by it.
:::
:::

::: challenge 5 What does the second stack save?
Write `ex5.c`, which calculates how much RAM the stacks of a device need. Each line of standard input is either

- `task NAME BYTES`: a task, and how much it needs for itself at its deepest point, or
- `handler NAME PRIORITY BYTES`: a handler, its priority (0 to 255), and what it needs for itself.

Every interruption puts a frame of 32 bytes on the stack that is in use at that moment. Handlers with the same priority never interrupt each other. So from each priority, only the largest one counts.

*With one stack pointer*, each task needs: its own BYTES, and for each used priority 32 bytes plus the largest handler. Add up all tasks. *With two*, each task needs its own BYTES plus one frame (if there is any handler). The main stack is needed only once. On it are the largest handler of each used priority, and the frames of handlers that were interrupted by others. With P priorities, these are P - 1 frames, because the first one is on the stack of the task.

```text
one pointer: 1392 bytes
two pointers: 928 bytes
saved: 464 bytes
```

This is the output for `task a 200`, `task b 200`, `task c 200`, `handler x 0 100`, `handler y 64 60`, `handler z 64 100`. BYTES are from 0 to 100,000. At most 30 tasks and 100 handlers. NAME has at most 15 characters, and is not used further. A wrong line, or too many: `line N: wrong` on stderr and exit status 2.

::: hint
An array `largest[256]` with -1 at the beginning. From it, you get the sum of the largest ones and the number of used priorities.
:::

::: solution
```c file=ex5.c std=gnu17 input="task a 200\ntask b 200\ntask c 200\nhandler x 0 100\nhandler y 64 60\nhandler z 64 100\n"
#include <stdio.h>

enum { TASKS = 30, HANDLERS = 100, PRIORITIES = 256, FRAME = 32, MOST = 100000 };

int main(void)
{
    int largest[PRIORITIES];
    char line[100];
    int number = 0;
    int tasks = 0;
    int handlers = 0;
    int levels = 0;
    long own = 0;                               /* of all tasks together */
    long nested = 0;                            /* one handler of each priority */

    for (int i = 0; i < PRIORITIES; i++) {
        largest[i] = -1;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[16] = "";
        char rest[2] = "";
        int priority = 0;
        int bytes = 0;

        number++;
        if (sscanf(line, "task %15s %d %1s", name, &bytes, rest) == 2 && bytes >= 0
            && bytes <= MOST && tasks < TASKS) {
            own += bytes;
            tasks++;
        } else if (sscanf(line, "handler %15s %d %d %1s", name, &priority, &bytes, rest) == 3
                   && priority >= 0 && priority < PRIORITIES && bytes >= 0 && bytes <= MOST
                   && handlers < HANDLERS) {
            largest[priority] = bytes > largest[priority] ? bytes : largest[priority];
            handlers++;
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    for (int i = 0; i < PRIORITIES; i++) {
        if (largest[i] >= 0) {
            nested += largest[i];
            levels++;
        }
    }

    long one = own + tasks * (nested + (long)levels * FRAME);
    long two = own + nested + (levels > 0 ? (long)tasks * FRAME + (long)(levels - 1) * FRAME : 0);

    printf("one pointer: %ld bytes\n", one);
    printf("two pointers: %ld bytes\n", two);
    printf("saved: %ld bytes\n", one - two);
    return 0;
}
```

```output for=ex5.c stream=stdout
one pointer: 1392 bytes
two pointers: 928 bytes
saved: 464 bytes
```

```output for=ex5.c stream=stdout input="task a 100\nhandler x 0 50\n" exit=0
one pointer: 182 bytes
two pointers: 182 bytes
saved: 0 bytes
```

```output for=ex5.c input="task a\n" exit=2
task a
line 1: wrong
```

With a single task, nothing is saved: the same bytes are only divided up differently. The more tasks there are, and the deeper the handlers, the larger the difference. This is why every RTOS on this core uses the second pointer.
:::
:::

## Quiz [Core]

```quiz
Q: Unprivileged code executes `cpsid i`. What happens?
- [ ] The interrupts are locked :: Only privileged code can do this.
- [ ] a fault :: This would be more helpful, but it is not so.
- [x] nothing at all, and without a message :: Yes. So a critical section with PRIMASK protects nothing here.
why: Only access to the registers of the core leads to a fault.

Q: How does unprivileged code get something done that it may not do itself?
- [x] with `svc`: a privileged handler checks the wish and does it :: Yes. As in every operating system.
- [ ] It sets the bit in CONTROL back :: It may not do this, either.
- [ ] It calls a function from a privileged file :: Privileges belong to the state of the core, and not to files.
why: The guest goes to the reception.

Q: Which stack does a handler use?
- [ ] always the one of the interrupted task :: Only the eight registers land there.
- [x] always the main stack (MSP) :: Yes. In handler mode, bit 1 in CONTROL does not count.
- [ ] the one that bit 1 in CONTROL says :: This is only for thread mode.
why: So each task stack needs only 32 more bytes for interrupts.

Q: Why does PendSV get the least important priority?
- [ ] because its work is unimportant :: Changing the task is very important, only not urgent.
- [ ] so that it interrupts `main` less often :: It comes just as often.
- [x] so that it runs only when no other handler is active or waiting :: Yes. Then it is safe to change the task.
why: Last, but reliably.

Q: A service gets an address from unprivileged code, and writes there. What is missing?
- [x] a check whether this area belongs to the caller :: Yes. Otherwise the service lends out its privileges.
- [ ] `volatile` at the pointer :: This would not make a wrong address right.
- [ ] nothing, the core checks the address :: For the handler, everything is allowed.
why: Whoever has more rights must look more closely.
```

::: summary
- Privileged code may do everything. Unprivileged code gets a fault at the registers of the core, and `cpsid i` is ignored.
- Bit 0 in CONTROL gives up the privileges. Only a handler can give them back.
- `svc N` calls a privileged handler. Parameters and result are in the saved frame, and the number is 2 bytes in front of the return address.
- A service checks everything that it gets.
- MSP: main stack, always for handlers. PSP: second stack, for tasks.
- PendSV with the least important priority runs after all other handlers. An RTOS changes its tasks there.

| I want to | I write |
|---|---|
| give up privileges | `msr control` with bit 0, then `isb` |
| use the second stack | `msr psp`, then bit 1 in CONTROL, `isb` |
| ask for a service | `svc N` |
| do something after all handlers | bit 28 in `ICSR` |
:::

Each task needs a stack. How large must it be? If it is too small, it silently destroys what lies beside it. If it is too large, RAM is wasted. This question, and how to live without `malloc`, is the topic of [Memory without malloc](18-09-memory-without-malloc.md).
