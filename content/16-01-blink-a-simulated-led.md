# Blink a simulated LED

Go through your home in your mind, and count the computers. The laptop, the phone, perhaps a games console. Have you finished?

The washing machine has one. The microwave oven, too, and the electric toothbrush, the remote control, the headphones, the smoke detector, the kitchen scales, the bathroom thermometer. In a modern car, there are often more than a hundred. Each of them contains a small chip with a processor, and a program is running in it, day and night.

Somebody has written each of these programs, and most of them were written in C. They have no screen, no keyboard and no files. Nobody starts them, and they never end. When the current comes, they begin, and when it goes, they stop.

The first program that everybody writes for such a chip does not print `Hello, World`. How should it, without a screen? It lets a lamp blink. You will write it in this chapter: first for a chip that is only simulated on your computer. And then, without changing a single line, as machine code for a real kind of processor. An *emulator* will execute it, a program that imitates this processor instruction by instruction.

::: goals
- Say what firmware is, and what is different from a normal program
- Switch an LED on and off by writing to an address
- Explain why the main loop never ends
- Build a program for a Cortex-M3, and let it run in QEMU
- Say what a simulation can show, and what it cannot
:::

## What is firmware? [Core]

**Firmware** is the program that lives in a device and makes it work. The chip on which it runs is usually a **microcontroller**: a processor, memory, and connections to the outside world, all in one single piece, often for less than one euro. The part that executes the instructions is called the **core**.

| | A program under Linux | Firmware on a small chip |
|---|---|---|
| who starts it? | the user, or another program | the current |
| below it | the operating system | nothing |
| memory | gigabytes | often 16 to 512 *kilo*bytes |
| where is the program? | on the disk, and is loaded | fixed in the flash memory of the chip, which keeps its content without current |
| output | screen, files, network | *pins*, small metal legs that carry a voltage or do not |
| end | `return 0` | never |
| after a wrong pointer | "Segmentation fault" | anything: standing still, wrong values, a new start |

The language remains the same. Pointers, structures, bits, `volatile`: you already know everything that you need for it. What is new is that there is nobody any more between you and the hardware.

## An LED is a bit at an address [Core]

How does one switch on a lamp from C? There is no function for it, and no keyword. The makers of the chip have connected certain *addresses* with the hardware. Such a place is called a **register**. If you write a number there, no memory cell changes. Something happens.

On the board that we use in this part, two green LEDs belong to the register at the address `0x40028000`. Bit 0 is the first LED, and bit 1 the second one:

```layers alt="The LED register at address 0x40028000 with 32 bits. Bits 31 to 2 are not used here, bit 1 is LED 1, bit 0 is LED 0."
**bits 31 to 2** | **bit 1** | **bit 0**
not used here | LED 1 | LED 0
```

So "switch on LED 0" is an assignment. For this, one needs a pointer to this address:

```c
#define LEDS (*(volatile uint32_t *)0x40028000)

LEDS = 1;                   /* bit 0 is 1: LED 0 is on */
LEDS = 0;                   /* both off */
```

Read the first line from the inside to the outside: `0x40028000` is a number. The cast turns it into a pointer to a `volatile uint32_t`, and the star in front follows this pointer. After that, `LEDS` can be used like a variable, only that it lies in the hardware.

`volatile` is necessary here. Without it, the compiler would think: "nobody reads this variable, and nobody needs the 1 before it becomes 0". You have seen this in [volatile](13-07-volatile.md).

Controlling hardware in this way, by addresses, is called **memory-mapped I/O** (input/output). The processor does not know that there is an LED behind the address. For it, it is an ordinary store instruction.

::: mental-model The switchboard in the basement
Imagine a long row of letter boxes. If you put a note into most of them, it simply lies there, until you take it out again. This is the memory. But some boxes have no bottom. Behind them, a cable leads to somewhere in the house. Whoever puts in a 1 there switches on the light in the stairwell.

From the outside, both kinds look the same. Only the plan of the house, the *data sheet*, tells you which box leads where.

**Where this breaks down:** from a letter box, one takes out what one has put in. With a register, this need not be so. Some show something quite different when reading from what was written, and some cannot be read at all.
:::

## First on the PC [Core]

One can test firmware on a PC, if one replaces the hardware by something that behaves similarly. On your PC, there is no LED behind `0x40028000`, and writing there would crash the program. So we put this decision into a header, `board.h`:

```c file=board.h
#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

#ifdef __arm__                          /* the real address on the board */
#define LEDS (*(volatile uint32_t *)0x40028000)
#else                                   /* on the PC: an ordinary variable */
extern volatile uint32_t simulated_leds;
#define LEDS simulated_leds
#endif

/* Bit 0: LED 0. Bit 1: LED 1. */
enum { LED0 = 1u << 0, LED1 = 1u << 1 };

void wait_ms(int ms);

#endif
```

The compiler for the chip defines `__arm__`, and the one for a usual PC does not. (If your PC itself has an ARM processor with 64 bits, `__aarch64__` is defined there, and not `__arm__`. So this works, too.)

And here is the whole firmware:

```c file=blink.c std=gnu17 with="sim.c"
#include "board.h"

int main(void)
{
    for (;;) {
        LEDS = LED0;
        wait_ms(500);
        LEDS = 0;
        wait_ms(500);
    }
}
```

`for (;;)` is a loop without a condition, so it never ends. This is right here. Where should `main` return to? There is nobody who has called it and who is waiting for a result.

For the PC, the function `wait_ms` is still missing. In the simulation, it does not really wait. It writes down what the LEDs show during this time. After 3 simulated seconds, it prints the picture, and ends the program:

```c file=sim.c std=gnu17 part
#include <stdio.h>
#include <stdlib.h>
#include "board.h"

/* The board on the PC. One character stands for 100 ms. */
enum { STEP = 100, STEPS = 30, LED_COUNT = 2 };

volatile uint32_t simulated_leds;

static void print_and_end(char picture[LED_COUNT][STEPS + 1])
{
    for (int led = 0; led < LED_COUNT; led++) {
        printf("LED %d  %s\n", led, picture[led]);
    }
    exit(0);
}

void wait_ms(int ms)
{
    static char picture[LED_COUNT][STEPS + 1];
    static int now = 0;                         /* simulated time in ms */

    for (int i = 0; i < ms; i++) {
        if (now % STEP == 0) {
            for (int led = 0; led < LED_COUNT; led++) {
                picture[led][now / STEP] = simulated_leds >> led & 1u ? '#' : '.';
            }
        }
        now++;
        if (now == STEP * STEPS) {
            print_and_end(picture);
        }
    }
}
```

```output for=blink.c
LED 0  #####.....#####.....#####.....
LED 1  ..............................
```

(Compile it with `gcc -std=gnu17 blink.c sim.c -o blink`.) Half a second on, half a second off, three times in three seconds. LED 1 stays dark.

You do not have to understand each line of `sim.c`. It is the test bench, and not the firmware. In the firmware, there is not a single `printf`.

```quiz
Q: What happens if you write `*(volatile uint32_t *)0x40028000 = 1;` in a normal program on your PC?
- [ ] An LED on the keyboard goes on :: The address only has this meaning on our board.
- [x] The program crashes, normally with a segmentation fault :: Yes. This address does not belong to your process.
- [ ] Nothing, the line is skipped :: `volatile` even forces the compiler to execute it.
why: Which hardware lies behind which address is different for each chip. On a PC with an operating system, a program may not get there at all.
```

## Now on the chip [Core]

The real thing needs three more pieces:

- **another compiler:** `arm-none-eabi-gcc` (on Ubuntu: `sudo apt install gcc-arm-none-eabi qemu-system-arm`) runs on your PC, but creates machine code for ARM. (`none` means: without an operating system.) This is called *cross-compiling*.
- **two files that prepare the start:** `startup.c` and `chip.ld`. They say what the processor does first, and what goes where in the memory. For the moment, we simply use them. You find them, like all files of this chapter, in the folder `code/16-01-blink-a-simulated-led/`. They are explained in [Startup code](16-08-startup-code.md) and [Linker scripts](16-09-linker-scripts.md).
- **a chip.** We use **QEMU**, a program that imitates whole computers. Our board is called `mps2-an385`, with a Cortex-M3. This is one of the most widespread processor cores for microcontrollers.

On the board, `wait_ms` must really wait. For this, there is another register. At the address `0x40028014`, the board counts up by itself, 100 times per second. So one count takes 10 ms, and 500 ms are 50 counts. (Times below 10 ms are not possible with it.)

```c file=chip.c part
#include "board.h"

/* Counts up by itself, 100 times per second. Only for reading. */
#define CLOCK_100HZ (*(const volatile uint32_t *)0x40028014)

void wait_ms(int ms)
{
    uint32_t start = CLOCK_100HZ;

    while (CLOCK_100HZ - start < (uint32_t)ms / 10) {
        /* look again, until enough time has passed */
    }
}
```

Look at this loop with the eyes of a normal programmer: nobody in it changes anything, so it would have to run for ever. But the number changes, because hardware is behind it. This is the other half of memory-mapped I/O: *reading* a register asks the device.

```c file=startup.c hidden part
#include <stdint.h>

/* The first thing that runs. Explained in chapter 16-08. */
extern uint32_t stack_top, data_begin, data_end, data_source, bss_begin, bss_end;
int main(void);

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
    for (;;) {
        /* main must not return. If it does, stay here. */
    }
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

Now we build it, and let it run for a bit more than two seconds. The option `-trace "led_change*"` makes QEMU report each change of an LED, and `grep` picks out ours, which is called `USERLED0` there:

```console needs="qemu-system-arm"
$ arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -O2 -Wall -ffreestanding -nostdlib -T chip.ld startup.c chip.c blink.c -o blink.elf
$ timeout 2.3 qemu-system-arm -M mps2-an385 -display none -serial none -monitor none -kernel blink.elf -trace "led_change*" 2>&1 | grep USERLED0
led_change_intensity LED desc:'USERLED0' color:green intensity 0% -> 100%
led_change_intensity LED desc:'USERLED0' color:green intensity 100% -> 0%
led_change_intensity LED desc:'USERLED0' color:green intensity 0% -> 100%
led_change_intensity LED desc:'USERLED0' color:green intensity 100% -> 0%
led_change_intensity LED desc:'USERLED0' color:green intensity 0% -> 100%
$ arm-none-eabi-size blink.elf
   text	   data	    bss	    dec	    hex	filename
    176	      0	      0	    176	     b0	blink.elf
```

It blinks. (The first line comes from QEMU itself. When switching on, it begins with all lamps on. So our first `LEDS = LED0` changes nothing for LED 0. After that, every line is half a second later than the one before.) `blink.c` was not changed for this. Below it, there is no Linux, no C library and no other program: after switching on, the very first instruction that the processor executes is one of ours.

`timeout` ends QEMU, because the firmware never ends by itself. If you start it without `timeout`, Ctrl+C ends it. And the last command shows how small everything is: the complete program with its preparations is smaller than this paragraph.

```flow alt="blink.c is built twice: with sim.c by gcc for the PC, which prints a picture, and with chip.c, startup.c and chip.ld by arm-none-eabi-gcc for the chip, which runs in QEMU or on a real board." tree
`blink.c`: the firmware -> with `sim.c`, by `gcc` -> runs on the PC, and prints a picture
`blink.c`: the firmware -> with `chip.c`, `startup.c`, `chip.ld`, by `arm-none-eabi-gcc` -> runs on the chip, in QEMU
```

## Mistakes everyone makes [Core]

::: mistake One LED switches off the other one
First, LED 0 should go on, and one second later, LED 1 *in addition*:

```c file=both.c std=gnu17 with="sim.c" broken
#include "board.h"

int main(void)
{
    LEDS = LED0;
    wait_ms(1000);
    LEDS = LED1;                /* wrong: LED 0 goes off */
    for (;;) {
        wait_ms(1000);
    }
}
```

```output for=both.c
LED 0  ##########....................
LED 1  ..........####################
```

**What you see:** as soon as LED 1 goes on, LED 0 goes off.

**Why:** both LEDs are in the *same* register. `LEDS = LED1` writes all 32 bits, and in this number, bit 0 is 0.

**How to avoid it:** only change your own bit. `LEDS |= LED1;` switches on, `LEDS &= ~LED1;` switches off, `LEDS ^= LED1;` changes over. You know this from [Bitwise basics](04-12-bitwise-basics.md). (There is a trap in it as soon as interrupts are added. More about this in [Register hazards](16-04-register-hazards.md).)
:::

::: mistake Forgetting volatile
```c file=forgetful.c part
#include <stdint.h>

#define LEDS (*(uint32_t *)0x40028000)          /* volatile is missing */

void flash(void)
{
    LEDS = 1;
    for (int i = 0; i < 1000000; i++) {
        /* wait a little */
    }
    LEDS = 0;
}
```

```console
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - forgetful.c | sed -n '/^flash:/,/bx/p' | grep -v '@'
flash:
	movs	r2, #0
	ldr	r3, .L3
	str	r2, [r3]
	bx	lr
```

**What you see:** the LED never goes on. Without the optimiser, it works.

**Why:** there is only one `str` (store) in the machine code, the one with the 0. The compiler believes that nobody sees the 1 before it is overwritten, so it has thrown it away. The loop has disappeared as well, because it does nothing.

**How to avoid it:** every access to a register needs `volatile`. And for waiting, one asks a clock, as in `chip.c`, and does not count in an empty loop. In the headers of the chip makers, it is always there.
:::

Two more in one line each:

- **`main` returns.** On a chip, the program then runs on somewhere, or stops. So the main loop is always endless.
- **Blinking without waiting.** The LED then changes a million times per second. The eye only sees that it is half as bright.

::: tip No board? No problem. With a board?
Everything in Parts 16 to 19 runs in QEMU, so you do not need to buy anything. If you want to have something real on your table, a board such as the *Nucleo-F103RB* (Cortex-M3) is suitable. But there, the addresses are different, and one has to wake up the pins first (this is the subject of the next chapter). The way there is described at the end of the chapters concerned. NOT TESTED for this book: no real board was available.
:::

### What a simulation cannot show

| Already on the PC | In QEMU as well | Only on a real board |
|---|---|---|
| the logic: which bit, in which order | whether the program starts at all | whether the LED is connected the right way round |
| calculations, tables, state machines | the registers that QEMU knows | exact times: QEMU does not count single clock cycles |
| sanitizers, tests, gdb | crashes and wrong addresses | electrical things, and how long the battery lasts |

That is why one works in three steps: first the PC, then the emulator, then the real hardware. Most mistakes are already found in the first step, where searching is easy.

::: in-firmware You are there
From now on, this box is no longer necessary. The rest of the book *is* firmware.
:::

::: wondering Why does everybody begin with an LED?
Because it answers the most important question: "Is my program running at all?" On a new board, a hundred things can be wrong: the power supply, the cable, the linker script, the clock. If the LED blinks, all of them are right. Experienced developers do this first on each new board, too. And many devices keep the LED later as a sign of life.
:::

## A look at the machine code [Deeper]

What does the processor really do when an LED goes on? One can take the finished program apart:

```console setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -O2 -ffreestanding -nostdlib -T chip.ld startup.c chip.c blink.c -o blink.elf"
$ arm-none-eabi-objdump -d --no-show-raw-insn blink.elf | sed -n '/<main>:/,/^$/p'
0000008c <main>:
  8c:	movs	r5, #1
  8e:	push	{r3, lr}
  90:	ldr	r4, [pc, #24]	@ (ac <main+0x20>)
  92:	mov.w	r0, #500	@ 0x1f4
  96:	str	r5, [r4, #0]
  98:	bl	68 <wait_ms>
  9c:	movs	r3, #0
  9e:	mov.w	r0, #500	@ 0x1f4
  a2:	str	r3, [r4, #0]
  a4:	bl	68 <wait_ms>
  a8:	b.n	92 <main+0x6>
  aa:	nop
  ac:	.word	0x40028000
```

You know the instructions from [Reading assembly](13-15-reading-assembly.md). The address `0x40028000` is loaded into a register of the processor. (The word has two meanings: *processor registers* such as `r4` are the fast storage places in the core. *Hardware registers* such as `LEDS` have an address.) After that, each switching is one single instruction: `str`. At the end, a jump leads back to the beginning. There is no way out.

## Details [Expert]

- **The cast from a number to a pointer** is implementation-defined (section 6.3.2.3 of the C standard). All compilers for microcontrollers do what one expects.
- **Which addresses are permitted?** With a Cortex-M, the address space is divided in a fixed way: from `0x00000000` the program, from `0x20000000` the RAM, from `0x40000000` the devices. The area for devices has special properties: the processor does not change the order of accesses there, and does not execute any code from it.
- **`mps2-an385`** is not a board that one can buy in a shop. It is a development board of the company Arm. Its registers are described in the document "Application Note AN385". For learning, it has an advantage: QEMU imitates it well.
- **`-ffreestanding`** tells the compiler that there is no complete C library, and that `main` has no special meaning. `-nostdlib` tells the linker not to add any libraries or start files.
- **Reading `LEDS` back** works on this board. With other chips, there are separate registers for writing and for reading. So the data sheet decides whether `|=` is possible.

## Exercises [Core]

Copy `board.h` and `sim.c` from `code/16-01-blink-a-simulated-led/` into your folder. Compile with `gcc -std=gnu17 ex1.c sim.c -o ex1`.

::: exercise 1 What do the lamps do?
Draw the picture for both LEDs, with one character for 100 ms: `#` for on, `.` for off. The simulation runs for 3 seconds, so there are 30 characters.

```c file=ex1.c std=gnu17 with="sim.c"
#include "board.h"

int main(void)
{
    LEDS = LED1;
    for (;;) {
        wait_ms(200);
        LEDS ^= LED0;
        wait_ms(300);
        LEDS ^= LED0 | LED1;
    }
}
```

Then replace the second `^=` by `=`, and predict again.

::: hint
Write down the register after each line: at first, it is `10` in binary.
:::

::: solution
```output for=ex1.c
LED 0  ..###..###..###..###..###..###
LED 1  #####.....#####.....#####.....
```

At the beginning, the register is `10`. After 200 ms, bit 0 changes: `11`. After another 300 ms, both change: `00`. 200 ms later, `01`, and then 300 ms later, `10` again. So everything repeats after one second.

With `=` in the last line, the register is always `11` there. Then `^= LED0` makes `10` out of it after 200 ms, for 300 ms. So LED 1 stays on, and LED 0 is on for 200 ms and off for 300 ms from then on.
:::
:::

::: exercise 2 The heartbeat
Many devices do not blink evenly, but like a heart: two short beats, and then a pause. Complete the program for LED 0: 100 ms on, 100 ms off, 100 ms on, 700 ms off. LED 1 should be on all the time, and must not flicker.

```c file=ex2-start.c std=gnu17 starter with="sim.c"
#include "board.h"

static void beat(void)
{
    /* TODO: LED 0 on for 100 ms, without changing LED 1 */
    wait_ms(100);
}

int main(void)
{
    for (;;) {
        beat();
        wait_ms(100);
        beat();
        wait_ms(700);
    }
}
```

::: hint
`|=` for switching on, `&= ~` for switching off. And who switches on LED 1?
:::

::: solution
```c file=ex2.c std=gnu17 with="sim.c"
#include "board.h"

static void beat(void)
{
    LEDS |= LED0;
    wait_ms(100);
    LEDS &= ~LED0;
}

int main(void)
{
    LEDS |= LED1;
    for (;;) {
        beat();
        wait_ms(100);
        beat();
        wait_ms(700);
    }
}
```

```output for=ex2.c
LED 0  #.#.......#.#.......#.#.......
LED 1  ##############################
```
:::
:::

::: exercise 3 The level crossing
At a level crossing, two lamps blink in turns: when one is on, the other one is off, each for 500 ms. This program does something else. Find the mistake, and repair it.

```c file=ex3-start.c std=gnu17 starter with="sim.c"
#include "board.h"

int main(void)
{
    LEDS = LED0;
    for (;;) {
        wait_ms(500);
        LEDS |= LED1;
        LEDS &= LED0;
        wait_ms(500);
        LEDS |= LED0;
        LEDS &= LED1;
    }
}
```

::: hint
What remains after `&= LED0`? And what should remain?
:::

::: solution
```c file=ex3.c std=gnu17 with="sim.c"
#include "board.h"

int main(void)
{
    LEDS = LED0;
    for (;;) {
        wait_ms(500);
        LEDS |= LED1;
        LEDS &= ~LED0;
        wait_ms(500);
        LEDS |= LED0;
        LEDS &= ~LED1;
    }
}
```

```output for=ex3.c
LED 0  #####.....#####.....#####.....
LED 1  .....#####.....#####.....#####
```

The `~` was missing. `LEDS &= LED0` keeps *only* bit 0, and deletes all others. It is even shorter with `LEDS ^= LED0 | LED1;`, because both always change over at the same time.
:::
:::

::: exercise 4 An alarm with a pattern
Write `ex4.c`. LED 0 blinks fast: 100 ms on, 100 ms off, five times. Then it is off for 500 ms. All this repeats without end. LED 1 shows the alarm itself: it is on during the five flashes (for 1000 ms altogether), and off during the pause. Store the durations and the number in an `enum`, so that they are easy to change.

::: hint
An inner loop for the five flashes, and the outer one without end.
:::

::: solution
```c file=ex4.c std=gnu17 with="sim.c"
#include "board.h"

enum { FLASHES = 5, FLASH_MS = 100, PAUSE_MS = 500 };

int main(void)
{
    for (;;) {
        LEDS |= LED1;
        for (int i = 0; i < FLASHES; i++) {
            LEDS |= LED0;
            wait_ms(FLASH_MS);
            LEDS &= ~LED0;
            wait_ms(FLASH_MS);
        }
        LEDS &= ~LED1;
        wait_ms(PAUSE_MS);
    }
}
```

```output for=ex4.c
LED 0  #.#.#.#.#......#.#.#.#.#......
LED 1  ##########.....##########.....
```

In the emulator, the same file runs with `chip.c` in place of `sim.c`.
:::
:::

::: challenge 5 Morse code
Write `ex5.c`. LED 0 sends the text `ET` in Morse code, again and again. A dot is on for 100 ms, and a dash for 300 ms. After each of them, there is a pause of 100 ms. After each letter, 200 ms more, and after the text, another 400 ms more. Write a function `send(const char *text)`, which gets normal letters, so `send("ET")`. It looks up the code of each letter in a table from A to Z, in which `.` stands for a dot and `-` for a dash. Other characters are ignored. LED 1 stays off.

The table: A `.-`, B `-...`, C `-.-.`, D `-..`, E `.`, F `..-.`, G `--.`, H `....`, I `..`, J `.---`, K `-.-`, L `.-..`, M `--`, N `-.`, O `---`, P `.--.`, Q `--.-`, R `.-.`, S `...`, T `-`, U `..-`, V `...-`, W `.--`, X `-..-`, Y `-.--`, Z `--..`

Test it also with `SOS`. (The simulation ends after 3 seconds, so you only see the beginning.)

::: hint
`static const char *const codes[26]`, and the place is `letter - 'A'`.
:::

::: solution
```c file=ex5.c std=gnu17 with="sim.c"
#include "board.h"

enum { DOT_MS = 100, DASH_MS = 300, GAP_MS = 100, LETTER_MS = 200, TEXT_MS = 400 };

static const char *const codes[26] = {
    ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..",
    "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-",
    "-.--", "--.."
};

static void send_letter(const char *code)
{
    for (; *code != '\0'; code++) {
        LEDS |= LED0;
        wait_ms(*code == '.' ? DOT_MS : DASH_MS);
        LEDS &= ~LED0;
        wait_ms(GAP_MS);
    }
    wait_ms(LETTER_MS);
}

static void send(const char *text)
{
    for (; *text != '\0'; text++) {
        if (*text >= 'A' && *text <= 'Z') {
            send_letter(codes[*text - 'A']);
        }
    }
    wait_ms(TEXT_MS);
}

int main(void)
{
    for (;;) {
        send("ET");
    }
}
```

```output for=ex5.c
LED 0  #...###.......#...###.......#.
LED 1  ..............................
```

Both words `const` in the table are important on a chip: it can then stay in the flash memory, and does not need any of the scarce RAM.
:::
:::

## Quiz [Core]

```quiz
Q: What is a hardware register?
- [ ] a variable of the compiler :: Variables lie in normal memory.
- [x] a place with an address that is connected with the hardware :: Yes. Writing or reading there makes something happen, or asks something.
- [ ] a list of all devices :: This is a device tree or a data sheet.
why: For the processor, it is an ordinary address. What happens there is decided by the chip.

Q: Why does the main loop of firmware never end?
- [x] There is nothing to which `main` could return :: Yes. No operating system, no shell.
- [ ] because the compiler removes `return` :: It does not do that.
- [ ] so that the LED does not go out :: It would even stay on. But the device would no longer do anything.
why: The device should work as long as there is current.

Q: `LEDS = LED1;` What happens with LED 0?
- [ ] nothing :: The assignment writes all bits of the register.
- [ ] It goes on :: Its bit is 0 in the new number.
- [x] It goes off :: Yes. Only `|=` leaves the other bits as they are.
why: One register, many lamps: change only your own bit.

Q: `while (CLOCK_100HZ - start < 50) { }` Why does this loop end?
- [ ] The compiler counts along :: It does not know this register.
- [ ] It does not end :: It would not end with a normal variable.
- [x] The hardware changes the number, and `volatile` makes the program look each time :: Yes.
why: Reading a register asks the device.

Q: The program runs perfectly in QEMU. What do you *not* know yet?
- [ ] whether the right bits are written :: QEMU has shown this.
- [x] whether the times are exact to the microsecond on the real board :: Yes. QEMU does not count clock cycles.
- [ ] whether the program starts :: It has started there.
why: An emulator shows the logic, and not the electricity and the exact timing.
```

::: summary
- Firmware is the program inside a device. It starts with the current, has no operating system below it, and never ends.
- Hardware is controlled over registers: places with fixed addresses. `*(volatile uint32_t *)address` makes them usable in C.
- One register often contains several things. Change single bits with `|=`, `&= ~` and `^=`.
- With a header such as `board.h`, the same firmware runs on the PC and on the chip.
- QEMU runs the real machine code. Exact times and electrical things only show up on a real board.

| Task | Code |
|---|---|
| name a register | `#define LEDS (*(volatile uint32_t *)0x40028000)` |
| switch on | `LEDS \|= LED0;` |
| switch off | `LEDS &= ~LED0;` |
| change over | `LEDS ^= LED0;` |
| main loop | `for (;;) { ... }` |
| build for the chip | `arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb ...` |
| run it | `qemu-system-arm -M mps2-an385 -kernel blink.elf ...` |
:::

An LED, a counter: both were simply "there", at some address. But what else is there in such a chip? Who decides how fast it works, and why does a pin often do nothing at all until one has switched on something else first? For this, we look [inside a microcontroller](16-02-inside-a-microcontroller.md).
