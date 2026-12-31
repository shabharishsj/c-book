# Register hazards

A machine has a motor and a warning lamp. Both hang on the same port, the motor on bit 0, the lamp on bit 1. The main program controls the motor. The lamp blinks by itself: a timer calls a small function regularly, an *interrupt*, and this function changes over the lamp.

```c
/* in the main loop */                  /* in the interrupt */
PORT_OUT &= ~MOTOR;                     PORT_OUT ^= LAMP;
```

Two lines, each of them right. Neither touches the bit of the other one. The machine runs in the test for weeks. Then a customer reports: about once a day, the lamp misses a beat. Nobody pays attention to that.

In the next version, the machine gets a button for the emergency stop. When somebody presses it, another interrupt comes, once, and switches off the motor: `PORT_OUT &= ~MOTOR;`. And the lamp is now switched by the main loop. It is the same mistake, only with exchanged roles. Now it is no longer a lamp that misses a beat once a day. It is a motor that goes on running, although somebody has pressed the button.

Both lines are still right. What is wrong is that there are *two* of them.

::: goals
- Say which three steps are hidden in `|=`, and what can happen between them
- Protect a change against interrupts
- Use set and clear registers, and say why they exist
- Treat flags that one deletes by writing a 1
- Recognise registers that change when they are read
:::

## Three steps, and a gap [Core]

`PORT_OUT ^= LAMP;` looks like one action. In [Threads](13-11-threads.md), you saw that it consists of three: **read, change, write back** (*read-modify-write*). The core has no instruction that changes a bit in memory directly.

An **interrupt** can come between any two instructions. The core stops the main program, executes a certain function, and then goes on where it stopped. (How to set this up comes in [Interrupt basics](16-13-interrupt-basics.md). Here, we only use it.) What if it comes exactly in the gap?

| Step | Main program | Interrupt | `PORT_OUT` |
|---|---|---|---|
| 1 | reads `01`: motor on, lamp off | | `01` |
| 2 | | reads `01`, writes `11`: lamp on | `11` |
| 3 | deletes bit 0 in *its* copy: `00` | | `11` |
| 4 | writes `00` | | `00` |

The main program has written back an old copy. The change of the interrupt is lost, as if it had never happened. Nobody has made a mistake in calculating, and there is no error message.

::: mental-model Two people and one whiteboard
Two people use the same whiteboard. The first one takes a photo of it, goes to the desk, and thinks about what should be changed. Then this person comes back, wipes the *whole* board, and writes down everything as on the photo, with the change. In the meantime, the second one had added a line. It is not on the photo, and so it disappears.

**Where this breaks down:** two people would notice each other. An interrupt and the main program know nothing about each other, and the main program does not even notice that it was interrupted.
:::

### Seeing it happen

Is this only theory? The following program runs on the emulated Cortex-M3. A variable plays the port. The timer of the core interrupts the main program 2000 times, and inverts bit 1 each time. The main program inverts bit 0 all the time. After each change, it checks whether bit 1 is as it should be. (The timer counts down from the number in LOAD to 0, and begins again. The 7 in CONTROL sets three bits: on, with interrupt, and with the clock of the core.)

```c file=race.c part
#include "say.h"

#define SYSTICK_CONTROL (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD (*(volatile uint32_t *)0xE000E014)

enum { MOTOR = 1u << 0, LAMP = 1u << 1, TICKS = 2000 };

static volatile uint32_t port;
static volatile uint32_t wanted;                /* how the lamp should be */
static volatile uint32_t ticks;

void systick(void)                              /* called by the timer */
{
    port ^= LAMP;
    wanted ^= LAMP;
    ticks++;
}

int main(void)
{
    uint32_t lost = 0;

    SYSTICK_LOAD = 10007 - 1;                   /* every 10,007 clock cycles */
    SYSTICK_CONTROL = 7;                        /* on, with interrupt */
    while (ticks < TICKS) {
        port ^= MOTOR;                          /* read, change, write back */

        __asm__ volatile ("cpsid i");           /* no interrupts: check in peace */
        if (((port ^ wanted) & LAMP) != 0) {
            lost++;
            wanted ^= LAMP;
        }
        __asm__ volatile ("cpsie i");
    }
    SYSTICK_CONTROL = 0;
    say_number("lost:", lost);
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
__attribute__((weak)) void systick(void)
{
    /* the program can bring its own */
}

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
    (const void *)fault, (const void *)fault,   /* after a wrong access */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    (const void *)systick                       /* place 15: the timer */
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

```console needs="qemu-system-arm" timeout=60 setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -O2 -ffreestanding -nostdlib -T chip.ld startup.c say.c race.c -o race.elf; alias board='qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting'; shopt -s expand_aliases"
$ board -kernel race.elf
lost: 0
$ board -icount shift=5 -kernel race.elf
lost: 749
$ board -icount shift=3 -kernel race.elf
lost: 0
```

(`board` is an abbreviation here for the long QEMU command from the last chapters.)

Three times the same program, and three results. What is different?

- **The first time**, QEMU works in its usual way. For more speed, it executes a whole block of instructions at once, and only looks for interrupts *between* these blocks. Reading, changing and writing are in the same block here. So the interrupt never falls into the gap.
- **The second time**, QEMU counts every single instruction, and the timer strikes exactly when its time is over, as on a real chip. (`shift=5` means: an instruction takes 2⁵ = 32 nanoseconds.) Now the interrupt also falls into the gap, and hundreds of changes are lost.
- **The third time** is the same, only with a chip that is four times as fast: 8 nanoseconds per instruction. Now the interrupt always comes at a different, harmless place in the loop. The mistake has disappeared, although not a single letter of the program has changed.

Remember this: **the emulator had hidden the mistake, and a faster clock hid it, too.** A test that passes only proves that the mistake did not show itself this time.

## Three ways out [Core]

### 1. Lock out the interrupt for a moment

The core has a small register of its own, PRIMASK. If it is 1, no interrupts come. `cpsid i` sets it to 1, so: no interrupts now. `cpsie i` sets it to 0, and permits them again. `mrs` reads such a register of the core, and `msr` writes it. If the three steps stand between them, nobody can interrupt. Such a section is called a **critical section**:

```c file=critical.h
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

```c
uint32_t before = critical_begin();

PORT_OUT &= ~MOTOR;
critical_end(before);
```

Why not simply `cpsid` and `cpsie`? Suppose a function with a critical section is called by another function that has already locked the interrupts. A simple `cpsie` at the end would open them again, in the middle of the critical section of the caller. So one remembers how it was, and restores exactly that.

Keep such sections very short. As long as they last, the chip does not hear anything: no byte from the serial port, no tick of the timer.

### 2. Registers for setting and deleting

The makers of chips know this problem, and have built in a better way. Many ports have three registers for the same bits:

| Register | Writing a 1 | Writing a 0 |
|---|---|---|
| OUT | makes the bit 1 | makes the bit 0 |
| SET | makes the bit 1 | does nothing |
| CLEAR | makes the bit 0 | does nothing |

```c
PORT_CLEAR = MOTOR;             /* the motor is off. Nothing else has changed */
PORT_SET = LAMP;                /* the lamp is on */
```

No reading, no calculating, one single write. There is no gap in which somebody could come. The hardware itself changes only the bits at which there is a 1. That is why there is a simple `=` here, and *not* `|=`. (`|=` would first read the register, and with SET, nobody knows what one gets then.) If your chip has such registers, always use them. They are safer *and* faster. With the family STM32, the two are combined in one register with 32 bits, called BSRR, for 16 pins: a 1 in bit 0 sets pin 0, and a 1 in bit 16 deletes pin 0.

### 3. Divide up the responsibility

The simplest way is often the best one: only *one* place in the program writes the register. The interrupt does not switch the lamp, but only sets a variable, `lamp_wanted = true;`, and the main loop does the rest. (For an emergency stop, this would be too slow. There, SET and CLEAR are right.) Or the lamp gets a port of its own when the board is designed. Where nobody shares, nothing can collide.

```flow alt="Do both the main program and an interrupt change the register? If no, a simple change is enough. If yes, does the chip have set and clear registers? If yes, use them. If no, use a short critical section."
Do two places change it? -no-> a simple change is enough [good]
Do two places change it? -yes-> Are there SET and CLEAR? -yes-> use them [good]
Are there SET and CLEAR? -no-> a short critical section [good]
```

```quiz
Q: Why does one write `PORT_SET = LAMP;` and not `PORT_SET |= LAMP;`?
- [ ] Both are the same :: The second one reads first, and this is unnecessary and dangerous.
- [x] The register changes only the bits with a 1 anyway :: Yes. With `|=`, the gap would be back, and reading may even give nonsense.
- [ ] `|=` is not permitted with `volatile` :: It is permitted.
why: Set and clear registers exist exactly so that one does not have to read.
```

## Flags: deleting by writing a 1 [Core]

Peripherals report events with single bits, called **flags**: "a byte has arrived", "the time is over", "there was an error". The hardware sets them. The program looks at them, deals with them, and then deletes them, so that the next event can be recognised.

How does one delete a flag? With many registers, by writing a **1** into it. In the manual, this is called *write 1 to clear*, abbreviated `w1c` or `rc_w1` (*read, clear by writing 1*). This sounds upside down at first. But it solves the same problem as above: writing a 0 does nothing. So one can delete a single flag, without touching the others, and without a gap.

Let us try it with a real timer of the board:

```c file=flag.c part
#include "say.h"

#define TIMER_CONTROL (*(volatile uint32_t *)0x40000000)
#define TIMER_VALUE (*(volatile uint32_t *)0x40000004)
#define TIMER_RELOAD (*(volatile uint32_t *)0x40000008)
#define TIMER_FLAG (*(volatile uint32_t *)0x4000000C)

int main(void)
{
    TIMER_RELOAD = 2500000;                     /* 100 ms at 25 MHz */
    TIMER_VALUE = 2500000;
    TIMER_CONTROL = 1u << 0 | 1u << 3;          /* on, and report the end */
    say_hex("at the start ", TIMER_FLAG);
    while (TIMER_FLAG == 0) {
        /* wait until it has counted down to 0 */
    }
    TIMER_CONTROL = 0;
    say_hex("time is over ", TIMER_FLAG);
    TIMER_FLAG = 0;
    say_hex("after = 0    ", TIMER_FLAG);
    TIMER_FLAG = 1;
    say_hex("after = 1    ", TIMER_FLAG);
    return 0;
}
```

```console needs="qemu-system-arm" setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -O2 -ffreestanding -nostdlib -T chip.ld startup.c say.c flag.c -o flag.elf; alias board='qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting'; shopt -s expand_aliases"
$ board -kernel flag.elf
at the start  0x00000000
time is over  0x00000001
after = 0     0x00000001
after = 1     0x00000000
```

Writing 0 has no effect. Writing 1 makes a 0 out of the 1. This is certainly not a memory cell.

::: mistake One flag too many
A register contains three flags: bit 0 "byte received", bit 1 "sent", bit 2 "error". You have dealt with the byte, and want to delete this flag:

```c
FLAGS |= RECEIVED;              /* wrong! */
FLAGS = RECEIVED;               /* right */
```

**What you see:** sometimes, an error report or the end of sending gets lost, always when two things happen at nearly the same time.

**Why:** `|=` first reads. If "error" is just set as well, this is `101`. Then `101 | 001` is still `101`, and this number is written back. So there are ones at *two* places, and both flags are deleted. Nobody has ever seen the error.

**How to avoid it:** with `w1c` registers, always a simple `=`, with exactly the flags that you have dealt with. This is the opposite of the rule for normal registers! `FLAGS &= ~RECEIVED` is even worse: with `101`, it writes `100`. So it deletes the error, and leaves the flag that it was meant to delete.
:::

In the PC simulation, one can see it step by step. `hazard.h` offers a small port with all these kinds of registers. (You will use it in the exercises.)

```c file=hazard.h
#ifndef HAZARD_H
#define HAZARD_H

#include <stdint.h>

enum reg {
    OUT,                /* read and write */
    SET,                /* only write: ones set bits in OUT */
    CLEAR,              /* only write: ones delete bits in OUT */
    FLAGS,              /* write 1 to clear */
    DATA                /* reading takes out the oldest byte */
};

/* Flags */
enum { RECEIVED = 1u << 0, SENT = 1u << 1, ERROR = 1u << 2 };

void reg_write(enum reg r, uint32_t value);
uint32_t reg_read(enum reg r);

/* ---- what the outside world does ---- */

void device_sets_flags(uint32_t flags);
void device_sends_byte(uint8_t byte);           /* also sets RECEIVED */

/* f is called once, directly after the next reg_read. This is the worst
   moment: in the gap. While interrupts are locked, it has to wait. */
void interrupt_in_the_gap(void (*f)(void));
void interrupts_off(void);
void interrupts_on(void);

#endif
```

```c file=hazard.c std=gnu17 part hidden
#include <stdbool.h>
#include <stddef.h>
#include "hazard.h"

enum { BYTES = 16 };

static uint32_t out;
static uint32_t flags;
static uint8_t bytes[BYTES];
static unsigned int bytes_in;
static unsigned int bytes_out;
static void (*waiting)(void);
static bool locked;
static bool pending;

static void run_interrupt(void)
{
    void (*f)(void) = waiting;

    waiting = NULL;
    pending = false;
    if (f != NULL) {
        f();
    }
}

void reg_write(enum reg r, uint32_t value)
{
    switch (r) {
    case OUT:
        out = value;
        break;
    case SET:
        out |= value;
        break;
    case CLEAR:
        out &= ~value;
        break;
    case FLAGS:
        flags &= ~value;
        break;
    case DATA:
        break;
    }
}

uint32_t reg_read(enum reg r)
{
    uint32_t value = 0;

    if (r == OUT) {
        value = out;
    } else if (r == FLAGS) {
        value = flags;
    } else if (r == DATA && bytes_in != bytes_out) {
        value = bytes[bytes_out % BYTES];
        bytes_out++;
    }
    if (waiting != NULL) {
        if (locked) {
            pending = true;
        } else {
            run_interrupt();
        }
    }
    return value;
}

void device_sets_flags(uint32_t new_flags)
{
    flags |= new_flags;
}

void device_sends_byte(uint8_t byte)
{
    if (bytes_in - bytes_out < BYTES) {
        bytes[bytes_in % BYTES] = byte;
        bytes_in++;
    }
    flags |= RECEIVED;
}

void interrupt_in_the_gap(void (*f)(void))
{
    waiting = f;
}

void interrupts_off(void)
{
    locked = true;
}

void interrupts_on(void)
{
    locked = false;
    if (pending) {
        run_interrupt();
    }
}
```

```c file=toomany.c std=gnu17 with="hazard.c"
#include <stdio.h>
#include "hazard.h"

int main(void)
{
    device_sets_flags(RECEIVED | ERROR);
    reg_write(FLAGS, reg_read(FLAGS) | RECEIVED);       /* FLAGS |= RECEIVED */
    printf("with |=  %u: the error has disappeared\n", (unsigned)reg_read(FLAGS));

    device_sets_flags(RECEIVED | ERROR);
    reg_write(FLAGS, RECEIVED);                         /* FLAGS = RECEIVED */
    printf("with =   %u: the error is still there\n", (unsigned)reg_read(FLAGS));
    return 0;
}
```

```output for=toomany.c
with |=  0: the error has disappeared
with =   4: the error is still there
```

### Delete first, or deal with it first?

Suppose a new byte arrives while you are dealing with the old one. If you delete the flag *afterwards*, you also delete the report about the new byte, which nobody has seen. So, as a rule: **first delete the flag, then deal with the event.** In the worst case, you look once too often, and find nothing. This is better than looking once too rarely.

## Registers that change when they are read [Core]

With variables, reading is harmless. With registers, it can have an effect:

- **The data register of a serial port:** each reading takes the oldest byte out. Reading twice delivers two *different* bytes.
- **Flags that are deleted by reading:** in the manual, they have the letters `rc_r` (*read, clear by read*). Whoever looks at them twice sees them only once.
- **Counters** go on running. Two readings in one line, such as `if (COUNTER > 10 && COUNTER < 20)`, see two different values.

So for all registers: **read once into a variable, and then only use the variable.**

```c
uint32_t flags = FLAGS;                 /* look only once */

FLAGS = flags;                          /* delete exactly those that we have seen */
if (flags & ERROR) { ... }
if (flags & RECEIVED) { ... }
```

The second line is a well-known pattern: write back what one has read. All flags that were seen are deleted. One that came in the meantime is 0 in the copy, and therefore remains. And whatever happens after this line sets its flag again.

::: mistake The debugger reads along
**What you see:** without the debugger, everything works. As soon as you look at the registers of the serial port with it, bytes are missing.

**Why:** the window of the debugger reads all registers of the peripheral again and again in order to show them, also the data register. So the debugger has taken the bytes away from your program.

**How to avoid it:** do not keep the window for such peripherals open. Copy the values into variables in the program, and look at these.
:::

::: tip Write it beside the register
Give each register in the header a short comment with its letters from the manual: `/* rw */`, `/* r */`, `/* w1c */`, `/* reading takes out */`. This costs five minutes, and saves days. In code reviews, `|=` with a `w1c` register is then noticed at once.
:::

::: wondering Do the variables that I share with an interrupt have the same problem?
Yes, exactly the same. `counter++` in the main program and in an interrupt loses steps, `volatile` or not. For registers, the hardware offers help (SET, CLEAR). For variables, there remain the critical section and, on a Cortex-M3, the atomics from [Atomics](13-13-atomics.md). More about this in Part 18.
:::

## Without locking: LDREX and STREX [Deeper]

The Cortex-M3 has two special instructions, with which one can notice the gap instead of preventing it. `ldrex` reads, and marks the address. `strex` writes, but only if nobody has interfered in the meantime. It reports whether it has worked: 0 in the result register (below, `r2`) means yes. If not, one begins again. C uses them for `atomic_fetch_or` and its relatives:

```c file=atomic.c part
#include <stdatomic.h>
#include <stdint.h>

void set_bits(_Atomic uint32_t *word, uint32_t bits)
{
    atomic_fetch_or_explicit(word, bits, memory_order_relaxed);
}
```

```console
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - atomic.c | sed -n '/^set_bits:/,/bx/p' | grep -v '@'
set_bits:
.L2:
	ldrex	r3, [r0]
	orrs	r3, r3, r1
	strex	r2, r3, [r0]
	cmp	r2, #0
	bne	.L2
	bx	lr
```

Read, change, write with a condition, and jump back if it has failed. Interrupts remain permitted the whole time. But this is meant for variables in the RAM. With registers of peripherals, it does not work on many chips, or has no defined effect. So there: SET and CLEAR.

## When the flag comes back [Expert]

- **The flag is deleted, and the interrupt comes a second time.** Writes to slow peripherals first go into a small buffer (*write buffer*). If the interrupt function ends directly after deleting the flag, the core may still see the old state, and calls the function again. Remedy: read the register back once after deleting, or use the instruction `dsb`, which waits until all writes have arrived. Better still, delete the flag at the beginning.
- **Mixed registers:** the worst ones contain normal bits *and* `w1c` flags in the same register. Then `reg |= ENABLE` also deletes all flags that are just set. One has to write the flags as 0 on purpose: `reg = (reg & ~ALL_FLAGS) | ENABLE;`. Such places deserve a comment.
- **Locked registers:** some settings (watchdog, clock, flash) can only be changed after one has written a certain key into another register, such as `0x1ACCE551` with peripherals from Arm. (Read it as "access".) This protects against programs that write to random addresses because of a mistake.
- **Order between two registers:** `volatile` keeps the order in the code. The Cortex-M3 also keeps the order for the area of the peripherals. But two peripherals on different buses can still take effect in a different order.
- **`PRIMASK` locks nearly everything.** With another register of the core, `BASEPRI`, one can lock only the less important interrupts, and let the most urgent ones through. Real-time operating systems do this.

## Exercises [Core]

For the exercises, copy `hazard.h` and `hazard.c` from `code/16-04-register-hazards/`. Compile with `gcc -std=gnu17 ex1.c hazard.c -o ex1`.

::: exercise 1 What is left?
What does this program print? For each line, write down OUT in binary, and pay attention to the moment of the interrupt.

```c file=ex1.c std=gnu17 with="hazard.c"
#include <stdio.h>
#include "hazard.h"

static void on_interrupt(void)
{
    reg_write(SET, 8);
}

int main(void)
{
    reg_write(OUT, 1);
    reg_write(SET, 4);
    reg_write(CLEAR, 1);
    printf("%u\n", (unsigned)reg_read(OUT));

    interrupt_in_the_gap(on_interrupt);
    reg_write(OUT, reg_read(OUT) | 2);          /* OUT |= 2 */
    printf("%u\n", (unsigned)reg_read(OUT));

    interrupt_in_the_gap(on_interrupt);
    reg_write(SET, 1);
    printf("%u\n", (unsigned)reg_read(OUT));
    printf("%u\n", (unsigned)reg_read(OUT));
    return 0;
}
```

::: hint
The interrupt comes directly after the *next* `reg_read`, no matter in which line this one stands. The value that was read is already on its way.
:::

::: solution
```output for=ex1.c
4
6
7
15
```

- 1, then 5, then 4.
- `reg_read` returns 4. Then the interrupt makes 12 out of it. But now 4 | 2 = 6 is written. The 8 is lost.
- `SET` does not read, so the interrupt does not come yet. OUT becomes 7. The first `printf` reads 7, and only then does the interrupt come. The second one reads 15.
:::
:::

::: exercise 2 A safe change
Complete `change_bits`. It deletes the bits in `clear`, and sets the bits in `set`, in the register OUT. No change of an interrupt may be lost. Do it with a critical section, because for this exercise, SET and CLEAR do not exist. Interrupts must be permitted again afterwards.

```c file=ex2-start.c std=gnu17 starter with="hazard.c"
#include <stdio.h>
#include "hazard.h"

static void change_bits(uint32_t clear, uint32_t set)
{
    /* TODO */
    (void)clear;
    (void)set;
}

static void on_interrupt(void)
{
    reg_write(OUT, reg_read(OUT) | 0x80);
}

int main(void)
{
    reg_write(OUT, 0x0F);
    interrupt_in_the_gap(on_interrupt);
    change_bits(0x03, 0x10);
    printf("0x%02X\n", (unsigned)reg_read(OUT));
    return 0;
}
```

::: hint
Which steps belong between `interrupts_off` and `interrupts_on`? All three.
:::

::: solution
```c file=ex2.c std=gnu17 with="hazard.c"
#include <stdio.h>
#include "hazard.h"

static void change_bits(uint32_t clear, uint32_t set)
{
    interrupts_off();
    reg_write(OUT, (reg_read(OUT) & ~clear) | set);
    interrupts_on();
}

static void on_interrupt(void)
{
    reg_write(OUT, reg_read(OUT) | 0x80);
}

int main(void)
{
    reg_write(OUT, 0x0F);
    interrupt_in_the_gap(on_interrupt);
    change_bits(0x03, 0x10);
    printf("0x%02X\n", (unsigned)reg_read(OUT));
    return 0;
}
```

```output for=ex2.c
0x9C
```

0x0F without 0x03 is 0x0C, with 0x10 it is 0x1C, and the interrupt adds the 0x80. It was held back, and came directly after `interrupts_on`. Without the critical section, 0x1C would be the result.
:::
:::

::: exercise 3 The lost error
The device reports a byte and, directly afterwards, an error. The program should print both. But the error is never reported. Find the mistake, and repair it.

```c file=ex3-start.c std=gnu17 starter with="hazard.c"
#include <stdio.h>
#include "hazard.h"

static void look(void)
{
    if (reg_read(FLAGS) & RECEIVED) {
        printf("byte %u\n", (unsigned)reg_read(DATA));
        reg_write(FLAGS, reg_read(FLAGS) | RECEIVED);
    }
    if (reg_read(FLAGS) & ERROR) {
        printf("error\n");
        reg_write(FLAGS, reg_read(FLAGS) | ERROR);
    }
}

int main(void)
{
    device_sends_byte(65);
    device_sets_flags(ERROR);
    look();
    printf("flags left: %u\n", (unsigned)reg_read(FLAGS));
    return 0;
}
```

::: hint
FLAGS is a register of the kind "write 1 to clear".
:::

::: solution
```c file=ex3.c std=gnu17 with="hazard.c"
#include <stdio.h>
#include "hazard.h"

static void look(void)
{
    uint32_t flags = reg_read(FLAGS);           /* look only once */

    reg_write(FLAGS, flags);                    /* delete what we have seen */
    if (flags & RECEIVED) {
        printf("byte %u\n", (unsigned)reg_read(DATA));
    }
    if (flags & ERROR) {
        printf("error\n");
    }
}

int main(void)
{
    device_sends_byte(65);
    device_sets_flags(ERROR);
    look();
    printf("flags left: %u\n", (unsigned)reg_read(FLAGS));
    return 0;
}
```

```output for=ex3.c
byte 65
error
flags left: 0
```

It would be enough to replace both `|` by a simple `reg_write(FLAGS, RECEIVED)`. But the solution with one look is better: every flag is dealt with exactly once, and those that come in the meantime remain for the next time.
:::
:::

::: exercise 4 A receiver that loses nothing
Write `ex4.c` with a function `void receive(void)`. It is called when RECEIVED may be set. It fetches *all* waiting bytes from DATA, and prints each one as a character. The problem: the flag only says "at least one byte", and DATA returns 0 if nothing is there. (So here, no byte with the value 0 is ever sent.) And a further byte can arrive at any time, also in the middle of `receive`. If a byte is still lying there after `receive`, its flag must be set, so that the next call finds it.

Begin with this:

```c file=ex4-start.c std=gnu17 starter with="hazard.c"
#include <stdio.h>
#include "hazard.h"

static void receive(void)
{
    /* TODO */
}

static void one_more(void)
{
    device_sends_byte('!');
}

int main(void)
{
    device_sends_byte('H');
    device_sends_byte('i');
    interrupt_in_the_gap(one_more);     /* arrives during the first read */
    receive();
    printf("\nflags %u\n", (unsigned)reg_read(FLAGS));
    receive();
    printf("\nflags %u\n", (unsigned)reg_read(FLAGS));
    return 0;
}
```

::: hint
First delete the flag, then read until 0 comes. Why not the other way round?
:::

::: solution
```c file=ex4.c std=gnu17 with="hazard.c"
#include <stdio.h>
#include "hazard.h"

static void receive(void)
{
    uint32_t byte = 0;

    if ((reg_read(FLAGS) & RECEIVED) == 0) {
        return;
    }
    reg_write(FLAGS, RECEIVED);                 /* first delete, ... */
    while ((byte = reg_read(DATA)) != 0) {      /* ... then fetch everything */
        putchar((int)byte);
    }
}

static void one_more(void)
{
    device_sends_byte('!');
}

int main(void)
{
    device_sends_byte('H');
    device_sends_byte('i');
    interrupt_in_the_gap(one_more);     /* arrives during the first read */
    receive();
    printf("\nflags %u\n", (unsigned)reg_read(FLAGS));
    receive();
    printf("\nflags %u\n", (unsigned)reg_read(FLAGS));
    return 0;
}
```

```output for=ex4.c
Hi!
flags 0

flags 0
```

In this run, the third byte arrives directly after the first look at the flags, so it is fetched together with the others. If it arrived after the last reading of DATA, its flag would be set, and the next `receive` would get it.

If one deleted the flag at the end, there would be a gap: a byte that arrives between the last reading and the deleting would lie there without a flag. Only when a further one comes would it be found, much too late.
:::
:::

::: challenge 5 The examiner
Write `ex5.c`, a program that *finds* this kind of mistake. It gets one of three functions for switching on bit 0 of OUT, by its name as the argument:

- `simple`: `OUT = OUT | 1`
- `locked`: the same with a critical section
- `set`: `SET = 1`

The examiner tries out each possible moment: it lets an interrupt come after the first, the second, the third `reg_read` and so on, up to the tenth. The interrupt sets bit 7 with the register SET. After each trial, both bits must be set. For each trial in which something was lost, it prints `lost at read N`. At the end, it prints `ok` and returns 0, or it prints `broken` and returns 1. Wrong use: `Usage: ex5 simple|locked|set` on stderr and 2.

`interrupt_in_the_gap` only knows the *next* read. How do you reach the third one? And if fewer reads take place than expected, the interrupt has not come yet. Then the examiner has to trigger it after the function by reading itself.

::: hint
Let the interrupt function count: as long as it is not the right moment yet, it only orders itself again with `interrupt_in_the_gap`.
:::

::: solution
```c file=ex5.c std=gnu17 with="hazard.c" args="simple" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "hazard.h"

enum { MINE = 1u << 0, OTHER = 1u << 7, MOMENTS = 10 };

static int reads_left;
static bool has_come;

static void on_interrupt(void)
{
    reads_left--;
    if (reads_left > 0) {
        interrupt_in_the_gap(on_interrupt);     /* not yet */
        return;
    }
    reg_write(SET, OTHER);
    has_come = true;
}

static void simple(void)
{
    reg_write(OUT, reg_read(OUT) | MINE);
}

static void locked(void)
{
    interrupts_off();
    reg_write(OUT, reg_read(OUT) | MINE);
    interrupts_on();
}

static void with_set(void)
{
    reg_write(SET, MINE);
}

/* true if nothing is lost when the interrupt comes after this read. */
static bool survives(void (*function)(void), int moment)
{
    reg_write(OUT, 0);
    reads_left = moment;
    has_come = false;
    interrupt_in_the_gap(on_interrupt);
    function();
    while (!has_come) {
        reg_read(FLAGS);                        /* let it come now */
    }
    return reg_read(OUT) == (MINE | OTHER);
}

int main(int argc, char *argv[])
{
    static const struct {
        const char *name;
        void (*function)(void);
    } candidates[] = {{"simple", simple}, {"locked", locked}, {"set", with_set}};
    void (*function)(void) = NULL;
    bool ok = true;

    for (size_t i = 0; argc == 2 && i < 3; i++) {
        if (strcmp(argv[1], candidates[i].name) == 0) {
            function = candidates[i].function;
        }
    }
    if (function == NULL) {
        fprintf(stderr, "Usage: ex5 simple|locked|set\n");
        return 2;
    }
    for (int moment = 1; moment <= MOMENTS; moment++) {
        if (!survives(function, moment)) {
            printf("lost at read %d\n", moment);
            ok = false;
        }
    }
    printf("%s\n", ok ? "ok" : "broken");
    return ok ? 0 : 1;
}
```

```output for=ex5.c
lost at read 1
broken
```

```output for=ex5.c args="locked" exit=0
ok
```

```output for=ex5.c args="set" exit=0
ok
```

```output for=ex5.c args="" exit=2
Usage: ex5 simple|locked|set
```

Waiting until such a mistake happens by chance can take years. Trying out every possible moment takes milliseconds. This idea is behind serious tools that check programs for races.
:::
:::

## Quiz [Core]

```quiz
Q: Why can an interrupt destroy `PORT_OUT |= 1;`?
- [x] The line consists of reading, changing and writing, and it can come in between :: Yes. Then an old copy is written back.
- [ ] `|=` is slow :: Even a fast one would have the gap.
- [ ] `volatile` is missing :: It does not help here.
why: Three steps, one gap.

Q: A register has the letters `w1c`. How do you delete the flag in bit 3?
- [ ] `FLAGS &= ~(1u << 3);` :: This writes a 0 at bit 3, which does nothing, and ones at all other flags that are set!
- [ ] `FLAGS |= 1u << 3;` :: This also deletes all others that are just set.
- [x] `FLAGS = 1u << 3;` :: Yes. Exactly one 1, for exactly this flag.
why: Zeros do nothing, ones delete.

Q: The test in the emulator runs for a day without a mistake. What does this say about the gap?
- [ ] It does not exist :: The emulator may execute several instructions in one piece.
- [x] Only that it did not show itself there :: Yes. As in our example: no losses the one time, hundreds the other time.
- [ ] The program is proven to be right :: A test never proves this.
why: Races are found by thinking, and not by waiting.

Q: Why does `critical_end` get the old state in place of simply permitting interrupts?
- [ ] It is faster :: The speed is the same.
- [ ] so that the interrupt comes at once :: It comes at once in both cases.
- [x] so that it does not open them if the caller had already locked them :: Yes. Then critical sections can be nested.
why: Leave things as you found them.

Q: In which order do you treat a flag and its event?
- [x] first delete the flag, then deal with the event :: Yes. What comes in the meantime sets the flag again.
- [ ] first deal with the event, then delete the flag :: Then you may delete the report of the next event.
- [ ] The order does not matter :: It only seems so, as long as nothing happens at the same time.
why: Looking once too often does no harm. Looking once too rarely does.
```

::: summary
- `|=`, `&=` and `^=` with a register are three steps. If an interrupt changes the same register, one of the changes can be lost.
- Ways out: set and clear registers, a short critical section, or only one responsible place.
- Flags of the kind `w1c` are deleted with a simple `=`, and never with `|=`.
- First delete the flag, then deal with the event.
- Reading can have an effect as well. So read once into a variable.
- An emulator can hide races.

| Kind of register | Right | Wrong |
|---|---|---|
| normal, nobody else changes it | `REG \|= BIT;` | |
| normal, an interrupt changes it, too | critical section around it | `REG \|= BIT;` alone |
| SET, CLEAR | `SET = BIT;` | `SET \|= BIT;` |
| write 1 to clear | `FLAGS = BIT;` | `FLAGS \|= BIT;`, `FLAGS &= ~BIT;` |
| reading takes something out | `x = DATA;` once | `if (DATA > 1 && DATA < 9)` |
:::

So far, each register was a `#define` of its own. A real peripheral has twenty of them, and a chip has three equal serial ports. Nobody wants to write sixty lines for this. How a single structure solves it, and what the ready-made headers of the chip makers look like, comes in [Register structs and vendor headers](16-05-register-structs-and-vendor-headers.md).
