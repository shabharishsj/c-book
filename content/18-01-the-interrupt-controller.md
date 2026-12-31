# The interrupt controller

A machine has an emergency stop. Its button is connected to an interrupt, because the motor must stop at once. The same machine also writes a log over a serial port, and a second interrupt takes care of that. Now and then, this one needs a long time.

The programmer knows that interrupts can have a *priority*, a number that says how important they are. So the emergency stop gets a very high number, 200. The log gets a low one, 10. This program plays the case in which somebody presses the button exactly while the log is being written:

```c file=nvic.h
#ifndef NVIC_H
#define NVIC_H

#include <stdint.h>

/* The interrupt controller of the Cortex-M3. number: the number of the
   peripheral in the manual of the chip, from 0 on. */
#define NVIC_ISER ((volatile uint32_t *)0xE000E100)     /* permit */
#define NVIC_ICER ((volatile uint32_t *)0xE000E180)     /* forbid */
#define NVIC_ISPR ((volatile uint32_t *)0xE000E200)     /* make it wait */
#define NVIC_ICPR ((volatile uint32_t *)0xE000E280)     /* forget it */
#define NVIC_IPR  ((volatile uint8_t *)0xE000E400)      /* priorities, one byte each */

static inline void nvic_enable(unsigned int number)
{
    NVIC_ISER[number / 32] = 1u << number % 32;
}

static inline void nvic_disable(unsigned int number)
{
    NVIC_ICER[number / 32] = 1u << number % 32;
    __asm__ volatile ("dsb\n\tisb");            /* really off from here on */
}

/* As if the peripheral had reported just now. */
static inline void nvic_trigger(unsigned int number)
{
    NVIC_ISPR[number / 32] = 1u << number % 32;
    __asm__ volatile ("dsb\n\tisb");
}

static inline void nvic_forget(unsigned int number)
{
    NVIC_ICPR[number / 32] = 1u << number % 32;
}

static inline void nvic_priority(unsigned int number, uint8_t priority)
{
    NVIC_IPR[number] = priority;
}

#endif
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

```c file=emergency.c part
#include "nvic.h"
#include "say.h"

enum { EMERGENCY = 8, LOG = 9 };        /* we borrow the numbers of two timers */

void timer0(void);
void timer0(void)
{
    say("    MOTOR OFF\n");
}

void timer1(void);
void timer1(void)
{
    say("log: begin\n");
    nvic_trigger(EMERGENCY);            /* just now, somebody presses the button */
    say("log: half of it\n");
    say("log: end\n");
}

int main(void)
{
    nvic_priority(EMERGENCY, 200);      /* very important! BROKEN - do not copy */
    nvic_priority(LOG, 10);
    nvic_enable(EMERGENCY);
    nvic_enable(LOG);
    nvic_trigger(LOG);
    say("main goes on\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build emergency.c -o emergency.elf
$ board -kernel emergency.elf
log: begin
log: half of it
log: end
    MOTOR OFF
main goes on
```

The motor stops only when the log is complete. On this chip, it is the other way round from what most people expect: **the smaller number is more important.** 0 comes before 10, and 10 comes before 200. We exchange the two numbers with `sed`, and try again:

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ sed 's/EMERGENCY, 200/EMERGENCY, 10/; s/LOG, 10/LOG, 200/' emergency.c > right.c
$ build right.c -o right.elf
$ board -kernel right.elf
log: begin
    MOTOR OFF
log: half of it
log: end
main goes on
```

(In the program, we borrow three interrupts from the timers of our board. Number 8 belongs to the function `timer0`, 9 to `timer1`, and 10 to `dualtimer`. This is what the vector table in `startup.c` says. The timers themselves are switched off. The line with `nvic_trigger` plays the hardware: from this moment on, the interrupt has reported.)

Now the handler for the emergency stop interrupts the handler of the log in the middle. After that, the log goes on. The log had no idea of this.

Who decides all of this is a part of the core with the name NVIC. You have used one of its registers in [Timers](17-03-timers.md). This chapter is about the rest.

::: goals
- Say what the NVIC knows about each interrupt
- Switch interrupts on and off, and trigger them from the program
- Choose priorities, and not fall into the trap with the unused bits
- Say who interrupts whom, and who has to wait
- Explain why two interrupts one after the other cost less than twice the time
:::

## What the NVIC notes for each interrupt [Core]

NVIC stands for *nested vectored interrupt controller*. *Nested*, because one handler can interrupt another one. *Vectored*, because the core finds the right handler in the vector table by itself. The peripherals do not talk to the core directly. Each one has a wire to the NVIC, and each wire has a number. The Cortex-M3 has room for up to 240 of them, and the maker of the chip decides how many there are, and which peripheral gets which number.

For each number, the NVIC notes four things:

| Question | Name | Changed by |
|---|---|---|
| Is it permitted? | *enabled* | your program |
| How important is it? | *priority* | your program |
| Has it reported, and nobody has come yet? | **pending** | the peripheral, or your program |
| Is its handler running at the moment? | **active** | the core |

```flow alt="A peripheral reports, so the interrupt is pending. Is it permitted? If no, it stays pending. If yes: is it more important than what is running? If no, it stays pending until later. If yes, the handler runs."
Peripheral reports -> Now it is pending -> Permitted? -yes-> More important than what is running? -yes-> Handler runs [good]
Permitted? -no-> stays pending
More important than what is running? -no-> waits its turn
```

"Pending" is a note, and not a counter. It says "yes" or "no". If the same interrupt reports three times before its handler gets its turn, there is only one note, and the handler runs once.

When the handler begins, the core deletes the note by itself. The flag *in the peripheral* is something else. Your handler must delete this one, as you know from [Timers](17-03-timers.md). If it does not, the peripheral goes on reporting, and the note is set again as soon as the handler ends.

::: mental-model The emergency room of a hospital
Patients come through several doors. At the reception, there is a nurse with a list. Whoever comes in is written down (pending). The nurse compares: is this patient more urgent than the one the doctor is treating at the moment? If yes, the doctor leaves the present patient lying there, and comes at once. If no, the new one waits. When the doctor is finished, the nurse sends the most urgent one from the list, and not the one who came first. And a patient with a broken leg who is interrupted because of a heart attack is treated later, exactly from where the doctor stopped.

**Where this breaks down:** a nurse sees who suffers. The NVIC knows only the numbers that you have given it. And if the same patient reports twice, there is still only one entry on the list.
:::

### The registers

You have seen `nvic.h` at the beginning. The first four registers are bit fields with one bit for each number. Since there can be more than 32 interrupts, there are several words behind each other. Number 40 is in word 40 / 32 = 1, and there it is bit 40 % 32 = 8.

| Name | Writing a 1 | Reading |
|---|---|---|
| `ISER` (*set enable*) | permits | is it permitted? |
| `ICER` (*clear enable*) | forbids | the same |
| `ISPR` (*set pending*) | notes it, as if it had reported | is it pending? |
| `ICPR` (*clear pending*) | deletes the note | the same |
| `IPR` (*priority*) | does not work with single bits: here, there is one *byte* for each number, and you write the priority into it | the priority |

In the first four, a 0 changes nothing. So there is no `|=`, and nobody can disturb you between reading and writing. You know this trick from [Register hazards](16-04-register-hazards.md), where it was called SET and CLEAR.

`nvic_trigger` is useful for more than experiments: with it, a program can report an interrupt itself. The handler then runs according to all the rules of the hardware, so it may also have to wait. No peripheral has a flag set in this case, so our handlers need not delete one. In our examples, we can use it to play the case that the button is pressed at exactly this line.

The headers of the makers (CMSIS) contain the same functions with longer names: `NVIC_EnableIRQ`, `NVIC_DisableIRQ`, `NVIC_SetPendingIRQ`, `NVIC_ClearPendingIRQ` and `NVIC_SetPriority`. In a real project, use those. We build our own so that you see what is in them. (`dsb` and `isb` are explained in [Barriers, DMA and cache](18-04-barriers-dma-and-cache.md). Until then: they wait until the change has really taken effect.)

This program shows the notes. First, the interrupt is not permitted, and reports three times. Then `main` permits it:

```c file=pending.c part
#include "nvic.h"
#include "say.h"

enum { NUMBER = 8 };

static volatile uint32_t runs;

void timer0(void);
void timer0(void)
{
    runs++;
}

static void show(const char *when)
{
    say(when);
    say(NVIC_ISPR[NUMBER / 32] >> NUMBER % 32 & 1u ? "pending, " : "not pending, ");
    say_number("runs", runs);
}

int main(void)
{
    show("at the beginning: ");
    nvic_trigger(NUMBER);
    nvic_trigger(NUMBER);
    nvic_trigger(NUMBER);
    show("reported 3 times: ");
    nvic_enable(NUMBER);
    show("permitted:        ");
    nvic_disable(NUMBER);
    nvic_trigger(NUMBER);
    nvic_forget(NUMBER);
    nvic_enable(NUMBER);
    show("forgotten:        ");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build pending.c -o pending.elf
$ board -kernel pending.elf
at the beginning: not pending, runs 0
reported 3 times: pending, runs 0
permitted:        not pending, runs 1
forgotten:        not pending, runs 1
```

Two things to notice. The three reports have become one single run. And an interrupt that reports while it is forbidden is not gone: it comes at the moment when you permit it. This surprises many people when a device starts. An old report from the time before is still there, and the handler runs once too often, right at the beginning. If you do not want that, call `nvic_forget` before `nvic_enable`. (And first delete the flag in the peripheral, or it reports again at once.)

## Priorities [Core]

A **priority** is a number from 0 to 255. Three rules are enough for nearly everything:

1. **The smaller number wins.** After a reset, all of them have 0, so all are equally important.
2. **Only a smaller number interrupts a running handler.** This is called **nesting** (or *preemption*). With the same number or a larger one, it has to wait.
3. **If several are waiting,** the smallest number comes next. If two have the same priority, the lower interrupt number comes first.

`main` itself has no priority. Every permitted interrupt may interrupt it.

And three things stand above all of this and cannot be moved: reset (-3), NMI (-2) and HardFault (-1). (*NMI*, the non-maskable interrupt, is one that cannot be locked.) So a crash is still reported, even from the most important handler.

Here, all three rules can be seen at work. `main` locks interrupts, lets three of them report, and unlocks:

```c file=order.c part
#include "nvic.h"
#include "say.h"

void timer0(void);
void timer0(void)
{
    say("  8 (priority 64)\n");
}

void timer1(void);
void timer1(void)
{
    say("  9 (priority 32) begins\n");
    nvic_trigger(8);
    say("  9 ends\n");
}

void dualtimer(void);
void dualtimer(void)
{
    say("  10 (priority 64) begins\n");
    nvic_trigger(9);
    say("  10 ends\n");
}

int main(void)
{
    nvic_priority(8, 64);
    nvic_priority(9, 32);
    nvic_priority(10, 64);
    for (unsigned int i = 8; i <= 10; i++) {
        nvic_enable(i);
    }
    __asm__ volatile ("cpsid i");               /* lock all */
    nvic_trigger(10);
    nvic_trigger(8);
    say("8 and 10 are waiting\n");
    __asm__ volatile ("cpsie i");               /* unlock */
    say("main goes on\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build order.c -o order.elf
$ board -kernel order.elf
8 and 10 are waiting
  8 (priority 64)
  10 (priority 64) begins
  9 (priority 32) begins
  9 ends
  10 ends
  8 (priority 64)
main goes on
```

Go through it line by line:

| What happens | Why |
|---|---|
| 8 comes before 10, although 10 reported first | the same priority, so the lower number is first |
| 10 runs, and 9 cuts in | 32 is smaller than 64 |
| in the middle of 9, number 8 reports, and nothing happens | 64 is not smaller than 32 |
| 9 ends, and 10 goes on, although 8 is waiting | 10 has already begun, and 8 is not more important |
| 10 ends, then 8 | now it is its turn |

Each interrupted handler leaves its registers on the stack, just as `main` does. So nesting costs stack. Suppose that you have four different priorities. In the worst case, the first handler interrupts `main`, the second one interrupts the first, and so on. Then the registers are saved four times, so four times 32 bytes, plus whatever each of the four handlers needs for itself. And if there are ten handlers, but only four priorities? Handlers with the *same* priority never interrupt each other, so at most four can be begun at the same time. For the size of the stack, take the one with the largest need from each priority, and add these four up.

### Which number for whom?

Do not ask "how important is this for the customer?". Ask: **how quickly must somebody react, before something is lost or broken?** This is why receiving characters is usually more important than a button, even if the button is much more visible. A person does not notice 10 milliseconds. A serial port with 115,200 baud loses a character after 87 microseconds.

| Level | For example |
|---|---|
| highest | motor current too high, emergency stop: something breaks |
| high | receiving without a buffer: data are lost |
| middle | timers, control loops |
| low | buttons, display, everything for people |

Few levels are better than many. With three or four, you can still say who interrupts whom. With twelve, nobody can.

::: mistake The priority that becomes 0
**What you see:** you give an interrupt priority 5, and another one priority 1. The first one should have to wait for the second one. But neither of them ever interrupts the other.

**Why:** hardly any chip has all 8 bits of the priority. Many have only 4, some 3. And these are the *upper* bits of the byte. The lower ones do not exist: what you write there is lost, and they read as 0. With 4 bits, a 5 (`0x05`) becomes `0x00`, and so does a 1.

```c file=bits.c std=gnu17
#include <stdint.h>
#include <stdio.h>

/* What remains if the chip has only so many bits. */
static unsigned int stored(uint8_t written, unsigned int bits)
{
    return written & (0xFF00u >> bits) & 0xFFu;
}

int main(void)
{
    const uint8_t values[] = {1, 5, 16, 80, 200, 255};

    printf("written   8 bits   4 bits   3 bits\n");
    for (size_t i = 0; i < sizeof values; i++) {
        printf("%7u %8u %8u %8u\n", values[i], stored(values[i], 8), stored(values[i], 4),
               stored(values[i], 3));
    }
    return 0;
}
```

```output for=bits.c
written   8 bits   4 bits   3 bits
      1        1        0        0
      5        5        0        0
     16       16       16        0
     80       80       80       64
    200      200      192      192
    255      255      240      224
```

**How to avoid it:** use steps that every chip can do, such as 0, 64, 128 and 192. Or think in *levels*, and shift them to the top: with 4 bits, level 5 is `5 << (8 - 4)`, so 80. `NVIC_SetPriority` from CMSIS does this shift for you. So there, you pass 5, and not 80. If you want to know how many bits your chip has, write `0xFF`, and read what is left. (QEMU imitates all 8 bits, so you cannot see this mistake there.)
:::

SysTick and the other parts of the core have priorities, too. They are in other registers, from `0xE000ED18` on. SysTick is at `0xE000ED23`. With CMSIS, you use the same function: `NVIC_SetPriority(SysTick_IRQn, 15)`.

## Two in a row: tail-chaining [Core]

You know what an interrupt costs besides the handler itself: 12 cycles for saving the eight registers and starting, and about the same again for the way back. Suppose that two interrupts are waiting. After the first handler, the core would have to load eight registers from the stack, only to save exactly the same ones again a moment later. That would be work for nothing.

So the core leaves it out. It goes directly from one handler to the next, and needs only about 6 cycles for this. This is called **tail-chaining**:

```timeline alt="Without tail-chaining: 12 cycles save, 20 handler A, 12 restore, 12 save, 20 handler B, 12 restore, 88 in all. With tail-chaining: 12 save, 20 handler A, 6 change, 20 handler B, 12 restore, 70 in all."
unit: cycles
without | 0-12 save, 12-32 handler A, 32-44 load, 44-56 save, 56-76 handler B, 76-88 load
with | 0-12 save, 12-32 handler A, 32-38 change, 38-58 handler B, 58-70 load
```

There is a second trick of the same kind, *late arrival*. Suppose that the core is just saving the registers for an unimportant interrupt, and in this moment, an important one reports. The registers have to be saved in either case. So the core finishes saving, and then starts the important handler first. The other one follows, by tail-chaining.

You do not have to switch anything on for this, and your program does not notice it. But it answers a practical question: is it bad to have many short handlers instead of a few long ones? On this core, hardly. (The numbers come from the manual of the Cortex-M3, for memory without waiting times. QEMU does not count cycles, so we cannot measure them here.)

::: fun-fact Sound or printer?
In the first IBM PC, there was a chip with a similar task. It had eight wires for interrupts, and later models had fifteen that could be used. Each expansion card needed one for itself, and two cards on the same wire usually disturbed each other. So in the 1990s, whoever put a sound card into their computer had to choose a number, often by moving small plugs (jumpers) on the card, and then type the same number into each game: "IRQ 5 or 7?". Number 7 usually belonged to the printer. If one chose wrongly, the card reported on one wire, and the game listened on another. So the game waited for a report that never came: it was silent, or it stood still at the first sound.

What it teaches: an interrupt number is an agreement between hardware and software. If the two sides do not mean the same wire, there is no error message. On a microcontroller, it is still like this: a wrong number in `nvic_enable` permits somebody else's interrupt.
:::

## Locking only the unimportant ones [Core]

With `cpsid i`, you lock everything, including the emergency stop. Often, this is more than necessary. If only the timer and the log share a variable, it is enough to keep these two out.

For this, there is a register in the core with the name **`BASEPRI`**. If it contains 64, all interrupts with priority 64 *and larger numbers* have to wait. The smaller numbers still get through. `main` and a handler that is already running are not affected. They go on. The value 0 has a special meaning: lock nothing. (As with the priorities, only the upper bits exist.)

`BASEPRI` has no address. Like PRIMASK, it can only be reached with two special instructions: `mrs` reads such a register, and `msr` writes it. So we need a line of assembly, as in [Inline assembly](13-16-inline-assembly.md):

```c file=basepri.c part
#include "nvic.h"
#include "say.h"

/* Locks everything from this priority on. Returns how it was before. */
static uint32_t lock_from(uint32_t priority)
{
    uint32_t before = 0;

    __asm__ volatile ("mrs %0, basepri" : "=r" (before));
    __asm__ volatile ("msr basepri_max, %0\n\tisb" : : "r" (priority) : "memory");
    return before;
}

static void unlock(uint32_t before)
{
    __asm__ volatile ("msr basepri, %0\n\tisb" : : "r" (before) : "memory");
}

void timer0(void);
void timer0(void)
{
    say("  emergency (priority 0)\n");
}

void timer1(void);
void timer1(void)
{
    say("  log (priority 128)\n");
}

int main(void)
{
    uint32_t before = 0;

    nvic_priority(8, 0);
    nvic_priority(9, 128);
    nvic_enable(8);
    nvic_enable(9);
    before = lock_from(64);
    say("locked from 64 on\n");
    nvic_trigger(9);
    nvic_trigger(8);
    say("unlock\n");
    unlock(before);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build basepri.c -o basepri.elf
$ board -kernel basepri.elf
locked from 64 on
  emergency (priority 0)
unlock
  log (priority 128)
```

The emergency stop came through in the middle of the locked piece. The log had to wait.

`msr basepri_max` writes the same register, but the core checks first: it accepts a new value only if it locks *more* than before. If nothing was locked (0), every value is accepted. If 64 is there, 32 is accepted, but 128 is ignored. So if two such pieces of code are inside each other, the inner one cannot unlock by mistake what the outer one has locked.

There is a price. A handler that comes through the lock must not touch the data that are being protected. Here, `timer0` must never use what `main` and `timer1` share. Write this down beside the variable. FreeRTOS works in just this way, as you will see in Part 19: interrupts above a certain level are never locked, but they may not call any function of the system.

::: tip A table in the project
Write one table into your project with *all* interrupts: number, name, priority, what it shares with whom, and how long it takes at most. Put the priorities into one file as an `enum`. If they are spread over ten drivers, nobody notices that two people have both chosen "the most important one".
:::

::: wondering
**Can a handler change its own priority?** It can write the register, but this is a source of surprises, and hardly anybody needs it. Decide the priorities once at the start, before you permit the interrupts.

**What happens if the emergency handler itself takes too long?** Then everything else waits, `main` and all other handlers. A high priority is no gift for a handler, but a duty: the more important, the shorter.

**Do all other microcontrollers count like this?** No. On some, the larger number is more important, and on some, the order is fixed. It is one of the first things to look up. FreeRTOS counts its *tasks* the other way round as well: there, the larger number wins. Both can appear in the same program.
:::

## Groups and subpriorities [Deeper]

One can divide the byte with the priority into two parts. The upper part, the *group*, decides who interrupts whom. The lower part, the *subpriority*, decides only who comes first if several are waiting. Two handlers of the same group never interrupt each other.

How many bits belong to which part is in the field PRIGROUP of the register `AIRCR` (`0xE000ED0C`, bits 8 to 10). You can write to this register only with a key: the upper 16 bits must be `0x05FA`. (You know this from the restart by software in [the thermostat](16-99-wrap-up.md).) The value 0, after a reset, means 7 bits for the group and 1 for the subpriority.

Most projects do not need subpriorities. If a library asks for "4 bits group, 0 bits subpriority", it wants to say: all bits decide about interrupting. FreeRTOS demands this.

## More from the register map [Expert]

- **`IABR`** (`0xE000E300`): which handlers are active, so running or interrupted. Useful in the debugger.

- **`ICSR`** (`0xE000ED04`): the number of the running handler, and the one that is waiting next. Here, you can also set SysTick and PendSV to pending.
- **`STIR`** (`0xE000EF00`): writing a number here triggers this interrupt. Programs that otherwise may not touch the NVIC can be allowed to do this one thing. (See [Privilege and two stacks](18-08-privilege-and-two-stacks.md).)
- **`FAULTMASK`**, set by `cpsid f`: like PRIMASK, but it also locks HardFault. Only for fault handlers.
- **Sleep on exit**, bit 1 in `SCR` (`0xE000ED10`): after the last handler, the core goes straight back to sleep, and `main` does not run at all. For devices that do everything in handlers.
- The Cortex-M0 has only 2 bits of priority, so 4 levels, and no `BASEPRI`.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-01/`.

::: exercise 1 Who is next?
This program imitates how the NVIC chooses. What does it print? Write it down first.

```c file=ex1.c std=gnu17
#include <stdio.h>

struct interrupt {
    int number;
    int priority;
    int pending;
};

/* The place of the one that comes next, or -1. */
static int next(const struct interrupt *all, int count)
{
    int best = -1;

    for (int i = 0; i < count; i++) {
        if (all[i].pending && (best == -1 || all[i].priority < all[best].priority)) {
            best = i;
        }
    }
    return best;
}

int main(void)
{
    struct interrupt all[] = {{3, 128, 1}, {5, 0, 0}, {8, 64, 1}, {9, 64, 1}, {12, 192, 1}};
    int i = 0;

    while ((i = next(all, 5)) != -1) {
        printf("%d ", all[i].number);
        all[i].pending = 0;
    }
    printf("\n");
    return 0;
}
```

Then change one number so that 12 comes first.

::: hint
One of the five is not pending at all.
:::

::: solution
```output for=ex1.c
8 9 3 12
```

8 and 9 have the same priority. The program goes through the numbers upwards, and replaces the best one only if another is really *smaller*. So the lower number wins, as on the chip. For 12 to come first, its priority must be smaller than 64, for example 0.
:::
:::

::: exercise 2 Levels
With many chips, one thinks in levels: 0 is the most important one, 15 the least important, if there are 4 bits. Complete `priority_byte`. It returns the byte for the register `IPR`, for a chip with `bits` bits (1 to 8). A level that does not exist becomes the least important one, and not by chance a very important one.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static uint8_t priority_byte(unsigned int level, unsigned int bits)
{
    /* TODO */
    (void)bits;
    return (uint8_t)level;
}

int main(void)
{
    printf("%u\n", priority_byte(0, 4));
    printf("%u\n", priority_byte(5, 4));
    printf("%u\n", priority_byte(15, 4));
    printf("%u\n", priority_byte(16, 4));
    printf("%u\n", priority_byte(3, 3));
    printf("%u\n", priority_byte(255, 8));
    printf("%u\n", priority_byte(1000, 2));
    return 0;
}
```

::: hint
With `bits` bits, there are `1 << bits` levels. The bits belong to the top of the byte.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static uint8_t priority_byte(unsigned int level, unsigned int bits)
{
    unsigned int lowest = (1u << bits) - 1;

    if (level > lowest) {
        level = lowest;
    }
    return (uint8_t)(level << (8 - bits));
}

int main(void)
{
    printf("%u\n", priority_byte(0, 4));
    printf("%u\n", priority_byte(5, 4));
    printf("%u\n", priority_byte(15, 4));
    printf("%u\n", priority_byte(16, 4));
    printf("%u\n", priority_byte(3, 3));
    printf("%u\n", priority_byte(255, 8));
    printf("%u\n", priority_byte(1000, 2));
    return 0;
}
```

```output for=ex2.c
0
80
240
240
96
255
192
```

Without the check, level 16 would become `16 << 4` = 256, and cut off to a byte, 0. The least important interrupt would suddenly be the most important one.
:::
:::

::: exercise 3 The wrong interrupt
In this program, two arrays play the registers `ISER` and `ICER`: what one writes to them changes `permitted`. At the end, interrupts 5, 37 and 70 should be permitted. But something else happens. Repair `enable` and `disable`.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static uint32_t permitted[3];

/* Play the hardware: a 1 changes something, a 0 does not. */
static void write_iser(unsigned int word, uint32_t value)
{
    permitted[word] |= value;
}

static void write_icer(unsigned int word, uint32_t value)
{
    permitted[word] &= ~value;
}

static void enable(unsigned int number)
{
    write_iser(0, 1u << (number & 31));
}

static void disable(unsigned int number)
{
    write_icer(number / 32, ~(1u << number % 32));
}

int main(void)
{
    enable(5);
    enable(6);
    enable(37);
    enable(70);
    disable(6);
    for (unsigned int i = 0; i < 96; i++) {
        if (permitted[i / 32] >> i % 32 & 1u) {
            printf("%u ", i);
        }
    }
    printf("\n");
    return 0;
}
```

::: hint
Two mistakes. In `enable`: which word? In `disable`: which bits are written as 1?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static uint32_t permitted[3];

/* Play the hardware: a 1 changes something, a 0 does not. */
static void write_iser(unsigned int word, uint32_t value)
{
    permitted[word] |= value;
}

static void write_icer(unsigned int word, uint32_t value)
{
    permitted[word] &= ~value;
}

static void enable(unsigned int number)
{
    write_iser(number / 32, 1u << number % 32);
}

static void disable(unsigned int number)
{
    write_icer(number / 32, 1u << number % 32);
}

int main(void)
{
    enable(5);
    enable(6);
    enable(37);
    enable(70);
    disable(6);
    for (unsigned int i = 0; i < 96; i++) {
        if (permitted[i / 32] >> i % 32 & 1u) {
            printf("%u ", i);
        }
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
5 37 70
```

The first mistake is found only when the chip has more than 32 interrupts, so perhaps years later with the next, larger chip. The second one comes from the habit `&= ~mask`. With `ICER`, a 1 means "forbid", so `~mask` forbids everything *except* the one.
:::
:::

::: exercise 4 All at once
Write `ex4.c`. In standard input, there is one interrupt per line: `NUMBER PRIORITY`. All of them are waiting at the same time. Print their numbers in the order in which their handlers run, separated by spaces. The chip has only as many bits for the priority as the program gets as its argument: `./ex4 BITS` (1 to 8). So first cut off the bits that do not exist. In a second line, print how many *different* priorities the given interrupts still have.

For `./ex4 4` and the lines `7 5`, `2 32`, `4 1`, it prints:

```text
4 7 2
2 levels
```

NUMBER is from 0 to 239, PRIORITY from 0 to 255. Each number appears at most once. (If one appears twice, this is a wrong line.) Wrong use: `Usage: ex4 BITS` on stderr and exit status 2. A wrong line: `line N: wrong` on stderr and 2. Without any line: `nothing` and exit status 0.

::: hint
An array with 240 places, one for each number, saves you from sorting: go through the priorities from 0 to 255, and for each one through all numbers.
:::

::: solution
```c file=ex4.c std=gnu17 args="4" input="7 5\n2 32\n4 1\n9 200\n1 207\n"
#include <stdio.h>
#include <stdlib.h>

enum { NUMBERS = 240, LEVELS = 256 };

int main(int argc, char *argv[])
{
    int priority[NUMBERS];
    char line[100];
    char *end = NULL;
    long bits = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int lines = 0;
    int levels = 0;
    int printed = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || bits < 1 || bits > 8) {
        fprintf(stderr, "Usage: ex4 BITS\n");
        return 2;
    }
    for (int i = 0; i < NUMBERS; i++) {
        priority[i] = -1;                       /* not waiting */
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        int number = 0;
        int p = 0;
        char rest[2] = "";

        lines++;
        if (sscanf(line, "%d %d %1s", &number, &p, rest) != 2 || number < 0 || number >= NUMBERS
            || p < 0 || p >= LEVELS || priority[number] != -1) {
            fprintf(stderr, "line %d: wrong\n", lines);
            return 2;
        }
        priority[number] = p & (0xFF00 >> bits);
    }
    if (lines == 0) {
        printf("nothing\n");
        return 0;
    }
    for (int p = 0; p < LEVELS; p++) {
        int before = printed;

        for (int i = 0; i < NUMBERS; i++) {
            if (priority[i] == p) {
                printf("%s%d", printed > 0 ? " " : "", i);
                printed++;
            }
        }
        levels += printed > before;
    }
    printf("\n%d levels\n", levels);
    return 0;
}
```

```output for=ex4.c stream=stdout
4 7 2 1 9
3 levels
```

```output for=ex4.c stream=stdout args="8" input="7 5\n2 32\n4 1\n" exit=0
4 7 2
3 levels
```

```output for=ex4.c args="9" input="" exit=2
Usage: ex4 BITS
```

```output for=ex4.c args="4" input="7 5\n7 6\n" exit=2
7 5
7 6
line 2: wrong
```

Compare the first two tests. With 4 bits, the priorities 5 and 1 have become the same, and so 4 comes before 7 only because of its smaller number.
:::
:::

::: challenge 5 The NVIC on the PC
Write `ex5.c`, a simulation with nesting. In standard input, there is one interrupt per line, at most 20: `NAME PRIORITY TIME DURATION`. It reports at TIME, and its handler needs DURATION steps of time. The number of an interrupt is its place in the input: the first line has number 0.

The rules:

- Time begins at 0, and goes on in steps of 1. The simulation ends when all handlers are finished.
- An interrupt *waits* if its TIME has been reached and its handler has not begun yet. The *best* waiting one has the smallest PRIORITY. With equal ones, the lower number wins.
- In each step, there are three things to do, in this order. (1) If the running handler has nothing left to do, it ends. If it had interrupted another one, this one is now the running handler again. (2) If the best waiting one is more important than the running handler, or if no handler is running, it begins. (3) The running handler does one step of its work.
- Saving and restoring costs no time here.

Print a line for each event, with the time: `5: log begins`, `7: log interrupted by stop`, `9: stop ends`, `9: log goes on`. If something begins at the moment when another one ends, first the end is printed. At the end: `deepest 2`, the largest number of handlers that were begun and not finished at the same time.

NAME has at most 15 characters, PRIORITY is from 0 to 255, TIME from 0 to 1000, DURATION from 1 to 1000. A wrong line, or too many: `line N: wrong` on stderr and exit status 2.

::: hint
An array as a stack contains the handlers that were begun: the top one is running. If a new one begins, it is put on top.
:::

::: hint
At each moment: is the top one finished? Then report its end, and take it away. Find the best waiting one. If the stack is empty or the waiting one is more important than the top one: begin. Otherwise, if something has just ended and the stack is not empty: the top one goes on.
:::

::: solution
```c file=ex5.c std=gnu17 input="log 128 0 6\nstop 0 2 2\nbutton 128 3 1\nuart 64 3 2\n"
#include <stdbool.h>
#include <stdio.h>

enum { MOST = 20, NAME = 16 };

struct interrupt {
    char name[NAME];
    int priority;
    int time;
    int left;                                   /* steps to do */
    bool begun;
};

static bool parse(const char *line, struct interrupt *n)
{
    char rest[2] = "";

    *n = (struct interrupt){0};
    return sscanf(line, "%15s %d %d %d %1s", n->name, &n->priority, &n->time, &n->left, rest) == 4
           && n->priority >= 0 && n->priority <= 255 && n->time >= 0 && n->time <= 1000
           && n->left >= 1 && n->left <= 1000;
}

/* The place of the best one that is waiting, or -1. */
static int best_waiting(const struct interrupt *all, int count, int now)
{
    int best = -1;

    for (int i = 0; i < count; i++) {
        if (!all[i].begun && all[i].time <= now
            && (best == -1 || all[i].priority < all[best].priority)) {
            best = i;
        }
    }
    return best;
}

int main(void)
{
    struct interrupt all[MOST];
    int stack[MOST];                            /* the top one is running */
    int depth = 0;
    int deepest = 0;
    int count = 0;
    int finished = 0;
    char line[100];

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &all[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    for (int now = 0; finished < count; now++) {
        bool ended = false;
        int waiting = 0;

        if (depth > 0 && all[stack[depth - 1]].left == 0) {
            printf("%d: %s ends\n", now, all[stack[depth - 1]].name);
            depth--;
            finished++;
            ended = true;
        }
        waiting = best_waiting(all, count, now);
        if (waiting != -1
            && (depth == 0 || all[waiting].priority < all[stack[depth - 1]].priority)) {
            if (depth > 0 && !ended) {
                printf("%d: %s interrupted by %s\n", now, all[stack[depth - 1]].name,
                       all[waiting].name);
            }
            printf("%d: %s begins\n", now, all[waiting].name);
            all[waiting].begun = true;
            stack[depth] = waiting;
            depth++;
            deepest = depth > deepest ? depth : deepest;
        } else if (ended && depth > 0) {
            printf("%d: %s goes on\n", now, all[stack[depth - 1]].name);
        }
        if (depth > 0) {
            all[stack[depth - 1]].left--;
        }
    }
    printf("deepest %d\n", deepest);
    return 0;
}
```

```output for=ex5.c stream=stdout
0: log begins
2: log interrupted by stop
2: stop begins
4: stop ends
4: uart begins
6: uart ends
6: log goes on
10: log ends
10: button begins
11: button ends
deepest 2
```

```output for=ex5.c stream=stdout input="a 10 0 2\nb 10 1 2\n" exit=0
0: a begins
2: a ends
2: b begins
4: b ends
deepest 1
```

```output for=ex5.c input="a 300 0 2\n" exit=2
a 300 0 2
line 1: wrong
```

At time 4, `stop` ends, and `uart` begins directly. The log had no chance to go on in between. This is just the situation for tail-chaining. And `button` has the same priority as the log, so it waits until the log is finished, although it reported at time 3.
:::
:::

## Quiz [Core]

```quiz
Q: Interrupt A has priority 32, B has 96. The handler of B is running, and A reports. What happens?
- [ ] A waits until B is finished :: This would be so if A had a larger or the same number.
- [x] A interrupts B, and B goes on afterwards :: Yes. 32 is smaller, so it is more important.
- [ ] B is broken off, and does not go on :: Its registers are on the stack, so nothing is lost.
why: The smaller number wins, and only a smaller one may cut in.

Q: An interrupt reports five times while interrupts are locked. How many times does its handler run after unlocking?
- [x] once :: Yes. "Pending" is only a yes or no.
- [ ] five times :: For this, the NVIC would need a counter.
- [ ] never, the reports are lost :: One of them is remembered.
why: So do not lock for longer than the time between two reports.

Q: A chip has 3 bits of priority. You write 20 (`0x14`). What does the NVIC use?
- [ ] 20 :: The lower five bits do not exist.
- [ ] 4 :: It is not the lower bits that remain, but the upper ones.
- [x] 0, the most important priority :: Yes. The upper three bits of `0x14` are all 0.
why: Shift levels to the top, or use steps such as 32, 64, 96.

Q: You write 64 to BASEPRI. Which interrupts can still come?
- [ ] those with priority 64 and larger :: These are just the ones that are locked.
- [x] those with priority 0 to 63 :: Yes. The more important ones get through.
- [ ] none :: PRIMASK would do this.
why: The handlers that get through must not touch the protected data.

Q: What does tail-chaining save?
- [ ] the second handler :: Both run completely.
- [ ] the flag in the peripheral :: You still have to delete it yourself.
- [x] loading the registers and saving the same ones again between two handlers :: Yes. About 6 cycles in place of 24.
why: The core does this by itself.
```

::: summary
- The NVIC notes for each interrupt: permitted, priority, pending, active.
- Pending is a note, not a counter. It also remains while an interrupt is forbidden.
- The smaller number is more important. Only a smaller number interrupts a running handler. With equal ones, the lower interrupt number is first.
- Chips have only the upper bits of the priority. Small numbers become 0.
- `BASEPRI` locks from one priority on. The more important ones still come, and must not touch the shared data.
- Two waiting handlers follow each other directly (tail-chaining).

| I want to | I write |
|---|---|
| permit number n | `ISER[n / 32] = 1u << n % 32` |
| forbid it | `ICER[n / 32] = 1u << n % 32` |
| forget an old report | `ICPR[n / 32] = 1u << n % 32` |
| set its priority | `IPR[n] = level << (8 - bits)` |
| report it from the program | `ISPR[n / 32] = 1u << n % 32` |
:::

Now you decide who may cut in. But even the most important handler does not run at once. How long can it take, in the worst case? And what may it do when it finally gets its turn? This is the topic of [Fast and safe handlers](18-02-fast-and-safe-handlers.md).
