# Hardware debugging

A device prints one line, and then nothing more comes:

```text
waiting for the sensor
```

There is no error message and no crash. The program is in the flash, and it is running, but nobody knows where. You could put in more `say`, build again, flash again, try again. If the mistake appears only once a day, this takes weeks.

There is another way. One connects a cable to the *running* device, stops it for a moment, and looks inside: at which line it is, what is in each variable, what is in each register of each peripheral. In this chapter, you do this. For this device, it takes nine commands, and at the end, it goes on running, without having been restarted.

You already know GDB, and also with a chip ([Cross-compiling](16-07-cross-compiling.md), [Images and flashing](16-12-images-and-flashing.md)). Now we look at what is between GDB and the chip: what the cable does, what can be seen with it, and what one must not do. And about the second important tool on the desk of a firmware developer, the logic analyser.

::: goals
- Explain what SWD, JTAG, a debug probe and a GDB server are
- Attach to a running device, and find out why it hangs
- Let the hardware report who changes a variable
- Say why one must not simply stop some devices
- Choose the right sampling rate for a logic analyser, and avoid the usual mistakes
:::

## The door into the chip [Core]

In nearly every microcontroller, there is a small second unit beside the core. It is called the **debug port**. It has access to the same bus as the core. So it can read and write all of the memory and all registers of the peripherals, even while the core is running. And it can stop the core, let it go on, or let it execute a single instruction.

This unit needs only a few pins to the outside. There are two common ways:

| | SWD (*Serial Wire Debug*) | JTAG |
|---|---|---|
| Wires | 2: clock (SWCLK) and data (SWDIO), plus ground | 4 or 5: TCK, TMS, TDI, TDO, and perhaps TRST |
| Where | only Arm Cortex | nearly all processors, also RISC-V, and large chips |
| Several chips on one cable | hardly | yes, one behind the other in a chain |

On a Cortex-M, one nearly always takes SWD, because pins are precious. In addition, one connects ground, the supply voltage (so that the probe knows which level is "high") and best of all also the reset pin.

A PC cannot speak SWD. For this, there is a **debug probe**, a small box between USB and the chip, such as ST-LINK, J-Link, or a probe with the open standard CMSIS-DAP. On many development boards, one is already built in.

And on the PC, there is a program that knows the probe and the chip: the **GDB server**. The most widely used free one is **OpenOCD**. So there is a whole chain between your keyboard and the core:

```layers alt="The chain from top to bottom: GDB knows your source code. Over a network connection, it talks to the GDB server OpenOCD, which knows the probe and the chip. Over USB, it talks to the debug probe. Over SWD, the probe talks to the debug port in the chip, which controls core and memory."
GDB | knows your source code and the ELF file
GDB server (OpenOCD) | knows the probe and the chip | port 3333 on your PC
Debug probe | speaks USB on one side and SWD on the other
Debug port in the chip | reads, writes, stops, continues
Core, memory, peripherals | your program
```

Why is GDB not enough by itself? It knows `main` and `ticks`, but it does not know how to erase the flash of your chip. The server knows this, but nothing about C. Between them, there is only a simple language, which you will see in a moment.

::: mental-model The interpreter chain at a conference
A guest speaks only Japanese, and you only English. There is no interpreter for both. So one translates from English to French, and the next one from French to Japanese. Each of them knows only two languages, and none of them knows what the conversation is about.

If something does not work, ask first *at which place* in the chain. If the server does not find the probe, it is of no use to change something in GDB.

**Where this breaks down:** human interpreters notice when an answer makes no sense. This chain passes on everything, also the nonsense from a loose cable.
:::

With a real board, it looks like this. (NOT TESTED: no board was connected for this book. The names of the files depend on your probe and your chip.)

```console not-tested="needs a real board with a debug probe"
$ openocd -f interface/stlink.cfg -f target/stm32f1x.cfg
```

And in a second terminal, `gdb-multiarch program.elf`, and there `target extended-remote :3333`. From here on, everything is as in the emulator: QEMU contains such a server, too, on the same port if you want.

::: fun-fact Made for solder joints
JTAG stands for *Joint Test Action Group*. This was a group of engineers from several companies, and it met for the first time in the middle of the 1980s. They were not interested in software at all. Their problem was solder.

At that time, chips became smaller, and their legs disappeared under the housing. Until then, one had tested a finished board by pressing needles onto all connections. Now one could no longer reach many of them. So the idea was: put a small circuit behind each pin that can read it and set it. All of these circuits are connected in a long chain. Then chip A sets a pin to 1, and chip B says whether it has arrived there. If not, a solder joint is bad.

In 1990, this became a standard, IEEE 1149.1. And since every larger chip now had this chain anyway, the makers used it for something else as well: to look into the processor. Today, most people think that JTAG was invented for debugging.
:::

## What is it doing just now? [Core]

This is our device from the beginning. A timer plays the sensor: when it reports, the measurement is ready.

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

```c file=stuck.c part
#include <stdbool.h>

#include "say.h"

#define TIMER_CONTROL (*(volatile uint32_t *)0x40000000)
#define TIMER_VALUE   (*(volatile uint32_t *)0x40000004)
#define TIMER_RELOAD  (*(volatile uint32_t *)0x40000008)
#define TIMER_FLAG    (*(volatile uint32_t *)0x4000000C)

static volatile bool measured;

void timer0(void);
void timer0(void)
{
    TIMER_FLAG = 1;                             /* delete the flag */
    measured = true;
}

static void wait_for_sensor(void)
{
    while (!measured) {
        /* wait */
    }
}

int main(void)
{
    TIMER_RELOAD = 25000 - 1;                   /* one millisecond */
    TIMER_VALUE = 25000 - 1;
    TIMER_CONTROL = 9;                          /* on, with interrupt */
    say("waiting for the sensor\n");
    wait_for_sensor();
    say("the sensor is ready\n");
    return 0;
}
```

You can perhaps already see the mistake. But let us behave as if we did not. A program with 20,000 lines cannot be read through.

In real life, you would type the commands one by one, and think after each answer. Here, they are in a file, so that you can repeat everything. (So the last two lines already contain the end of the story.)

```text file=look.gdb
target remote :47312
backtrace
print measured
print/x *(unsigned int *)0x40000000
print/x *(unsigned int *)0x4000000c
print/x *(unsigned int *)0xE000E200
print/x *(unsigned int *)0xE000E100
set var *(unsigned int *)0xE000E100 = 1 << 8
continue
```

We start the device, wait for a second, and only then connect GDB. (`&` lets QEMU run in the background, and `sleep 1` waits for a second. With a real board, the device would simply be on the table.)

```console needs="qemu-system-arm gdb-multiarch" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -g -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 15 qemu-system-arm -M mps2-an385 -display none -monitor none -semihosting $@; }"
$ build stuck.c -o stuck.elf
$ board -serial file:out.txt -gdb tcp:127.0.0.1:47312 -kernel stuck.elf & sleep 1
$ gdb-multiarch -q -batch -x look.gdb stuck.elf
wait_for_sensor () at stuck.c:21
21	    while (!measured) {
#0  wait_for_sensor () at stuck.c:21
#1  main () at stuck.c:32
$1 = false
$2 = 0x9
$3 = 0x1
$4 = 0x100
$5 = 0x0
[Inferior 1 (process 1) exited normally]
$ wait; cat out.txt
waiting for the sensor
the sensor is ready
```

Read the answers like a doctor reads results:

1. **Where is it?** `target remote` stops the core. It is in `wait_for_sensor`, called by `main`. So it has not crashed. It is waiting.
2. **For what?** `measured` is `false`. This variable is set only by the interrupt handler `timer0`.
3. **Is the timer running?** Its control register is 9: switched on (bit 0) and "please report" (bit 3). This is as we wanted it.
4. **Has it reported?** Its flag is 1. Yes, it has.
5. **Has the report arrived at the NVIC?** The register at `0xE000E200` says which interrupts are waiting. It is `0x100`, so bit 8, our timer. Yes.
6. **Is it permitted?** The register at `0xE000E100` says which ones may interrupt. It is 0. **No.**

There it is. Everything is right, only nobody has permitted the interrupt in the NVIC. The report has been waiting at the closed door since the first millisecond.

And now the last trick. `set var` writes the missing bit into the register of the running device. After `continue`, the handler runs at once, and the program goes on. So the guess is *proved*, before a single line has been changed. The repair is then one line in `main`, before the timer is started: `nvic_enable(8);`, with `nvic.h` from chapter 18-01.

This way of asking works for nearly every peripheral that "does nothing". Follow the way of the signal, from the peripheral to your code: is it switched on (on many chips, it first needs a clock), is it set up, has it reported, has the report arrived at the NVIC, is it permitted there? Look at one register after the other. At the first wrong answer, you have found the place.

## Who changes this variable? [Core]

In this program, `limit` changes from 80 to 24, and there is no line that does this. (The two attributes with `section` make sure that `limit` lies directly behind the array in the memory. Otherwise, this would be left to chance.)

```c file=who.c part
#include "say.h"

enum { MOST = 4 };

/* The linker puts them one after the other, in this order. */
__attribute__((section(".data.1"))) static volatile uint32_t samples[MOST] = {1};
__attribute__((section(".data.2"))) static volatile uint32_t limit = 80;

/* BROKEN - do not copy: nobody checks where the array ends. */
__attribute__((noinline)) static void store(uint32_t value)
{
    static uint32_t place;

    samples[place] = value;
    place++;
}

static void measure(void)
{
    for (uint32_t i = 0; i < 5; i++) {
        store(20 + i);
    }
}

int main(void)
{
    say_number("limit", limit);
    measure();
    say_number("limit", limit);
    return 0;
}
```

```text file=watch.gdb
target remote | qemu-system-arm -M mps2-an385 -display none -monitor none -serial null -semihosting -S -gdb stdio -kernel who.elf
break main
continue
watch limit
continue
backtrace
print place
print &samples[4]
print &limit

```

```console needs="qemu-system-arm gdb-multiarch" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -g -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 15 qemu-system-arm -M mps2-an385 -display none -monitor none -semihosting $@; }"
$ build who.c -o who.elf
$ board -serial stdio -kernel who.elf
limit 80
limit 24
$ gdb-multiarch -q -batch -x watch.gdb who.elf | grep -v '^$' | tail -n 11
Old value = 80
New value = 24
store (value=value@entry=24) at who.c:15
15	    place++;
#0  store (value=value@entry=24) at who.c:15
#1  0x00000246 in measure () at who.c:21
#2  main () at who.c:28
$1 = 4
$2 = (volatile uint32_t *) 0x20000010 <limit>
$3 = (volatile uint32_t *) 0x20000010 <limit>
[Inferior 1 (process 1) detached]
```

(`target remote |` starts QEMU directly from GDB. `-S` means: stop before the first instruction.)

You know `watch` from [GDB in depth](12-02-gdb-in-depth.md). On a chip, it is especially valuable. The core compares the address of *every* access with the wanted one, in hardware, while the program runs at full speed. It stops directly *after* the instruction that has written. So GDB shows line 15 with `place++`, and the guilty line is the one before it: `samples[place] = value`, in `store`, called by `measure`, with the value 24. And `place` is 4, for an array with four elements. `&samples[4]` and `&limit` are the same address.

The hardware has only a few such comparators. A Cortex-M3 has four for watchpoints and six for breakpoints in the flash. If you set a seventh breakpoint, GDB says that it cannot insert it. (In the RAM, it can put a special instruction into the program. In the flash, this is not possible without erasing.) So delete the ones that you no longer need.

::: tip Look for the state, not for the line
Beginners go through a program step by step and hope to see the mistake. This rarely works, and with interrupts even less. It is quicker to think: "which *state* must not occur?" Then let the hardware watch for it: a watchpoint on the variable, a breakpoint with a condition, a breakpoint in the fault handler and in the function that `configASSERT` calls. Then let the device run. It stops by itself when it happens, perhaps in the middle of the night, and in the morning, everything is still there.
:::

## What travels over the cable [Core]

What do GDB and the server say to each other? GDB shows it if you ask:

```text file=packets.gdb
target remote | qemu-system-arm -M mps2-an385 -display none -monitor none -serial null -semihosting -S -gdb stdio -kernel who.elf
break main
continue
set debug remote 1
print/x *(unsigned int *)0
print/x $pc
```

```console needs="qemu-system-arm gdb-multiarch" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -g -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; build who.c -o who.elf"
$ gdb-multiarch -q -batch -x packets.gdb who.elf 2>&1 | grep -A 3 'packet: .m'
[remote] Sending packet: $m0,4#fd
[remote] Received Ack
[remote] Packet received: 00500020
$1 = 0x20005000
```

This is a small protocol of text. Each packet has the form `$` content `#` checksum. The checksum is the sum of all characters of the content, of this the lowest 8 bits, in hexadecimal. The receiver first confirms each packet with a single character: `+` for "arrived without a mistake" (GDB writes *Ack* for it), or `-` for "please send it again". Then comes the answer, as a packet of its own.

`m0,4` means: "read memory from address 0, 4 bytes". The answer `00500020` are the four bytes, the smallest first, so `0x20005000`, the start of the stack.

A handful of such commands is enough for everything: `m` read, `M` write, `g` all registers, `c` continue, `s` one step, `Z` set a breakpoint. So it is possible to build a GDB server oneself, even into one's own firmware. In exercise 5, you write a small one.

## What you must not do [Core]

::: mistake Stopped in the middle of the movement
**What you see:** you set a breakpoint in the control of a motor. It is hit. Something smells burnt.

**Why:** the *core* stands still, but the world does not. The PWM timer goes on with its last value. The control that would switch off when the current becomes too large does not run any more. The heating heats, the motor pulls, the valve stays open.

**How to avoid it:** many chips have a register that stops certain timers together with the core (on an STM32, `DBGMCU`). Switch this on for the watchdog, or it will restart your device in the middle of the search, and for the timers of a motor. For the first tests, disconnect the dangerous part, or use a power supply that limits the current. And do not stop such a device at all if you can avoid it, but record and look afterwards.
:::

There are more things that become different when one stops:

- **Other devices do not wait.** The radio module breaks off the connection, the other CAN node reports an error.
- **Reading can change something.** If GDB shows the data register of a serial port, the character is fetched, and your program does not see it any more. So do not use the windows of a development environment that always show all registers of a peripheral.
- **Races disappear.** With breakpoints, everything has a different rhythm. The mistake "does not come any more". See the *Heisenbug* in [A debugging method](12-01-a-debugging-method.md).

So one often wants to see something *without* stopping. For this, there are several ways:

| Way | How | Cost |
|---|---|---|
| serial port | `say`, needs a pin | 87 microseconds per character at 115,200 baud (10 bits), if one waits |
| semihosting | the probe fetches the text | the core stands still for milliseconds each time |
| SWO | an additional output pin of the debug port | nearly nothing, but not every chip and cable has it |
| RTT | a ring buffer in the RAM. The probe reads it over SWD while the core is running | nearly nothing |
| a pin | set to 1 and 0 | two instructions |
| a ring of events in the RAM | read only after the mistake | a few instructions per event |

For the ring of events, the program writes a small entry at each interesting place, such as "12,345 microseconds: handler begins", into an array that is used in a circle, so that it always contains the last 100. After the mistake, one reads the array with the debugger.

RTT and the ring of events are often the best choice for mistakes in time. They hardly change the behaviour.

## Watching the wires [Core]

The debugger shows what the program *believes*. Whether the byte really leaves the chip, it cannot say. For this, one needs a **logic analyser**: a small box with 8 or 16 wires that records the levels of the pins many million times per second. A program on the PC draws them, and also translates them: "address 0x48, acknowledged, data 0x1A". Simple devices cost no more than a meal in a restaurant, and the free program *sigrok* with the surface *PulseView* works with many of them.

(An **oscilloscope** shows the exact *voltage* over time, for few wires. You need it if the level itself is in question: slow edges, noise, a supply that breaks down. For "what was sent?", take the logic analyser.)

### How often must it look?

The analyser does not see the signal itself. It only looks at regular intervals, and notes 0 or 1. If it looks too rarely, its picture is wrong, and nothing tells you so. This program plays a signal that is high for 3 microseconds and low for 7, and records it with three different rates:

```c file=sample.c
#include <stdio.h>

/* A signal that is high for 3 us and low for 7 us, again and again. */
static int signal_at(int time_us)
{
    return time_us % 10 < 3;
}

static void record(int every_us)
{
    printf("every %2d us: ", every_us);
    for (int time = 0; time < 120; time += every_us) {
        putchar(signal_at(time) ? '#' : '_');
    }
    putchar('\n');
}

int main(void)
{
    record(1);
    record(4);
    record(9);
    return 0;
}
```

```output for=sample.c
every  1 us: ###_______###_______###_______###_______###_______###_______###_______###_______###_______###_______###_______###_______
every  4 us: #__#_#__#_#__#_#__#_#__#_#__#_
every  9 us: #_______###___
```

Each character is one look. In the first line, 1 microsecond passes from one character to the next, in the last one 9.

The first line is right. Every 4 microseconds, the pulses still appear, but with wrong lengths. And every 9 microseconds, one sees a beautiful, regular signal, which does not exist. It is nine times slower than the real one. This effect is called **aliasing**. It is the same as with the wheels of a carriage in an old film that seem to turn backwards.

As a rule: **the sampling rate should be at least four times, better ten times, the frequency of the fastest signal.** For SPI with a clock of 10 MHz, you need at least 40, better 100 MHz. For a serial port with 115,200 baud, 1 MHz is good.

### The first connection

1. **Ground first.** Connect the ground of the analyser to the ground of the device. Without it, one sees nonsense, or nothing.
2. **Check the voltage.** The inputs of the analyser must stand the voltage of your device. If the device works with 5 volts, and the analyser only stands 3.3, it may break. Look into its manual first.
3. **Set a trigger**: "begin when the wire CS goes to 0". Otherwise, you look for a millisecond in ten seconds.
4. **Record more than you think.** Also the reset, the interrupt line, and a free pin that your program sets at an interesting place. So one sees both on one picture: what the program does, and what happens on the wire.
5. **Set the right translator**: the speed for a serial port, the mode for SPI, 7-bit addresses for I2C.

The wires of the analyser are a load. With fast signals, 20 centimetres of loose wire can disturb the signal so much that the mistake appears only because of measuring, or disappears.

::: in-firmware Provide the door on your board
If you design a board yourself, bring the pins for SWD, ground, supply, reset and one serial port to the outside. For this, one needs no connector. Small round areas of copper are enough, onto which one can press needles. And two free pins for measuring. This costs nothing. Without them, the first difficult mistake costs days. For the finished device, switch on the read-out protection from [Trusted firmware](19-11-trusted-firmware.md), or this door is also open for everybody else.
:::

More mistakes, in one line each:

- The ELF file in GDB is not the program in the device. Then all lines are wrong. `compare-sections` tells you whether they fit.
- The pins for SWD are used as normal outputs. Then the probe no longer gets in, as soon as the program runs. Remedy: the probe holds the chip in reset with the reset pin while it connects. The option is often called "connect under reset".
- The program sleeps deeply, and the debug port sleeps along. Many chips have a bit that keeps it awake during development.
- The clock of the probe is too fast for a long cable. If the connection breaks off, first try 1 MHz or less.
- `-Os` moves lines around, and variables are "optimized out". Look at the registers and at the machine code, or build only this one file with `-Og`.

::: wondering
**Can I see all tasks of FreeRTOS?** Yes. OpenOCD knows the lists of FreeRTOS. With the setting `-rtos auto` in its configuration file, GDB treats each task like a thread of a PC program: `info threads` lists them, `thread 3` changes to number 3, and `backtrace` shows where it waits. Without this, GDB shows only the task that is just running.

**Does the debugger slow my program down?** As long as it does not stop and reads nothing: no. Breakpoints and watchpoints in the hardware cost no time.

**I have no probe. What now?** For many mistakes, the emulator is enough, or a test on the PC with simulated registers. But as soon as you work with a real board, buy one. A simple probe costs less than an hour of searching.
:::

## Looking back in time [Deeper]

Larger cores (M3 and up, if the chip maker has built it in) contain a unit with the name **ETM**. It reports over additional pins which way the program has taken, instruction by instruction. With a special, more expensive probe, one records millions of instructions. When the device crashes, one can go *backwards* from the crash to the cause. 
A cheap relative is the **MTB** of the Cortex-M0+. It writes the last jumps into a small ring in the RAM. Often, already the last 50 jumps before a fault explain everything.

And the DWT, the unit in the core that contains the comparators for the watchpoints, can do more: it can count cycles (`CYCCNT`), and send the present value of `pc` out over SWO at regular intervals. From this, a program on the PC calculates where the time is spent, without any change in your code.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/19-12/`.

::: exercise 1 What does the analyser see?
A signal changes every 5 microseconds: 5 high, 5 low. What does this program print?

```c file=ex1.c std=gnu17
#include <stdio.h>

static void record(int first, int every)
{
    for (int time = first; time < first + 8 * every; time += every) {
        putchar(time % 10 < 5 ? '1' : '0');
    }
    putchar('\n');
}

int main(void)
{
    record(0, 5);
    record(2, 10);
    record(7, 10);
    record(0, 11);
    return 0;
}
```

::: hint
Write down the times: with `record(2, 10)`, they are 2, 12, 22, 32 and so on.
:::

::: solution
```output for=ex1.c
10101010
11111111
00000000
11111000
```

In the second and the third line, the analyser looks exactly once per period. It sees a wire that never moves, once at 1, once at 0. If you see a signal that "does nothing", first choose a faster rate.
:::
:::

::: exercise 2 The checksum of a packet
Complete `make_packet`. It puts the content between `$` and `#` and adds the checksum: the sum of all characters of the content, of this the lowest 8 bits, as two hexadecimal digits in small letters. It returns `false` if the result does not fit into `packet`.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

static bool make_packet(const char *content, char *packet, size_t size)
{
    /* TODO */
    (void)content;
    (void)packet;
    (void)size;
    return false;
}

int main(void)
{
    const char *const contents[] = {"m0,4", "OK", "", "m20000010,4", "this one is too long"};

    for (int i = 0; i < 5; i++) {
        char packet[20];

        if (make_packet(contents[i], packet, sizeof packet)) {
            printf("%s\n", packet);
        } else {
            printf("does not fit\n");
        }
    }
    return 0;
}
```

The first line should be `$m0,4#fd`, as in the recording above.

::: hint
Add the characters in a variable of the type `unsigned char`. Then only the lowest 8 bits remain.
:::

::: hint
`snprintf` returns how long the text would be. If this is less than `size`, everything has fitted.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

static bool make_packet(const char *content, char *packet, size_t size)
{
    unsigned char sum = 0;
    int length = 0;

    for (const char *p = content; *p != '\0'; p++) {
        sum = (unsigned char)(sum + (unsigned char)*p);
    }
    length = snprintf(packet, size, "$%s#%02x", content, sum);
    return length >= 0 && (size_t)length < size;
}

int main(void)
{
    const char *const contents[] = {"m0,4", "OK", "", "m20000010,4", "this one is too long"};

    for (int i = 0; i < 5; i++) {
        char packet[20];

        if (make_packet(contents[i], packet, sizeof packet)) {
            printf("%s\n", packet);
        } else {
            printf("does not fit\n");
        }
    }
    return 0;
}
```

```output for=ex2.c
$m0,4#fd
$OK#9a
$#00
$m20000010,4#50
does not fit
```

`$#00`, the empty packet, has a meaning of its own: "I do not know this command". So GDB finds out what a server can do, and an old GDB can talk to a new server.
:::
:::

::: exercise 3 The longest pulse
A recording consists of characters, one per microsecond: `1` high, `0` low. This program should find the longest time for which the signal was high. For the three recordings, it should print 3, 4 and 6, but the second and the third result are wrong. Correct `longest_high`.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>

static int longest_high(const char *recording)
{
    int longest = 0;
    int length = 0;

    for (const char *p = recording; *p != '\0'; p++) {
        if (*p == '1') {
            length++;
        } else {
            if (length > longest) {
                longest = length;
            }
        }
    }
    return longest;
}

int main(void)
{
    printf("%d\n", longest_high("0011100"));
    printf("%d\n", longest_high("0110111100"));
    printf("%d\n", longest_high("010111111"));
    return 0;
}
```

::: hint
There are two mistakes. What must happen to `length` when a pulse is over? And what if the recording ends in the middle of a pulse?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>

static int longest_high(const char *recording)
{
    int longest = 0;
    int length = 0;

    for (const char *p = recording; *p != '\0'; p++) {
        length = *p == '1' ? length + 1 : 0;
        if (length > longest) {
            longest = length;
        }
    }
    return longest;
}

int main(void)
{
    printf("%d\n", longest_high("0011100"));
    printf("%d\n", longest_high("0110111100"));
    printf("%d\n", longest_high("010111111"));
    return 0;
}
```

```output for=ex3.c
3
4
6
```

If one compares in every step, the end of the recording needs no special case. (To be exact: a pulse that is cut off by the end of the recording may have been even longer. A good evaluation says so.)
:::
:::

::: exercise 4 Measure a PWM signal
Many analysers store only the *changes*. Write `ex4.c`. It reads lines `TIME LEVEL` from standard input: the time in nanoseconds, and the new level, 0 or 1. The levels always alternate, and the times become larger. SHORT is a time in nanoseconds: pulses that are shorter are counted as suspicious. For `./ex4 50` and the input

```text
0 1
300 0
1000 1
1300 0
2010 1
2020 0
2040 1
2350 0
3000 1
```

it prints

```text
5 rising edges
period 30 to 1010 ns
high 10 to 310 ns
1 pulses shorter than 50 ns
```

A *period* is the time from one rising edge (a change to 1) to the next one. "High" is the time from a rising to the next falling edge. For both, the smallest and the largest value are printed. The pulses in the last line are the times of being high that are shorter than SHORT. With fewer than two rising edges, leave out the second line. If there is no complete pulse, leave out the third one. The exit status is 0 if there was no short pulse, otherwise 1.

TIME is from 0 to 10^15, SHORT from 0 to 10^9. A wrong line, two equal levels one after the other, or a time that is not larger than the last one: `line N: wrong` on stderr and exit status 2. Wrong use: `Usage: ex4 SHORT` on stderr and 2.

::: hint
Remember the time of the last rising edge. At the next rising edge, you know the period, at the next falling one, the pulse.
:::

::: solution
```c file=ex4.c std=gnu17 args="50" input="0 1\n300 0\n1000 1\n1300 0\n2010 1\n2020 0\n2040 1\n2350 0\n3000 1\n" exit=1
#include <stdio.h>
#include <stdlib.h>

struct range {
    long long least;
    long long most;
    long count;
};

static void add(struct range *r, long long value)
{
    r->least = r->count == 0 || value < r->least ? value : r->least;
    r->most = value > r->most ? value : r->most;
    r->count++;
}

int main(int argc, char *argv[])
{
    char line[100];
    char *end = NULL;
    long shortest = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    struct range period = {0};
    struct range high = {0};
    long long rising = -1;                      /* time of the last one, -1: none yet */
    long long before = -1;
    int level = -1;
    long edges = 0;
    long glitches = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || shortest < 0 || shortest > 1000000000) {
        fprintf(stderr, "Usage: ex4 SHORT\n");
        return 2;
    }
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        long long time = 0;
        int next = 0;
        char rest[2] = "";

        if (sscanf(line, "%lld %d %1s", &time, &next, rest) != 2 || time <= before
            || time > 1000000000000000 || (next != 0 && next != 1) || next == level) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        before = time;
        level = next;
        if (level == 1) {
            if (rising >= 0) {
                add(&period, time - rising);
            }
            rising = time;
            edges++;
        } else if (rising >= 0) {
            add(&high, time - rising);
            glitches += time - rising < shortest;
        }
    }
    printf("%ld rising edges\n", edges);
    if (period.count > 0) {
        printf("period %lld to %lld ns\n", period.least, period.most);
    }
    if (high.count > 0) {
        printf("high %lld to %lld ns\n", high.least, high.most);
    }
    printf("%ld pulses shorter than %ld ns\n", glitches, shortest);
    return glitches > 0;
}
```

```output for=ex4.c stream=stdout
5 rising edges
period 30 to 1010 ns
high 10 to 310 ns
1 pulses shorter than 50 ns
```

```output for=ex4.c stream=stdout args="50" input="5 0\n10 1\n" exit=0
1 rising edges
0 pulses shorter than 50 ns
```

```output for=ex4.c stream=stdout args="50" input="" exit=0
0 rising edges
0 pulses shorter than 50 ns
```

```output for=ex4.c args="50" input="5 0\n10 0\n" exit=2
5 0
10 0
line 2: wrong
```

```output for=ex4.c args="fast" input="" exit=2
Usage: ex4 SHORT
```

The pulse of 10 nanoseconds is a *glitch*. On an oscilloscope, one easily overlooks it among thousands of good periods. A program does not get tired. It can be noise, or two parts of the program that set the same pin.
:::
:::

::: challenge 5 Your own GDB server
Write `ex5.c`. It understands a small part of the language between GDB and a server. The "chip" has 64 bytes of memory from address `0x20000000` on. At the beginning, byte number i contains the value i.

Each line from standard input is a packet of the form `$content#checksum`. For each one, answer with one line:

- If it does not have this form, or the checksum is wrong: `-`, which means "please again".
- Otherwise `+`, a blank, and the packet with the answer, also with `$`, `#` and a checksum.

| Content | Meaning | Answer |
|---|---|---|
| `mADDRESS,LENGTH` | read | two hexadecimal digits per byte |
| `MADDRESS,LENGTH:DATA` | write | `OK` |
| `?` | why have you stopped? | `S05` |
| `D` | goodbye | `OK`, and the program ends with exit status 0 |
| anything else | | empty |

ADDRESS and LENGTH are hexadecimal, without `0x`. If the area is not completely in the memory, if LENGTH is 0, or if DATA does not have exactly 2 × LENGTH hexadecimal digits, answer `E01`. After the end of the input without `D`, the exit status is 1. A line has at most 200 characters. For

```text
$m20000010,4#50
$M20000010,2:beef#fa
$m20000010,4#50
$m20000010,4#7b
$g#67
$D#44
```

it prints

```text
+ $10111213#8a
+ $OK#9a
+ $beef1213#59
-
+ $#00
+ $OK#9a
```

::: hint
First write a function that checks a line and cuts out the content, and one that prints an answer. Both need the checksum.
:::

::: hint
`strtoul(text, &end, 16)` reads a hexadecimal number and tells you where it ends. Check the area without an overflow: `address >= BASE && address - BASE < SIZE && length <= SIZE - (address - BASE)`.
:::

::: solution
```c file=ex5.c std=gnu17 input="$m20000010,4#50\n$M20000010,2:beef#fa\n$m20000010,4#50\n$m20000010,4#7b\n$g#67\n$D#44\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SIZE = 64 };

#define BASE 0x20000000ul

static unsigned char memory[SIZE];

static unsigned int sum_of(const char *text)
{
    unsigned int sum = 0;

    for (; *text != '\0'; text++) {
        sum += (unsigned char)*text;
    }
    return sum & 0xff;
}

static void answer(const char *content)
{
    printf("+ $%s#%02x\n", content, sum_of(content));
}

/* Cuts the line down to the content. NULL: not a right packet. */
static char *unpack(char *line)
{
    char *mark = NULL;
    char wanted[3] = "";

    line[strcspn(line, "\n")] = '\0';
    mark = strrchr(line, '#');
    if (line[0] != '$' || mark == NULL) {
        return NULL;
    }
    *mark = '\0';
    snprintf(wanted, sizeof wanted, "%02x", sum_of(line + 1));
    return strcmp(mark + 1, wanted) == 0 ? line + 1 : NULL;
}

/* Reads "ADDRESS,LENGTH". Returns what comes behind it, or NULL. */
static const char *parse_area(const char *text, unsigned long *place, unsigned long *length)
{
    char *end = NULL;
    unsigned long address = 0;

    if (!isxdigit((unsigned char)text[0])) {
        return NULL;
    }
    address = strtoul(text, &end, 16);
    if (*end != ',' || !isxdigit((unsigned char)end[1])) {
        return NULL;
    }
    *length = strtoul(end + 1, &end, 16);
    if (address < BASE || address - BASE >= SIZE || *length == 0
        || *length > SIZE - (address - BASE)) {
        return NULL;
    }
    *place = address - BASE;
    return end;
}

static void read_memory(const char *text)
{
    unsigned long place = 0;
    unsigned long length = 0;
    const char *rest = parse_area(text, &place, &length);
    char digits[2 * SIZE + 1] = "";

    if (rest == NULL || *rest != '\0') {
        answer("E01");
        return;
    }
    for (unsigned long i = 0; i < length; i++) {
        snprintf(digits + 2 * i, 3, "%02x", memory[place + i]);
    }
    answer(digits);
}

static void write_memory(const char *text)
{
    unsigned long place = 0;
    unsigned long length = 0;
    const char *rest = parse_area(text, &place, &length);

    if (rest == NULL || *rest != ':' || strlen(rest + 1) != 2 * length
        || strspn(rest + 1, "0123456789abcdefABCDEF") != 2 * length) {
        answer("E01");
        return;
    }
    for (unsigned long i = 0; i < length; i++) {
        const char pair[3] = {rest[1 + 2 * i], rest[2 + 2 * i], '\0'};

        memory[place + i] = (unsigned char)strtoul(pair, NULL, 16);
    }
    answer("OK");
}

int main(void)
{
    char line[220];

    for (int i = 0; i < SIZE; i++) {
        memory[i] = (unsigned char)i;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        const char *content = unpack(line);

        if (content == NULL) {
            printf("-\n");
        } else if (content[0] == 'm') {
            read_memory(content + 1);
        } else if (content[0] == 'M') {
            write_memory(content + 1);
        } else if (strcmp(content, "?") == 0) {
            answer("S05");
        } else if (strcmp(content, "D") == 0) {
            answer("OK");
            return 0;
        } else {
            answer("");
        }
    }
    return 1;
}
```

```output for=ex5.c stream=stdout
+ $10111213#8a
+ $OK#9a
+ $beef1213#59
-
+ $#00
+ $OK#9a
```

```output for=ex5.c stream=stdout input="$?#3f\n$m2000003f,2#86\n$m20000000,1#4c\nhello\n" exit=1
+ $S05#b8
+ $E01#a6
+ $00#60
-
```

With the commands for registers, continuing and stopping, this would be a real server. Some devices have one built in. It uses the normal serial port, and then no debug probe is needed at all. (`S05` is the number of the signal SIGTRAP: "stopped by a breakpoint".)
:::
:::

## Quiz [Core]

```quiz
Q: What is the task of OpenOCD?
- [ ] It translates C into machine code. :: The compiler does this.
- [x] It connects GDB with the debug probe and knows the chip. :: Yes. It is a GDB server.
- [ ] It is the part in the chip that stops the core. :: This is the debug port.
why: GDB knows your source code, the server knows the hardware.

Q: A handler is never called. In the NVIC, the interrupt is waiting, but not permitted. Where is the mistake?
- [ ] in the peripheral :: It has reported, or nothing would be waiting.
- [x] the program has forgotten to permit the interrupt in the NVIC :: Yes. So the report stands at a closed door.
- [ ] in the handler :: It has not even been called.
why: Go from the inside to the outside, register by register.

Q: You want to know who overwrites a variable. What do you take?
- [ ] a breakpoint in each function that uses it :: The guilty one probably does not use it on purpose.
- [ ] a logic analyser :: It sees only pins.
- [x] a watchpoint :: Yes. The hardware checks every access at full speed.
why: It stops at the instruction that writes.

Q: What happens to a motor when you stop the core with the debugger?
- [ ] It stops as well. :: The core and the motor are not connected directly.
- [x] The PWM timer goes on with the last value, without any control. :: Yes. This can become dangerous.
- [ ] The motor runs backwards. :: Nothing changes the direction.
why: The debugger stops the core, not the world.

Q: A clock signal has a frequency of 1 MHz. Which sampling rate is sensible?
- [ ] 1 MHz :: Then you may see a wire that never moves.
- [ ] 1.5 MHz :: This gives a wrong picture that looks right.
- [x] 10 MHz :: Yes. Four times is the least, ten times is good.
why: Too few samples do not give an error message, but a wrong picture.
```

::: summary
- The debug port can read and write everything, and stop the core. SWD needs two wires, JTAG four or five.
- GDB - server (OpenOCD) - probe - chip. In case of trouble: at which link is it?
- One can attach to a running device. Ask from the inside to the outside: clock, setup, flag, NVIC.
- `watch` on a chip runs at full speed, but there are only a few comparators.
- Stopping the core does not stop the motor, the watchdog or the other side.
- Without stopping: RTT, SWO, a pin, a ring of events.
- Logic analyser: ground first, 4 to 10 times the rate of the signal, a trigger.

| You want to know | Take |
|---|---|
| where the program is | debugger, `backtrace` |
| who has changed a value | watchpoint |
| whether the byte leaves the chip | logic analyser |
| whether the level is clean | oscilloscope |
| what happened before a crash | crash note, ring of events, RTT |
:::

You can now find mistakes in nearly every device. But the best mistake is the one that is never made. In cars, trains and medical devices, one therefore does not even write certain things that C permits. Which ones, and why, is written in a book with about 200 rules. This is the next chapter.
