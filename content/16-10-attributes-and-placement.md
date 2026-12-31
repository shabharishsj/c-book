# Attributes and placement

A device receives measurements over a serial line. Each one arrives as a row of 9 bytes, a so-called **frame**: first the byte `0x7E`, which marks the beginning, then the time, then the measured value, 4 bytes each. Somebody writes this function to store the last measurement:

```c file=receive.c part
#include "say.h"

struct reading {
    uint32_t time;
    uint32_t value;
};

/* 0x7E, then the time 1000, then the value 2000 */
_Alignas(4) static uint8_t frame[] = {0x7E, 0xE8, 0x03, 0, 0, 0xD0, 0x07, 0, 0};
struct reading last;

__attribute__((noinline))
static void store(const uint8_t *bytes)
{
    last = *(const struct reading *)(bytes + 1);        /* BROKEN - do not copy */
}

int main(void)
{
    store(frame);
    say_number("time", last.time);
    say_number("value", last.value);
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

The finished device is built with `-Os`, for small code. It works. Weeks later, the same person looks for a completely different mistake. The debugger is easier to use without optimisation, so this time, the same files are built with `-O0`. (Here, a fixed array takes the place of the serial line.)

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -Os -T placement.ld startup.c say.c receive.c -o small.elf
$ board -kernel small.elf
time 1000
value 2000
$ build -O0 -T placement.ld startup.c say.c receive.c -o debug.elf
$ board -kernel debug.elf
fault, reason 0x01000000
```

(`build` and `board` are the same abbreviations as in the last two chapters. This time, `build` also contains `-Wall -Wextra`, but no `-O`, so you see it in each line. If `-mcpu` appears a second time behind it, the last one counts. The word `__attribute__` above `store` is explained in a moment. Here, it only keeps `store` a function of its own, so that we can find it in the machine code later.)

Not one character of the C code has changed, and there was no warning. And yet, one of the two programs crashes. The mistake was there from the beginning. The version with `-Os` only had luck.

The reason has to do with the place at which `time` lies. This chapter is about such places: where data may lie, where code may lie, and how you tell the compiler. The tool for it is the strange word with the double brackets.

::: goals
- Read and write the eight attributes that appear in nearly every firmware
- Explain why reading a number at an odd address can crash, and do it safely
- Protect code and data from being thrown away
- Let a function run from the RAM, and say when this is necessary
- Say which attributes an interrupt function needs on your chip
:::

## Notes for the compiler [Core]

An **attribute** is a note for the compiler (or, passed on by it, for the linker). It stands beside a function, a variable or a structure, and says something about it that C has no words for:

```c
__attribute__((noinline)) static void store(const uint8_t *bytes);
__attribute__((section(".ramfunc"), noinline)) static void erase_all(void);
struct __attribute__((packed)) frame { ... };
```

The double brackets belong to it. Several attributes are separated by commas. For functions and variables, write them at the very beginning. For a structure, write them between `struct` and its name.

Attributes are not part of C17. They are an extension of GCC, and Clang understands most of them. (C23 has a form of its own with square brackets, `[[gnu::noinline]]`. You know it from [C23 attributes and preprocessor](13-20-c23-attributes-and-preprocessor.md).)

These eight are the ones you will meet all the time. You have already met most of them one by one. Here they are together:

| Attribute | What the note says | Typical use |
|---|---|---|
| `section("name")` | put it into this section | vector table, code in the RAM |
| `used` | keep it, even if it looks unused | vector table, version text |
| `weak` | another function with this name may replace it | default functions |
| `alias("other")` | only a second name for `other` | the empty places in the vector table |
| `noinline` | never copy its body into the caller | code in the RAM, measuring |
| `packed` | no padding, may lie anywhere | frames, file formats |
| `aligned(n)` | the address must be divisible by `n` | DMA buffers, vector table in the RAM |
| `interrupt` | the hardware calls this function | interrupts on some cores |

::: mental-model Stickers on the boxes
In [Cross compiling](16-07-cross-compiling.md), the finished program was a removal van with labelled boxes. Attributes are the stickers that you put on single things before the removal firm comes. "Do not throw away." "Into the cellar, not into the living room." "This side up." The firm would treat the thing differently without the sticker, and nobody could blame it, because it cannot know what you know.

**Where this breaks down:** a human reads a misspelled sticker and still understands it. The compiler does not. And it does not check whether a sticker is *true*, either. Some of them, such as a wrong `section`, can break a program that was right without them.
:::

### A note that nobody can read

What happens with a typing mistake? It depends on where it is:

```c file=typo.c part
__attribute__((noinlin)) int first(void)
{
    return 1;
}

__attribute__((section(".ramfunk"))) int second(void)
{
    return 2;
}
```

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -Os -c typo.c 2>&1 | grep warning
typo.c:2:1: warning: 'noinlin' attribute directive ignored [-Wattributes]
$ arm-none-eabi-objdump -h typo.o | grep -o '\.ram[a-z]*'
.ramfunk
```

The first function has a wrong attribute name. There is one warning, and then the compiler goes on without it. The second one has a wrong *section* name, `.ramfunk` instead of `.ramfunc`. There is no warning at all, because you may invent any names you like. The function is now in a section that no line of the linker script mentions. The linker puts it anywhere (an orphan). So a function that you wanted in the RAM is perhaps in the flash, and nobody tells you.

So do not type section names again and again. Give the note a name once, in a header:

```c
#define RAM_CODE __attribute__((section(".ramfunc"), noinline))

RAM_CODE static void erase_all(void);
```

If you now write `RAM_COED`, there is an error.

## Why the reading crashed [Core]

Back to the crash. The message was `fault, reason 0x01000000`. It comes from the function `fault` in our helper file `say.c`, which stands in the vector table. The core calls it when something goes wrong. It reads the register at `0xE000ED28`, in which the core notes the reason, and prints it. Here, only bit 24 is set. In the manual of the Cortex-M3, this bit is called `UNALIGNED`.

You know the rule from [Alignment](07-07-alignment.md): a `uint32_t` belongs at an address divisible by 4. The buffer `frame` begins at such an address. But the first byte is `0x7E`. So the time begins one byte later:

```layers alt="Groups of four bytes. Bytes 0 to 3: 7E, then the first three bytes of the time. Bytes 4 to 7: the last byte of the time, then three bytes of the value. Byte 8: the last byte of the value."
**Bytes 0 to 3** | `7E` | time | time | time
**Bytes 4 to 7** | time | value | value | value
**Byte 8** | value | - | - | -
```

Both numbers lie across a border between two groups of four. If an instruction reads or writes a number at an address that does not suit its size, this is called an **unaligned access**. For C, it is undefined behaviour, no matter which chip you have. But why did one version work?

Look at the instructions that the compiler has chosen for reading the frame:

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -Os -T placement.ld startup.c say.c receive.c -o small.elf; build -O0 -T placement.ld startup.c say.c receive.c -o debug.elf"
$ arm-none-eabi-objdump -d --no-show-raw-insn small.elf | grep -A6 '<store.*>:' | grep 'ldr\.w'
 188:	ldr.w	r0, [r2, #1]
 18c:	ldr.w	r1, [r2, #5]
$ arm-none-eabi-objdump -d --no-show-raw-insn debug.elf | grep -A8 '<store.*>:' | grep 'ldmia'
 262:	ldmia.w	r2, {r0, r1}
```

- With `-Os`, there are two single `ldr` instructions. Each of them reads one number.
- With `-O0`, there is one `ldmia`. This is a form of `ldm` (*load multiple*): it reads several numbers that lie one behind the other, here two, into several registers.

(The `.w` only says that the instruction is 4 bytes long, and not 2.)

A Cortex-M3 treats these two differently. Here they are, with their relatives. The `b` stands for *byte*, the `h` for *half* a word, and the `d` for *double*:

| Instruction | Reads | At an unaligned address |
|---|---|---|
| `ldrb` | 1 byte | there is no unaligned address for 1 byte |
| `ldrh`, `ldr` | 2 or 4 bytes | works, but takes longer |
| `ldrd`, `ldm` | two or more numbers of 4 bytes | always a fault, if the address is not divisible by 4 |

So the program works as long as the compiler happens to choose `ldr`. It chooses anew at every change: another option, another version of GCC, one more member in the structure. The cast `(const struct reading *)` was a promise from you: "at this address, there is a properly aligned structure". The compiler believed it.

On other chips, it is stricter:

- The smaller **Cortex-M0** and **M0+** cannot do *any* unaligned access. There, already the plain `ldr` leads to a fault.
- In the area of the **peripheral registers**, unaligned accesses are not allowed on the M3 either.

::: fun-fact The kernel that repairs your mistake
Many older Arm processors could not do unaligned accesses either, and programs that had been written on a PC were full of them. The Linux kernel for Arm therefore got a part that catches such a fault. It looks at which instruction has failed, collects the bytes one by one, and lets the program go on as if nothing had happened. Through the file `/proc/cpu/alignment`, one can choose: repair silently, print a warning, or end the program.

And the same page of the kernel documentation that describes this calls it a bad idea to rely on it. Each repair is very slow, because the kernel has to step in for a single number. On a chip without an operating system, there is nobody who repairs anything.
:::

## Three safe ways [Core]

**1. Put the number together from its bytes.** This is the best way for everything that comes from outside. Single bytes may lie anywhere. And the order of the bytes is written down in your code: the first one is the smallest. So the result is the same on every processor:

```c
static uint32_t read_u32(const uint8_t *bytes)
{
    return bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16
           | (uint32_t)bytes[3] << 24;
}
```

**2. Copy the bytes with `memcpy`** into a real variable. You know this from [Alignment](07-07-alignment.md). The byte order remains that of the processor.

**3. Copy the whole frame with `memcpy` into a `packed` structure.** With this attribute, the structure has no padding, so its members lie exactly as in the frame. *And* they count as "may lie anywhere", so the compiler only uses instructions that can cope with it. You will do this in exercise 3. (Do not cast the pointer to such a structure instead. The alignment would be right then, but the rule of [Strict aliasing](13-04-strict-aliasing.md) would still be broken.)

With the first way, our function is repaired. Both versions work now, and not by luck:

```c file=repaired.c part
#include "say.h"

struct reading {
    uint32_t time;
    uint32_t value;
};

_Alignas(4) static uint8_t frame[] = {0x7E, 0xE8, 0x03, 0, 0, 0xD0, 0x07, 0, 0};
struct reading last;

static uint32_t read_u32(const uint8_t *bytes)
{
    return bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16
           | (uint32_t)bytes[3] << 24;
}

static void store(const uint8_t *bytes)
{
    last.time = read_u32(bytes + 1);
    last.value = read_u32(bytes + 5);
}

int main(void)
{
    store(frame);
    say_number("time", last.time);
    say_number("value", last.value);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -Os -T placement.ld startup.c say.c repaired.c -o small.elf
$ board -kernel small.elf
time 1000
value 2000
$ build -O0 -T placement.ld startup.c say.c repaired.c -o debug.elf
$ board -kernel debug.elf
time 1000
value 2000
```

Is the first way not terribly slow, with four reads and three shifts? Let us look at what the compiler makes of it, once for a Cortex-M3 and once for a Cortex-M0:

```c file=safe.c part
#include <stdint.h>

struct __attribute__((packed)) frame {
    uint8_t start;
    uint32_t time;
    uint32_t value;
};

uint32_t read_u32(const uint8_t *bytes)
{
    return bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16
           | (uint32_t)bytes[3] << 24;
}

uint32_t get_time(const struct frame *f)
{
    return f->time;
}
```

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -Os -c safe.c -o m3.o
$ arm-none-eabi-objdump -d --no-show-raw-insn m3.o | tail -n +7
00000000 <read_u32>:
   0:	ldr	r0, [r0, #0]
   2:	bx	lr

00000004 <get_time>:
   4:	ldr.w	r0, [r0, #1]
   8:	bx	lr
$ build -mcpu=cortex-m0 -Os -c safe.c -o m0.o
$ arm-none-eabi-objdump -d m0.o | grep -c ldrb
8
```

On the Cortex-M3, *one* `ldr` remains of the whole expression with shifts. GCC has recognised what you want, and knows that a single `ldr` may be unaligned here. For the Cortex-M0, it reads single bytes with `ldrb`, 4 in each of the two functions, because nothing else works there. The same C code is right on both, and as fast as possible on each.

::: mistake The address of a packed member
`packed` protects only as long as the compiler can see it:

```c file=lost.c part
#include <stdint.h>

struct __attribute__((packed)) frame {
    uint8_t start;
    uint32_t time;
    uint32_t value;
};

uint32_t *time_of(struct frame *f)
{
    return &f->time;                    /* BROKEN - do not copy */
}
```

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -Os -c lost.c 2>&1 | grep -o 'warning:.*'
warning: taking address of packed member of 'struct frame' may result in an unaligned pointer value [-Waddress-of-packed-member]
```

**What you see:** this warning, and perhaps, much later, a crash in a completely different file.

**Why:** the result is an ordinary `uint32_t *`. Whoever gets it does not know anything about `packed`, and may read it with any instruction.

**How to avoid it:** pass on the *value* (`f->time`), or a pointer to the whole structure. And let GCC tell you about suspicious casts, too: `-Wall -Wextra` said nothing about our `receive.c`, but `-Wcast-align=strict` does:

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -Os -Wcast-align=strict -c receive.c 2>&1 | grep -o 'warning:.*'
warning: cast increases required alignment of target type [-Wcast-align]
```
:::

```quiz
Q: On your Cortex-M3, a program reads a `uint32_t` at the address 0x20000003, and the result is right. What does this prove?
- [ ] The code is right, at least for this chip :: The compiler may choose `ldrd` or `ldm` at the next change, and these always fail.
- [x] Nothing. The compiler has chosen an instruction that can cope with it :: Yes. This time. You have no influence on it.
- [ ] The buffer was aligned :: 0x20000003 is not divisible by 4.
why: Undefined behaviour can look right for years. Only the type (`packed`, or single bytes) makes sure that the compiler knows about the address.
```

## The opposite: aligned [Core]

`packed` lowers the demand. `aligned(n)` raises it: the address must be divisible by `n`, a power of two. Standard C has had a word of its own for this since C11, `_Alignas`, and you should prefer it where it fits:

```c file=buffers.c part
#include <stdint.h>

char small;
_Alignas(32) uint8_t receive_buffer[100];
__attribute__((aligned(32))) uint8_t send_buffer[100];
```

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -Os -c buffers.c
$ arm-none-eabi-nm -n buffers.o
00000000 B send_buffer
00000080 B receive_buffer
000000e4 B small
```

The compiler may choose the order, and it has turned it round here. `send_buffer` begins at 0 and `receive_buffer` at `0x80`, which is 128. Both are divisible by 32. `send_buffer` has only 100 bytes, so the 28 bytes behind it stay unused. `small` may lie anywhere, and follows directly behind `receive_buffer`. (These are the places within the object file. The linker also puts the buffers only at addresses divisible by 32.)

You need this if the *hardware* reads the memory, and not only your code:

- **Vector table in the RAM:** the address in `VTOR` must be divisible by at least 128, as you saw in [Startup code](16-08-startup-code.md).
- **DMA buffers:** DMA is a peripheral that copies data without the core. Some of them want addresses divisible by 4, 16 or 32. The manual says which. It has its chapter in Part 17.

There is one thing that only the attribute can do: it may stand at a whole type, `struct __attribute__((aligned(8))) message { ... };`. Then every variable of this type is aligned in this way.

## Do not throw this away [Core]

Two tools remove things that look unused, one after the other. You need to stop each of them separately:

| Who | When | What stops it |
|---|---|---|
| the compiler | a `static` thing that nobody in this file uses | `used` |
| the linker, with `--gc-sections` | a section that nobody refers to | `KEEP` in the script |

An example that many devices have: a version text in the flash. No code reads it. But if somebody sends in a broken device, you can read out its flash, and look for the text.

```c file=version.c part
__attribute__((used)) static const char version[] = "firmware 1.4.2";
```

We compile it twice, the second time without the attribute (`sed` removes it):

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -Os -c version.c
$ strings version.o | grep firmware
firmware 1.4.2
$ sed 's/__attribute__((used)) //' version.c > without.c
$ build -Os -c without.c 2>&1 | grep -o 'warning:.*'
warning: 'version' defined but not used [-Wunused-const-variable=]
$ strings without.o | grep -c firmware
0
```

Without `used`, the text has not even reached the object file. No `KEEP` in the linker script could bring it back. The other way round, `used` does not help against `--gc-sections`. So if you build with this option, the text needs a section of its own, and a line in the script that keeps it:

```c
__attribute__((section(".version"), used)) static const char version[] = "firmware 1.4.2";

KEEP(*(.version))                       /* in the linker script, inside .text */
```

The vector table has both for the same reason.

The third note of this kind is `noinline`. At higher optimisation levels, the compiler likes to copy the body of a small function directly into its caller. Then the function as such no longer exists. Mostly, this is good. It is bad if the *place* of the function matters. You will see such a case below, with code in the RAM, and it ends badly.

## Weak, and where it fails [Core]

In the startup file, `weak` and `alias` filled the empty places of the vector table. `weak` is useful in your own code, too: a module brings a default, and each project may replace it. Here, a module tests a sensor. If the sensor is broken, it calls `on_error`. By default, nothing happens then. Our project controls a heating, and it must be switched off in this case. (The test is left out here. The module always reports an error.)

```c file=module.c part
#include "say.h"

/* A project may write its own on_error. */
__attribute__((weak)) void on_error(void)
{
    say("default: nothing happens\n");
}

void test_sensor(void)
{
    on_error();
}
```

```c file=project.c part
#include "say.h"

void on_error(void)
{
    say("project: heating off\n");
}
```

```c file=weak-main.c part
void test_sensor(void);

int main(void)
{
    test_sensor();
    return 0;
}
```

This works well, as the first program shows. But then the project grows, and somebody packs `project.o` into a library, for the second program:

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }; build -Os -c startup.c say.c weak-main.c module.c project.c"
$ build -T placement.ld startup.o say.o weak-main.o module.o project.o -o one.elf
$ board -kernel one.elf
project: heating off
$ arm-none-eabi-ar rcs libproject.a project.o
$ build -T placement.ld startup.o say.o weak-main.o module.o libproject.a -o two.elf
$ board -kernel two.elf
default: nothing happens
```

::: mistake The replacement in the library
**What you see:** the second program uses the default, although a strong `on_error` exists. There is no message from the linker. The heating stays on.

**Why:** the linker takes an object file out of a library only if a name is *still missing*. (You know this from [Symbols and linking](09-04-symbols-and-linking.md).) But `on_error` is not missing. The weak one is already there. So the linker never looks into the library for it.

**How to avoid it:** hand over files that replace weak functions directly, as an object file, or put `-Wl,--whole-archive` in front of the library and `-Wl,--no-whole-archive` behind it. (`-Wl,` hands an option on to the linker, as with `--gc-sections`.) Then all of it is taken. And check it with `nm`: `T on_error` is the strong one, `W on_error` the weak one.
:::

## Functions that run from the RAM [Core]

Normally, the core fetches each instruction directly from the flash. Now the program itself wants to change the flash, for example to save a setting, or to install an update. For this, it must first erase a part of it. With many chips, one can read *nothing* from this flash while it is being erased or written. This takes some milliseconds.

But where does the next instruction come from? Out of the flash. Depending on the chip, the core then stands still until the erasing is finished, or it reads nonsense, and crashes. The way out: the function that erases must lie in the RAM.

For this, three things have to work together.

**1. The C code puts the function into a section of its own.** This program does the worst thing possible. It erases its *whole* flash, and with it everything that it consists of. Then it sends one more character:

```c file=erase.c part
#include "say.h"

#define UART_DATA  (*(volatile uint32_t *)0x40004000)
#define UART_STATE (*(volatile uint32_t *)0x40004004)

#define RAM_CODE __attribute__((section(".ramfunc"), noinline))

extern uint32_t flash_begin[];          /* from the linker script */
extern uint32_t flash_end[];

RAM_CODE static void erase_all(void)
{
    for (volatile uint32_t *p = flash_begin; p < flash_end; p++) {
        *p = 0xFFFFFFFF;
    }
    while (UART_STATE & 1u) {
        /* wait until there is room */
    }
    UART_DATA = '!';
    /* The same as stop(). But stop() was in the flash. */
    __asm__ volatile ("mov r0, #0x18\n"
                      "ldr r1, =0x20026\n"
                      "bkpt 0xAB" : : : "r0", "r1", "memory");
}

int main(void)
{
    say("erasing everything\n");
    erase_all();
    return 0;
}
```

(A real flash cannot be erased by plain writing. This needs a certain order of register accesses, which is in the manual. In QEMU, the flash of this board behaves like a RAM, and we use this for our experiment.)

**2. The linker script puts this section into `.data`.** Compared with `small.ld` from the last chapter, there is one more pattern in the block:

```c
    .data :
    {
        data_begin = .;
        *(.data*)
        . = ALIGN(4);
        *(.ramfunc*)                    /* new */
        . = ALIGN(4);
        data_end = .;
    } > ram AT > flash
```

(The script also defines `flash_begin` and `flash_end`.)

**3. The startup code copies it.** For this, you do not have to do anything. `.data` is stored in the flash and copied into the RAM before `main`. The instructions of `erase_all` are now part of it, and the loop does not care whether it copies numbers or instructions.

Let us try it, first with the function in the RAM. In the second attempt, `sed` removes the attributes, so that it lies in the flash like all others:

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build -Os -T placement.ld startup.c say.c erase.c -o ram.elf
$ arm-none-eabi-nm ram.elf | grep ' erase_all'
20000000 t erase_all
$ board -kernel ram.elf; echo
erasing everything
!
$ sed 's/^RAM_CODE //; s/^static void erase_all/__attribute__((noinline)) &/' erase.c > flash.c
$ build -Os -T placement.ld startup.c say.c flash.c -o flash.elf
$ arm-none-eabi-nm flash.elf | grep ' erase_all'
00000184 t erase_all
$ board -kernel flash.elf 2>&1 | head -2
erasing everything
qemu: fatal: Lockup: can't escalate 3 to HardFault (current priority -1)
```

In the first program, `erase_all` lies at `0x20000000`, the beginning of the RAM. (This program has no variables of its own in `.data`. They would come before it.) It survives its own work, and sends the `!`. In the second one, it lies in the flash. At some point, the loop erases the very instructions that it consists of. After that, there is not even a vector table for the fault, and the core gives up.

```memory-map alt="Flash from 0: vector table, say and main, and the stored copy of erase_all. RAM from 0x20000000: the running copy of erase_all, free room, and the stack at the top." key
stack grows | Stack | from 0x20005000 downwards
free | free
static | erase_all | at 0x20000000, copied by reset, runs here
free | nothing | no memory between flash and RAM
static | Flash: stored values of .data | with the instructions of erase_all
static | Flash: vectors, say, main | erased during the experiment
```

### What the function may use

A function in the RAM is only safe if *everything* it touches is outside of the flash as well:

- **Calls:** if it calls `say`, the core jumps into the flash. Every function that it calls must be `RAM_CODE`, too.
- **Hidden calls:** the compiler can insert calls to `memcpy` or to the library for divisions, without your writing them.
- **Constants:** texts and `const` tables lie in the flash. That is why there is a single `'!'` above, and no text. Single numbers and characters are no problem: they are inside the instructions, or directly behind the function, and are copied with it.
- **Interrupts:** the vector table and the interrupt functions usually lie in the flash. So lock the interrupts for this time, or put both into the RAM.

So look into the finished machine code. But mind a trap. We add a call of `say` to our function, and look for the calls in it:

```console setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ sed "s/^    UART_DATA = '!';/    say(\"done\");/" erase.c > calls.c
$ build -Os -T placement.ld startup.c say.c calls.c -o calls.elf
$ arm-none-eabi-objdump -d --no-show-raw-insn calls.elf | grep -A20 '<erase_all>:' | grep -w bl
2000001a:	bl	20000040 <__say_veneer>
$ arm-none-eabi-nm calls.elf | grep -w -E 'say|__say_veneer'
20000040 t __say_veneer
00000088 T say
```

At first sight, the call goes to an address in the RAM. But look at the name. `bl` can only jump about 16 MB far, and the flash is 512 MB away. So the linker has inserted a small piece of code in between, a **veneer**. It lies in the RAM, and does nothing but jump on to the real `say`, in the flash. There is no warning. So a RAM function is only right if its calls go to addresses beginning with `2000`, *and* none of them has `veneer` in its name.

::: mistake The function that came back into the flash
Somebody thinks that `noinline` is not important, and only writes the section. The function comes back into the flash by a detour:

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -Wall -Wextra -ffreestanding -nostdlib $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ sed 's/, noinline//' erase.c > inlined.c
$ build -Os -T placement.ld startup.c say.c inlined.c -o inlined.elf
$ arm-none-eabi-nm inlined.elf | grep -c erase_all
0
$ board -kernel inlined.elf 2>&1 | head -2
erasing everything
qemu: fatal: Lockup: can't escalate 3 to HardFault (current priority -1)
```

**What you see:** no warning, but the function no longer exists in the program, and it crashes.

**Why:** `erase_all` is `static`, and is called only once. So GCC has copied its body into `main`. And `main` lies in the flash.

**How to avoid it:** always write `section` and `noinline` together, best in one macro such as `RAM_CODE`. The makers of chips do the same. In the library for the Raspberry Pi Pico, for example, there is a macro with the long name `__no_inline_not_in_flash_func`, which says exactly these two things.
:::

::: tip Only what has to be there
Code from the RAM can also be faster, because the flash of fast chips is slower than the core. But each function in the RAM costs its size twice: once in the flash, and once in the RAM, of which there is much less. So take only what has to be there, and measure before you do it for the speed.
:::

## The attribute interrupt [Core]

An interrupt function is not called by your code. The hardware interrupts the program between any two instructions, and goes to the function. Afterwards, everything must be as it was. For this, many cores need a special way in and a special way back. **`interrupt`** tells the compiler to generate them.

Do you need it on a Cortex-M? We compile the same function with and without the attribute, for two processors. First for an ARM7TDMI, an older Arm core:

```c file=irq.c part
void count(void);

__attribute__((interrupt)) void marked(void)
{
    count();
}

void plain(void)
{
    count();
}
```

```console
$ arm-none-eabi-gcc -mcpu=arm7tdmi -marm -Os -c irq.c -o arm7.o
$ arm-none-eabi-objdump -d --no-show-raw-insn arm7.o | tail -n +7
00000000 <marked>:
   0:	sub	lr, lr, #4
   4:	push	{r0, r1, r2, r3, ip, lr}
   8:	bl	0 <count>
   c:	ldm	sp!, {r0, r1, r2, r3, ip, pc}^

00000010 <plain>:
  10:	push	{r4, lr}
  14:	bl	0 <count>
  18:	pop	{r4, lr}
  1c:	bx	lr
$ arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -c irq.c -o m3.o
$ arm-none-eabi-objdump -d --no-show-raw-insn m3.o | tail -n +7
00000000 <marked>:
   0:	mov	r0, sp
   2:	bic.w	r1, r0, #7
   6:	mov	sp, r1
   8:	push	{r0, lr}
   a:	bl	0 <count>
   e:	ldmia.w	sp!, {r0, lr}
  12:	mov	sp, r0
  14:	bx	lr

00000016 <plain>:
  16:	b.w	0 <count>
```

You do not have to understand each line. Look at how each function ends.

- **ARM7:** at an interrupt, this core notes an address in `lr` that is 4 too high. So `marked` first corrects it (`sub lr, lr, #4`). It also saves more registers, because the interrupted program did not expect a call, and still needs all of them. And it goes back with a special instruction (the `^` at the end), which also switches the core back from "in an interrupt" to normal. Without the attribute, all this is missing. After the first interrupt, the program would go on at a wrong place and in a wrong state.
- **Cortex-M3:** `marked` goes back with `bx lr`, the ordinary way back from any function. `plain` is even shorter: it jumps to `count`, and `count` goes back for both of them. Nothing special is needed, because the hardware itself saves the registers and restores them. So on a Cortex-M, an interrupt function is a completely normal C function. The few additional lines in `marked` only make sure that the stack address is divisible by 8, as the rules for Arm functions demand. Nearly all Cortex-M cores do this by themselves as well (only the very first version of the M3 did not do it by default), so nothing is lost without them.

So on a Cortex-M, you can leave `interrupt` out, and most people do. On other families (older Arm cores, RISC-V, AVR), it is necessary, or there is a macro of the maker that contains it. If you take over code for another chip, look for it first. How interrupts work, you will see in [Interrupt basics](16-13-interrupt-basics.md).

::: in-firmware All of them in one project
In a real project, you find these attributes in only a few places: the startup file (`weak`, `alias`, `section`, `used`), the driver for the flash (`section`, `noinline`), the code that takes frames apart (`packed`), and the DMA buffers (`aligned`). If they appear everywhere, something is wrong. Each one is a place at which the compiler can no longer check your work.
:::

::: wondering
**Why does the compiler not warn about unaligned accesses by itself?** It cannot know the address. `bytes` could point to anything. It only sees your cast, and with it, you say: "I know better." With `-Wcast-align=strict`, it reports each of these casts, also those at which you know that the address is suitable.

**Why is `packed` not simply always on?** Because every access might then be slow, and on a Cortex-M0, every 4-byte number would need several instructions. Padding costs a little memory, and saves much time.
:::

## Let the chip find it [Deeper]

The Cortex-M3 has a switch that makes it as strict as a Cortex-M0. In the register `CCR` (address `0xE000ED14`), bit 3 is called `UNALIGN_TRP`. If it is set, *every* unaligned access leads to a fault, also with `ldr`:

```c
#define CCR (*(volatile uint32_t *)0xE000ED14)

CCR |= 1u << 3;                         /* at the beginning of main */
```

In the test version of a device, this is a good idea: such mistakes show up at the first access, and not only after a change of the compiler. But be careful: GCC itself uses unaligned `ldr` on purpose, as you saw with `read_u32`. So you have to compile everything with `-mno-unaligned-access`, also the libraries. This option says: never generate unaligned accesses.

NOT TESTED: QEMU 10.2.1 does not imitate this switch in our experiment. An unaligned `ldr` still works there after setting the bit. So you can see the effect only on a real chip.

## More notes, and their traps [Expert]

- **`long_call`:** with this attribute at the declaration of a function, the caller loads its full address into a register, and jumps there directly. Then no veneer is needed. In our program, the linker has inserted one for the call from `main` to `erase_all`, too. This one is harmless, because the flash is still intact at this moment.
- **`retain`**, from GCC 11 on and with a linker that knows it, also protects from `--gc-sections`, without `KEEP`.
- **`naked`:** the compiler generates no beginning and no end for the function. Only assembly is allowed in it. This is for switching between tasks in a small operating system (Part 19).
- **`constructor`:** the function is called before `main`, if the startup code goes through `.init_array`.
- **`optimize("O0")`** for a single function: the documentation of GCC recommends it for debugging only, not for finished programs.
- **RAM without execution:** many chips have a unit that can forbid certain accesses to an area of the memory (the *memory protection unit*). If it forbids execution in the RAM, `RAM_CODE` leads to a fault. Then this area needs a rule of its own.
- **Caches:** a Cortex-M7 has two caches, one for data and one for instructions. After copying, the new instructions are perhaps only in the data cache, and the core does not look for instructions there. CMSIS has two functions for this: `SCB_CleanDCache` writes the data back into the memory, and `SCB_InvalidateICache` empties the other cache.
- **`packed` and `aligned` together:** `struct __attribute__((packed, aligned(4)))` has no padding inside, but the whole begins at an address divisible by 4.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/16-10/`.

::: exercise 1 With and without gaps
Which numbers does this program print? Write them down first. (The three structures have the same members.)

```c file=ex1.c std=gnu17
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct normal {
    uint8_t start;
    uint32_t time;
    uint16_t sum;
};

struct __attribute__((packed)) tight {
    uint8_t start;
    uint32_t time;
    uint16_t sum;
};

struct __attribute__((aligned(16))) wide {
    uint8_t start;
    uint32_t time;
    uint16_t sum;
};

int main(void)
{
    printf("normal: time at %zu, size %zu\n", offsetof(struct normal, time),
           sizeof(struct normal));
    printf("tight: time at %zu, size %zu\n", offsetof(struct tight, time),
           sizeof(struct tight));
    printf("wide: time at %zu, size %zu\n", offsetof(struct wide, time),
           sizeof(struct wide));
    return 0;
}
```

Then change `tight` to `packed, aligned(4)`. What is its size now, and why?

::: hint
The size of a structure is always a multiple of its alignment, so that arrays work.
:::

::: solution
```output for=ex1.c
normal: time at 4, size 12
tight: time at 1, size 7
wide: time at 4, size 16
```

`normal` has 3 bytes of padding behind `start`, and 2 at the end, so that the size is divisible by 4. `tight` has none: 1 + 4 + 2. `wide` looks like `normal` inside, but its size is rounded up to 16.

With `packed, aligned(4)`, `time` still lies at 1, but the size is 8, the next multiple of 4 after 7.
:::
:::

::: exercise 2 Reading a frame properly
Complete the two functions, so that they work at any address and on any processor. The smallest byte comes first. No casts to other pointer types, and no `memcpy`.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static uint32_t read_u32(const uint8_t *bytes)
{
    /* TODO */
    (void)bytes;
    return 0;
}

static void write_u32(uint8_t *bytes, uint32_t value)
{
    /* TODO */
    (void)bytes;
    (void)value;
}

int main(void)
{
    uint8_t frame[9] = {0x7E, 0xE8, 0x03, 0, 0, 0xD0, 0x07, 0, 0x80};

    printf("%u\n", (unsigned)read_u32(frame + 1));
    printf("0x%08X\n", (unsigned)read_u32(frame + 5));
    write_u32(frame + 1, 0x12345678);
    for (int i = 0; i < 9; i++) {
        printf("%02X ", (unsigned)frame[i]);
    }
    printf("\n");
    return 0;
}
```

::: hint
Convert each byte to `uint32_t` *before* you shift it. Otherwise, it becomes an `int`, and `0x80 << 24` does not fit into it.
:::

::: hint
For writing: `bytes[i] = (uint8_t)(value >> (8 * i));`
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static uint32_t read_u32(const uint8_t *bytes)
{
    uint32_t value = 0;

    for (int i = 0; i < 4; i++) {
        value |= (uint32_t)bytes[i] << (8 * i);
    }
    return value;
}

static void write_u32(uint8_t *bytes, uint32_t value)
{
    for (int i = 0; i < 4; i++) {
        bytes[i] = (uint8_t)(value >> (8 * i));
    }
}

int main(void)
{
    uint8_t frame[9] = {0x7E, 0xE8, 0x03, 0, 0, 0xD0, 0x07, 0, 0x80};

    printf("%u\n", (unsigned)read_u32(frame + 1));
    printf("0x%08X\n", (unsigned)read_u32(frame + 5));
    write_u32(frame + 1, 0x12345678);
    for (int i = 0; i < 9; i++) {
        printf("%02X ", (unsigned)frame[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex2.c
1000
0x800007D0
7E 78 56 34 12 D0 07 00 80
```

The first byte, `7E`, and the last four are unchanged. So `write_u32` has touched exactly its four bytes.
:::
:::

::: exercise 3 The time is wrong
This program copies the 7 bytes of a frame into a structure, with `memcpy`, so there is no unaligned access. And yet, it prints wrong numbers. It should print `start 7E, time 1000, sum 517`. Repair it with *one* attribute.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct frame {
    uint8_t start;
    uint32_t time;
    uint16_t sum;
};

int main(void)
{
    const uint8_t bytes[7] = {0x7E, 0xE8, 0x03, 0, 0, 0x05, 0x02};
    struct frame f = {0};

    memcpy(&f, bytes, sizeof bytes);
    printf("start %02X, time %u, sum %u\n", (unsigned)f.start, (unsigned)f.time,
           (unsigned)f.sum);
    return 0;
}
```

::: hint
Where does `time` lie in the structure, and where in the bytes?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct __attribute__((packed)) frame {
    uint8_t start;
    uint32_t time;
    uint16_t sum;
};

_Static_assert(sizeof(struct frame) == 7, "the frame has 7 bytes");

int main(void)
{
    const uint8_t bytes[7] = {0x7E, 0xE8, 0x03, 0, 0, 0x05, 0x02};
    struct frame f = {0};

    memcpy(&f, bytes, sizeof bytes);
    printf("start %02X, time %u, sum %u\n", (unsigned)f.start, (unsigned)f.time,
           (unsigned)f.sum);
    return 0;
}
```

```output for=ex3.c
start 7E, time 1000, sum 517
```

Without `packed`, there are three bytes of padding behind `start`, and the first three bytes of the time disappeared into them. The line with `_Static_assert` is not necessary, but it would have found the mistake when compiling. This solution relies on a processor that stores the smallest byte first. The one from exercise 2 does not.
:::
:::

::: exercise 4 Does it crash?
Write `ex4.c`. `./ex4 CORE` gets `m0` or `m3`. Standard input contains one access per line: an instruction and an address in hexadecimal, for example `ldr 20000002`. For each line, print what happens:

- `ok` if the address is suitable. `ldrb` can use any address, `ldrh` needs one divisible by 2, and `ldr`, `ldrd` and `ldm` need one divisible by 4.
- Otherwise `slow` or `fault`. On the `m0`, every unaligned access is a `fault`. On the `m3`, `ldrh` and `ldr` are `slow`, and `ldrd` and `ldm` are a `fault`. But from `40000000` to `5FFFFFFF`, where the peripherals are, `ldrh` and `ldr` are a `fault` on the `m3`, too.

The form is `ldr 0x20000002: slow`, for `ok` and `fault` as well, with the address as `0x%08X`. Return 1 if there was at least one `fault`, otherwise 0. Wrong use: `Usage: ex4 m0|m3` on stderr and 2. A line with a wrong form or an unknown instruction: `line N: wrong` on stderr and 2.

(A real M0 has no `ldrd` at all. Your program treats it like the other instructions all the same.)

::: hint
Make a table of structures: name, needed alignment, and whether the M3 can do it unaligned.
:::

::: hint
`sscanf(line, "%7s %x %1s", name, &address, rest) == 2` with an `unsigned int address`. The third part finds something superfluous.
:::

::: solution
```c file=ex4.c std=gnu17 args="m3" input="ldrb 20000003\nldrh 20000003\nldr 20000004\nldr 20000002\nldr 40000002\nldm 20000002\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct instruction {
    const char *name;
    unsigned int alignment;
    bool tolerant;                      /* unaligned is possible on the M3 */
};

static const struct instruction all[] = {
    {"ldrb", 1, true}, {"ldrh", 2, true}, {"ldr", 4, true},
    {"ldrd", 4, false}, {"ldm", 4, false}
};

/* NULL if it is unknown. */
static const struct instruction *find(const char *name)
{
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) {
        if (strcmp(all[i].name, name) == 0) {
            return &all[i];
        }
    }
    return NULL;
}

static const char *result(const struct instruction *in, unsigned int address, bool m3)
{
    bool peripheral = address >= 0x40000000 && address <= 0x5FFFFFFF;

    if (address % in->alignment == 0) {
        return "ok";
    }
    return m3 && in->tolerant && !peripheral ? "slow" : "fault";
}

int main(int argc, char *argv[])
{
    char line[100];
    int number = 0;
    bool any_fault = false;

    if (argc != 2 || (strcmp(argv[1], "m0") != 0 && strcmp(argv[1], "m3") != 0)) {
        fprintf(stderr, "Usage: ex4 m0|m3\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[8] = "";
        char rest[2] = "";
        unsigned int address = 0;
        const struct instruction *in = NULL;

        number++;
        if (sscanf(line, "%7s %x %1s", name, &address, rest) == 2) {
            in = find(name);
        }
        if (in == NULL) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        const char *what = result(in, address, strcmp(argv[1], "m3") == 0);

        printf("%s 0x%08X: %s\n", name, address, what);
        any_fault = any_fault || strcmp(what, "fault") == 0;
    }
    return any_fault ? 1 : 0;
}
```

```output for=ex4.c
ldrb 20000003
ldrb 0x20000003: ok
ldrh 20000003
ldrh 0x20000003: slow
ldr 20000004
ldr 0x20000004: ok
ldr 20000002
ldr 0x20000002: slow
ldr 40000002
ldr 0x40000002: fault
ldm 20000002
ldm 0x20000002: fault
```

```output for=ex4.c args="m0" input="ldr 20000004\nldrh 20000001\n" exit=1
ldr 20000004
ldr 0x20000004: ok
ldrh 20000001
ldrh 0x20000001: fault
```

```output for=ex4.c args="m3" input="ldr 20000001\n" exit=0
ldr 20000001
ldr 0x20000001: slow
```

```output for=ex4.c args="m3" input="str 20000001\n" exit=2
str 20000001
line 1: wrong
```

```output for=ex4.c args="m4" input="" exit=2
Usage: ex4 m0|m3
```
:::
:::

::: challenge 5 Who still lives in the flash?
A function in the RAM must not call anything in the flash, not even indirectly. Write `ex5.c`, which checks this. `./ex5 FUNCTION` gets the name of the function that erases the flash. Standard input contains two kinds of lines:

- `at NAME ADDRESS`: the function begins at this hexadecimal address
- `call FROM TO`: the first function calls the second one

Each function has its `at` line before it is used in a `call` line. At most 50 functions, names up to 30 characters. Everything from `20000000` on is RAM, everything below it is flash.

Go through all functions that can be reached from `FUNCTION`, including itself. For each one in the flash, print `NAME is in the flash`, in the order of the `at` lines. If there is none, print `ok`. Return 1 if at least one was found, otherwise 0. Functions can call each other in a circle.

Wrong use: `Usage: ex5 FUNCTION` on stderr and 2. A wrong line, an unknown name in a `call` line, or a name defined twice: `line N: wrong` on stderr and 2. If `FUNCTION` itself is unknown: `unknown function` on stderr and 2.

::: hint
This is a graph, as in [Graphs](14-12-graphs.md). Mark each function that you have already visited, and then a circle does no harm.
:::

::: hint
`static bool calls[50][50];` and a function `visit(int from)` that calls itself.
:::

::: solution
```c file=ex5.c std=gnu17 args="erase" input="at erase 20000000\nat wait 20000040\nat memcpy 1a0\nat main 100\ncall main erase\ncall erase wait\ncall wait memcpy\ncall wait erase\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 50, NAME = 31, LINE = 200, RAM_BEGIN = 0x20000000 };

struct function {
    char name[NAME];
    unsigned int address;
    bool visited;
};

static struct function functions[MOST];
static int count;
static bool calls[MOST][MOST];

/* -1 if it is unknown. */
static int find(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(functions[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void visit(int from)
{
    if (functions[from].visited) {
        return;
    }
    functions[from].visited = true;
    for (int to = 0; to < count; to++) {
        if (calls[from][to]) {
            visit(to);
        }
    }
}

/* false for a wrong line. */
static bool take(const char *line)
{
    char first[NAME] = "";
    char second[NAME] = "";
    char rest[2] = "";
    unsigned int address = 0;

    if (sscanf(line, "at %30s %x %1s", first, &address, rest) == 2) {
        if (count == MOST || find(first) != -1) {
            return false;
        }
        strcpy(functions[count].name, first);
        functions[count].address = address;
        count++;
        return true;
    }
    if (sscanf(line, "call %30s %30s %1s", first, second, rest) == 2) {
        int from = find(first);
        int to = find(second);

        if (from == -1 || to == -1) {
            return false;
        }
        calls[from][to] = true;
        return true;
    }
    return false;
}

int main(int argc, char *argv[])
{
    char line[LINE];
    int number = 0;
    bool found = false;

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 FUNCTION\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        number++;
        if (!take(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }

    int start = find(argv[1]);

    if (start == -1) {
        fprintf(stderr, "unknown function\n");
        return 2;
    }
    visit(start);
    for (int i = 0; i < count; i++) {
        if (functions[i].visited && functions[i].address < RAM_BEGIN) {
            printf("%s is in the flash\n", functions[i].name);
            found = true;
        }
    }
    if (!found) {
        printf("ok\n");
    }
    return found ? 1 : 0;
}
```

```output for=ex5.c
at erase 20000000
at wait 20000040
at memcpy 1a0
at main 100
call main erase
call erase wait
call wait memcpy
call wait erase
memcpy is in the flash
```

```output for=ex5.c args="erase" input="at erase 20000000\nat main 100\ncall main erase\n" exit=0
at erase 20000000
at main 100
call main erase
ok
```

```output for=ex5.c args="erase" input="at erase 20000000\ncall erase say\n" exit=2
at erase 20000000
call erase say
line 2: wrong
```

```output for=ex5.c args="wipe" input="at erase 20000000\n" exit=2
at erase 20000000
unknown function
```

`main` lies in the flash too, but it does not count: it calls `erase`, and is not called by it. In a real project, you can get the lines from `objdump -d`: the addresses, and one `bl` for each call.
:::
:::

## Quiz [Core]

```quiz
Q: A structure is `packed`. Which of these is dangerous?
- [ ] `f.time = 5;` :: The compiler knows that `time` may be unaligned.
- [ ] `uint32_t t = f.time;` :: This copies the value into an aligned variable.
- [x] `uint32_t *p = &f.time;` :: Yes. The pointer no longer knows anything about `packed`.
why: The protection belongs to the type of the structure. It is lost with an ordinary pointer.

Q: The same code reads unaligned numbers with a cast. It works on a Cortex-M3 with `-Os`. Where can it crash?
- [x] on a Cortex-M0, and on the M3 after another choice of the compiler :: Yes. The M0 can do no unaligned access at all, and the M3 cannot with `ldm` and `ldrd`.
- [ ] only on a PC :: A PC usually copes with it.
- [ ] nowhere, as `ldr` can do it :: You do not choose the instruction. The compiler does.
why: Put the number together from its bytes. This is right everywhere.

Q: A `static const` text is missing in the finished program. In the linker script, there is `KEEP` for its section. What is missing?
- [ ] `noinline` :: This is for functions.
- [ ] `weak` :: This permits a replacement.
- [ ] `aligned` :: The place does not matter here.
- [x] `used` :: Yes. The compiler has removed it before the linker even saw it.
why: `used` stops the compiler, `KEEP` stops the linker.

Q: A function for erasing the flash has `section(".ramfunc")`, but not `noinline`. What can happen?
- [ ] It is copied into the RAM twice :: It is copied once, or not at all.
- [x] The compiler copies its body into the caller, which lies in the flash :: Yes. Then the section has no effect any more.
- [ ] The linker reports an error :: For it, everything is in order.
why: Where the place matters, the function must remain a function.

Q: Why must a function in the RAM not print a text such as `"done"` while the flash is being erased?
- [x] The text lies in the flash :: Yes, and probably so does the function that prints it.
- [ ] Texts are too long for the RAM :: Four letters fit in.
- [ ] The serial port is switched off :: It works independently of the flash.
why: Everything that it touches must be outside of the flash: functions, constants, and the interrupts.
```

::: summary
- An attribute is a note for the compiler: `__attribute__((name))`. Misspelled names give a warning, misspelled section names do not.
- An unaligned access is undefined in C. On a Cortex-M3, `ldr` copes with it, but `ldrd` and `ldm` do not. On a Cortex-M0, nothing does.
- Data from outside: put it together from its bytes. Never cast a `uint8_t *` to a pointer to something larger.
- `used` stops the compiler, `KEEP` the linker.
- Bit 24 in the fault reason means: unaligned access.
- A function in the RAM needs `section`, `noinline`, a place in `.data`, and may not touch anything in the flash.
- On a Cortex-M, interrupt functions are ordinary functions. On other cores, they need `interrupt`.

| You want | Write |
|---|---|
| read 4 bytes from a frame | `read_u32(bytes + 1)` |
| a structure without padding | `struct __attribute__((packed)) name` |
| a buffer at a multiple of 32 | `_Alignas(32) uint8_t buffer[100];` |
| keep an unused thing | `__attribute__((used))`, and `KEEP` in the script |
| a default that can be replaced | `__attribute__((weak))` |
| a second name | `__attribute__((alias("other")))` |
| a function in the RAM | `__attribute__((section(".ramfunc"), noinline))` |
| find dangerous casts | `-Wcast-align=strict` |
:::

So far, we have printed with a small function of our own, `say_number`. Everybody asks sooner or later: why not `printf`? It is in the C library. But where does it send its characters if there is no screen and no operating system? The answer consists of a few functions that you write yourself: [A small C library](16-11-a-small-c-library.md).
