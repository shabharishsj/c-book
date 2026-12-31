# Sharing data with interrupts

On the afternoon of 14 August 2003, the operators of a power company in the American state of Ohio were sitting in front of quiet screens. No alarm was ringing. So they believed that all was well.

But outside, one power line after another was failing. The alarm program was not reporting anything any more, because it had been hanging for more than an hour. When the operators noticed it, it was too late. The failure spread from one network to the next, and about 50 million people in the USA and Canada had no electricity.

Why did the alarm program hang? The company that had written it looked for the reason for weeks, in about a million lines of code. It was this:

1. Two parts of the program worked with the same data in memory.
2. Because of a mistake, both could write there at the same time. This was possible only during a tiny gap, a matter of milliseconds.
3. On this afternoon, so many alarms came that it happened. The data were half from the one part and half from the other, so they made no sense.
4. The alarm program worked with these data, and never came out of a loop again.

Before that, the program had run at many customers for years without this mistake ever showing itself. It was a **race condition**: the result depends on who is faster by chance.

An interrupt can come between *any* two instructions of your program. So every microcontroller has such gaps, thousands of them. In this chapter, you learn how to recognise them, how to close them, and how to test them without waiting for years.

::: goals
- Say when data are in danger, and when they are not
- Explain why `volatile` does not help against it
- Choose between five ways of sharing data safely
- Keep locks short, and put one inside another without an accident
- Test a race on the PC, at every possible place
:::

## Volatile is not atomic [Core]

Here, `main` and a handler count in the same variable. It is `volatile`, as it should be. `main` counts 200,000 times, and the handler counts how many times it was called, once in this variable and once in one of its own:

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

```c file=race.c part
#include "say.h"
#include "systick.h"

static volatile uint32_t both;                  /* main and the handler */
static volatile uint32_t only_handler;

void systick(void);
void systick(void)
{
    both++;
    only_handler++;
}

int main(void)
{
    const uint32_t rounds = 200000;

    systick_start(25000);
    for (uint32_t i = 0; i < rounds; i++) {
        both++;                                 /* BROKEN - do not copy */
    }
    SYSTICK_CONTROL = 0;
    say(both == rounds + only_handler ? "nothing is missing\n" : "something is missing\n");
    say_number("handler calls:", only_handler);
    say_number("missing:", rounds + only_handler - both);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build race.c -o race.elf
$ board -kernel race.elf
something is missing
handler calls: 805
missing: 483
```

A large part of what the handler has counted has disappeared. The compiler shows why:

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }" match="ldr[\s\S]*adds[\s\S]*str"
$ build race.c -o race.elf
$ arm-none-eabi-objdump -d race.elf | grep -A 12 '<systick>:' | head -n 5
00000204 <systick>:
 204:	4b03      	ldr	r3, [pc, #12]	@ (214 <systick+0x10>)
 206:	681a      	ldr	r2, [r3, #0]
 208:	3201      	adds	r2, #1
 20a:	601a      	str	r2, [r3, #0]
```

The first `ldr` only fetches the address of `both`. The next three lines are what matters. `both++` consists of three instructions: load the number into a register (`ldr`), add 1 there (`adds`), and store it back (`str`). (These lines are from the handler. In `main`, it is the same.) If the handler comes between loading and storing, this happens:

| Step | Who | `both` in memory | Register of `main` |
|---|---|---|---|
| 1 | `main` loads | 100 | 100 |
| 2 | interrupt: the handler loads 100, and stores 101 | **101** | 100 |
| 3 | `main` adds 1 | 101 | 101 |
| 4 | `main` stores | 101 | 101 |

Two have counted, but it has become only one more. The handler's work was overwritten with an old number.

And `volatile`? It did exactly what it promises: each access to the variable really takes place, in the order of the program. It has never promised that nothing comes in between. An operation that nobody can interrupt is called **atomic** ("that cannot be divided"). You know the word from [Atomics](13-13-atomics.md).

| | `volatile` | atomic |
|---|---|---|
| The compiler does not leave out any access | yes | yes, in practice |
| Nobody comes in between loading and storing | **no** | yes |
| Two variables fit together | **no** | **no** |

The last line is important, too. Even atomic variables do not help if two values belong together, such as seconds and tenths in [Interrupt basics](16-13-interrupt-basics.md).

::: mental-model The shopping list on the fridge
Two people share a list on the fridge. One of them takes a *photo* of it, goes into another room, writes a clean copy with one more line, and hangs it up in place of the old one. If the other one has written "milk" on it in the meantime, the milk is gone.

`volatile` means: always look at the fridge itself, never at a photo from yesterday. That is good, but it does not help here. What helps is a rule: whoever wants to change the list takes it down from the fridge, and hangs it up again when finished. So long, nobody else can write.

**Where this breaks down:** two people can wait for each other. A handler cannot wait for `main`, because `main` stands still while the handler is running. So only `main` can make sure that the handler does not come at all. That is what locking interrupts means.
:::

## When is there a danger at all? [Core]

Not every shared variable is a problem. Ask these questions, one after the other:

```flow alt="Do main and a handler both use the variable? If no: no danger. Does anybody change it? If no: no danger. Does more than one side change it? If yes: protect it. Is it larger than one word, or does it belong to another variable? If yes: protect it. Otherwise volatile is enough."
Do both sides use it? -yes-> Does anybody change it? -yes-> Do both sides change it? -no-> Read in one step? -yes-> `volatile` is enough [good]
Do both sides use it? -no-> no danger [good]
Does anybody change it? -no-> no danger here [good]
Do both sides change it? -yes-> protect it [bad]
Read in one step? -no-> protect it, too [bad]
```

"In one step" means: a single variable with at most 32 bits, at an address that fits (as always, unless you have used `packed`). The Cortex-M3 loads and stores this with one instruction. This is not guaranteed by the C standard, but by the core together with the compiler. The following are *not* in one step:

- `uint64_t`, `double`, and every structure (they are loaded in several pieces);
- two variables that belong together;
- setting a bit in a variable: `flags |= 4` is loading, changing, storing;
- "first look, then act": `if (count > 0) { count--; }`.

"Both sides" can also be two handlers with different priorities. If they have the same priority, they never interrupt each other, and there is no danger between them.

## Five safe ways [Core]

### 1. One writer for each variable

The best lock is the one that you do not need. In [Interrupt basics](16-13-interrupt-basics.md), there were two counters: the handler counted in `happened` how many events there were, and `main` counted in `done` how many it had dealt with. Each side only wrote its own counter, so no change could be lost. The difference between the two is the work that is left. The ring buffer also works in this way: only one side changes `in`, and only the other side changes `out`. See [UART with interrupts](17-09-uart-with-interrupts.md).

So before you lock anything, ask whether the data can be divided up differently.

### 2. A critical section

You know it from [Register hazards](16-04-register-hazards.md): lock, do it, restore. The functions are in `critical.h`:

```c file=locked.c part
#include "critical.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t both;
static volatile uint32_t only_handler;

void systick(void);
void systick(void)
{
    both++;                                     /* main cannot interrupt us */
    only_handler++;
}

int main(void)
{
    const uint32_t rounds = 200000;

    systick_start(25000);
    for (uint32_t i = 0; i < rounds; i++) {
        uint32_t before = critical_begin();

        both++;
        critical_end(before);
    }
    SYSTICK_CONTROL = 0;
    say_number("missing:", rounds + only_handler - both);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build locked.c -o locked.elf
$ board -kernel locked.elf
missing: 0
```

The handler needs no lock here, because `main` can never interrupt it. The rule is: **whoever can be interrupted by the other side has to lock.** If there were a second, more important handler that also changes `both`, then our `systick` could be interrupted by it. So `systick` would need a lock, but the more important one would not.

Why does `critical_begin` return something? Because critical sections may be inside each other. Look at this:

```c
void log_event(int number)
{
    __asm__ volatile ("cpsid i");
    /* ... write into the ring ... */
    __asm__ volatile ("cpsie i");       /* BROKEN: unlocks in any case */
}

void change_settings(void)
{
    __asm__ volatile ("cpsid i");
    first_half();
    log_event(7);                       /* from here on, nothing is locked */
    second_half();
    __asm__ volatile ("cpsie i");
}
```

`log_event` unlocks, although its caller still wants the lock. So `second_half` runs without any protection, and nobody sees it in the text of `change_settings`. With `critical_end(before)`, the inner section restores the state that it has found: locked. Only the outer one unlocks.

### 3. An atomic operation

For *one* variable, C11 has the right tool, in `<stdatomic.h>`. On a Cortex-M3, it needs no lock at all, and so nobody has to wait:

```c file=atomic.c part
#include <stdatomic.h>
#include "say.h"
#include "systick.h"

static _Atomic uint32_t both;
static volatile uint32_t only_handler;
static _Atomic uint32_t flags;

void systick(void);
void systick(void)
{
    atomic_fetch_add(&both, 1);
    atomic_fetch_or(&flags, 1u << 0);           /* bit 0: a tick has come */
    only_handler++;
}

int main(void)
{
    const uint32_t rounds = 200000;
    uint32_t seen = 0;

    systick_start(25000);
    for (uint32_t i = 0; i < rounds; i++) {
        atomic_fetch_add(&both, 1);
        if (atomic_exchange(&flags, 0) & 1u << 0) {     /* fetch all, delete all */
            seen++;
        }
    }
    SYSTICK_CONTROL = 0;
    say_number("missing:", rounds + only_handler - both);
    say(seen > 0 && seen <= only_handler ? "ticks were seen\n" : "strange\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build atomic.c -o atomic.elf
$ board -kernel atomic.elf
missing: 0
ticks were seen
```

`atomic_fetch_or` sets bits, in the same way as `atomic_fetch_add` adds. And `atomic_exchange(&flags, 0)` is a very useful line. In a single step, `main` gets all bits that the handlers have set, and deletes them. With `f = flags; flags = 0;`, a bit that is set in between would be lost.

How does it work without a lock? You have seen the instructions `ldrex` and `strex` in [Register hazards](16-04-register-hazards.md), in the section for later. The core notices if an interrupt has come between `ldrex` (load) and `strex` (store). Then `strex` does not store, and the program tries it again. (The Cortex-M0, a smaller core, does not have these instructions. There, the compiler inserts a call of a library function such as `__atomic_fetch_add_4`. It is not in the usual libraries for chips, so the linker reports an unknown name. In this case, take a critical section.)

### 4. Read again until it fits

Sometimes only the handler writes, but the value is larger than one word. An example is a time in milliseconds with 64 bits. It is stored in two words, `high` and `low`. When `low` overflows, the handler adds 1 to `high`. `main` could read `high` as 0, then the overflow comes, and then `main` reads `low` as 0. It would believe that the time is 0, although it is just over 4 billion.

`main` can avoid this without a lock:

```c file=time64.c part
#include "say.h"
#include "systick.h"

static volatile uint32_t high;                  /* together, a number with 64 bits */
static volatile uint32_t low = 0u - 2000;       /* for the test: low overflows soon */

void systick(void);
void systick(void)
{
    low++;
    if (low == 0) {
        high++;
    }
}

static uint64_t now(void)
{
    uint32_t h = 0;
    uint32_t l = 0;

    do {
        h = high;
        l = low;
    } while (h != high);                        /* it has changed: once more */
    return (uint64_t)h << 32 | l;
}

int main(void)
{
    uint64_t before = 0;
    uint32_t backwards = 0;

    systick_start(100000);
    while (now() < (1ull << 32) + 2000) {
        uint64_t t = now();

        backwards += t < before;
        before = t;
    }
    SYSTICK_CONTROL = 0;
    say_number("time went backwards:", backwards);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build time64.c -o time64.elf
$ board -kernel time64.elf
time went backwards: 0
```

`main` reads `high`, then `low`, and then `high` once more. If `high` has not changed, no overflow has come in between, so `low` belongs to it. Otherwise, it reads everything again. (This works for `main`. A *more important* handler must not read the time in this way: it could interrupt `systick` between its two lines, and nothing would change while it looks.) You know the idea from the [real-time clock](17-06-real-time-clock.md), which one also reads twice.

### 5. Lock only what matters

If only the serial port uses the data, you can forbid only *its* interrupt for a moment, with `nvic_disable` and `nvic_enable`. Or you lock from a certain priority on, with `BASEPRI`. Both are in [The interrupt controller](18-01-the-interrupt-controller.md). More urgent interrupts, such as an emergency stop, are then not affected.

Careful with `nvic_disable`: if the function is called while the interrupt is forbidden anyway, `nvic_enable` at the end permits it by mistake. It is the same trap as with `cpsie i`. And the cure is the same, too: first read in `ISER` whether it was permitted, and switch it on again only then.

| Way | Good for | The price |
|---|---|---|
| one writer each | counters, rings | you have to think about it early |
| critical section | several values, any structure | makes all interrupts late |
| atomic operation | one number, flag bits | only one variable |
| read again | one writer, less important readers | the reader may have to repeat |
| lock only some | if other interrupts are urgent | easy to forget somebody |

## Keep it short [Core]

While interrupts are locked, everybody else waits. You know this from the [previous chapter](18-02-fast-and-safe-handlers.md): the longest lock is part of the latency of *all* interrupts. So only the copying belongs into the critical section, and not the work:

```c
/* bad: calculates and prints while everything is locked */
uint32_t before = critical_begin();
print_report(&measurements);
critical_end(before);

/* good: copy quickly, then take your time */
struct measurements copy;
uint32_t state = critical_begin();
copy = measurements;
critical_end(state);
print_report(&copy);
```

::: tip One sentence for every shared variable
Write behind each shared variable who writes it, who reads it, and what protects it:

`static uint32_t in;    /* written by uart0_receive, read by main: one writer */`

If you cannot complete this sentence, you have found a race. And if the variable is hidden in one file (`static`), with two functions for access, you only have to get the protection right in one place.
:::

::: mistake Adding volatile until it works
**What you see:** a counter is wrong now and then. Somebody adds `volatile`, tries it for an hour, and it seems to be right. Two weeks later, the message comes back from the customer.

**Why:** `volatile` changes the machine code a little, and so the gap has moved. It has become rarer, but it is still there. With races, "I tried it, and it worked" proves nothing.

**How to avoid it:** do not try things out. Find the three steps, draw the table with `main` and the handler, and look for the row in which it goes wrong. Only then repair it. And test it as in the next section.
:::

::: mistake First look, then act
**What you see:** a shop machine has one last bar of chocolate. Two people pay for it at the same moment, one at each of two buttons. Afterwards, the count of bars is suddenly 4,294,967,295. (`count` is unsigned, and this is what 0 - 1 gives.)

**Why:** in `main`, it says `if (count > 0) { count--; }`. Between looking and taking away, a handler (the second button) took the last one. Each of the two lines is right on its own. But the answer to the question was already old when `main` acted on it.

**How to avoid it:** the question *and* the action belong into the same critical section.
:::

## Testing at every place [Core]

In the real device, the interrupt has to hit a gap of a few nanoseconds. You could wait for months. On the PC, you can do better: you let the interrupt come at *every* possible place, one after the other. For this, the function under test gets a small hook between its steps:

```c file=everywhere.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

static int seconds;
static int tenths;

static int place;                       /* the step that we are at */
static int interrupt_at;                /* here, the interrupt comes */
static bool locked;
static bool pending;

static void handler(void)
{
    tenths++;
    if (tenths == 10) {
        tenths = 0;
        seconds++;
    }
}

/* Between two steps. On the chip, this would be an empty macro. */
static void step(void)
{
    if (place == interrupt_at) {
        if (locked) {
            pending = true;             /* it waits until we unlock */
        } else {
            handler();
        }
    }
    place++;
}

static void lock(void)
{
    locked = true;
}

static void unlock(void)
{
    locked = false;
    if (pending) {
        pending = false;
        handler();
    }
}

static int time_open(void)
{
    step();
    int s = seconds;
    step();
    int t = tenths;
    step();
    return s * 10 + t;
}

static int time_locked(void)
{
    step();
    lock();
    step();
    int s = seconds;
    step();
    int t = tenths;
    step();
    unlock();
    step();
    return s * 10 + t;
}

static void examine(const char *name, int (*function)(void), int steps)
{
    int bad = 0;

    for (interrupt_at = 0; interrupt_at < steps; interrupt_at++) {
        int result = 0;

        place = 0;
        seconds = 7;
        tenths = 9;                     /* the most dangerous moment */
        result = function();
        if (result != 79 && result != 80) {
            printf("%s: interrupt at %d gives %d\n", name, interrupt_at, result);
            bad++;
        }
    }
    printf("%s: %d of %d places are bad\n", name, bad, steps);
}

int main(void)
{
    examine("open", time_open, 3);
    examine("locked", time_locked, 5);
    return 0;
}
```

```output for=everywhere.c predict
open: interrupt at 1 gives 70
open: 1 of 3 places are bad
locked: 0 of 5 places are bad
```

Before the interrupt, it is 7.9, and after it 8.0. So 79 and 80 are both right: the function may say what was true before or after. But 70 was *never* true. That is the measure for every such function: **the result must be one that would be possible without any interruption in the middle.**

This program runs in a millisecond, and finds what in the field happens once a year. Two things are important here. Choose the starting values so that the interrupt changes as much as possible (7.9, and not 7.3). And put a hook between *all* steps. A line such as `s++` consists of three of them. So write it as three lines for the test: `int copy = s;`, `copy++;`, `s = copy;`, with a hook between them.

::: in-firmware Which variables does the handler touch?
In a finished project, make a list: for each handler, all variables that it uses, also in the functions that it calls. For each one, look for all other places where it is used. In most projects, there are fewer than thirty. This takes an afternoon, and it is one of the best afternoons that you can spend on a device. Many teams do it before every release.
:::

::: wondering
**Must a variable inside a critical section still be `volatile`?** Usually not. `critical_begin` contains `"memory"` in its assembly line. So the compiler may not keep any values in registers across it. But if you also read the variable outside of it, for example in a waiting loop, it needs `volatile`.

**Why did the program with the mistake work for years?** Because the gap was tiny, and the load was never large enough. The probability of a race grows with the number of events. So it appears on the worst day of all, when the most is happening.

**Can I use a mutex from Part 13?** Not between `main` and a handler. The handler would wait for something that only `main` can give back, and `main` does not run. Between *tasks* of an RTOS, it is possible (Part 19).
:::

## What an interrupt does to ldrex [Deeper]

`ldrex` loads a value, and the core notes: "this program has reserved something". `strex` stores only if the reservation is still there, and says whether it has worked. Each beginning and each end of a handler deletes the reservation. So if a handler came in between, `strex` fails, no matter whether the handler has touched this variable. The loop repeats, now with the new value:

```c
uint32_t add_one(volatile uint32_t *p)
{
    uint32_t value;
    uint32_t failed;

    do {
        __asm__ volatile ("ldrex %0, %1" : "=r" (value) : "Q" (*p));
        value++;
        __asm__ volatile ("strex %0, %2, %1" : "=&r" (failed), "=Q" (*p) : "r" (value));
    } while (failed);
    return value;
}
```

This is, apart from details, what the compiler makes of `atomic_fetch_add`. Can the loop run forever? Only if a handler comes in *every* round, so every few cycles. Then nothing else would work in this device, either.

The price of a critical section with PRIMASK is small as well: about five instructions. So use atomics because they express clearly what is meant, and because nobody has to wait. The speed is hardly a reason.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-03/`.

::: exercise 1 Who counts?
Each string in this program tells a story, letter by letter. `L`, `A` and `S` are the three steps of `main` for `n++`: load, add, store. `I` is an interrupt, whose handler does `n++` completely. What does the program print?

```c file=ex1.c std=gnu17
#include <stdio.h>

static int run(const char *story)
{
    int n = 0;
    int copy = 0;

    for (; *story != '\0'; story++) {
        switch (*story) {
        case 'L':
            copy = n;
            break;
        case 'A':
            copy++;
            break;
        case 'S':
            n = copy;
            break;
        case 'I':
            n++;
            break;
        }
    }
    return n;
}

int main(void)
{
    printf("%d %d %d %d\n", run("ILAS"), run("LIAS"), run("LASILAS"), run("LIIIAS"));
    return 0;
}
```

Then invent a story with exactly three `I` and two times `L`, `A`, `S` that ends with 2.

::: hint
Everything that comes between `L` and `S` is overwritten.
:::

::: solution
```output for=ex1.c
2 1 3 1
```

In the last case, *three* events have disappeared at once. For the second task: at least one round must swallow all three interrupts, for example `LASLIIIAS`: 1 after the first round, then the copy is 1, and the end is 2. `LIIIASLAS` is also right.
:::
:::

::: exercise 2 One lock inside another
Here, `locked` plays the register PRIMASK. Complete `critical_begin` and `critical_end` so that sections may be inside each other. The program should print `1 1 1 0`.

```c file=ex2-start.c std=gnu17 starter
#include <stdio.h>

static unsigned int locked;                     /* 1: no interrupt comes */

static unsigned int critical_begin(void)
{
    locked = 1;                                 /* TODO */
    return 0;
}

static void critical_end(unsigned int before)
{
    (void)before;                               /* TODO */
    locked = 0;
}

static void inner(void)
{
    unsigned int before = critical_begin();

    printf("%u ", locked);
    critical_end(before);
}

int main(void)
{
    unsigned int before = critical_begin();

    printf("%u ", locked);
    inner();
    printf("%u ", locked);
    critical_end(before);
    printf("%u\n", locked);
    return 0;
}
```

::: hint
What must `critical_begin` remember before it changes `locked`?
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdio.h>

static unsigned int locked;                     /* 1: no interrupt comes */

static unsigned int critical_begin(void)
{
    unsigned int before = locked;

    locked = 1;
    return before;
}

static void critical_end(unsigned int before)
{
    locked = before;
}

static void inner(void)
{
    unsigned int before = critical_begin();

    printf("%u ", locked);
    critical_end(before);
}

int main(void)
{
    unsigned int before = critical_begin();

    printf("%u ", locked);
    inner();
    printf("%u ", locked);
    critical_end(before);
    printf("%u\n", locked);
    return 0;
}
```

```output for=ex2.c
1 1 1 0
```

The third number is the important one. In the starter, it is 0: the outer section believes that it is protected, and is not.
:::
:::

::: exercise 3 The last bar of chocolate
The program tests `sell` with an interrupt at each of its places. The handler sells a bar as well. It must never happen that more bars are sold than there are. Repair `sell` with `lock` and `unlock`. Keep the calls of `step`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

static int bars;
static int sold;
static int place;
static int interrupt_at;
static bool locked;
static bool pending;

static void handler(void)
{
    if (bars > 0) {
        bars--;
        sold++;
    }
}

static void step(void)
{
    if (place == interrupt_at) {
        if (locked) {
            pending = true;
        } else {
            handler();
        }
    }
    place++;
}

static void lock(void)
{
    locked = true;
}

static void unlock(void)
{
    locked = false;
    if (pending) {
        pending = false;
        handler();
    }
}

static void sell(void)
{
    step();
    if (bars > 0) {
        step();
        bars--;
        step();
        sold++;
    }
    step();
}

int main(void)
{
    int bad = 0;

    lock();                             /* only so that both are used */
    unlock();
    for (interrupt_at = 0; interrupt_at < 4; interrupt_at++) {
        place = 0;
        bars = 1;
        sold = 0;
        sell();
        printf("interrupt at %d: %d left, %d sold\n", interrupt_at, bars, sold);
        bad += bars != 0 || sold != 1;
    }
    printf("%d bad\n", bad);
    return 0;
}
```

::: hint
The question `bars > 0` belongs into the lock as well.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

static int bars;
static int sold;
static int place;
static int interrupt_at;
static bool locked;
static bool pending;

static void handler(void)
{
    if (bars > 0) {
        bars--;
        sold++;
    }
}

static void step(void)
{
    if (place == interrupt_at) {
        if (locked) {
            pending = true;
        } else {
            handler();
        }
    }
    place++;
}

static void lock(void)
{
    locked = true;
}

static void unlock(void)
{
    locked = false;
    if (pending) {
        pending = false;
        handler();
    }
}

static void sell(void)
{
    step();
    lock();
    if (bars > 0) {
        step();
        bars--;
        step();
        sold++;
    }
    unlock();
    step();
}

int main(void)
{
    int bad = 0;

    for (interrupt_at = 0; interrupt_at < 4; interrupt_at++) {
        place = 0;
        bars = 1;
        sold = 0;
        sell();
        printf("interrupt at %d: %d left, %d sold\n", interrupt_at, bars, sold);
        bad += bars != 0 || sold != 1;
    }
    printf("%d bad\n", bad);
    return 0;
}
```

```output for=ex3.c
interrupt at 0: 0 left, 1 sold
interrupt at 1: 0 left, 1 sold
interrupt at 2: 0 left, 1 sold
interrupt at 3: 0 left, 1 sold
0 bad
```

In the starter, the interrupt at place 1 leads to -1 bars and 2 sold. With the lock, the handler comes after everything is finished, and finds an empty shelf.
:::
:::

::: exercise 4 The list of shared variables
Write `ex4.c`, which checks a list as in the box "Which variables does the handler touch?". Each line of standard input says who accesses which variable, and how: `WHO read VARIABLE` or `WHO write VARIABLE`, with an optional `locked` at the end. For each variable, in the order of the first appearance, print one verdict, the first one in this list that is true:

1. `private`: only one WHO uses it.
2. `never written`: nobody writes it.
3. `one writer`: exactly one WHO writes it.
4. `protected`: all accesses are `locked`.
5. `RACE`

For the lines

```text
main write limit
tick write count
main write count locked
uart write in
main read in
```

the output is:

```text
limit: private
count: RACE
in: one writer
1 race
```

The last line counts the races (`0 races`, `1 race`, `2 races`). The exit status is 1 if there is one, otherwise 0. Names have at most 15 characters. At most 20 variables, and at most 8 different WHO. A wrong line, or too many names: `line N: wrong` on stderr and exit status 2.

::: hint
Give each WHO a number from 0 to 7. For each variable, one bit mask of the users and one of the writers is enough. "Exactly one bit": `mask != 0 && (mask & (mask - 1)) == 0`.
:::

::: solution
```c file=ex4.c std=gnu17 input="main write limit\ntick write count\nmain write count locked\nuart write in\nmain read in\nmain write mode locked\ntick write mode locked\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { VARIABLES = 20, PEOPLE = 8, NAME = 16 };

struct variable {
    char name[NAME];
    unsigned int users;                         /* one bit for each WHO */
    unsigned int writers;
    bool all_locked;
};

/* The place of the name. A new one is added. -1: no more room. */
static int find_person(char people[][NAME], int *count, const char *name)
{
    for (int i = 0; i < *count; i++) {
        if (strcmp(people[i], name) == 0) {
            return i;
        }
    }
    if (*count == PEOPLE) {
        return -1;
    }
    strcpy(people[*count], name);
    (*count)++;
    return *count - 1;
}

static struct variable *find_variable(struct variable *all, int *count, const char *name)
{
    for (int i = 0; i < *count; i++) {
        if (strcmp(all[i].name, name) == 0) {
            return &all[i];
        }
    }
    if (*count == VARIABLES) {
        return NULL;
    }
    all[*count] = (struct variable){.all_locked = true};
    strcpy(all[*count].name, name);
    (*count)++;
    return &all[*count - 1];
}

static bool one_bit(unsigned int mask)
{
    return mask != 0 && (mask & (mask - 1)) == 0;
}

static const char *verdict(const struct variable *v)
{
    return one_bit(v->users)     ? "private"
           : v->writers == 0     ? "never written"
           : one_bit(v->writers) ? "one writer"
           : v->all_locked       ? "protected"
                                 : "RACE";
}

int main(void)
{
    static struct variable all[VARIABLES];
    char people[PEOPLE][NAME];
    char line[100];
    int variables = 0;
    int persons = 0;
    int number = 0;
    int races = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char who[NAME] = "";
        char how[NAME] = "";
        char name[NAME] = "";
        char lock[NAME] = "";
        char rest[2] = "";
        int parts = sscanf(line, "%15s %15s %15s %15s %1s", who, how, name, lock, rest);
        bool writes = strcmp(how, "write") == 0;
        bool ok = (parts == 3 || (parts == 4 && strcmp(lock, "locked") == 0))
                  && (writes || strcmp(how, "read") == 0);
        int person = ok ? find_person(people, &persons, who) : -1;
        struct variable *v = person >= 0 ? find_variable(all, &variables, name) : NULL;

        number++;
        if (v == NULL) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        v->users |= 1u << person;
        v->writers |= writes ? 1u << person : 0u;
        v->all_locked = v->all_locked && parts == 4;
    }
    for (int i = 0; i < variables; i++) {
        const char *text = verdict(&all[i]);

        printf("%s: %s\n", all[i].name, text);
        races += strcmp(text, "RACE") == 0;
    }
    printf("%d race%s\n", races, races == 1 ? "" : "s");
    return races > 0;
}
```

```output for=ex4.c stream=stdout
limit: private
count: RACE
in: one writer
mode: protected
1 race
```

```output for=ex4.c stream=stdout input="main read version\ntick read version\n" exit=0
version: never written
0 races
```

```output for=ex4.c input="main reads x\n" exit=2
main reads x
line 1: wrong
```

The program is stricter than necessary: a handler does not need a lock against `main`. And it does not know whether a variable fits into one word. It is a first look, and does not replace thinking. But it never forgets a line.
:::
:::

::: challenge 5 All possible places
Write `ex5.c`, a tiny machine that finds races. There is one variable `n`, and one register for `main` and one for the handler. Standard input contains the instructions of both, one per line:

- `main load`: the register of `main` becomes `n`. `main add 5`: adds 5 to the register (also negative). `main store`: `n` becomes the register.
- `main lock` and `main unlock`.
- the same with `handler` in front, but without `lock` and `unlock`.

The program begins with the value of `n` from the argument: `./ex5 100`. It tries everything: the interrupt comes before the first instruction of `main` (place 0), after the first one (place 1), and so on, up to after the last one. The handler then runs completely. If interrupts are locked, it runs directly after the next `main unlock`, or at the very end if there is none. Both registers are 0 at the start of each attempt.

For each place, print the final value: `place 0: 102`. At the end, `always 102`, and the exit status is 0. If the values are not all the same: `2 different results` (with the right number), and the exit status is 1.

START and the numbers behind `add` are from -1,000,000 to 1,000,000. At most 50 instructions for each side. Wrong use: `Usage: ex5 START` on stderr and exit status 2. A wrong line, or too many: `line N: wrong` on stderr and 2.

::: hint
Write a function that executes *one* instruction for a register, and use it for both sides. The function for one attempt gets the place, and goes through the program of `main` with a flag "pending".
:::

::: solution
```c file=ex5.c std=gnu17 args="100" input="main load\nmain add 1\nmain store\nhandler load\nhandler add 1\nhandler store\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 50, LARGEST = 1000000 };
enum operation { LOAD, ADD, STORE, LOCK, UNLOCK };

struct instruction {
    enum operation operation;
    long number;
};

struct program {
    struct instruction list[MOST];
    int count;
};

/* The words behind "main" or "handler". */
static bool parse(const char *text, struct instruction *i)
{
    char word[10] = "";
    char rest[2] = "";
    int parts = sscanf(text, "%9s %ld %1s", word, &i->number, rest);

    if (parts == 2 && strcmp(word, "add") == 0) {
        i->operation = ADD;
        return labs(i->number) <= LARGEST;
    }
    if (parts != 1) {
        return false;
    }
    if (strcmp(word, "load") == 0) {
        i->operation = LOAD;
    } else if (strcmp(word, "store") == 0) {
        i->operation = STORE;
    } else if (strcmp(word, "lock") == 0) {
        i->operation = LOCK;
    } else if (strcmp(word, "unlock") == 0) {
        i->operation = UNLOCK;
    } else {
        return false;
    }
    /* "load x" also gives 1 part, but there is something behind it */
    return sscanf(text, "%*s %1s", rest) != 1;
}

static void execute(const struct instruction *i, long *n, long *reg)
{
    if (i->operation == LOAD) {
        *reg = *n;
    } else if (i->operation == ADD) {
        *reg += i->number;
    } else if (i->operation == STORE) {
        *n = *reg;
    }
}

static void run_handler(const struct program *p, long *n)
{
    long reg = 0;

    for (int i = 0; i < p->count; i++) {
        execute(&p->list[i], n, &reg);
    }
}

/* The interrupt comes when main has executed so many instructions. */
static long attempt(const struct program *m, const struct program *h, long n, int place)
{
    long reg = 0;
    bool locked = false;
    bool pending = false;

    for (int i = 0; i <= m->count; i++) {
        if (i == place) {
            pending = true;
        }
        if (pending && (!locked || i == m->count)) {
            run_handler(h, &n);
            pending = false;
        }
        if (i < m->count) {
            execute(&m->list[i], &n, &reg);
            if (m->list[i].operation == LOCK) {
                locked = true;
            } else if (m->list[i].operation == UNLOCK) {
                locked = false;
            }
        }
    }
    return n;
}

int main(int argc, char *argv[])
{
    static struct program m;
    static struct program h;
    long results[MOST + 1];
    char *end = NULL;
    long start = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    char line[100];
    int number = 0;
    int different = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || labs(start) > LARGEST) {
        fprintf(stderr, "Usage: ex5 START\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        bool is_main = strncmp(line, "main ", 5) == 0;
        bool is_handler = strncmp(line, "handler ", 8) == 0;
        struct program *p = is_main ? &m : &h;
        struct instruction i = {0};

        number++;
        if ((!is_main && !is_handler) || p->count == MOST
            || !parse(line + (is_main ? 5 : 8), &i)
            || (is_handler && (i.operation == LOCK || i.operation == UNLOCK))) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        p->list[p->count] = i;
        p->count++;
    }
    for (int place = 0; place <= m.count; place++) {
        bool known = false;

        results[place] = attempt(&m, &h, start, place);
        printf("place %d: %ld\n", place, results[place]);
        for (int i = 0; i < place; i++) {
            known = known || results[i] == results[place];
        }
        different += !known;
    }
    if (different == 1) {
        printf("always %ld\n", results[0]);
        return 0;
    }
    printf("%d different results\n", different);
    return 1;
}
```

```output for=ex5.c stream=stdout
place 0: 102
place 1: 101
place 2: 101
place 3: 102
2 different results
```

```output for=ex5.c stream=stdout args="100" input="main lock\nmain load\nmain add 1\nmain store\nmain unlock\nhandler load\nhandler add 1\nhandler store\n" exit=0
place 0: 102
place 1: 102
place 2: 102
place 3: 102
place 4: 102
place 5: 102
always 102
```

```output for=ex5.c args="100" input="handler lock\n" exit=2
handler lock
line 1: wrong
```

```output for=ex5.c args="x" input="" exit=2
Usage: ex5 START
```

Try a program in which the order matters without any mistake, for example when `main` stores a new value, and the handler doubles it. Then there are two different results, and both can be right. "Different" is therefore a reason to think, and not yet a proof of a race.
:::
:::

## Quiz [Core]

```quiz
Q: `static volatile uint32_t n;` The handler does `n++`, and `main` does `n++`, too. What is right?
- [ ] It is safe, because `n` is `volatile` :: This only makes sure that each access takes place.
- [x] Now and then, a step of the handler is lost :: Yes. It can come between loading and storing in `main`.
- [ ] It is safe, because `uint32_t` is read in one step :: Reading is. But `n++` is three steps.
why: `volatile` is not atomic.

Q: Only the handler writes `static volatile uint32_t ms;`, and `main` only reads it. What is needed on a Cortex-M3?
- [x] nothing more :: Yes. One writer, and the reading is a single instruction.
- [ ] a critical section around each reading :: This would do no harm, but it is not necessary.
- [ ] an atomic exchange :: `main` does not want to change anything.
why: With `uint64_t`, it would be different.

Q: Why does `critical_end` get the state from before, and does not simply unlock?
- [ ] It is faster :: The difference is hardly measurable.
- [ ] The core demands it :: `cpsie i` is allowed at any time.
- [x] so that an inner section does not end the lock of the outer one :: Yes.
why: Whoever locks does not know who has called them.

Q: `f = flags; flags = 0;` in `main`, and handlers set bits in `flags`. What is better?
- [ ] `flags = 0; f = flags;` :: Then `f` is always 0.
- [x] `f = atomic_exchange(&flags, 0);` :: Yes. Reading and deleting in one step.
- [ ] `volatile` in front of `f` :: `f` belongs to `main` alone.
why: A bit that is set between the two lines would be deleted without anybody having seen it.

Q: A handler with priority 64 and one with priority 32 share a structure. `main` does not use it. Who needs a lock?
- [ ] nobody, handlers do not disturb each other :: They do if their priorities are different.
- [ ] the one with priority 32 :: The other one cannot interrupt it.
- [x] the one with priority 64 :: Yes. It can be interrupted by the more important one.
why: The one that can be interrupted must protect itself.
```

::: summary
- A race: the result depends on the moment at which the interrupt comes. It appears most easily under heavy load.
- `volatile` guarantees accesses, not indivisible operations. `n++` is loading, adding, storing.
- Safe ways: one writer, critical section, atomic operation, reading again, locking only some.
- `critical_begin` remembers the state, `critical_end` restores it.
- Lock only for copying. Question and action belong into the same lock.
- Test on the PC with an interrupt at every place. Each result must also be possible without an interruption in the middle.

| Shared | Enough |
|---|---|
| one number up to 32 bits, one writer | `volatile` |
| counter with two writers, flag bits | atomic operation |
| structure, two values, everything else | critical section and a copy |
| time with 64 bits, only the handler writes, `main` reads | read again |
:::

So far, there were two sides, `main` and the handler, and both ran on the same core. But a DMA controller also writes into the memory, and it does not stop for any critical section. Then even the *order* of two writes becomes a question. This is the topic of [Barriers, DMA and cache](18-04-barriers-dma-and-cache.md).
