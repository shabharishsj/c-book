# Images and flashing

Somebody has written the first linker script of their own. The program in it is tiny, not even 500 bytes long. In QEMU, it runs without any problem. For the real chip, they turn it into a file with the pure bytes, with the command `objcopy` that you know from [Startup code](16-08-startup-code.md). It takes strangely long. Then they look at the size of the file:

536,870,916 bytes. More than half a gigabyte, for a chip with 64 KB of flash.

The tool has done exactly what it was told to do. The reason is a line of the linker script that you have already met. To find it, one has to know what is really in such a file. We will solve this at the end of the first section.

This is our small example program. The startup file, `say.c` and the linker script `placement.ld` are the ones from [Attributes and placement](16-10-attributes-and-placement.md):

```c file=main.c part
#include "say.h"

int answer = 42;

int main(void)
{
    say_number("answer", (uint32_t)answer);
    return 0;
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

```c file=startup.c part hidden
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

typedef void (*handler)(void);

__attribute__((section(".vectors"), used))
static const union {
    const void *stack;
    handler function;
} vectors[16] = {
    [0] = {.stack = &stack_top},
    [1] = {.function = reset},
    [2] = {.function = nmi},
    [3] = {.function = fault},                  /* HardFault */
    [4] = {.function = fault},                  /* memory protection */
    [5] = {.function = fault},                  /* bus */
    [6] = {.function = fault},                  /* invalid instruction */
    [11] = {.function = svc},
    [14] = {.function = pendsv},
    [15] = {.function = systick}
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

::: goals
- Say what is in an ELF, a BIN and a HEX file, and when you need which one
- Read a line of a HEX file by hand
- Explain why flash must be erased before it is written
- Follow the ways on which a program gets into a chip
- Check that what is in the chip is really what you have built
:::

## Three forms of the same program [Core]

The linker delivers an ELF file. From it, `objcopy` can make two other forms:

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -g -T placement.ld startup.c say.c main.c -o hello.elf
$ arm-none-eabi-size hello.elf
   text	   data	    bss	    dec	    hex	filename
    472	      4	      0	    476	    1dc	hello.elf
$ arm-none-eabi-objcopy -O binary hello.elf hello.bin
$ arm-none-eabi-objcopy -O ihex hello.elf hello.hex
$ wc -c hello.bin hello.hex
 476 hello.bin
1389 hello.hex
1865 total
$ test $(stat -c %s hello.elf) -gt 50000 && echo "the ELF file is larger than 50000 bytes"
the ELF file is larger than 50000 bytes
```

(`build` and `board` are the abbreviations from the last chapters: the compiler for the Cortex-M3 with its options, and QEMU. `-O binary` and `-O ihex` choose the form of the output. `stat -c %s` prints the size of a file.)

The program itself has 476 bytes (text + data). Everything else in the files is information *about* it:

- **ELF** contains the program, its addresses, the names of all functions, and with `-g` everything that a debugger needs. That is why it is so much larger. None of this gets into the chip.
- **BIN** contains the pure bytes, exactly as they will lie in the flash, and *nothing else*. Not even the address at which they belong. You have to know it yourself.
- **HEX** contains the bytes *and* their addresses, as readable text, with a checksum in each line.

The bytes that finally lie in the flash are called the **image** of the program. All three files contain it, each packed in a different way.

::: mental-model Furniture on its way
The ELF file is the whole removal van from [Cross compiling](16-07-cross-compiling.md): furniture, lists, labels, the plans of the architect. The BIN file is only the furniture, in one long row, in the right order. Whoever unloads it must be told where the row begins. The HEX file is the furniture in numbered packets. On each packet, there is a note: "room 0x10, 16 pieces, checksum so-and-so."

**Where this breaks down:** in a row of furniture, one can leave a gap. A BIN file cannot. If two things are far apart in the memory, all the empty space between them is filled in with real bytes.
:::

### The puzzle of the half gigabyte

This last sentence solves the puzzle. In a right script, the block for `.data` ends with `} > ram AT > flash`. The author of this one had forgotten the last part, `AT > flash`. So the starting values were not stored behind the code in the flash, but at `0x20000000`, in the RAM. We build this mistake again (`sed` removes the words from our script):

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ sed 's/ AT > flash//' placement.ld > bad.ld
$ build -T bad.ld startup.c say.c main.c -o bad.elf
$ arm-none-eabi-readelf -l -W bad.elf | grep -E 'VirtAddr|LOAD' | tr -s ' '
 Type Offset VirtAddr PhysAddr FileSiz MemSiz Flg Align
 LOAD 0x010000 0x00000000 0x00000000 0x001d8 0x001d8 R E 0x10000
 LOAD 0x020000 0x20000000 0x20000000 0x00004 0x00004 RW 0x10000
$ echo $((0x20000000 + 4))
536870916
```

Look at the column PhysAddr. This is the LMA, the address at which something is stored. The first part goes to 0, and the second one, with 4 bytes, to `0x20000000`.

A BIN file knows no addresses. The first byte in the file is the one for the lowest address, the second byte is for the next address, and so on. So the 4 bytes for `0x20000000` can only stand at place `0x20000000` in the file, and `objcopy` has to fill in everything before them: more than 500 million zeros. The last line calculates where the file ends, behind these 4 bytes. This is the size from the beginning of the chapter.

And why did it work in QEMU? QEMU read the ELF file, and put the 4 bytes directly into the RAM. A real chip cannot do that. There, the RAM is empty after switching on.

A HEX file of the same program would have only about 1400 bytes, because it can give a new address in the middle. But it would be just as useless on the chip, for the same reason.

So if a BIN file is much larger than `text + data`, look at the PhysAddr column.

## Reading a HEX file [Core]

The HEX format is plain text. Here are the first three lines and the last four:

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -g -T placement.ld startup.c say.c main.c -o hello.elf; arm-none-eabi-objcopy -O ihex hello.elf hello.hex"
$ head -3 hello.hex
:1000000000500020430000004100000051010000AA
:1000100051010000510100005101000000000000EA
:10002000000000000000000000000000410000008F
$ tail -4 hello.hex
:0801D0006E73776572000000F8
:0401D8002A000000F9
:0400000300000043B6
:00000001FF
```

Each line is a **record**. It begins with a colon, and then there are only hexadecimal digits, two for each byte. Take the second of the last four lines, `:0401D8002A000000F9`. It contains the 42:

```layers alt="The record 04 01D8 00 2A000000 F9: 4 data bytes, address 01D8, type 00, the data 2A 00 00 00, and the checksum F9."
**`:`** | **`04`** | **`01D8`** | **`00`** | **`2A000000`** | **`F9`**
begin | how many data bytes | address | type | the data | checksum
```

So: 4 bytes belong to the address `0x01D8`, and they are `2A 00 00 00`. `0x2A` is 42, and in the *data*, the smallest byte comes first, as in the memory of the chip. In the *address*, it is the other way round: `01D8` is written as we write numbers. This is the starting value of `answer`, directly behind the code.

The **type** says what kind of record it is:

| Type | Meaning |
|---|---|
| `00` | data |
| `01` | the end of the file. Always the last line: `:00000001FF` |
| `04` | the upper 16 bits of all following addresses |
| `03`, `05` | the address at which the program starts (two ways of writing it). A Cortex-M takes it from the vector table, so it is ignored |

Type `04` is necessary because there is only room for 16 bits of address in each line. Many chips have their flash at `0x08000000`. There, the file begins with `:020000040800F2`. This means: "from now on, put `0x0800` in front of every address."

The **checksum** protects against mistakes on the way. You add up all bytes of the line, and take only the lowest 8 bits. The checksum is the number that one has to add so that these lowest 8 bits become `00`:

`04 + 01 + D8 + 00 + 2A + 00 + 00 + 00 = 0x107`. The lowest 8 bits are `07`. And `07 + F9 = 0x100`, so the lowest 8 bits are 0. Right.

If one digit arrives wrongly, the sum is no longer 0, and the programming device refuses the line.

::: fun-fact A format for paper
Why is there text in it, and not simply the bytes? The format is from Intel, from 1973. It was made for the *Intellec*, the computer with which one developed programs for the first microprocessors. Such a program was stored on a long strip of paper with punched holes, one row of holes for each character. The devices for these strips were made for text, so the program had to become text, too. And paper is not reliable: a strip can tear, or a hole can be blocked by dust. So each line got its own length and its own checksum, and the reader could notice the mistake.

The paper tape has long disappeared. But the format has survived, because it can do two things that a BIN file cannot: it knows its addresses, and one can look at it with any editor. Motorola had a similar idea. Their format is called *S-record*, and its lines begin with `S`. (`objcopy -O srec` makes it.)
:::

```quiz
Q: What does the line `:020000040800F2` mean?
- [ ] 2 bytes of data for the address 0x0408 :: Count: the address is `0000`, and then comes the type `04`.
- [x] The following addresses belong to 0x0800xxxx :: Yes. 2 bytes, type 04, and the bytes are `08 00`.
- [ ] The program has 0x0800 bytes :: No record contains the length of the whole program.
why: Length 02, address 0000, type 04, data 0800, checksum F2.
```

## Flash is not RAM [Core]

Now the bytes have to get into the flash. In the RAM, one simply writes. Flash has three rules of its own, and they explain everything that programming devices do:

**1. Erased flash contains only ones.** Every byte reads `0xFF`.

**2. Writing can only turn ones into zeros.** Never the other way round. (Some chips are even stricter, see the section for experts.)

**3. Erasing works only for a whole block at a time.** Such a block is called a **page** or **sector**. Depending on the chip, it has 1 KB, 4 KB, or even 128 KB. Erasing one takes some milliseconds up to more than a second.

What happens if somebody forgets to erase? This program imitates one byte of flash:

```c file=flash-byte.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static uint8_t cell = 0xFF;                     /* erased */

static void program(uint8_t value)
{
    cell &= value;                              /* only 1 -> 0 is possible */
    printf("wrote %02X, now there is %02X%s\n", (unsigned)value, (unsigned)cell,
           cell == value ? "" : "  <- wrong");
}

int main(void)
{
    program(0xA5);
    program(0x5A);
    cell = 0xFF;
    printf("erased\n");
    program(0x5A);
    return 0;
}
```

```output for=flash-byte.c
wrote A5, now there is A5
wrote 5A, now there is 00  <- wrong
erased
wrote 5A, now there is 5A
```

The first writing is right. The second one goes wrong: where a 0 was already, it remains. A 1 survives only where *both* values have one. `A5` is 1010 0101, and `5A` is 0101 1010, so there is no such place, and everything is 0. After erasing, it works.

So the order is always: **erase, write, check**.

A flash does not last for ever, either. Each erasing wears out the page a little. Typical chips promise 10,000 or 100,000 times. If you only install new firmware now and then, you will never reach this. But a program that writes a setting into the same page every second reaches 10,000 in less than three hours. How one does this better follows in Part 19.

::: mistake The neighbour in the same page
**What you see:** a device saves the new target temperature. Afterwards, the target is right, but the serial number of the device is gone. There, one now reads `FFFFFFFF`.

**Why:** both lie in the same page. To write the target, the program had to erase the page, and this erased the serial number as well. Then it wrote back only the target.

**How to avoid it:** put things that change at different times into different pages. If this is impossible: copy the page into the RAM, change it there, erase, and write back the *whole* page. (If the power fails in between, everything is lost. So the first way is better.)
:::

## Ways into the chip [Core]

There are three usual ways from your PC into the flash:

```flow alt="From the ELF, HEX or BIN file to the flash: through a debug probe with SWD, through the bootloader of the maker with a serial port or USB, or through your own bootloader."
Program file -> Which way?
Which way? -SWD-> A debug probe writes the flash through the debug pins -> New program in the flash [good]
Which way? -boot pin-> The bootloader of the maker receives it over serial port or USB -> New program in the flash
Which way? -update-> Your own bootloader receives it -> New program in the flash
```

**1. With a debug probe.** Every Cortex-M has a debug connection with two pins, called **SWD** (*serial wire debug*). A small device between USB and these pins, the *debug probe*, can read and write the memory of the chip, stop the core, and set breakpoints. On many boards for beginners, it is already on the board. This works even if the flash is empty, because the debug connection is part of the hardware. It needs no program in the chip that would answer.

**2. With the bootloader of the maker.** Many chips have a small fixed program in a ROM, as you saw in [Startup code](16-08-startup-code.md). A certain pin decides at the start whether this program runs. If it does, it receives your new program over a serial port or USB. You need no additional device.

**3. With a bootloader of your own.** For devices that are already with the customer: the update comes over the network, a cable, or a memory card. Part 19 builds one.

How does a debug probe write into the flash? Writing into the RAM is easy for it, but flash has to be erased, and needs certain register accesses. So it uses a trick: it first writes a tiny program into the *RAM*, the **flash loader**, and lets the core run it. This one erases and writes the flash. The probe only delivers the data. So it is exactly the function in the RAM from [Attributes and placement](16-10-attributes-and-placement.md). For each family of chips, one needs a different flash loader. This is why you have to tell the flashing software on the PC which chip you have.

### Loading with the debugger

GDB can do all this with one command, `load`. In our experiment, QEMU takes the part of the probe and the chip. (Its simulated flash behaves like RAM, so nothing has to be erased, and no flash loader is needed.) The commands are in a file:

- `target remote | ...` starts QEMU, and connects GDB to it directly. `-S` means: do not start the program yet. What the serial port sends goes into the file `out.txt`.
- `monitor` sends a command to the other side, here to QEMU: do a reset.

```text file=flash.gdb
target remote | qemu-system-arm -M mps2-an385 -display none -monitor none -serial file:out.txt -semihosting -S -gdb stdio
load
compare-sections
monitor system_reset
continue
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -g -T placement.ld startup.c say.c main.c -o hello.elf"
$ gdb-multiarch -q -batch -x flash.gdb hello.elf 2>&1 | grep -E 'Loading|matched|exited'
Loading section .text, size 0x1d8 lma 0x0
Loading section .data, size 0x4 lma 0x1d8
Section .text, range 0x0 -- 0x1d8: matched.
Section .data, range 0x1d8 -- 0x1dc: matched.
[Inferior 1 (process 1) exited normally]
$ cat out.txt
answer 42
```

- `load` writes `.text` to 0 and `.data` behind it, to the LMA. So GDB takes the addresses from the ELF file.
- `compare-sections` reads everything back, and compares. **matched** means that it is right.
- `[Inferior 1 ... exited normally]` is GDB's way of saying that our program has ended.
- After loading, there must be a *reset*. Otherwise, the core would go on somewhere in the old program, with the old stack address.

With a real board, only the first line of the script is different. There, one connects to a program that talks to the probe, for example OpenOCD.

### The usual commands

NOT TESTED: the following commands need a real board. They are here so that you recognise them. *OpenOCD* and *st-flash* are two free programs that talk to a debug probe. The chip is an STM32F103, whose flash begins at `0x08000000`, and the probe is an ST-Link, as on many boards. The two `.cfg` files describe the probe and the chip to OpenOCD:

```text
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program hello.elf verify reset exit"
st-flash write hello.bin 0x08000000
```

Notice the difference. With the ELF file, no address is necessary. With the BIN file, you have to give it, and nobody can check whether it is right.

::: mistake The right file at the wrong place
**What you see:** the programming program reports success. The device does nothing.

**Why:** the BIN file was written to `0x08000000`, but it was linked for `0x08004000`, behind a bootloader. Every address in it, beginning with the vector table, is wrong by `0x4000`. So the core jumps to places where there is nothing. (The opposite happens as well: a file for `0x08000000` is written to `0x08004000`.)

**How to avoid it:** use ELF or HEX wherever possible, because they know their address. If it has to be a BIN file, look at the second word, for example with `xxd -e -g 4 -l 8 program.bin`. This is the address of `reset` (plus 1). It must lie directly behind the address to which you are writing. `0x08004043` in a file that you are writing to `0x08000000` is suspicious.
:::

## Is the right program in the chip? [Core]

"I have flashed it, but nothing has changed." Everybody who writes firmware says this sentence some day. Mostly, one of these is the reason:

- An old file was flashed, because the build had failed without anybody noticing.
- Two folders contain nearly the same project. You changed the one, and flashed the file from the other.
- The flashing broke off with an error, and nobody read the message.

Three habits help:

**1. Read back and compare.** All programming tools can do this. In OpenOCD, it is the word `verify`.

**2. Let the program say who it is.** Print a version at the start. The best one comes from Git, as in [Git basics](11-11-git-basics.md), so that it changes by itself.

**3. Put a checksum into the image.** Then the bootloader can check before each start whether the program is complete. For this, one first makes the image a fixed size. All places that the program does not use get `0xFF`, like erased flash:

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -g -T placement.ld startup.c say.c main.c -o hello.elf"
$ arm-none-eabi-objcopy -O binary --gap-fill 0xFF --pad-to 0x400 hello.elf padded.bin
$ wc -c padded.bin
1024 padded.bin
$ xxd -R never -s 0x1d0 -l 32 padded.bin
000001d0: 6e73 7765 7200 0000 2a00 0000 ffff ffff  nswer...*.......
000001e0: ffff ffff ffff ffff ffff ffff ffff ffff  ................
```

You see the end of the last text, the `2A` of `answer`, and from then on only `ff`. The file now has exactly 1024 bytes. Next, one needs a small program on the PC, which you write yourself. It calculates a checksum over these 1024 bytes, and appends it to the file. Because the size is fixed, the bootloader in the chip knows where to find it: directly behind the 1024th byte. It does the same calculation, and compares. (One byte, as in the HEX file, is too weak for this. One takes a *CRC*, a better kind of checksum with 32 bits. It follows in Part 18.)

::: tip Keep the ELF file
Only the BIN or HEX file goes to the factory. But keep the ELF file of *every* version that has left your house. Suppose that a device notes the address of its last crash, and a customer sends you this number two years later. With `addr2line` and this file, you get the line in the source. A file that you build anew may have other addresses.
:::

::: in-firmware Locking the door
Whoever can connect to SWD can also read your program and copy it. That is why most chips have a *read-out protection*: after setting it, the debugger can no longer read the flash. In many chips, one can remove the protection again, but this erases the whole flash. In some, there is a highest level that can never be undone. Then even you can no longer get in. So never try out this setting on the only board that you have.
:::

::: wondering
**Why does the program run in QEMU although I have never flashed it?** With `-kernel`, QEMU writes the file directly into its simulated memory. It understands ELF and BIN files. For HEX files, there is `-device loader,file=hello.hex`.

**Is my program gone if the power fails while flashing?** Yes, at least in part. With SWD, you simply start again. In a device at the customer's, nobody can do this. That is why one needs a bootloader that is *never* erased, and best of all room for two versions of the program, as in exercise 5 of [Startup code](16-08-startup-code.md).
:::

## Two programs, one file [Deeper]

A factory wants *one* file for the bootloader and the program together. In HEX files, this is easy, because they contain the addresses. (If the programs lie above the first 64 KB, make sure that the second file begins with a record of type 04 of its own. `objcopy` writes one.) One takes the first file without its last line (the end record), and appends the second one:

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -T placement.ld startup.c say.c main.c -o hello.elf"
$ sed 's/ORIGIN = 0x00000000, LENGTH = 64K/ORIGIN = 0x00004000, LENGTH = 48K/' placement.ld > second.ld
$ build -T second.ld startup.c say.c main.c -o second.elf
$ arm-none-eabi-objcopy -O ihex hello.elf boot.hex
$ arm-none-eabi-objcopy -O ihex second.elf app.hex
$ (grep -v '^:00000001FF' boot.hex; cat app.hex) > both.hex
$ grep -c '^:00000001FF' both.hex
1
$ arm-none-eabi-objcopy -I ihex -O binary both.hex both.bin
$ xxd -R never -s 0x4000 -l 16 both.bin
00004000: 0050 0020 4340 0000 4140 0000 5141 0000  .P. C@..A@..QA..
```

Here, both are our small program, only linked for different places. `-I ihex` says that the input is a HEX file. At `0x4000`, there is the vector table of the second program: again the stack address, and then `4340 0000`. The smallest byte comes first, so this is `0x4043`, the address of its own `reset`. In the first program, it was `0x43`. (Nobody starts the second one here. A bootloader would do this.) (For real work, there is the tool `srec_cat`, which also notices if two files overlap.)

## More about files and flash [Expert]

- **UF2** is a format for boards that appear as a USB stick. You drag the file onto it, and it is flashed. It consists of blocks of 512 bytes, and each one contains its own address. So it does not matter in which order the PC writes them.
- **Smallest unit:** many chips cannot write single bytes, but only 2, 4, 8 or 16 at a time, at suitable addresses. Newer ones store additional check bits for each unit (*ECC*), with which they can find and repair wrong bits. There, one may write each unit only *once* after erasing. Otherwise, the check bits would no longer fit.
- **Flash outside of the chip** is connected with a few wires. The program often runs directly from there through a cache (*execute in place*, XIP). In this case, functions that write into the flash must lie in the RAM.
- **`--only-section`** and **`--remove-section`** of `objcopy` take single sections. This is useful for chips with settings at a far-away address, whose section would otherwise blow up the BIN file.
- **Settings of the chip** (*option bytes* or *fuses*) are flash cells of their own: read-out protection, boot source, watchdog. Changing them wrongly can make a chip unusable.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/16-12/`.

::: exercise 1 Without erasing
What does this program print? Work it out on paper first, bit by bit.

```c file=ex1.c std=gnu17
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t cell = 0xFF;
    const uint8_t values[] = {0xF0, 0x3C, 0x31};

    for (int i = 0; i < 3; i++) {
        cell &= values[i];
        printf("%02X\n", (unsigned)cell);
    }
    return 0;
}
```

Which value could you write as a fourth one so that it is stored correctly without erasing? Try your answer.

::: hint
`F0` is 1111 0000, and `3C` is 0011 1100. A 1 remains only where both have a 1.
:::

::: solution
```output for=ex1.c
F0
30
30
```

After the third writing, only two ones are left: `30` is 0011 0000. So without erasing, one can now store only `30` itself, `20`, `10`, and `00`. Some programs use this on purpose: they strike off entries in a list by writing `00` over them, and erase the page only when it is full.
:::
:::

::: exercise 2 The check number
Complete `checksum`. It gets the bytes of a HEX record without the colon and without the checksum, and returns the checksum.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static uint8_t checksum(const uint8_t *bytes, int count)
{
    /* TODO */
    (void)bytes;
    (void)count;
    return 0;
}

int main(void)
{
    const uint8_t data[] = {0x04, 0x01, 0xD8, 0x00, 0x2A, 0, 0, 0};
    const uint8_t upper[] = {0x02, 0x00, 0x00, 0x04, 0x08, 0x00};
    const uint8_t end[] = {0x00, 0x00, 0x00, 0x01};
    const uint8_t zero[] = {0x80, 0x80};

    printf("%02X\n", (unsigned)checksum(data, 8));
    printf("%02X\n", (unsigned)checksum(upper, 6));
    printf("%02X\n", (unsigned)checksum(end, 4));
    printf("%02X\n", (unsigned)checksum(zero, 2));
    return 0;
}
```

::: hint
Add everything up in an `unsigned int`. The number that you have to add to `sum` to reach 0 is `0u - sum`, and of this, only the lowest 8 bits are wanted.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static uint8_t checksum(const uint8_t *bytes, int count)
{
    unsigned int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += bytes[i];
    }
    return (uint8_t)(0u - sum);
}

int main(void)
{
    const uint8_t data[] = {0x04, 0x01, 0xD8, 0x00, 0x2A, 0, 0, 0};
    const uint8_t upper[] = {0x02, 0x00, 0x00, 0x04, 0x08, 0x00};
    const uint8_t end[] = {0x00, 0x00, 0x00, 0x01};
    const uint8_t zero[] = {0x80, 0x80};

    printf("%02X\n", (unsigned)checksum(data, 8));
    printf("%02X\n", (unsigned)checksum(upper, 6));
    printf("%02X\n", (unsigned)checksum(end, 4));
    printf("%02X\n", (unsigned)checksum(zero, 2));
    return 0;
}
```

```output for=ex2.c
F9
F2
FF
00
```

You know the first three from the chapter. The last one shows a frequent mistake: whoever calculates `256 - sum % 256` gets 256 here. In a `uint8_t`, this happens to become 0 again, but not in an `int`.
:::
:::

::: exercise 3 The serial number disappears
This program imitates a page of flash with 8 bytes. The serial number is in bytes 0 to 3, and the target temperature in byte 4. After saving the target, the serial number should still be there, but it is erased. Repair `save_target`. `erase_page` and `program_byte` must stay as they are, because the hardware works like this.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { PAGE = 8, TARGET = 4 };

static uint8_t page[PAGE] = {0x12, 0x34, 0x56, 0x78, 21, 0xFF, 0xFF, 0xFF};

static void erase_page(void)
{
    memset(page, 0xFF, sizeof page);
}

static void program_byte(int place, uint8_t value)
{
    page[place] &= value;
}

static void save_target(uint8_t target)
{
    erase_page();
    program_byte(TARGET, target);
}

int main(void)
{
    save_target(24);
    for (int i = 0; i < PAGE; i++) {
        printf("%02X ", (unsigned)page[i]);
    }
    printf("\n");
    return 0;
}
```

::: hint
Before erasing, you need a copy in the RAM.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { PAGE = 8, TARGET = 4 };

static uint8_t page[PAGE] = {0x12, 0x34, 0x56, 0x78, 21, 0xFF, 0xFF, 0xFF};

static void erase_page(void)
{
    memset(page, 0xFF, sizeof page);
}

static void program_byte(int place, uint8_t value)
{
    page[place] &= value;
}

static void save_target(uint8_t target)
{
    uint8_t copy[PAGE];

    memcpy(copy, page, sizeof copy);
    if (copy[TARGET] == target) {
        return;                                 /* nothing to do: saves an erase */
    }
    copy[TARGET] = target;
    erase_page();
    for (int i = 0; i < PAGE; i++) {
        program_byte(i, copy[i]);
    }
}

int main(void)
{
    save_target(24);
    for (int i = 0; i < PAGE; i++) {
        printf("%02X ", (unsigned)page[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
12 34 56 78 18 FF FF FF
```

`18` is 24 in hexadecimal. The comparison before erasing is not necessary for the exercise, but it makes the flash live longer: if somebody saves the same value again, nothing is erased.
:::
:::

::: exercise 4 What is in this HEX file?
Write `ex4.c`. It reads a HEX file from standard input, and prints which areas of the memory it fills. An area ends where the next data record does not begin directly behind the last one. For each area: `0x08000000: 20 bytes`. At the end, `total 20 bytes`.

It must understand the types `00`, `01` and `04`. For the types `03` and `05`, only the length and the checksum are checked. Otherwise, they are ignored. Type `04` must have exactly 2 data bytes. A data record with 0 bytes changes nothing. Lines may end in `\n` or `\r\n`. After the end record, reading stops. An example:

```text
:020000040800F2
:0400100001020304E2
:020100001234B7
:00000001FF
```

gives

```text
0x08000010: 4 bytes
0x08000100: 2 bytes
total 6 bytes
```

Mistakes (the number is the exit status): a line that does not begin with a colon, with wrong digits, a wrong length, or an unknown type: `line N: wrong` on stderr and 1. A wrong checksum: `line N: checksum` on stderr and 1. If the end record is missing: `no end` on stderr and 1. The areas that were finished before may already have been printed.

::: hint
Write a function that turns a line into an array of bytes. `strspn(text, "0123456789ABCDEFabcdef")` (from `string.h`) counts how many characters at the beginning of `text` are hexadecimal digits.
:::

::: hint
With the checksum, the sum of all bytes is 0 (in 8 bits). The number of bytes must be the length plus 5.
:::

::: solution
```c file=ex4.c std=gnu17 input=":020000040800F2\n:1000000000500020430000004100000051010000AA\n:0400100001020304E2\n:020100001234B7\n:00000001FF\n"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 255 + 5, LINE = 2 * MOST + 10 };

struct area {
    uint32_t begin;
    uint32_t length;
};

/* The number of bytes, or -1 for a wrong line. */
static int parse(const char *line, uint8_t *bytes)
{
    size_t digits = 0;

    if (line[0] != ':') {
        return -1;
    }
    line++;
    digits = strspn(line, "0123456789ABCDEFabcdef");
    if (digits % 2 != 0 || digits < 10 || digits / 2 > MOST
        || line[digits + strspn(line + digits, "\r\n")] != '\0') {
        return -1;
    }
    for (size_t i = 0; i < digits / 2; i++) {
        unsigned int byte = 0;

        sscanf(line + 2 * i, "%2x", &byte);
        bytes[i] = (uint8_t)byte;
    }
    return bytes[0] + 5 == (int)(digits / 2) ? (int)(digits / 2) : -1;
}

static bool checksum_ok(const uint8_t *bytes, int count)
{
    unsigned int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += bytes[i];
    }
    return (sum & 0xFFu) == 0;
}

static void print(const struct area *a)
{
    if (a->length > 0) {
        printf("0x%08X: %u bytes\n", (unsigned)a->begin, (unsigned)a->length);
    }
}

int main(void)
{
    char line[LINE];
    uint8_t bytes[MOST];
    struct area area = {0, 0};
    uint32_t upper = 0;
    unsigned int total = 0;
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        int count = parse(line, bytes);

        number++;
        if (count == -1) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 1;
        }
        if (!checksum_ok(bytes, count)) {
            fprintf(stderr, "line %d: checksum\n", number);
            return 1;
        }

        uint32_t length = bytes[0];
        uint32_t address = upper | (uint32_t)bytes[1] << 8 | bytes[2];

        switch (bytes[3]) {
        case 0:
            if (length > 0 && address != area.begin + area.length) {
                print(&area);
                area.begin = address;
                area.length = 0;
            }
            area.length += length;
            total += length;
            break;
        case 1:
            print(&area);
            printf("total %u bytes\n", total);
            return 0;
        case 4:
            if (length != 2) {
                fprintf(stderr, "line %d: wrong\n", number);
                return 1;
            }
            upper = (uint32_t)bytes[4] << 24 | (uint32_t)bytes[5] << 16;
            break;
        case 3:
        case 5:
            break;
        default:
            fprintf(stderr, "line %d: wrong\n", number);
            return 1;
        }
    }
    fprintf(stderr, "no end\n");
    return 1;
}
```

```output for=ex4.c stream=stdout
0x08000000: 20 bytes
0x08000100: 2 bytes
total 22 bytes
```

```output for=ex4.c input=":0400100001020304E3\n" exit=1
:0400100001020304E3
line 1: checksum
```

```output for=ex4.c input=":0400100001020304E2\n" exit=1
:0400100001020304E2
no end
```

```output for=ex4.c input="hello\n" exit=1
hello
line 1: wrong
```

Try it with a real file: `./ex4 < hello.hex`. If you do this with the HEX file of the broken linker script, you see a second area at `0x20000000` at once.
:::
:::

::: challenge 5 Your own objcopy
Write `ex5.c`. `./ex5 ADDRESS` reads any bytes from standard input, and prints a HEX file that puts them at this address (hexadecimal, with or without `0x`). It should look like this:

- At most 16 data bytes in each record, capital letters.
- A record of type `04` whenever the upper 16 bits of the address are different from the ones before. At the beginning, they are 0.
- No data record may go across an address that is divisible by `0x10000`, because the lower 16 bits of the address would overflow inside it. So the record ends directly before it, and the next one begins there.
- At the end, the end record. No records of type 03 or 05. Lines end in `\n`.

Wrong use: `Usage: ex5 ADDRESS` on stderr and 2. If the data would go beyond `0xFFFFFFFF`, `too long` on stderr and 1.

::: hint
Collect bytes in a small array. Print it when it has 16 bytes, when the next address is divisible by `0x10000`, or at the end of the input.
:::

::: hint
One function `record(type, address, bytes, count)` for all kinds of records also calculates the checksum.
:::

::: solution
```c file=ex5.c std=gnu17 args="0800FFF8" input="The program in the chip.\n"
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { PER_RECORD = 16 };

static bool parse(const char *text, uint32_t *value)
{
    char *end = NULL;

    errno = 0;

    unsigned long n = strtoul(text, &end, 16);

    if (end == text || *end != '\0' || text[0] == '-' || errno != 0 || n > UINT32_MAX) {
        return false;
    }
    *value = (uint32_t)n;
    return true;
}

static void record(unsigned int type, uint32_t address, const uint8_t *bytes, int count)
{
    unsigned int high = address >> 8 & 0xFFu;
    unsigned int low = address & 0xFFu;
    unsigned int sum = (unsigned int)count + high + low + type;

    printf(":%02X%02X%02X%02X", (unsigned)count, high, low, type);
    for (int i = 0; i < count; i++) {
        printf("%02X", (unsigned)bytes[i]);
        sum += bytes[i];
    }
    printf("%02X\n", (0u - sum) & 0xFFu);
}

/* A data record, and before it the upper bits if they have changed. */
static void data(uint32_t address, const uint8_t *bytes, int count, uint32_t *upper)
{
    uint32_t now = address >> 16;

    if (now != *upper) {
        const uint8_t two[2] = {(uint8_t)(now >> 8), (uint8_t)now};

        record(4, 0, two, 2);
        *upper = now;
    }
    record(0, address, bytes, count);
}

int main(int argc, char *argv[])
{
    uint8_t bytes[PER_RECORD];
    uint32_t begin = 0;                         /* the address of bytes[0] */
    uint32_t upper = 0;
    int count = 0;
    int c = 0;

    if (argc != 2 || !parse(argv[1], &begin)) {
        fprintf(stderr, "Usage: ex5 ADDRESS\n");
        return 2;
    }

    uint64_t next = begin;                      /* 64 bits: may be one too far */

    while ((c = getchar()) != EOF) {
        if (next > UINT32_MAX) {
            fprintf(stderr, "too long\n");
            return 1;
        }
        bytes[count] = (uint8_t)c;
        count++;
        next++;
        if (count == PER_RECORD || (next & 0xFFFFu) == 0) {
            data(begin, bytes, count, &upper);
            begin = (uint32_t)next;
            count = 0;
        }
    }
    if (count > 0) {
        data(begin, bytes, count, &upper);
    }
    record(1, 0, NULL, 0);
    return 0;
}
```

```output for=ex5.c stream=stdout
:020000040800F2
:08FFF8005468652070726F6708
:020000040801F1
:1000000072616D20696E2074686520636869702E66
:010010000AE5
:00000001FF
```

```output for=ex5.c stream=stdout args="0" input="A" exit=0
:0100000041BE
:00000001FF
```

```output for=ex5.c args="FFFFFFFF" input="AB" exit=1
AB
:02000004FFFFFC
:01FFFF0041C0
too long
```

```output for=ex5.c args="xyz" input="" exit=2
Usage: ex5 ADDRESS
```

Is it right? The best test is the original. `objcopy` can make a HEX file out of any bytes, too:

```console
$ gcc -std=gnu17 -Wall -Wextra ex5.c -o ex5
$ head -c 3000 ex5.c > input.bin
$ ./ex5 0800FF00 < input.bin > mine.hex
$ arm-none-eabi-objcopy -I binary -O ihex --change-addresses 0x0800FF00 input.bin original.hex
$ tr -d '\r' < original.hex | grep -v '^:0400000[35]' | cmp - mine.hex && echo "no difference"
no difference
```

(`objcopy` ends each line in `\r\n`. `tr -d '\r'` removes the `\r`. It also adds a record with a start address, type 03 or 05, which we do not need. `grep -v` removes it. `cmp` says nothing if two files are equal.)
:::
:::

## Quiz [Core]

```quiz
Q: You have only a BIN file. What do you need in addition to flash it?
- [x] the address at which it belongs :: Yes. It contains only the pure bytes.
- [ ] the source code :: This is needed for debugging, not for flashing.
- [ ] the names of the functions :: The chip knows no names.
why: ELF and HEX files contain addresses. BIN files do not.

Q: A program of 500 bytes becomes a BIN file of half a gigabyte. What is wrong?
- [ ] `-g` was used :: Debug information does not get into the BIN file.
- [x] One section has its LMA in the RAM, far away from the flash :: Yes. Everything in between is filled in.
- [ ] The flash is erased :: The file knows nothing about the state of the chip.
why: Usually, `AT > flash` is missing in the linker script.

Q: A byte in the flash contains 0x0F. You write 0xF0 without erasing. What is there afterwards?
- [ ] 0xF0 :: For this, zeros would have to become ones.
- [ ] 0xFF :: This is what one gets by erasing.
- [ ] 0x0F :: The four ones become zeros, because 0xF0 has zeros there.
- [x] 0x00 :: Yes. A 1 survives only where both have a 1.
why: Writing works like `&=`.

Q: Which file do you keep for every version that has been delivered?
- [ ] the BIN file, as it is the smallest :: One cannot find a line in the source with it.
- [ ] the HEX file, as it has addresses :: It has no names and no lines.
- [x] the ELF file :: Yes. It leads from an address back to the line in the source.
why: From an ELF file, you can make the other two at any time, but not the other way round.

Q: Why can a debug probe write into a chip whose flash is empty?
- [ ] The core has a small operating system :: There is none.
- [x] It has direct access to the memory through the debug pins, without a program in the chip :: Yes. Then it even puts its own small program into the RAM.
- [ ] It uses the serial port :: This is the way of the bootloader.
why: SWD is part of the hardware of the core.
```

::: summary
- ELF: everything, with addresses and names. HEX: bytes with addresses, as text. BIN: only the bytes.
- A HEX record: `:` length, address, type, data, checksum. All bytes together give 0.
- Flash: erased means `0xFF`. Writing only turns 1 into 0. Erasing works only for whole pages.
- Ways into the chip: a debug probe with SWD, the bootloader of the maker, or your own one.
- After flashing: compare, reset, and let the program print its version. Keep each ELF file.

| Command | Meaning |
|---|---|
| `objcopy -O binary a.elf a.bin` | the pure bytes |
| `objcopy -O ihex a.elf a.hex` | a HEX file |
| `--gap-fill 0xFF --pad-to 0x400` | fill gaps, and fill up to this address |
| `readelf -l a.elf` | PhysAddr: what goes where in the flash |
| `load`, `compare-sections` in GDB | write, and compare |
| `:00000001FF` | the last line of a HEX file |
:::

The program is in the chip, and its main loop runs in a circle. But until now, it has to ask for everything itself: is there a character? Is the time over? Is the button pressed? While it is asking one, it does not notice the others. There is a much better way: the hardware calls *you*. This is the subject of [Interrupt basics](16-13-interrupt-basics.md).
