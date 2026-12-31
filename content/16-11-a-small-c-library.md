# A small C library

For ten chapters, we have printed with a function of our own, `say_number`. It can print one text and one number. Now a program should print `temperature 21.5, target 23`, and suddenly we miss `printf`:

```c file=hello.c part
#include <stdio.h>

int main(void)
{
    printf("temperature %d\n", 21);
    return 0;
}
```

The compiler for Arm brings a C library along. `printf` is in it. So we only have to let the linker look into the library. Until now, we have forbidden this with `-nostdlib`. We leave this option out, and see what happens:

```c file=lib.ld hidden part
/* As placement.ld from chapter 16-10, plus names for the heap. */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
ENTRY(reset)
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash
    .data : { data_begin = .; *(.data*) . = ALIGN(4); data_end = .; } > ram AT > flash
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram

    stack_top = ORIGIN(ram) + LENGTH(ram);
    heap_begin = ALIGN(bss_end, 8);
    heap_end = stack_top - 4K;
    end = heap_begin;
    ASSERT(heap_begin <= heap_end, "no room for the heap")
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

```console setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles -T lib.ld $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build --specs=nano.specs startup.c say.c hello.c -o hello.elf 2>&1 | grep -o 'undefined.*' | sort
undefined reference to `_close'
undefined reference to `_fstat'
undefined reference to `_isatty'
undefined reference to `_lseek'
undefined reference to `_read'
undefined reference to `_sbrk'
undefined reference to `_write'
```

The linker has found `printf`. But `printf` needs seven other functions, and nobody has written them. This list is the subject of the chapter. Each name on it is a question that the library has for you: how do I send characters on *your* device? Where do I get memory?

(`build` is again an abbreviation. This time, it contains no `-ffreestanding -nostdlib`, but `-nostartfiles`: "take the library, but my own startup file". It also contains `-Os`, the three options that throw away unused functions (`-ffunction-sections -fdata-sections -Wl,--gc-sections`), and `-T lib.ld`. This linker script is the one from the last chapter, with a few additions that you will see below. `--specs=nano.specs` chooses the small library. More about it in a moment.)

::: goals
- Say what the C library does itself, and what it leaves to you
- Write the functions that `printf`, `scanf` and `malloc` need on a chip
- Choose between newlib and newlib-nano, and avoid the traps of the small one
- Explain where a printed text can get lost
- Use semihosting, and know why it must not be in the finished device
:::

## A library with open ends [Core]

On your PC, `printf` does two things. It turns 21 into the characters `2` and `1`. This is pure calculation, and is the same on every computer. Then it hands the finished text to the operating system, with the system call `write`. You know it from [System calls and file descriptors](15-01-system-calls-and-file-descriptors.md).

On the chip, the first half works at once. But there is no operating system for the second half. So the library for chips calls a function with the name `_write` there, and leaves it open. Whoever builds the device has to write it. Such a function is called a **syscall stub**: it stands in the place of a system call. (A *stub* is a short piece that stands for something larger.)

The C library that comes with the compiler for Arm is called **newlib**. It exists in two versions:

- **newlib**: complete, and rather large.
- **newlib-nano**: the same functions, but smaller, and with some things left out. One chooses it with `--specs=nano.specs`.

```layers alt="Your program calls printf. Newlib formats the text and calls _write. Your stub _write sends it to the UART."
**Your program** | `printf("temperature %d\\n", 21)`
**newlib** | makes a text out of it, collects it in a buffer
**Your stub** | `_write(1, "temperature 21\\n", 15)`
**Hardware** | the register of the serial port, byte by byte
```

::: mental-model A kitchen without connections
You buy a complete kitchen. Cooker, sink and dishwasher are all there, and work. But at the back, pipes and cables hang out with open ends. The maker of the kitchen cannot know where the water and the electricity come from in your house. So there is a list: "water here, waste water here, electricity here." Once you have connected them, you can cook, and never think about the pipes again.

**Where this breaks down:** if you do not connect the water, you notice it at once. A wrong stub is sometimes noticed only months later. You will see one in this chapter: a stub for memory that does not notice when the memory is full.
:::

::: fun-fact The company that sold help
Newlib comes from a company with the name Cygnus Support. It earned its money in a way that many people thought impossible at the time: with software that everybody could copy for free. The customers paid for help, and for adapting the GNU compiler to their processors.

For a chip, a compiler alone is not enough. One also needs a C library that runs without an operating system. So they put one together, with open ends, so that it can be connected to any device. Later, the same library also became the heart of Cygwin, which brings Unix programs to Windows. There, the open ends are connected to Windows.
:::

## Connecting printf [Core]

Here are the connections for our board. It looks like a lot, but only the first three functions really do something:

```c file=stubs.c part
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>
#include "say.h"

#define UART_DATA    (*(volatile uint32_t *)0x40004000)
#define UART_STATE   (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL (*(volatile uint32_t *)0x40004008)
#define UART_DIVIDER (*(volatile uint32_t *)0x40004010)

/* State: bit 0 sender full, bit 1 a character has arrived.
   Control: bit 0 sender on, bit 1 receiver on. */
enum { SENDER_FULL = 1u << 0, RECEIVED = 1u << 1, BOTH_ON = 3 };

extern char heap_begin[];               /* from the linker script */
extern char heap_end[];

int _write(int file, const char *text, int length);
int _read(int file, char *text, int length);
void *_sbrk(ptrdiff_t bytes);
int _close(int file);
int _fstat(int file, struct stat *info);
int _isatty(int file);
int _lseek(int file, int offset, int from);
int _getpid(void);
int _kill(int process, int signal);
_Noreturn void _exit(int status);

/* 1. Sends characters. Returns how many. */
int _write(int file, const char *text, int length)
{
    (void)file;                         /* stdout and stderr: the same port */
    UART_DIVIDER = 217;                 /* 25 MHz / 115200 */
    UART_CONTROL = BOTH_ON;
    for (int i = 0; i < length; i++) {
        while (UART_STATE & SENDER_FULL) {
            /* wait until there is room */
        }
        UART_DATA = (unsigned char)text[i];
    }
    return length;
}

/* 2. Waits for characters, at most until the end of the line. */
int _read(int file, char *text, int length)
{
    int count = 0;

    (void)file;
    UART_DIVIDER = 217;
    UART_CONTROL = BOTH_ON;
    while (count < length) {
        while (!(UART_STATE & RECEIVED)) {
            /* wait until somebody types */
        }
        char c = (char)UART_DATA;

        if (c == '\r') {                /* what the Enter key sends */
            c = '\n';
        }
        text[count] = c;
        count++;
        if (c == '\n') {
            break;
        }
    }
    return count;
}

/* 3. Gives the heap more memory. Returns the beginning of the new piece. */
void *_sbrk(ptrdiff_t bytes)
{
    static char *next = heap_begin;
    char *piece = next;

    if (bytes > heap_end - next) {
        errno = ENOMEM;
        return (void *)-1;              /* this means: nothing left */
    }
    next += bytes;
    return piece;
}

/* There are no files here, only one line to a terminal. */
int _close(int file)
{
    (void)file;
    return -1;
}

int _fstat(int file, struct stat *info)
{
    (void)file;
    info->st_mode = S_IFCHR;            /* a device, not a file */
    return 0;
}

int _isatty(int file)
{
    (void)file;
    return 1;                           /* yes, a terminal */
}

int _lseek(int file, int offset, int from)
{
    (void)file;
    (void)offset;
    (void)from;
    return 0;
}

/* There are no processes either. Only the large newlib asks for these. */
int _getpid(void)
{
    return 1;
}

int _kill(int process, int signal)
{
    (void)process;
    (void)signal;
    errno = EINVAL;
    return -1;
}

/* The end of the program. A real device would start anew here. */
void _exit(int status)
{
    (void)status;
    stop();
    for (;;) {
        /* stop does not return */
    }
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles -T lib.ld $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build --specs=nano.specs startup.c say.c stubs.c hello.c -o hello.elf
$ board -kernel hello.elf
temperature 21
```

`printf` works, on a chip without an operating system.

In `_write`, you find the loop from `say` again. The library calls it with a whole line, and not once for each character. The return value counts: it says how many characters were sent. If you return 0 or -1 by mistake, the library takes this for an error.

And what are the others asked for? Before the first output, the library wants to know what it is dealing with. `_fstat` fills in a structure with information about a file, as `fstat` does on Linux. We say only that this is a *device* (`S_IFCHR`), and `_isatty` says that it is a terminal. `_close` and `_lseek` would close a file, or go to another place in it. Nobody does this here, but the library contains calls to them, so the linker wants them to exist. `_exit` is called at the very end of `exit` or `abort`. Our small programs only use it if they call one of these.

The prototypes at the top are there because no header of the library declares all these names. The names begin with an underscore for a good reason: your program may contain a function `write` of its own, and it must not collide with that of the library.

### And reading?

With `_read`, `scanf` and `fgets` work as well:

```c file=ask.c part
#include <stdio.h>

int main(void)
{
    int target = 0;

    printf("target? ");
    fflush(stdout);
    if (scanf("%d", &target) == 1) {
        printf("heating to %d degrees\n", target);
    } else {
        printf("this is not a number\n");
    }
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles -T lib.ld $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build --specs=nano.specs startup.c say.c stubs.c ask.c -o ask.elf
$ echo 23 | board -kernel ask.elf
target? heating to 23 degrees
```

(Here, the 23 comes from `echo` and not from a keyboard, so you do not see it.)

Mind one thing: `_read` *waits*. While nobody types, the program stands still, and the heating is not controlled either. That is all right for an experiment. In a real device, the received characters go into a [ring buffer](14-06-ring-buffer.md), and the main loop looks into it now and then.

## Memory for malloc [Core]

`malloc` manages the heap. But who gives it the heap? On the PC, this is the kernel. Here, it is `_sbrk`. (*sbrk* is an old name from Unix, for "set the break", the end of the data area.) If `malloc` has nothing left, it calls `_sbrk(bytes)`. This means: "move the end of the heap by so many bytes, and tell me where the new piece begins."

So one needs an area for it. So our linker script has two more names, `heap_begin` and `heap_end`:

```c
    stack_top = ORIGIN(ram) + LENGTH(ram);
    heap_begin = ALIGN(bss_end, 8);     /* behind all variables */
    heap_end = stack_top - 4K;          /* 4 KB belong to the stack */
```

```memory-map alt="RAM of 20 KB. From the bottom: .data and .bss, then the heap growing upwards until heap_end, then 4 KB for the stack, which grows downwards from the top." key
stack grows | Stack | 4 KB, from stack_top downwards
free | not yet used | _sbrk refuses at heap_end
heap grows | Heap | from heap_begin upwards
static | .data and .bss | from 0x20000000
```

In many ready-made files, the check with `heap_end` is missing, or it compares with the present stack address. Then the heap grows until it touches the stack. No error is reported. Variables on the stack change by themselves, long after the `malloc` that was to blame. So keep the border.

And who uses the heap in our small program? We have written no `malloc`. Let us ask:

```c file=heap.c part
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "say.h"

extern char heap_begin[];
void *_sbrk(ptrdiff_t bytes);

/* _sbrk(0) takes nothing, and only says where the end is. */
static uint32_t used(void)
{
    return (uint32_t)((char *)_sbrk(0) - heap_begin);
}

int main(void)
{
    int blocks = 0;

    say_number("heap at the beginning:", used());
    printf("hello\n");
    say_number("after the first printf:", used());
    printf("hello again\n");
    say_number("after the second one:", used());
    while (malloc(1000) != NULL) {
        blocks++;
    }
    say_number("blocks of 1000 bytes:", (uint32_t)blocks);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles -T lib.ld $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build --specs=nano.specs startup.c say.c stubs.c heap.c -o heap.elf
$ board -kernel heap.elf
heap at the beginning: 0
hello
after the first printf: 1032
hello again
after the second one: 1032
blocks of 1000 bytes: 14
```

The *first* `printf` takes more than 1000 bytes from the heap. Inside the library, it calls `malloc`, to get the buffer in which `stdout` collects its characters. On a PC, nobody notices it. On a chip with 20 KB, it is a twentieth of the whole memory, and it does not appear in the output of `size`.

At the end, `malloc` returns `NULL`, as it should, because our `_sbrk` says "no".

If you do not want the heap at all, give `stdout` a buffer of your own, or none, before the first `printf`:

```c
static char buffer[80];

setvbuf(stdout, buffer, _IOLBF, sizeof buffer);     /* one line */
```

```quiz
Q: Your firmware contains no `malloc`. Why does the linker still want `_sbrk`?
- [ ] Every C program needs a heap :: Our programs from the last chapters had none.
- [ ] for the stack :: The stack address comes from the vector table.
- [x] `printf` gets its buffer with `malloc` :: Yes. So the call is hidden in the library.
why: Library functions may use the heap without your seeing it. In newlib, `printf` does.
```

## The small one leaves things out [Core]

How large is all this? We print the temperature in five ways:

1. only with `say_number`
2. make the text with `snprintf`, and send it with `say`
3. `printf` from newlib-nano (`hello.c` from the beginning)
4. the same with a decimal point, for which nano needs an additional option, `-u _printf_float`
5. `hello.c` with the large newlib

```c file=only-say.c part
#include "say.h"

int main(void)
{
    say_number("temperature", 21);
    return 0;
}
```

```c file=snprintf.c part
#include <stdio.h>
#include "say.h"

int main(void)
{
    char line[40];

    snprintf(line, sizeof line, "temperature %d\n", 21);
    say(line);
    return 0;
}
```

```c file=decimal.c part
#include <stdio.h>

int main(void)
{
    printf("temperature %.1f\n", 21.5);
    return 0;
}
```

```console setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles -T lib.ld $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build --specs=nano.specs startup.c say.c only-say.c -o 1-say.elf
$ build --specs=nano.specs startup.c say.c stubs.c snprintf.c -o 2-snprintf.elf
$ build --specs=nano.specs startup.c say.c stubs.c hello.c -o 3-nano.elf
$ build --specs=nano.specs -u _printf_float startup.c say.c stubs.c decimal.c -o 4-nano-float.elf
$ build startup.c say.c stubs.c hello.c -o 5-newlib.elf
$ arm-none-eabi-size [1-5]*.elf
   text	   data	    bss	    dec	    hex	filename
    472	      0	      0	    472	    1d8	1-say.elf
   4132	     84	     12	   4228	   1084	2-snprintf.elf
   6728	     96	    328	   7152	   1bf0	3-nano.elf
  20112	    460	    328	  20900	   51a4	4-nano-float.elf
  29572	   1724	    372	  31668	   7bb4	5-newlib.elf
```

Look at the column `text`. With our own function, the whole program needs 472 bytes. With `printf` from the small library (`3-nano`), it is about 14 times as much. The large library (`5-newlib`) needs more than four times as much again. In a chip with 64 KB, this one line would fill nearly half of the flash. And the decimal point (`4-nano-float`) costs 20112 - 6728 bytes more than `3-nano`, so about 13 KB. So on a chip, one nearly always takes newlib-nano.

But what exactly was left out? This program shows it:

```c file=formats.c part
#include <stdio.h>

int main(void)
{
    printf("float: %.1f\n", 21.5);
    printf("size_t: %zu\n", sizeof(int));
    printf("long long: %lld\n", 5000000000LL);
    printf("int: %5d, %-5d, %05d, %x\n", 42, 42, 42, 42);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles -T lib.ld $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build --specs=nano.specs startup.c say.c stubs.c formats.c -o nano.elf
$ board -kernel nano.elf
float: 
size_t: zu
long long: ld
int:    42, 42   , 00042, 2a
$ build startup.c say.c stubs.c formats.c -o full.elf
$ board -kernel full.elf
float: 21.5
size_t: zu
long long: 5000000000
int:    42, 42   , 00042, 2a
```

::: mistake The empty number
**What you see:** `float: ` and behind it, nothing. Or the text `zu` or `ld` in place of a number.

**Why:** newlib-nano leaves out floating-point numbers unless you ask for them, and it does not know the size `ll` at all. And `z`, which came with C99, is missing here even in the large library. This depends on how the library was built. In the one that Ubuntu delivers, which I use here, it was left out. The compiler cannot warn you. It checks the format against the C standard, and by that, everything is right here.

**How to avoid it:**

- For floating-point numbers, link with `-u _printf_float` (and `-u _scanf_float` for reading). This costs about 13 KB, as you saw above. `-u name` means: "act as if somebody needed this name".
- Or do without them. Calculate in tenths of a degree: `printf("%d.%d\n", tenths / 10, tenths % 10);`. This is what most firmware does. (For negative temperatures, one has to print the sign separately.)
- For `size_t`, write `%u` with a cast to `unsigned`. This works everywhere. For `long long`, take the large library, or a function of your own.
:::

::: tip The middle way
`snprintf` and `say` together need no buffer on the heap, and of all the stubs only `_sbrk`, and one sees exactly how long a text can get. For many devices, this is enough. (`_sbrk` is needed because `snprintf` contains a part that could use the heap.)
:::

## The lost line [Core]

A device crashes. To find the place, somebody inserts a `printf` directly before the suspicious line:

```c file=lost.c part
#include <stdio.h>

int main(void)
{
    printf("step 1\n");
    printf("step 2");
    *(volatile int *)0x60000000 = 1;    /* nobody lives here: crash */
    printf("step 3\n");
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles -T lib.ld $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build --specs=nano.specs startup.c say.c stubs.c lost.c -o lost.elf
$ board -kernel lost.elf
step 1
fault at 0x60000000
```

`step 2` is missing, so this person believes that the crash happened between step 1 and step 2, and searches there. But there is nothing. In truth, the program got past the second `printf`. But `printf` only puts its characters into the buffer. They are sent when a line ends, or the buffer is full, or somebody calls `fflush`. (That is why `step 1`, with its `\n`, did appear. And it is the reason for the `fflush` in `ask.c`.) Here, the crash came first, and the text was still in the RAM.

You know this effect from the PC. On a chip, there is one more case. On the PC, the remaining text is sent when `main` returns, because then `exit` is called, and `exit` empties the buffers. Our `reset` does not call `exit`. After `main`, it simply stops. So a last text without `\n` is lost there as well, without any crash.

So: every debug message ends with `\n`. Or switch the buffer off, with `setvbuf(stdout, NULL, _IONBF, 0);`. Then each character is sent at once, and nothing is taken from the heap. The price: newlib-nano then calls `_write` once for every single character.

::: mistake printf in an interrupt
**What you see:** now and then, two lines are mixed, or the program stands still.

**Why:** an interrupt can come while `main` is in the middle of a `printf`. If the interrupt function also calls `printf`, both change the same buffer. If it comes in the middle of a `malloc`, even the lists of the heap can be damaged, and the next `malloc` never ends. In addition, `printf` takes long. A character needs 10 bits on the line (8, plus one at the beginning and one at the end). At 115,200 bits per second, these are about 3.5 milliseconds for a line of 40 characters, and our `_write` waits for it.

**How to avoid it:** in an interrupt, only set a flag, or put a number into a ring buffer. `main` does the printing.
:::

## Printing through the debugger: semihosting [Core]

What if a device has no free serial port? There is a second way out. The chip is connected to your PC with a debugger anyway. **Semihosting** means that the program asks the *debugger* to do something for it: print a text, read a file, end the program.

You have been using it all the time. Our function `stop` works in this way. The program puts the number of a request into `r0`, and what belongs to it into `r1`. For a text, this is its address. Then it executes the instruction `bkpt 0xAB`. This is a breakpoint. The core stops, and the debugger looks at why. With the number `0xAB`, it knows: "this is a request." It reads `r0` and `r1`, does the work, and lets the program go on. QEMU plays the debugger for us, with the option `-semihosting`.

Request 4 prints a text:

```c file=semi.c part
#include "say.h"

/* Asks the debugger. Without one, this is a crash. */
static int ask_debugger(int request, const void *argument)
{
    register int r0 __asm__("r0") = request;
    register const void *r1 __asm__("r1") = argument;

    __asm__ volatile ("bkpt 0xAB" : "+r" (r0) : "r" (r1) : "memory");
    return r0;
}

int main(void)
{
    say("this comes through the serial port\n");
    ask_debugger(4, "this comes through the debugger\n");
    say("still running\n");
    return 0;
}
```

We run it twice. The second time, QEMU gets no `-semihosting`. This is like a device without a debugger:

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles -T lib.ld $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build --specs=nano.specs startup.c say.c semi.c -o semi.elf
$ board -kernel semi.elf
this comes through the serial port
this comes through the debugger
still running
$ qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -kernel semi.elf 2>&1 | head -3
this comes through the serial port
fault, reason 0x00000000
qemu: fatal: Lockup: can't escalate 3 to HardFault (current priority -1)
```

Without a debugger, `bkpt` leads to a fault. (Our function `fault` prints this. The reason is 0 here, because the register that `fault` prints contains only certain faults. A `bkpt` without a debugger is noted in another one, the *HardFault status register* at `0xE000ED2C`. Then `fault` calls `stop`, which is also semihosting. So there is a second fault, and the core gives up. This is what the line from QEMU says.)

::: mistake It works only on the desk
**What you see:** the device works on the desk for weeks. Then the debugger is unplugged, the device is put into its case, and does not even start.

**Why:** there is still a semihosting call somewhere, often a forgotten `printf` in a program that was linked with ready-made semihosting stubs (you will see them in a moment). With the debugger, it works. Without it, the first one ends in `fault`.

**How to avoid it:** never link semihosting into the finished program. You can search for it: `arm-none-eabi-objdump -d program.elf | grep 'bkpt'` should find nothing with `0x00ab`. (Our own experiments would not pass this: `stop` in `say.c` contains such a `bkpt`, so that QEMU ends. In a real device, `stop` and `_exit` would start the chip anew instead.) And always test the finished device once *without* a debugger, after switching it off and on.
:::

The library also has ready-made stubs of this kind. `--specs=rdimon.specs` connects everything to the debugger, even files. Normally, the startup file of the library asks the debugger to open `stdin` and `stdout`. We use our own one, so we have to call this function ourselves:

```c file=file.c part
#include <stdio.h>

void initialise_monitor_handles(void);  /* from the library: opens stdout */

int main(void)
{
    initialise_monitor_handles();
    printf("hello through the library\n");

    FILE *file = fopen("log.txt", "w");

    if (file == NULL) {
        printf("no file\n");
        return 1;
    }
    fprintf(file, "written by the chip\n");
    fclose(file);
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections -nostartfiles -T lib.ld $@; }; board() { timeout 5 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting $@; }"
$ build --specs=rdimon.specs startup.c say.c file.c -o file.elf
$ board -kernel file.elf
hello through the library
$ cat log.txt
written by the chip
```

The chip has written a file on your PC. (`log.txt` lies in the folder in which QEMU was started.) This is practical for tests: a program reads a large table of test data from the PC, and writes its results back. But it is slow. With real hardware, the core stands still for each request, often for some milliseconds.

| Way | Needs | Good for |
|---|---|---|
| `say` and a serial port | a free port, two pins | always; also in the finished device |
| `printf` with stubs | about 7 KB of flash, 1 KB of heap | comfortable messages |
| semihosting | a debugger | tests, first steps without a port |

::: in-firmware Which specs file?
In the projects of the chip makers, you find three names again and again:

- `nano.specs`: take the small library.
- `nosys.specs`: ready-made stubs that all say "I cannot do this". Everything can be linked, but `printf` prints nothing. The linker warns: `_write is not implemented and will always fail`. This is only meant for the beginning, until you write your own.
- `rdimon.specs`: stubs with semihosting.

A *specs file* is a small text file with additional rules for `gcc`. You may combine `nano.specs` with one of the other two. If a program prints nothing at all, first look at which of them is in the build.
:::

::: wondering
**Why does newlib not simply contain a `_write` for my chip?** It would have to know which serial port you use, on which pins, and at which speed. This is different on every board, even with the same chip.

**Do real devices use this library?** Yes. `memcpy`, `strlen` and `snprintf` from newlib are in millions of devices. But you should know how much a function brings with it. `size` and the map file of the linker (`-Wl,-Map=out.map`) tell you.
:::

## Several tasks, one library [Deeper]

Some functions of the library remember something between two calls: `errno`, the buffers of `stdout`, the place in `strtok`. Newlib keeps all this in one structure, `struct _reent`. (*Reentrant* means: may be called a second time before the first call is finished.) A global pointer, `_impure_ptr`, points to the structure that is in use at the moment.

As long as only `main` uses the library, you do not have to know this. With an RTOS, a small operating system for chips (Part 19), several tasks run at the same time, similar to threads, and each one needs its own `errno`. Then the RTOS gives each task a structure of its own, and changes the pointer at each switch. In FreeRTOS, this is an option in its configuration.

And two tasks may call `malloc` at the same time. For this, newlib has two more open ends, `__malloc_lock` and `__malloc_unlock`. The ready-made versions do nothing. If you forget them in a program with several tasks, everything works for a long time, and then the heap is damaged.

## Smaller still [Expert]

- **`iprintf`, `siprintf`** and relatives are additions of newlib: the versions without floating-point numbers. In the large library, they save some kilobytes.
- **`-Wdouble-promotion`** warns when a `float` becomes a `double`. This happens at every `printf` with a `float`. On a core without a unit for floating-point numbers, each calculation with `double` is a call of a library function.
- **`assert`** calls `fprintf` and `abort`, and so brings half of the library with it. Many firmware projects write their own `assert`, which only notes the file and the line.
- **Functions before `main`:** the library normally expects that the startup code calls `__libc_init_array()`. This calls all functions that are to run before `main` (see [Startup code](16-08-startup-code.md)). Programs in pure C usually work without it. With C++, it is necessary.
- **picolibc** is a younger relative, put together from newlib and the library for AVR chips (a family of small processors) by Keith Packard in 2019. Its `printf` can manage without `malloc`. Zephyr, an operating system for chips, uses it.
- **Printing through a debugger without stopping:** with *RTT*, the program only writes into a buffer in the RAM, and the debugger fetches the text from there while the program is running. With *SWO*, the core sends the characters over an additional pin to the debugger. Both are much faster than semihosting.

## Exercises [Core]

The exercises run on the PC. The hardware is an array there. Save your answers in `my-work/16-11/`.

::: exercise 1 Who gets which piece?
This is our `_sbrk`, with a heap of only 100 bytes. What does the program print? Write it down first.

```c file=ex1.c std=gnu17
#include <stddef.h>
#include <stdio.h>

static char heap[100];

static void *my_sbrk(ptrdiff_t bytes)
{
    static char *next = heap;
    char *piece = next;

    if (bytes > heap + sizeof heap - next) {
        return (void *)-1;
    }
    next += bytes;
    return piece;
}

int main(void)
{
    const ptrdiff_t wishes[] = {40, 50, 20, 10, 0, 1};

    for (int i = 0; i < 6; i++) {
        char *piece = my_sbrk(wishes[i]);

        if (piece == (void *)-1) {
            printf("%td: refused\n", wishes[i]);
        } else {
            printf("%td: at %td\n", wishes[i], piece - heap);
        }
    }
    return 0;
}
```

Then change the heap to 120 bytes. Which lines change?

::: hint
A refused wish does not move `next`.
:::

::: solution
```output for=ex1.c
40: at 0
50: at 40
20: refused
10: at 90
0: at 100
1: refused
```

40 and 50 leave 10 bytes. 20 is refused, but 10 still fits exactly. A wish for 0 bytes is always possible, and says where the end is. With 120 bytes, 20 begins at 90, 10 at 110, 0 says 120, and 1 is still refused.
:::
:::

::: exercise 2 For old terminals
Many terminal programs only go down one line at `\n`, and do not return to the left edge. They want `\r\n`. Complete `my_write`, so that it sends a `\r` before each `\n`. `send` plays the register of the serial port. Mind the return value: the library wants to know how many of *its* characters were handled.

```c file=ex2-start.c std=gnu17 starter
#include <stdio.h>

static char sent[100];
static int sent_count;

static void send(char c)
{
    if (sent_count < (int)sizeof sent) {
        sent[sent_count] = c;
        sent_count++;
    }
}

static int my_write(const char *text, int length)
{
    /* TODO */
    (void)text;
    (void)length;
    (void)send;
    return 0;
}

int main(void)
{
    int result = my_write("on\n\noff", 7);

    printf("result %d, sent %d:", result, sent_count);
    for (int i = 0; i < sent_count; i++) {
        printf(" %02X", (unsigned)sent[i]);
    }
    printf("\n");
    return 0;
}
```

::: hint
`length` counts, not a `'\0'`. The text may not have one.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdio.h>

static char sent[100];
static int sent_count;

static void send(char c)
{
    if (sent_count < (int)sizeof sent) {
        sent[sent_count] = c;
        sent_count++;
    }
}

static int my_write(const char *text, int length)
{
    for (int i = 0; i < length; i++) {
        if (text[i] == '\n') {
            send('\r');
        }
        send(text[i]);
    }
    return length;
}

int main(void)
{
    int result = my_write("on\n\noff", 7);

    printf("result %d, sent %d:", result, sent_count);
    for (int i = 0; i < sent_count; i++) {
        printf(" %02X", (unsigned)sent[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex2.c
result 7, sent 9: 6F 6E 0D 0A 0D 0A 6F 66 66
```

7 characters came in, and 9 went out. The result is still 7. If you returned 9, the library would believe that you had sent more than it gave you.
:::
:::

::: exercise 3 The heap that knows no end
This `my_sbrk` has two mistakes. The program should print `0 60 refused 90`: somebody asks for 60, then 30, then 60 bytes from a heap of 100. The third wish does not fit. The last call asks for 0 bytes, and so shows where the used area ends. Repair it without changing `main`.

```c file=ex3-start.c std=gnu17 starter
#include <stddef.h>
#include <stdio.h>

static char heap[100];

static void *my_sbrk(ptrdiff_t bytes)
{
    static ptrdiff_t used;

    used += bytes;
    if (used > (ptrdiff_t)sizeof heap) {
        return (void *)-1;
    }
    return heap + used;
}

static void show(ptrdiff_t bytes)
{
    char *piece = my_sbrk(bytes);

    if (piece == (void *)-1) {
        printf("refused ");
    } else {
        printf("%td ", piece - heap);
    }
}

int main(void)
{
    show(60);
    show(30);
    show(60);
    show(0);
    printf("\n");
    return 0;
}
```

::: hint
Which address does the caller want: the one before or the one after the new piece?
:::

::: hint
Test first, then change.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stddef.h>
#include <stdio.h>

static char heap[100];

static void *my_sbrk(ptrdiff_t bytes)
{
    static ptrdiff_t used;
    ptrdiff_t begin = used;

    if (bytes > (ptrdiff_t)sizeof heap - used) {
        return (void *)-1;
    }
    used += bytes;
    return heap + begin;
}

static void show(ptrdiff_t bytes)
{
    char *piece = my_sbrk(bytes);

    if (piece == (void *)-1) {
        printf("refused ");
    } else {
        printf("%td ", piece - heap);
    }
}

int main(void)
{
    show(60);
    show(30);
    show(60);
    show(0);
    printf("\n");
    return 0;
}
```

```output for=ex3.c
0 60 refused 90
```

The first mistake returned the end of the piece, so the caller would have written into memory that did not belong to it. The second one counted refused wishes as well. After one wish that was too large, every further one would have been refused, although there was still room.
:::
:::

::: exercise 4 A printf of your own
Write `ex4.c` with a function `void tiny_printf(const char *format, ...)`. It uses only `putchar` for its output, and no other function for printing. It knows:

- `%d` for `int` (also negative, also `INT_MIN`), `%u` for `unsigned int`, `%x` for `unsigned int` in hexadecimal with small letters
- `%s` for a text, `%c` for a character, `%%` for a percent sign
- After any other character behind `%`, it prints `?`, and goes on. A `%` at the very end of the format is ignored.

No widths, so `%5d` is not needed. In `main`, test it with these four lines:

```c
tiny_printf("%s: %d of %d%%\n", "heating", -5, INT_MIN);
tiny_printf("%u 0x%x %c\n", UINT_MAX, 0xBEEFu, 'z');
tiny_printf("[%s] %d %q\n", "", 0);
tiny_printf("end\n%");
```

It should print:

```text
heating: -5 of -2147483648%
4294967295 0xbeef z
[] 0 ?
end
```

(`INT_MIN` and `UINT_MAX` are in `limits.h`.)

::: hint
You know `va_start`, `va_arg` and `va_end` from [Variadic functions](10-10-variadic-functions.md). `%c` arrives as an `int`.
:::

::: hint
One function `put_number(unsigned int value, unsigned int base)` is enough for `%d`, `%u` and `%x`. For a negative `int`, print the `-`, and then `0u - (unsigned int)n`.
:::

::: solution
```c file=ex4.c std=gnu17
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>

static void put_text(const char *text)
{
    for (; *text != '\0'; text++) {
        putchar(*text);
    }
}

static void put_number(unsigned int value, unsigned int base)
{
    char digits[sizeof value * CHAR_BIT];
    int count = 0;

    do {
        digits[count] = "0123456789abcdef"[value % base];
        count++;
        value /= base;
    } while (value > 0);
    while (count > 0) {
        count--;
        putchar(digits[count]);
    }
}

static void put_signed(int n)
{
    if (n < 0) {
        putchar('-');
        put_number(0u - (unsigned int)n, 10);
    } else {
        put_number((unsigned int)n, 10);
    }
}

static void tiny_printf(const char *format, ...)
{
    va_list rest;

    va_start(rest, format);
    for (; *format != '\0'; format++) {
        if (*format != '%') {
            putchar(*format);
            continue;
        }
        format++;
        if (*format == '\0') {
            break;
        }
        switch (*format) {
        case 'd':
            put_signed(va_arg(rest, int));
            break;
        case 'u':
            put_number(va_arg(rest, unsigned int), 10);
            break;
        case 'x':
            put_number(va_arg(rest, unsigned int), 16);
            break;
        case 's':
            put_text(va_arg(rest, const char *));
            break;
        case 'c':
            putchar(va_arg(rest, int));
            break;
        case '%':
            putchar('%');
            break;
        default:
            putchar('?');
            break;
        }
    }
    va_end(rest);
}

int main(void)
{
    tiny_printf("%s: %d of %d%%\n", "heating", -5, INT_MIN);
    tiny_printf("%u 0x%x %c\n", UINT_MAX, 0xBEEFu, 'z');
    tiny_printf("[%s] %d %q\n", "", 0);
    tiny_printf("end\n%");
    return 0;
}
```

```output for=ex4.c
heating: -5 of -2147483648%
4294967295 0xbeef z
[] 0 ?
end
```

If you replace `putchar` by the loop from `_write`, you have a `printf` for a chip that needs less than a kilobyte, no heap and no buffer. Many small devices contain exactly such a function.
:::
:::

::: challenge 5 A line with corrections
Whoever types over a serial line wants to correct mistakes. On a PC, the terminal takes care of this. On a chip, you have to. Write `ex5.c`. It reads single characters from standard input, as they would come from the serial port, and builds lines from them:

- `\n` or `~` ends the line. But the pair `~` and `\n` directly behind it counts as *one* end of line.
- `<` deletes the last character of the line. In an empty line, nothing happens.
- `^` deletes the whole line.
- Other characters below 32 are ignored.
- A line has at most 20 characters. Further ones are ignored.

(`~`, `<` and `^` stand for keys that are hard to type into a test. A real terminal sends 13, which is `\r`, for the Enter key, often followed by `\n`. It sends 8 or 127 for backspace, and 21 for Ctrl+U. So write the three characters as constants at the top. For the chip, one then only changes these numbers.)

After each finished line, the program executes it: `get` prints `target N`. `set N` with a whole number from 5 to 30 sets the target, and prints `ok`. An empty line does nothing. Everything else prints `what?`, also `set 12abc`. (Whether you accept additional spaces is up to you.) At the beginning, the target is 21. At the end of the input, an unfinished line is thrown away, and the program returns 0.

::: hint
For the pair, remember the previous character. If a `\n` comes directly after a `~`, skip it.
:::

::: hint
Separate the two tasks: one function takes a single character and returns `true` when a line is finished. Another one executes the finished line.
:::

::: solution
```c file=ex5.c std=gnu17 input="gwt<<et~set 24~\nget\nset 99\n\nset^get\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 20 };

/* On a real terminal: 13, 8 (or 127) and 21. */
enum { ENTER = '~', BACKSPACE = '<', CTRL_U = '^' };

struct editor {
    char line[MOST + 1];
    int length;
    int previous;
};

/* Takes one character. true if a line is finished. */
static bool take(struct editor *e, int c)
{
    int previous = e->previous;

    e->previous = c;
    if (c == '\n' && previous == ENTER) {
        return false;                   /* the second half of the pair */
    }
    if (c == '\n' || c == ENTER) {
        e->line[e->length] = '\0';
        e->length = 0;
        return true;
    }
    if (c == BACKSPACE) {
        if (e->length > 0) {
            e->length--;
        }
    } else if (c == CTRL_U) {
        e->length = 0;
    } else if (c >= 32 && e->length < MOST) {
        e->line[e->length] = (char)c;
        e->length++;
    }
    return false;
}

static void execute(const char *line, int *target)
{
    int n = 0;
    char rest = 0;

    if (line[0] == '\0') {
        return;
    }
    if (strcmp(line, "get") == 0) {
        printf("target %d\n", *target);
    } else if (sscanf(line, "set %d%c", &n, &rest) == 1 && n >= 5 && n <= 30) {
        *target = n;
        printf("ok\n");
    } else {
        printf("what?\n");
    }
}

int main(void)
{
    struct editor e = {0};
    int target = 21;
    int c = 0;

    while ((c = getchar()) != EOF) {
        if (take(&e, c)) {
            execute(e.line, &target);
        }
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
target 21
ok
target 24
what?
target 24
```

```output for=ex5.c stream=stdout input="get and much more than twenty\nset 5\nget" exit=0
what?
ok
```

In the first test, somebody types `gwt`, deletes two characters, and goes on with `et`. In the last line, `^` deletes `set`. In the second test, the first line is too long, and the last one has no end, so neither of them does anything useful. The function `take` never waits for anything. That is why it also fits into the main loop of a real device, and you will meet it again in the final project.
:::
:::

## Quiz [Core]

```quiz
Q: The linker reports `undefined reference to '_write'`. What does this mean?
- [ ] The library is damaged :: It is complete, but has open ends on purpose.
- [x] The library wants to know how characters are sent on your device :: Yes. You write this function.
- [ ] You have forgotten `#include <stdio.h>` :: Then the compiler would complain, not the linker.
why: Formatting is the same everywhere. Sending is different on each board.

Q: With newlib-nano, `printf("%.1f\n", 21.5)` prints an empty line. What is missing?
- [ ] a larger buffer :: Four characters fit into any buffer.
- [ ] `#include <math.h>` :: `printf` does not need this.
- [x] the linker option `-u _printf_float` :: Yes. Without it, nano leaves out this part.
why: It would cost about 13 KB in every program, also in those without floating-point numbers.

Q: Why must `_sbrk` compare with a border?
- [x] Otherwise the heap grows into the stack, without any message :: Yes. Nobody else watches over it.
- [ ] because `malloc` does so itself :: `malloc` believes everything that `_sbrk` says.
- [ ] so that `printf` is faster :: This has nothing to do with speed.
why: On the PC, the kernel would stop the program. On a chip, there is only your code.

Q: A device stands still as soon as the debugger is unplugged. What do you suspect first?
- [ ] a stack that is too small :: This would also happen with the debugger.
- [ ] missing pull-up resistors :: Possible, but there is a far more frequent reason.
- [ ] a wrong linker script :: Then it would not run with the debugger either.
- [x] a semihosting call, `bkpt 0xAB`, in the program :: Yes. Without a debugger, this is a fault.
why: Search the machine code for `bkpt`, and look at whether `rdimon.specs` is in the build.

Q: `printf("here");` directly before a crash, and nothing appears. Why?
- [ ] The crash happened earlier :: Perhaps, but this output does not prove it.
- [x] The text was still in the buffer :: Yes. Without `\n` or `fflush`, it is not sent yet.
- [ ] `_write` only sends whole words :: It sends whatever it gets.
why: End each debug message with `\n`.
```

::: summary
- Newlib formats, but does not know your hardware. You write the stubs: `_write` sends, `_read` receives, `_sbrk` gives memory. The others only have to exist.
- The first `printf` takes about 1 KB from the heap for its buffer.
- newlib-nano is much smaller. Floating-point numbers only with `-u _printf_float`, and no `%lld`. `%zu` may be missing in both.
- Text without `\n` stays in the buffer, and is lost in a crash.
- Semihosting prints through the debugger with `bkpt 0xAB`. Without a debugger, it is a crash.

| Option | Meaning |
|---|---|
| `-nostdlib` | no library, no startup files |
| `-nostartfiles` | with the library, but with your own startup file |
| `--specs=nano.specs` | the small library |
| `--specs=nosys.specs` | stubs that do nothing |
| `--specs=rdimon.specs` | stubs with semihosting |
| `-u _printf_float` | floating-point numbers in `printf` of nano |
:::

Our program now prints like a real one. But it still lies in an ELF file on the PC, and QEMU can read this format. A real chip cannot. It only has a flash full of bytes. How does the program get from the file into the chip, and in which form? This is the subject of [Images and flashing](16-12-images-and-flashing.md).
