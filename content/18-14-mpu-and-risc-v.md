# MPU and RISC-V

This program contains three mistakes that you know from this book. It reads through a `NULL` pointer. It changes a table that is meant to be constant. And it jumps into an array, as an attacker would do who has smuggled in machine code as "data". What happens on the chip?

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

```c file=three.c part
#include "say.h"

struct sensor {
    uint32_t value;
};

static struct sensor *volatile found;                   /* NULL */
static uint32_t limits[8] __attribute__((aligned(32))) = {10, 20, 30};
static uint16_t message[2] = {0x4770, 0x4770};          /* "bx lr": return at once */

int main(void)
{
    struct sensor *s = found;
    void (*volatile jump)(void) = (void (*)(void))((uint32_t)message | 1);

    say_hex("read through NULL:", s->value);            /* BROKEN - do not copy */
    limits[0] = 99;
    say_number("the limit is now", limits[0]);
    jump();
    say("the received data have been executed\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build three.c -o three.elf
$ board -kernel three.elf
read through NULL: 0x20005000
the limit is now 99
the received data have been executed
```

(`0x20005000` is the first word of the vector table, the start of the stack. You know this from the [previous chapter](18-13-decoding-a-hardfault.md). `bx lr` is the instruction with which a function returns.)

All three went through without a word. The chip has obeyed, as always. But it contains a unit that can say "no" to each of the three. Up to now, nobody has given it any rules.

::: goals
- Say what the MPU can do, and what it cannot
- Set up an area with an address, a size and permissions
- Lock a part of the program into its own memory
- Know the usual uses in small devices
- Name what is different on a chip with a RISC-V core
:::

## Rules for areas of memory [Core]

The **MPU** (*memory protection unit*) sits between the core and the memory. With each single access, it looks into a small table: does this address belong to an area with a rule? Is this access allowed? If not, it stops the access *before* anything is changed, and the core triggers the fault MemManage.

The table has 8 places on most Cortex-M3. Each one describes a **region**:

| Property | Possible values |
|---|---|
| where it begins | an address |
| how large it is | 32 bytes, 64, 128 ... up to 4 GB: always a power of two |
| who may do what | for privileged and unprivileged code separately: nothing, read, read and write |
| may code be executed there? | yes or no (*execute never*, XN) |
| may it be cached? | for chips with a [cache](18-04-barriers-dma-and-cache.md) |

It costs no time. The check runs beside the access, in the hardware.

::: mental-model The caretaker with eight keys
A large building has a caretaker with a list of eight lines at most: "Room 12: only for staff. Archive: read, but take nothing away. Cellar: nobody." At every door, he looks at the list, and he is infinitely fast.

The lines have numbers from 0 to 7. If a room is on the list twice, the line with the larger number counts. And if somebody tries a forbidden door, the caretaker does not write a note for tomorrow. He sounds the alarm at once, and he knows who it was, and which door.

**Where this breaks down:** a caretaker knows the people. The MPU only knows two kinds: privileged and not. If two parts of the program should be protected from each other, somebody has to exchange the list each time when the other one gets its turn. An RTOS does this.
:::

Do not confuse it with the *MMU* of a PC. That one can *move* addresses: each program believes that it has the whole memory for itself (see [Virtual memory and cache](07-08-virtual-memory-and-cache.md)). The MPU moves nothing. An address remains the same address. It only permits or forbids.

### The registers

| Register | Address | Meaning |
|---|---|---|
| `CTRL` | `0xE000ED94` | bit 0: on. Bit 2: where there is no rule, privileged code may do everything as before |
| `RNR` | `0xE000ED98` | the number of the region that is being described |
| `RBAR` | `0xE000ED9C` | its address. It must be divisible by its size |
| `RASR` | `0xE000EDA0` | bit 0: on. Bits 1 to 5: size. Bits 24 to 26: permissions. Bit 28: never execute |

(`FAULT_SWITCHES` in the code below is not part of the MPU. It is the register from [Privilege and two stacks](18-08-privilege-and-two-stacks.md) that switches on the separate faults.)

The size is stored in an unusual way: the number n in bits 1 to 5 stands for 2 to the power of n + 1 bytes. So 32 bytes are 4, and 1024 bytes are 9. We put all of this behind a border:

```c file=mpu.h
#ifndef MPU_H
#define MPU_H

#include <stdbool.h>
#include <stdint.h>

/* MPU_X_Y: X is for privileged code, Y for unprivileged code. ALL means read and
   write. Executing is decided separately. The numbers come from the manual. */
enum mpu_access {
    MPU_NOTHING = 0,
    MPU_ALL_NOTHING = 1,
    MPU_ALL_READ = 2,
    MPU_ALL_ALL = 3,
    MPU_READ_NOTHING = 5,
    MPU_READ_READ = 6
};

/* Describes region 0 to 7. If two overlap, the larger number counts.
   size: a power of two, at least 32. begin: divisible by size.
   false: this is not possible, and nothing was changed. */
bool mpu_region(unsigned int number, uint32_t begin, uint32_t size, enum mpu_access access,
                bool execute);

/* From now on, the rules hold. Where there is none, privileged code may do everything. */
void mpu_start(void);

#endif
```

```c file=mpu.c std=gnu17 part
#include "mpu.h"

#define MPU_CTRL (*(volatile uint32_t *)0xE000ED94)
#define MPU_RNR  (*(volatile uint32_t *)0xE000ED98)
#define MPU_RBAR (*(volatile uint32_t *)0xE000ED9C)
#define MPU_RASR (*(volatile uint32_t *)0xE000EDA0)
#define FAULT_SWITCHES (*(volatile uint32_t *)0xE000ED24)

enum { REGIONS = 8, SMALLEST = 32 };
enum { ON = 1u << 0, DEFAULT_FOR_PRIVILEGED = 1u << 2 };
enum { NEVER_EXECUTE = 1u << 28 };
enum { NORMAL_MEMORY = 1u << 17 };              /* may be cached (no matter on an M3) */

bool mpu_region(unsigned int number, uint32_t begin, uint32_t size, enum mpu_access access,
                bool execute)
{
    uint32_t n = 4;                             /* 2 to the power of 4 + 1 is 32 */

    if (number >= REGIONS || size < SMALLEST || (size & (size - 1)) != 0 || begin % size != 0) {
        return false;
    }
    while (size >> (n + 1) != 1) {
        n++;
    }
    MPU_RNR = number;
    MPU_RBAR = begin;
    MPU_RASR = (execute ? 0u : NEVER_EXECUTE) | (uint32_t)access << 24 | NORMAL_MEMORY | n << 1
               | ON;
    return true;
}

void mpu_start(void)
{
    FAULT_SWITCHES |= 1u << 16;                 /* MemManage as a fault of its own */
    MPU_CTRL = DEFAULT_FOR_PRIVILEGED | ON;
    __asm__ volatile ("dsb\n\tisb" : : : "memory");
}
```

## Three rules against three mistakes [Core]

Now the program from the beginning gets its rules. After each fault, the device would restart. So we try out one mistake at a time, and choose it with `-DMISTAKE=`:

```c file=rules.c part
#include "mpu.h"
#include "say.h"

struct sensor {
    uint32_t value;
};

static struct sensor *volatile found;                   /* NULL */
static uint32_t limits[8] __attribute__((aligned(32))) = {10, 20, 30};
static uint16_t message[2] = {0x4770, 0x4770};

/* Takes the place of the one in say.c. */
void fault(void);
void fault(void)
{
    uint32_t reason = *(volatile uint32_t *)0xE000ED28;

    if (reason & 1u << 7) {
        say_hex("STOPPED at address", *(volatile uint32_t *)0xE000ED34);
    } else if (reason & 1u << 0) {
        say("STOPPED: no code may be executed there\n");
    } else {
        say_hex("another fault", reason);
    }
    stop();
}

int main(void)
{
    struct sensor *s = found;
    void (*volatile jump)(void) = (void (*)(void))((uint32_t)message | 1);
    bool ok = mpu_region(0, 0x20000000, 32 * 1024, MPU_ALL_NOTHING, false)      /* the RAM */
              && mpu_region(1, 0x00000000, 32, MPU_NOTHING, false)              /* NULL */
              && mpu_region(2, (uint32_t)limits, 32, MPU_READ_NOTHING, false);

    say(ok ? "rules are set\n" : "impossible rules\n");
    mpu_start();
    say_number("reading the limits is allowed:", limits[1]);
    if (MISTAKE == 1) {
        say_hex("read through NULL:", s->value);
    } else if (MISTAKE == 2) {
        limits[0] = 99;
    } else {
        jump();
    }
    say("nobody gets here\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }; sed -i 's/^void fault(void)$/void old_fault(void)/' say.c"
$ for m in 1 2 3; do build -DMISTAKE=$m rules.c mpu.c -o rules.elf; board -kernel rules.elf; done
rules are set
reading the limits is allowed: 20
STOPPED at address 0x00000000
rules are set
reading the limits is allowed: 20
STOPPED at address 0x20000020
rules are set
reading the limits is allowed: 20
STOPPED: no code may be executed there
```

Go through the three regions once more:

- **Region 0: the whole RAM,** readable and writable for privileged code, but *never execute*. With this one rule, a whole class of attacks is stopped. In them, the attacker sends machine code as data, and then brings the program to jump into it.
- **Region 1: the first 32 bytes.** Nobody may read or write there. So every access through `NULL` is noticed. (The core still finds its vector table there, because the MPU does not check it when it fetches the addresses of handlers. And if a structure is larger than 32 bytes, its later members lie behind the guard. Then take a larger region.)
- **Region 2: the limits,** a small area in the middle of region 0. The larger number wins, so they are only readable here. A useful pattern: fill the settings at the start, then lock them.

And notice *when* the alarm comes. In [Decoding a HardFault](18-13-decoding-a-hardfault.md), a text had destroyed a pointer, and the crash came much later, somewhere else. Here, the program stops at the wrong access itself. `pc` now shows the culprit, and no longer the victim.

::: mistake The region that is shifted
**What you see:** you protect 1024 bytes from `0x20000200` on. But the rule covers another area, or does not work at all.

**Why:** a region with 1024 bytes must begin at a multiple of 1024. `0x20000200` is only a multiple of 512. The manual does not say what happens otherwise. Many chips silently ignore the lower bits of the address, and take `0x20000000` here. You cannot rely on it.

**How to avoid it:** check it in the function, as in `mpu_region`. Let the linker place the variables, with `aligned(1024)`, or with `ALIGN` in the linker script. And after setting up, *test* each rule once with a forbidden access.
:::

## Locking a part of the program in [Core]

In [Privilege and two stacks](18-08-privilege-and-two-stacks.md), the display had lost its privileges. Since then, it could no longer switch off SysTick. But it could still overwrite every variable of the motor control. Now we complete the protection. The display gets exactly three areas, and nothing else:

1. the flash: read and execute,
2. its own data, including its stack: read and write,
3. the serial port, because it prints something with it.

```layers alt="What the display may do: the serial port read and write, the motor's variables nothing, its own 1024 bytes read and write, the flash read and execute. Everything else is forbidden."
**Serial port** | `0x40004000` | read, write
**Other registers** | no region | **forbidden**
**Variables of the motor** | no region | **forbidden**
**Stack and screen of the display** | 1024 bytes of RAM | read, write
**Flash** | from `0x00000000` on | read, execute
```


```c file=locked.c part
#include "mpu.h"
#include "say.h"

enum { ROOM = 1024, STACK_WORDS = 160 };

/* Everything that belongs to the display: 1024 bytes, at a multiple of 1024. */
static struct {
    uint32_t stack[STACK_WORDS];
    char screen[ROOM - STACK_WORDS * 4];
} display __attribute__((aligned(1024)));

_Static_assert(sizeof display == ROOM, "must fill the region exactly");

static volatile uint32_t motor_speed = 1500;

void fault(void);
void fault(void)
{
    uint32_t reason = *(volatile uint32_t *)0xE000ED28;

    if (reason & 1u << 7) {
        uint32_t address = *(volatile uint32_t *)0xE000ED34;

        say(address == (uint32_t)&motor_speed ? "STOPPED: hands off the motor\n"
                                              : "STOPPED somewhere else\n");
    }
    say_number("the motor is still running at", motor_speed);
    stop();
}

/* Runs without privileges, on its own stack. */
__attribute__((noinline)) static void draw(void)
{
    display.screen[0] = 'A';
    say("display: my own memory is allowed\n");
    motor_speed = 0;                            /* BROKEN: a wrong write */
    say("nobody gets here\n");
}

__attribute__((naked, noinline)) static void run_locked(uint32_t *top, void (*function)(void))
{
    __asm__ volatile ("msr psp, r0\n\t"
                      "movs r0, #3\n\t"         /* second stack, no privileges */
                      "msr control, r0\n\t"
                      "isb\n\t"
                      "bx r1");
    (void)top;
    (void)function;
}

int main(void)
{
    bool ok = mpu_region(0, 0x00000000, 64 * 1024, MPU_READ_READ, true)
              && mpu_region(1, (uint32_t)&display, ROOM, MPU_ALL_ALL, false)
              && mpu_region(2, 0x40004000, 4096, MPU_ALL_ALL, false);

    say(ok ? "rules are set\n" : "impossible rules\n");
    mpu_start();
    run_locked(display.stack + STACK_WORDS, draw);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }; sed -i 's/^void fault(void)$/void old_fault(void)/' say.c"
$ build locked.c mpu.c -o locked.elf
$ board -kernel locked.elf
rules are set
display: my own memory is allowed
STOPPED: hands off the motor
the motor is still running at 1500
```

The write has not taken place. The motor keeps its speed. For unprivileged code, everything is forbidden that no region permits. (In `run_locked`, `r0` contains the first parameter, `top`, and `r1` the second one, `function`. It never returns here. In a real system, the display would ask with an `svc` for the control to be given back.)

Its stack lies at the *beginning* of the area on purpose. If it overflows, it leaves the region at the lower end, and the MPU reports it. This is how an RTOS with memory protection guards each task.

::: tip Which rules are worth it at once?
Even without unprivileged code, a few rules at the start cost nothing and find many mistakes:
1. The RAM is never executed.
2. The first bytes of the memory are forbidden (`NULL`).
3. 32 bytes at the lower end of the stack are forbidden: a **guard** that notices an overflow. (A function with a large local array moves the stack pointer down by the whole array at once. If it then writes only at the lower end of the array, it has jumped over a small strip. So take a larger one in this case. And the fault handler needs a stack that is still usable, as in [Memory without malloc](18-09-memory-without-malloc.md).)

Switch them on during development. If one day a fault appears, be glad: the mistake was there before, only silent.
:::

::: in-firmware What the MPU does not do
It checks only what the *core* does. A [DMA](17-13-dma.md) controller goes past it. So if unprivileged code may use the DMA, it can write anywhere. Its registers therefore belong to the privileged side.

And it does not protect from a mistake within one's own area. If the display destroys its own data, this is allowed. It limits the damage, but does not prevent it.
:::

## The other core: RISC-V [Core]

All chips in this part had a core from Arm. But there is a second family that you meet more and more often: **RISC-V** (say "risk five"). For example, the popular ESP32-C3 has such a core. What you have learned remains valid. The *words* are different, and some details are important.

::: fun-fact A project for one summer
In May 2010, at the University of California in Berkeley, Professor Krste Asanović and two of his students, Yunsup Lee and Andrew Waterman, were looking for a processor for their research. They wanted to change it, and publish the results.

The usual ones did not fit. They were very complicated, and one was not allowed simply to build and share one's own version of them. So the three decided to design an instruction set of their own, small and clean. They planned three months for it, one summer.

It took a few years longer. But they gave it away for free: everybody may build a chip that understands these instructions, without asking or paying anybody. No other widely used instruction set for processors offered this at the time in the same way. Today, a foundation with members in many countries takes care of it, and the cores are in billions of chips, often hidden in other devices. The V stands for "five", because it was the fifth processor design with simple instructions (RISC) in Berkeley.
:::

| Topic | Cortex-M | RISC-V (small microcontroller) |
|---|---|---|
| Who makes the core? | Arm, everybody else buys it | everybody may build one, so there are many different ones |
| Registers | `r0` to `r15` | `x0` to `x31`. `x0` is always 0. Small versions have only 16 |
| Beginning of a handler | the core saves eight registers | the core saves **nothing**. The compiler has to do it: `__attribute__((interrupt))` is necessary here |
| Which handler? | vector table with addresses | depends on the chip: one common function for everything, or a table with *jump instructions* |
| Cause and place | `CFSR`, frame on the stack | the registers `mcause`, `mepc` and `mtval` |
| Interrupt controller | NVIC, always the same | several kinds, depending on the maker (PLIC, CLIC and others) |
| Priorities | the smaller number wins | with PLIC and CLIC, the **larger** number wins |
| Locking interrupts | PRIMASK, `cpsid i` | a bit (MIE) in the register `mstatus` |
| System call | `svc` | `ecall` |
| Privileges | privileged, unprivileged | *machine mode*, *user mode* (larger ones also have *supervisor mode*) |
| Memory protection | MPU, larger number wins | PMP, the **smaller** number wins |
| Barriers | `dmb`, `dsb`, `isb` | `fence`, `fence.i` |
| Timer in the core | SysTick | `mtime` and `mtimecmp`: counts up, with 64 bits |
| Division by 0 | 0, or a fault if switched on | never a fault: the result is -1 (all bits 1) |
| Unaligned access | mostly works on an M3 | depends on the chip: works, is slow, or a fault |

You need not learn these names. The table is for the day on which you have such a chip in front of you, and search its manual for the counterpart of something you know.

(NOT TESTED: this table comes from the specifications. There is no RISC-V compiler on the computer on which the examples of this book run.)

What does this mean for your program? Look at which files know anything about the right column:

- **Startup code, linker script, interrupt controller, critical sections, fault handler:** they have to be written anew. If they are in a few files behind a border, this is a manageable task.
- **Drivers for peripherals:** they depend on the maker, not on the core. With another chip, they have to be changed in any case.
- **Everything above it:** state machines, filters, CRC, queues, your thermostat. Nothing has to be changed. In standard C, it does not matter which core is below.

This is the best reason for the [layers](18-07-driver-layers.md) from this part. And for all the places where this book said "implementation-defined": when moving to another core, exactly these are the places at which something can change.

::: mistake The handler without the attribute
**What you see:** a program was moved from a Cortex-M to a RISC-V chip. It runs, but now and then, a calculation in `main` is wrong. It happens more often the more interrupts there are.

**Why:** on a Cortex-M, a handler is a normal C function, because the core itself saves the registers. On RISC-V, it does not. Without `__attribute__((interrupt))`, the compiler treats it like a normal function, and overwrites registers that `main` is just using.

**How to avoid it:** use the macros of the maker for handlers. If there are none, write the attribute. (Some makers have changed their core so that it saves the registers itself. Then one needs *another* attribute. So here, too: read the manual.)
:::

::: wondering
**Which of the two should I learn?** The one that is in the chip on your desk. Whoever has understood interrupts, registers and startup code on one of them needs a few days for the other, not months.

**Does my chip have an MPU at all?** Read the register `TYPE` (`0xE000ED90`). Bits 8 to 15 contain the number of regions. 0 means: there is none. On the Cortex-M3 and M4, nearly all makers have built it in, on the M0 nobody (the M0+ can have one).

**Why always powers of two?** So that the hardware can compare addresses with a mask, without calculating. The newer cores (Cortex-M23, M33 and others) have a different MPU, which works with a beginning and an end in steps of 32 bytes. There, the registers are different, too, and overlapping regions are not allowed.
:::

## Eight pieces of one region [Deeper]

A region from 256 bytes on is divided into eight equal pieces, the *subregions*. For each one, there is a bit in `RASR` (bits 8 to 15) that switches this piece off. So one can cover areas that are not a power of two. For 6 kilobytes, take a region of 8, and switch off the last two pieces of 1 kilobyte each.

In the pieces that are switched off, the rule of the next lower region counts, or, if there is none, the default.

For the cache, there are three more bits: C (*cacheable*), B (*bufferable*) and S (*shareable*). With them, one marks the area for DMA buffers as "not through the cache", as promised in [Barriers, DMA and cache](18-04-barriers-dma-and-cache.md). The usual setting for this is TEX = 1, C = 0, B = 0 (bits 19 to 21, 17 and 16). Our `mpu_region` always sets C. On our chip without a cache, this has no effect. For a DMA buffer on a Cortex-M7, it would be wrong, and the function would need one more parameter.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-14/`.

::: exercise 1 Which rule counts?
This program imitates the MPU. What does it print?

```c file=ex1.c std=gnu17
#include <stdint.h>
#include <stdio.h>

struct region {
    uint32_t begin;
    uint32_t size;
    const char *rule;
};

static const struct region regions[] = {
    {0x20000000, 0x8000, "read and write"},
    {0x20001000, 0x1000, "read only"},
    {0x20001800, 0x0100, "nothing"}
};

static const char *rule_for(uint32_t address)
{
    const char *rule = "no rule";

    for (int i = 0; i < 3; i++) {
        if (address - regions[i].begin < regions[i].size) {
            rule = regions[i].rule;
        }
    }
    return rule;
}

int main(void)
{
    printf("%s\n", rule_for(0x20000FFF));
    printf("%s\n", rule_for(0x20001000));
    printf("%s\n", rule_for(0x200018FF));
    printf("%s\n", rule_for(0x20001900));
    printf("%s\n", rule_for(0x20008000));
    return 0;
}
```

How would you have to change `rule_for` so that it imitates the PMP of RISC-V, with the smallest number winning?

::: hint
The loop goes on after a match, so the last one counts.
:::

::: solution
```output for=ex1.c
read and write
read only
nothing
read only
no rule
```

For the PMP, return at the first match: `return regions[i].rule;` inside the `if`. Then the first region would hide both of the others, and one would have to enter them in the opposite order. When moving to another core, such things are easily overlooked. (The comparison `address - begin < size` also excludes smaller addresses: the difference becomes a very large number.)
:::
:::

::: exercise 2 The number for the size
Complete `size_code`. It returns the number n for the register, with 2 to the power of n + 1 = size. If the size is not a power of two, or is below 32: 0.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static unsigned int size_code(uint32_t size)
{
    /* TODO */
    return size;
}

int main(void)
{
    const uint32_t sizes[] = {32, 1024, 65536, 16, 1000, 0, 0x80000000};

    for (size_t i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
        printf("%u ", size_code(sizes[i]));
    }
    printf("\n");
    return 0;
}
```

::: hint
Count how often you can halve the size until 1 is left. That is n + 1.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static unsigned int size_code(uint32_t size)
{
    unsigned int halved = 0;

    if (size < 32 || (size & (size - 1)) != 0) {
        return 0;
    }
    while (size > 1) {
        size /= 2;
        halved++;
    }
    return halved - 1;
}

int main(void)
{
    const uint32_t sizes[] = {32, 1024, 65536, 16, 1000, 0, 0x80000000};

    for (size_t i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
        printf("%u ", size_code(sizes[i]));
    }
    printf("\n");
    return 0;
}
```

```output for=ex2.c
4 9 15 0 0 0 30
```

With GCC, `__builtin_ctz(size) - 1` does the same in one instruction. (`ctz` counts the zeros at the lower end.)
:::
:::

::: exercise 3 The protection with a hole
`cover` should find the smallest region that contains the whole buffer. It must be a power of two, at least 32, and begin at a multiple of its size. But for the second buffer, the end is not covered. Repair `cover`.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

struct region {
    uint32_t begin;
    uint32_t size;
};

static struct region cover(uint32_t address, uint32_t bytes)
{
    uint32_t size = 32;

    while (size < bytes) {
        size *= 2;
    }
    return (struct region){address / size * size, size};
}

static void show(uint32_t address, uint32_t bytes)
{
    struct region r = cover(address, bytes);

    printf("%x to %x: %s\n", (unsigned)r.begin, (unsigned)(r.begin + r.size),
           r.begin <= address && address + bytes <= r.begin + r.size ? "covered" : "HOLE");
}

int main(void)
{
    show(0x20000000, 100);
    show(0x20000060, 100);
    show(0x200003F0, 32);
    return 0;
}
```

::: hint
It is not enough that the size is large enough. The end of the buffer must lie within the region as well. Which condition belongs into the `while`?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

struct region {
    uint32_t begin;
    uint32_t size;
};

static struct region cover(uint32_t address, uint32_t bytes)
{
    uint32_t size = 32;

    while (address / size * size + size < address + bytes) {
        size *= 2;
    }
    return (struct region){address / size * size, size};
}

static void show(uint32_t address, uint32_t bytes)
{
    struct region r = cover(address, bytes);

    printf("%x to %x: %s\n", (unsigned)r.begin, (unsigned)(r.begin + r.size),
           r.begin <= address && address + bytes <= r.begin + r.size ? "covered" : "HOLE");
}

int main(void)
{
    show(0x20000000, 100);
    show(0x20000060, 100);
    show(0x200003F0, 32);
    return 0;
}
```

```output for=ex3.c
20000000 to 20000080: covered
20000000 to 20000100: covered
20000000 to 20000800: covered
```

Look at the last line. 32 bytes that lie across a border need a region of 2048 bytes, because every smaller one begins at the wrong place. So do not search for the region afterwards. Place the buffer correctly from the beginning, with `aligned`.
:::
:::

::: exercise 4 Allowed or not?
Write `ex4.c`, a complete little MPU. Standard input contains lines of two kinds, in any order:

- `region BEGIN SIZE PRIVILEGED USER`: the next region (the first one is number 0). BEGIN is hexadecimal with `0x`, SIZE decimal. PRIVILEGED and USER are the permissions: `none`, `r`, `rw`, `rx` or `rwx`.
- `access WHO WHAT ADDRESS`: WHO is `privileged` or `user`, WHAT is `r`, `w` or `x`, ADDRESS is hexadecimal with `0x`.

The rules: the region with the largest number that contains the address decides, with the regions that have been described up to this line. If there is none, privileged code may do everything, and user code nothing.

For each access, print `user w 0x20000010: ok` or `user w 0x20000010: FAULT (region 1)`, or `FAULT (no region)`. Write the address in the way in which it was given. At the end: `2 faults`.

At most 8 regions. SIZE is a power of two from 32 to 1,073,741,824, and BEGIN a multiple of it. Words have at most 11 characters. A wrong line, or too many regions: `line N: wrong` on stderr and exit status 2. The exit status is otherwise 1 if there was a fault, and 0 if not.

::: hint
Permission `rx` contains the letter `r` and the letter `x`. So `strchr(permission, what)` answers the question. It also works for `none`, because this word contains none of the three letters.
:::

::: solution
```c file=ex4.c std=gnu17 input="region 0x0 65536 rx rx\nregion 0x20000000 32768 rw none\nregion 0x20000400 1024 rw rw\naccess user x 0x100\naccess user w 0x20000410\naccess user w 0x20000010\naccess privileged x 0x20000010\naccess user r 0x40004000\naccess privileged w 0x40004000\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { REGIONS = 8, WORD = 12 };

struct region {
    unsigned int begin;
    unsigned int size;
    char privileged[WORD];
    char user[WORD];
};

static bool parse_address(const char *word, unsigned int *address)
{
    char rest[2] = "";

    return strncmp(word, "0x", 2) == 0 && strlen(word) <= 10
           && sscanf(word + 2, "%8x%1s", address, rest) == 1;
}

static bool is_permission(const char *word)
{
    static const char *const words[] = {"none", "r", "rw", "rx", "rwx"};

    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (strcmp(word, words[i]) == 0) {
            return true;
        }
    }
    return false;
}

static bool parse_region(const char *line, struct region *r)
{
    char begin[WORD] = "";
    char rest[2] = "";

    return sscanf(line, "region %11s %u %11s %11s %1s", begin, &r->size, r->privileged, r->user,
                  rest) == 4
           && parse_address(begin, &r->begin) && r->size >= 32 && r->size <= 1u << 30
           && (r->size & (r->size - 1)) == 0 && r->begin % r->size == 0
           && is_permission(r->privileged) && is_permission(r->user);
}

/* The number of the region that decides, or -1. */
static int find(const struct region *regions, int count, unsigned int address)
{
    for (int i = count - 1; i >= 0; i--) {
        if (address - regions[i].begin < regions[i].size) {
            return i;
        }
    }
    return -1;
}

int main(void)
{
    struct region regions[REGIONS];
    char line[120];
    int count = 0;
    int number = 0;
    int faults = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct region r = {0};
        char who[WORD] = "";
        char what[WORD] = "";
        char word[WORD] = "";
        char rest[2] = "";
        unsigned int address = 0;

        number++;
        if (count < REGIONS && parse_region(line, &r)) {
            regions[count] = r;
            count++;
            continue;
        }

        bool ok = sscanf(line, "access %11s %11s %11s %1s", who, what, word, rest) == 3
                  && parse_address(word, &address) && strlen(what) == 1
                  && strchr("rwx", what[0]) != NULL;
        bool user = strcmp(who, "user") == 0;

        if (!ok || (!user && strcmp(who, "privileged") != 0)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        int i = find(regions, count, address);
        bool allowed = !user;

        if (i != -1) {
            const char *permission = user ? regions[i].user : regions[i].privileged;

            allowed = strchr(permission, what[0]) != NULL;
        }
        printf("%s %s %s: ", who, what, word);
        if (allowed) {
            printf("ok\n");
        } else if (i == -1) {
            printf("FAULT (no region)\n");
            faults++;
        } else {
            printf("FAULT (region %d)\n", i);
            faults++;
        }
    }
    printf("%d faults\n", faults);
    return faults > 0;
}
```

```output for=ex4.c stream=stdout
user x 0x100: ok
user w 0x20000410: ok
user w 0x20000010: FAULT (region 1)
privileged x 0x20000010: FAULT (region 1)
user r 0x40004000: FAULT (no region)
privileged w 0x40004000: ok
3 faults
```

```output for=ex4.c stream=stdout input="access privileged x 0x100\n" exit=0
privileged x 0x100: ok
0 faults
```

```output for=ex4.c input="region 0x20000200 1024 rw rw\n" exit=2
region 0x20000200 1024 rw rw
line 1: wrong
```

With such a program, you can check a plan for the regions before the first line of it runs on the chip. For each part of the device, write down a few accesses that must work, and a few that must not.
:::
:::

::: challenge 5 As few regions as possible
Write `ex5.c`. `./ex5 BEGIN END` (both hexadecimal with `0x`) divides the area from BEGIN up to END (END no longer belongs to it) into as few regions as possible, so that they cover *exactly* this area. Each one is a power of two of at least 32 bytes, and begins at a multiple of its size.

Print them from the front, and then the number: for `./ex5 0x20000000 0x20001800`:

```text
0x20000000 4096
0x20001000 2048
2 regions
```

If there are more than 8, print the first 8, and then `too many: 9` (with the right number) and exit status 1. Otherwise 0.

BEGIN and END must be multiples of 32, BEGIN smaller than END, and both have at most 8 digits behind the `0x`. Otherwise, and with wrong use: `Usage: ex5 BEGIN END` on stderr and exit status 2.

::: hint
At each place, take the largest region that begins there correctly *and* does not go beyond the end. Then go on behind it.
:::

::: hint
Double the size as long as `begin % (2 * size) == 0` and `2 * size <= end - begin`. With `unsigned long long`, nothing can overflow, also with BEGIN = 0.
:::

::: solution
```c file=ex5.c std=gnu17 args="0x20000000 0x20001800"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { SMALLEST = 32, REGIONS = 8 };

static bool parse(const char *word, unsigned long long *value)
{
    char rest[2] = "";
    unsigned int n = 0;
    bool ok = strncmp(word, "0x", 2) == 0 && strlen(word) <= 10
              && sscanf(word + 2, "%8x%1s", &n, rest) == 1;

    *value = n;
    return ok && n % SMALLEST == 0;
}

int main(int argc, char *argv[])
{
    unsigned long long begin = 0;
    unsigned long long end = 0;
    int count = 0;

    if (argc != 3 || !parse(argv[1], &begin) || !parse(argv[2], &end) || begin >= end) {
        fprintf(stderr, "Usage: ex5 BEGIN END\n");
        return 2;
    }
    while (begin < end) {
        unsigned long long size = SMALLEST;

        while (begin % (2 * size) == 0 && 2 * size <= end - begin) {
            size *= 2;
        }
        count++;
        if (count <= REGIONS) {
            printf("0x%08llx %llu\n", begin, size);
        }
        begin += size;
    }
    if (count > REGIONS) {
        printf("too many: %d\n", count);
        return 1;
    }
    printf("%d regions\n", count);
    return 0;
}
```

```output for=ex5.c
0x20000000 4096
0x20001000 2048
2 regions
```

```output for=ex5.c args="0x20000020 0x20000fe0" exit=1
0x20000020 32
0x20000040 64
0x20000080 128
0x20000100 256
0x20000200 512
0x20000400 1024
0x20000800 1024
0x20000c00 512
too many: 12
```

```output for=ex5.c args="0x20000001 0x20001000" exit=2
Usage: ex5 BEGIN END
```

An area that begins or ends at a crooked address quickly eats up all eight regions. So plan the memory in blocks that begin and end at round addresses, and give the plan to the linker script.
:::
:::

## Quiz [Core]

```quiz
Q: What happens to the memory when the MPU forbids a write?
- [ ] The value is written, and then a fault comes :: The check comes first.
- [x] nothing: the write is stopped before it takes place :: Yes. So the data are undamaged.
- [ ] The value becomes 0 :: The MPU never changes data.
why: This is the difference to a crash that comes later.

Q: Regions 1 and 4 both contain the address. Which rule counts on a Cortex-M3?
- [ ] the stricter one :: The strictness does not matter.
- [ ] region 1 :: This would be so with the PMP of RISC-V.
- [x] region 4 :: Yes. The larger number wins.
why: So first the large areas, then the exceptions.

Q: Can a region with 4096 bytes begin at `0x20000800`?
- [x] no, only at a multiple of 4096 :: Yes. `0x800` is 2048.
- [ ] yes, at every multiple of 32 :: This is only enough for a region with 32 bytes.
- [ ] yes, if the RAM is large enough :: The alignment has nothing to do with this.
why: The address must be divisible by the size.

Q: You move a program from a Cortex-M to RISC-V. Which part needs the most attention?
- [ ] the state machines :: They are pure C.
- [x] interrupt handlers and everything around them :: Yes. The core does not save any registers there, for example.
- [ ] the CRC :: It gives the same result everywhere.
why: The core shows itself only at the lowest edge of the program.

Q: What can the MPU not prevent?
- [ ] that `NULL` is read :: A region at the beginning of the memory does this.
- [ ] that code is executed from the RAM :: This is what XN is for.
- [x] that a DMA controller writes to a wrong place :: Yes. It checks only the accesses of the core.
why: The DMA goes past the caretaker.
```

::: summary
- The MPU checks each access of the core against up to 8 regions, without costing time. A forbidden access does not take place, and triggers MemManage.
- Region: size a power of two from 32 bytes on, beginning at a multiple of its size. The larger number wins.
- Useful at once: RAM never executable, `NULL` forbidden, a guard below the stack, settings only readable.
- Together with unprivileged code, a part of the program can be locked into its own memory.
- RISC-V: other names, other details. Above all: the core saves no registers for a handler, and larger priority numbers win.
- What is above your border runs on both without a change.

| Rule | Against |
|---|---|
| XN for the RAM | smuggled-in code |
| nothing at address 0 | `NULL` pointers |
| strip below the stack | overflow |
| read only | wrong writes into settings |
| region per task | one part destroys another |
:::

With this, you have all building blocks of Part 18: order among interrupts, safe data, state machines, layers, and nets for the case that something goes wrong all the same. In the [wrap-up](18-99-wrap-up.md), they all go into your thermostat.
