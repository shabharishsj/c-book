# Register structs and vendor headers

Our board has several serial ports. All of them are built in the same way, with five registers each. In the style of the last chapters, this looks like this:

```c
#define UART0_DATA     (*(volatile uint32_t *)0x40004000)
#define UART0_STATE    (*(volatile uint32_t *)0x40004004)
#define UART0_CONTROL  (*(volatile uint32_t *)0x40004008)
#define UART0_FLAGS    (*(volatile uint32_t *)0x4000400C)
#define UART0_DIVIDER  (*(volatile uint32_t *)0x40004010)
#define UART1_DATA     (*(volatile uint32_t *)0x40005000)
#define UART1_STATE    (*(volatile uint32_t *)0x40005004)
...
```

With five ports, these are 25 lines, and 25 opportunities for a wrong digit. And a function `send(...)` that works with *any* of the ports cannot be written with them at all. It would have to know which macro to take.

But look at the addresses: they lie directly one behind the other, 4 bytes apart. There is something in C that looks exactly like this in memory. You have used it hundreds of times.

::: goals
- Describe a peripheral with one structure, and use it for all copies
- Fill gaps correctly, and let the compiler check the places
- Say why bit-fields are a bad idea for registers
- Convert between the byte order of the chip and that of others
- Read the headers of chip makers, and find your way in them
:::

## A structure on top of the hardware [Core]

A structure with five members of the type `uint32_t` lies in memory exactly like the five registers. So one describes the peripheral *once*, and puts the structure onto the right address with a pointer:

```c file=board.h
#ifndef BOARD_H
#define BOARD_H

#include <stddef.h>
#include <stdint.h>

/* A serial port */
struct uart {
    volatile uint32_t data;             /* rw: reading takes out a byte */
    volatile uint32_t state;            /* bit 0: sender full, 1: byte received */
    volatile uint32_t control;          /* bit 0: sender on, 1: receiver on */
    volatile uint32_t flags;            /* w1c */
    volatile uint32_t divider;          /* clock / speed, at least 16 */
};

#define UART0 ((struct uart *)0x40004000)
#define UART1 ((struct uart *)0x40005000)
#define UART2 ((struct uart *)0x40006000)

enum { UART_FULL = 1u << 0, UART_RECEIVED = 1u << 1 };          /* state */
enum { UART_SENDER = 1u << 0, UART_RECEIVER = 1u << 1 };        /* control */

/* LEDs, buttons and counters */
struct panel {
    volatile uint32_t leds;             /* 0x00 */
    uint32_t reserved1;                 /* 0x04 */
    const volatile uint32_t buttons;    /* 0x08, r */
    uint32_t reserved2;                 /* 0x0C */
    volatile uint32_t clock_1hz;        /* 0x10 */
    volatile uint32_t clock_100hz;      /* 0x14 */
    volatile uint32_t counter;          /* 0x18 */
    volatile uint32_t prescaler;        /* 0x1C */
};

#define PANEL ((struct panel *)0x40028000)

/* The compiler checks the places. A wrong one is an error, not a riddle. */
_Static_assert(offsetof(struct uart, divider) == 0x10, "struct uart");
_Static_assert(offsetof(struct panel, prescaler) == 0x1C, "struct panel");

#endif
```

Now `UART0->divider = 217;` means: go to `0x40004000`, 0x10 bytes further on, and store there. The compiler already calculates the address. There is no cost at run time.

And at last, one can write functions for *each* port:

```c file=ports.c part
#include "board.h"
#include "say.h"

static void uart_start(struct uart *u, uint32_t clock, uint32_t speed)
{
    u->divider = clock / speed;
    u->control = UART_SENDER;
}

static void uart_send(struct uart *u, const char *text)
{
    for (; *text != '\0'; text++) {
        while (u->state & UART_FULL) {
            /* wait until there is room */
        }
        u->data = (unsigned char)*text;
    }
}

int main(void)
{
    struct uart *const ports[] = {UART0, UART1};

    for (int i = 0; i < 2; i++) {
        uart_start(ports[i], 25000000, 115200);
    }
    uart_send(ports[0], "for the screen\n");
    uart_send(ports[1], "for the printer\n");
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
    (const void *)fault, (const void *)fault    /* after a wrong access */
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

QEMU connects the first port with the screen, and the second one with a file:

```console needs="qemu-system-arm" setup="arm-none-eabi-gcc -std=c17 -mcpu=cortex-m3 -mthumb -O2 -ffreestanding -nostdlib -T chip.ld startup.c say.c ports.c -o ports.elf"
$ qemu-system-arm -M mps2-an385 -display none -monitor none -semihosting -kernel ports.elf -serial stdio -serial file:printer.txt
for the screen
$ cat printer.txt
for the printer
```

One function, two ports. For the third one, a single line more would be enough.

::: mental-model The stencil for a shelf
In a hotel, all rooms on one side are furnished in the same way: the bed on the left, the lamp beside it, the window at the back. Whoever has cleaned one room can find everything in all others, too. One only needs to know the door.

The structure is the plan of the furniture. The address is the door.

**Where this breaks down:** if you forget one piece of furniture in the plan, all others behind it are in the wrong place. And in the room, nobody tells you that the plan is wrong.
:::

### Gaps

In `struct panel`, there are the members `reserved1` and `reserved2`. In the manual, nothing stands at 0x04 and 0x0C. In the structure, something must stand there. Otherwise, all following members move up.

::: mistake A forgotten gap
```c file=shifted.c std=gnu17 broken
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct panel {
    volatile uint32_t leds;             /* 0x00 */
    const volatile uint32_t buttons;    /* 0x08 in the manual! */
    volatile uint32_t clock_100hz;      /* 0x14 in the manual! */
};

int main(void)
{
    printf("buttons at 0x%02zX, clock at 0x%02zX\n",
           offsetof(struct panel, buttons), offsetof(struct panel, clock_100hz));
    return 0;
}
```

```output for=shifted.c
buttons at 0x04, clock at 0x08
```

**What you see:** the LEDs work. The buttons always read as 0, and the clock stands still.

**Why:** the compiler puts the members directly one behind the other. It does not know the manual. So `buttons` is at 0x04, where nothing is. And whoever reads `clock_100hz` gets the register at 0x08, so the buttons.

**How to avoid it:** write the offset from the manual behind each member, and fill gaps. For larger ones: `uint32_t reserved[12];`. And let the compiler check the *last* member with `_Static_assert` and `offsetof`. If this one is in the right place, usually all others are, too.
:::

```quiz
Q: The manual says: STATE at 0x00, DATA at 0x04, CONTROL at 0x20. How large must the array `reserved` between DATA and CONTROL be?
- [ ] `uint32_t reserved[0x1C]` :: These would be 28 elements, not 28 bytes.
- [x] `uint32_t reserved[6]` :: Yes. From 0x08 to 0x20, there are 0x18 = 24 bytes, so 6 registers.
- [ ] `uint32_t reserved[7]` :: DATA itself already occupies 0x04 to 0x07.
why: (offset of the next one - end of the last one) / 4.
```

## Why not bit-fields? [Core]

If the structure works so well for registers, why not go one step further, and describe the single bits in it as well?

```c file=fields.c part
#include <stdint.h>

struct flag_bits {
    uint32_t received : 1;
    uint32_t sent : 1;
    uint32_t error : 1;
    uint32_t : 29;
};

#define FLAGS (*(volatile struct flag_bits *)0x4000500C)

void clear_received(void)
{
    FLAGS.received = 1;                 /* w1c: delete this flag */
}
```

This is wonderful to read. Now look at what the compiler makes of it:

```console
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - fields.c | sed -n '/^clear_received:/,/bx/p' | grep -v '@'
clear_received:
	ldr	r2, .L3
	ldr	r3, [r2, #12]
	orr	r3, r3, #1
	str	r3, [r2, #12]
	bx	lr
```

`r2` gets the beginning of the peripheral, 0x40005000, and the register lies 12 = 0xC bytes further on. Then: read (`ldr`), change with `orr`, write back (`str`). It *must* do so, because it cannot write a single bit. But this is exactly `FLAGS |= 1`, the mistake from the [last chapter](16-04-register-hazards.md): all other flags that happen to be set at this moment are deleted, too. In the C code, nothing of it can be seen.

Bit-fields have three problems with registers:

1. **They hide the reading and writing.** With the register CONTROL of the chip Tiny, three lines `CONTROL.on = 1; CONTROL.send = 1; CONTROL.divider = 312;` would be three times read, change, write. The peripheral sees three intermediate states.
2. **The arrangement is decided by the compiler.** Whether the first field lies on the right or on the left is implementation-defined. With GCC for Arm, it fits. With another compiler, perhaps not.
3. **The width of the access** is not fixed by the standard. If a register may only be accessed with 32 bits, a compiler that uses a byte would cause a fault.

Some makers offer bit-fields in their headers all the same. With normal `rw` registers and one single compiler, it works. But the rule in most teams, and in the rules for safe C (*MISRA*), is: no bit-fields for registers. Masks look less nice, but one sees what happens.

## The byte order [Core]

The Cortex-M3 stores numbers with the *small* end first (*little-endian*), just like your PC. For registers, this does not matter: one always reads and writes them as a whole. It becomes important as soon as single *bytes* come from outside.

Many sensors send the *large* end first. If the two bytes 0x01 and 0x2C arrive, 300 is meant. Whoever puts them into memory and reads them as a `uint16_t` gets 0x2C01, so 11265. You already know the solution from [UDP sockets](15-10-udp-sockets.md): put the number together by calculating.

```c file=order.c part
#include <stdint.h>

/* The large end comes first, as most sensors and networks send it. */
uint32_t read_big(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] << 24 | (uint32_t)bytes[1] << 16
           | (uint32_t)bytes[2] << 8 | bytes[3];
}
```

Four reads, three shifts, three times `|`: is this not terribly slow on a small chip?

```console
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - order.c | sed -n '/^read_big:/,/bx/p' | sed 's/@.*//' | grep '[a-z]'
read_big:
	ldr	r0, [r0]	
	rev	r0, r0
	bx	lr
```

Besides the return (`bx lr`), these are two instructions. The compiler has recognised what is meant. It reads the whole number at once, and turns it round with `rev` (*reverse bytes*), an instruction that is made for exactly this. So write it in the clear way. A trick such as `*(uint32_t *)bytes` is not a replacement: it gives the wrong order, and it breaks two rules of C, strict aliasing and alignment. (The compiler may use a single `ldr` here all the same. It knows this processor, and knows that it can do this. The rules are only valid for the C code.)

## The headers of the makers [Core]

In practice, one does not write all these structures oneself. For each chip, there is a finished header from its maker, often with more than 10,000 lines. For chips with a Cortex-M, all makers keep to a common form, **CMSIS** (*Common Microcontroller Software Interface Standard*) from the company Arm. If you can read one, you can read all of them:

```layers alt="The header of the chip, for example stm32f103xb.h, contains structures, addresses and masks for the peripherals. It includes core_cm3.h from Arm with everything that belongs to the core. Your program includes only the first one."
Your program | `#include "stm32f103xb.h"`
Header of the chip, from its maker | structures, addresses and bits of all peripherals
`core_cm3.h`, from Arm | what is in every Cortex-M3: SysTick, interrupts, identity
```

This is a small part of such a header. It belongs to the STM32F103, so not to our board. It describes a port with pins (GPIO). You need not know the individual registers. Only look at the form:

```c
typedef struct {
    __IO uint32_t CRL;
    __IO uint32_t CRH;
    __I  uint32_t IDR;
    __IO uint32_t ODR;
    __O  uint32_t BSRR;
    __IO uint32_t BRR;
    __IO uint32_t LCKR;
} GPIO_TypeDef;

#define GPIOA_BASE          (APB2PERIPH_BASE + 0x00000800UL)
#define GPIOA               ((GPIO_TypeDef *)GPIOA_BASE)

#define GPIO_BSRR_BS5_Pos   (5U)
#define GPIO_BSRR_BS5_Msk   (0x1UL << GPIO_BSRR_BS5_Pos)
#define GPIO_BSRR_BS5       GPIO_BSRR_BS5_Msk
```

| In the header | Meaning |
|---|---|
| `__IO` | a macro for `volatile`: read and write |
| `__I` | `volatile const`: only read |
| `__O` | `volatile`: only write. (There is no word for "only write" in C, so the compiler does not stop you from reading.) |
| `GPIO_TypeDef` | the structure for one kind of peripheral |
| `GPIOA` | the pointer to the first copy |
| `..._Pos` | the position of a field |
| `..._Msk` | its mask |
| no ending | a ready-made value, here "set pin 5" |

BSRR is the register for setting and deleting from the last chapter, and BS5 means *bit set 5*. So `GPIOA->BSRR = GPIO_BSRR_BS5;` switches on pin 5 of port A, and no interrupt can come in between. You can now read this line completely.

From Arm come functions and names for the core, which are the same with every maker. (You have met most of these instructions in the last chapter. `wfi` lets the core sleep until the next interrupt.)

| Name | What it does |
|---|---|
| `SysTick->LOAD`, `SCB->CPUID` | registers of the core |
| `NVIC_EnableIRQ(USART1_IRQn)` | permits an interrupt |
| `__disable_irq()`, `__enable_irq()` | `cpsid i`, `cpsie i` |
| `__get_PRIMASK()`, `__set_PRIMASK(x)` | `mrs`, `msr` |
| `__DSB()`, `__WFI()`, `__REV(x)` | the instructions with these names |

### Three floors

Above the registers, the makers offer finished functions, often called **HAL** (*hardware abstraction layer*):

| Floor | Example (switching on a pin) | Good for | Price |
|---|---|---|---|
| registers | `GPIOA->BSRR = GPIO_BSRR_BS5;` | when it must be fast, full control | one must know the manual |
| thin functions (*low layer*, LL) | `LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_5);` | readable, still fast | very many functions |
| HAL | `HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);` | getting results quickly | more memory, and one does not see what happens |

None of them is the only right one. For a complicated peripheral such as USB, hardly anybody writes the registers by hand. For an interrupt that comes 100,000 times per second, one goes down to the registers. But one must be able to read the lowest floor, because in case of a mistake, one always ends up there.

::: tip One place for the board
The header of the maker describes the *chip*. What hangs on it, only you know: "the red LED is at pin A5". Write this down in one single file of your own, for example `board.h`. (In this chapter, `board.h` contains the chip as well, because there is no header of a maker for our board here.) Then in the rest of the program, there is `LED_RED` and never `GPIO_PIN_5`. When the next version of the board comes, you change one file.
:::

::: mistake Editing the header of the maker
**What you see:** after an update of the software of the maker, the program suddenly behaves differently.

**Why:** somebody had corrected a value or added a line in the maker's header. The update has overwritten it.

**How to avoid it:** never change foreign files. Put corrections and additions into a header of your own, which includes the foreign one.
:::

::: wondering Is the cast from a number to a structure pointer really allowed?
The conversion itself is implementation-defined, and works with all compilers for microcontrollers. Strictly speaking, no object of the type `struct uart` was ever created there. The C standard says nothing about hardware. But the whole industry works like this, and the makers of compilers know it.
:::

## Volatile: at the member or at the pointer? [Deeper]

There are two ways to write it:

```c
struct uart { volatile uint32_t data; ... };            /* 1: each member */
#define UART0 ((struct uart *)0x40004000)

struct uart { uint32_t data; ... };                     /* 2: the whole */
#define UART0 ((volatile struct uart *)0x40004000)
```

For normal use, both do the same. The first one is safer: every pointer to such a structure is automatically right, also one that you create later in a function. With the second one, somebody only has to forget the word once, as in `struct uart *u = ...`, and `volatile` is lost. (The compiler warns, at least.) CMSIS uses the first way.

And there is a trap in both: **never copy a register structure as a whole.**

```c
struct uart copy = *UART0;              /* reads all registers, also DATA! */
*UART0 = (struct uart){0};              /* writes all of them, in any order */
```

The copy takes a byte out of the receiver. And writing everything may delete flags, or switch off the port before it has finished sending.

## Generated headers [Expert]

- **SVD files:** the makers describe their chips in XML, in the format *CMSIS-SVD*. The headers are generated from them, and the debugger shows the registers by name. If a header contains a mistake, it is often already in the SVD file.
- **Anonymous unions** in headers, such as `union { __IO uint32_t DR; __IO uint8_t DR8; }`, offer several widths for the same address. With some SPI peripherals, the width of the access decides whether one or two bytes are sent.
- **Padding:** with only `uint32_t` members, there are never any gaps in a structure on Arm. As soon as `uint8_t` or `uint16_t` registers occur, check each offset. `__attribute__((packed))` is the *wrong* remedy here: then the compiler may split accesses into single bytes.
- **In C++**, one would use templates for this, and the compiler could refuse wrong combinations of peripheral and bit. In C, `static inline` functions with well-chosen types come closest to it.
- **`SCB->CPUID`** is `0xE000ED00`, the address that you read by hand in [Inside a microcontroller](16-02-inside-a-microcontroller.md).

## Exercises [Core]

::: exercise 1 Where does it lie?
Without a computer: which four numbers does this program print? All in hexadecimal.

```c file=ex1.c std=gnu17
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct timer {
    volatile uint32_t control;
    volatile uint32_t value;
    uint32_t reserved1[2];
    volatile uint32_t compare[4];
    uint32_t reserved2;
    volatile uint32_t flags;
};

int main(void)
{
    const uintptr_t timer2 = 0x40001000;

    printf("%X\n", (unsigned)offsetof(struct timer, compare));
    printf("%X\n", (unsigned)(timer2 + offsetof(struct timer, compare[2])));
    printf("%X\n", (unsigned)(timer2 + offsetof(struct timer, flags)));
    printf("%X\n", (unsigned)sizeof(struct timer));
    return 0;
}
```

::: hint
Each member has 4 bytes, and an array has 4 times its number of elements.
:::

::: solution
```output for=ex1.c
10
40001018
40001024
28
```

`control` 0x00, `value` 0x04, the reserved ones 0x08 and 0x0C, `compare` from 0x10 to 0x1F, `reserved2` 0x20, `flags` 0x24. So the structure has 0x28 = 40 bytes.
:::
:::

::: exercise 2 From the manual to the structure
Complete `struct watchdog` from this table. All registers have 32 bits. The program checks the places.

| Offset | Name | Letters |
|---|---|---|
| 0x000 | LOAD | rw |
| 0x004 | VALUE | r |
| 0x008 | CONTROL | rw |
| 0x00C | CLEAR | w |
| 0xC00 | LOCK | rw |

(This is the real watchdog of our board.)

```c file=ex2-start.c std=gnu17 starter
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct watchdog {
    volatile uint32_t load;
    volatile uint32_t value;            /* TODO: only for reading */
    volatile uint32_t control;
    volatile uint32_t clear;
    /* TODO: a large gap */
    volatile uint32_t lock;
};

int main(void)
{
    printf("%s\n", offsetof(struct watchdog, clear) == 0x00C ? "clear ok" : "clear wrong");
    printf("%s\n", offsetof(struct watchdog, lock) == 0xC00 ? "lock ok" : "lock wrong");
    printf("%s\n", _Generic(&((struct watchdog *)0)->value,
                            const volatile uint32_t *: "value is only for reading",
                            default: "value can be written"));
    return 0;
}
```

::: hint
How many registers fit between 0x010 and 0xC00? You can let the compiler calculate it: `uint32_t reserved[(0xC00 - 0x010) / 4];`
:::

::: solution
```c file=ex2.c std=gnu17
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct watchdog {
    volatile uint32_t load;
    const volatile uint32_t value;
    volatile uint32_t control;
    volatile uint32_t clear;
    uint32_t reserved[(0xC00 - 0x010) / 4];
    volatile uint32_t lock;
};

int main(void)
{
    printf("%s\n", offsetof(struct watchdog, clear) == 0x00C ? "clear ok" : "clear wrong");
    printf("%s\n", offsetof(struct watchdog, lock) == 0xC00 ? "lock ok" : "lock wrong");
    printf("%s\n", _Generic(&((struct watchdog *)0)->value,
                            const volatile uint32_t *: "value is only for reading",
                            default: "value can be written"));
    return 0;
}
```

```output for=ex2.c
clear ok
lock ok
value is only for reading
```

It is 764 registers. This large structure costs no memory: it only describes places. There is no variable of this type.
:::
:::

::: exercise 3 The sensor from the North Pole
A sensor sends 4 bytes: 2 for the temperature in tenths of a degree (it can be negative), and 2 for the air pressure in hectopascals, the large end first in both cases. The program shows nonsense. Repair it without a cast to a pointer. The right output is `19.7 degrees, 1013 hPa` and `-30.0 degrees, 990 hPa`.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct weather {
    int16_t temperature;
    uint16_t pressure;
};

static struct weather decode(const uint8_t bytes[4])
{
    struct weather w;

    memcpy(&w, bytes, sizeof w);
    return w;
}

int main(void)
{
    const uint8_t messages[][4] = {{0x00, 0xC5, 0x03, 0xF5}, {0xFE, 0xD4, 0x03, 0xDE}};

    for (int i = 0; i < 2; i++) {
        struct weather w = decode(messages[i]);

        printf("%.1f degrees, %u hPa\n", w.temperature / 10.0, w.pressure);
    }
    return 0;
}
```

::: hint
Put each number together from two bytes, first as `uint16_t`. The cast to `int16_t` then makes the negative number out of it.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

struct weather {
    int16_t temperature;
    uint16_t pressure;
};

static uint16_t read_big16(const uint8_t *bytes)
{
    return (uint16_t)(bytes[0] << 8 | bytes[1]);
}

static struct weather decode(const uint8_t bytes[4])
{
    return (struct weather){
        .temperature = (int16_t)read_big16(bytes),
        .pressure = read_big16(bytes + 2)
    };
}

int main(void)
{
    const uint8_t messages[][4] = {{0x00, 0xC5, 0x03, 0xF5}, {0xFE, 0xD4, 0x03, 0xDE}};

    for (int i = 0; i < 2; i++) {
        struct weather w = decode(messages[i]);

        printf("%.1f degrees, %u hPa\n", w.temperature / 10.0, w.pressure);
    }
    return 0;
}
```

```output for=ex3.c
19.7 degrees, 1013 hPa
-30.0 degrees, 990 hPa
```

`memcpy` had copied the bytes in the wrong order. On a computer with the large end first, it would even have worked: a mistake that depends on the machine.
:::
:::

::: exercise 4 One driver, four motors
Write `ex4.c`. A chip has four equal PWM channels for motors. (PWM: the channel switches on and off quickly, and the share of time in which it is on decides how fast the motor turns.) Each channel has four registers, in this order: CONTROL (bit 0: on), PERIOD, DUTY, and one reserved. They lie directly one behind the other. In the simulation, the array `static struct pwm chip[4];` is the hardware.

Write three functions, which all get a pointer to a channel:

- `bool pwm_set(struct pwm *p, uint32_t period, unsigned int percent)` sets PERIOD, and DUTY to this percentage of it, rounded down. `false`, without any change, if the period is 0 or more than 65535, or percent is more than 100.
- `void pwm_on(struct pwm *p)` and `void pwm_off(struct pwm *p)` change only bit 0 of CONTROL.

The program gets arguments of the form `CHANNEL:PERIOD:PERCENT`, for example `0:1000:25`. For each one, it sets the channel and switches it on, or prints `refused` on standard output. At the end, it prints for all four channels `N: CONTROL PERIOD DUTY`. A wrong form or a channel that does not exist: `Usage: ex4 CHANNEL:PERIOD:PERCENT ...` on stderr and 2.

::: hint
`sscanf(text, "%u:%u:%u%c", ...)` returns exactly 3 if nothing follows behind the third number.
:::

::: hint
`period * percent` can be up to 6,553,500. Does this fit into 32 bits?
:::

::: solution
```c file=ex4.c std=gnu17 args="0:1000:25 2:65535:100 3:0:50"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { CHANNELS = 4, PWM_ON = 1u << 0, LARGEST_PERIOD = 65535 };

struct pwm {
    volatile uint32_t control;          /* bit 0: on */
    volatile uint32_t period;
    volatile uint32_t duty;
    uint32_t reserved;
};

_Static_assert(sizeof(struct pwm) == 0x10, "the channels lie 0x10 apart");

static struct pwm chip[CHANNELS];       /* the hardware, in the simulation */

static bool pwm_set(struct pwm *p, uint32_t period, unsigned int percent)
{
    if (period == 0 || period > LARGEST_PERIOD || percent > 100) {
        return false;
    }
    p->period = period;
    p->duty = period * percent / 100;
    return true;
}

static void pwm_on(struct pwm *p)
{
    p->control |= PWM_ON;
}

static void pwm_off(struct pwm *p)
{
    p->control &= ~(uint32_t)PWM_ON;
}

int main(int argc, char *argv[])
{
    for (int i = 0; i < CHANNELS; i++) {
        pwm_off(&chip[i]);
    }
    for (int i = 1; i < argc; i++) {
        unsigned int channel = 0;
        unsigned int period = 0;
        unsigned int percent = 0;
        char rest = 0;

        if (sscanf(argv[i], "%u:%u:%u%c", &channel, &period, &percent, &rest) != 3
            || channel >= CHANNELS) {
            fprintf(stderr, "Usage: ex4 CHANNEL:PERIOD:PERCENT ...\n");
            return 2;
        }
        if (pwm_set(&chip[channel], period, percent)) {
            pwm_on(&chip[channel]);
        } else {
            printf("refused\n");
        }
    }
    for (int i = 0; i < CHANNELS; i++) {
        printf("%d: %u %u %u\n", i, (unsigned)chip[i].control, (unsigned)chip[i].period,
               (unsigned)chip[i].duty);
    }
    return 0;
}
```

```output for=ex4.c
refused
0: 1 1000 250
1: 0 0 0
2: 1 65535 65535
3: 0 0 0
```

```output for=ex4.c args="1:3:50 1:0:0"
refused
0: 0 0 0
1: 1 3 1
2: 0 0 0
3: 0 0 0
```

```output for=ex4.c args="4:1:1" exit=2
Usage: ex4 CHANNEL:PERIOD:PERCENT ...
```

On the real chip, only one line would change: `#define PWM ((struct pwm *)0x40012C00)` in place of the array. `PWM[2]` is then the third channel.
:::
:::

::: challenge 5 The header generator
Nobody likes to type register structures. Write `ex5.c`, which generates them. Standard input contains one register per line: name, offset (hexadecimal with `0x`), and `rw`, `r` or `w`. The registers are sorted by offset. The argument is the name of the structure. Example:

```
LEDS 0x00 rw
BUTTONS 0x08 r
CLOCK 0x14 rw
```

`./ex5 panel` prints:

```
struct panel {
    volatile uint32_t LEDS;
    uint32_t reserved0[1];
    const volatile uint32_t BUTTONS;
    uint32_t reserved1[2];
    volatile uint32_t CLOCK;
};
_Static_assert(offsetof(struct panel, CLOCK) == 0x14, "struct panel");
```

`rw` and `w` become `volatile`, and `r` becomes `const volatile`. Each gap becomes an array, numbered from 0. Names have at most 30 characters. If a line is wrong (not three words, wrong letters, an offset that is not divisible by 4, or one that is smaller than the end of the previous register), print `line N: wrong` to stderr, and return 1. Without exactly one argument, `Usage: ex5 NAME` on stderr and 2. Without any line, `no registers` on stderr and 1.

::: hint
Keep in a variable where the next register would lie without a gap. The difference to the real offset is the gap.
:::

::: hint
If a mistake is found in line 5, the first lines have already been printed. This is allowed here.
:::

::: solution
```c file=ex5.c std=gnu17 args="panel" input="LEDS 0x00 rw\nBUTTONS 0x08 r\nCLOCK 0x14 rw\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { NAME = 31, LINE = 200 };

/* NULL if the letters are wrong. */
static const char *type_for(const char *letters)
{
    if (strcmp(letters, "r") == 0) {
        return "const volatile uint32_t";
    }
    if (strcmp(letters, "rw") == 0 || strcmp(letters, "w") == 0) {
        return "volatile uint32_t";
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    char line[LINE];
    char name[NAME] = "";
    unsigned int offset = 0;
    unsigned int next = 0;                      /* here, the last one has ended */
    int number = 0;
    int gaps = 0;

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 NAME\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char letters[4] = "";
        char rest[2] = "";

        number++;

        int parts = sscanf(line, "%30s 0x%x %3s %1s", name, &offset, letters, rest);
        const char *type = type_for(letters);

        if (parts != 3 || type == NULL || offset % 4 != 0 || offset < next) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 1;
        }
        if (number == 1) {
            printf("struct %s {\n", argv[1]);
        }
        if (offset > next) {
            printf("    uint32_t reserved%d[%u];\n", gaps, (offset - next) / 4);
            gaps++;
        }
        printf("    %s %s;\n", type, name);
        next = offset + 4;
    }
    if (number == 0) {
        fprintf(stderr, "no registers\n");
        return 1;
    }
    printf("};\n_Static_assert(offsetof(struct %s, %s) == 0x%02X, \"struct %s\");\n",
           argv[1], name, offset, argv[1]);
    return 0;
}
```

```output for=ex5.c
LEDS 0x00 rw
struct panel {
    volatile uint32_t LEDS;
BUTTONS 0x08 r
    uint32_t reserved0[1];
    const volatile uint32_t BUTTONS;
CLOCK 0x14 rw
    uint32_t reserved1[2];
    volatile uint32_t CLOCK;
};
_Static_assert(offsetof(struct panel, CLOCK) == 0x14, "struct panel");
```

```output for=ex5.c args="x" input="A 0x00 rw\nB 0x02 rw\n" exit=1
A 0x00 rw
struct x {
    volatile uint32_t A;
B 0x02 rw
line 2: wrong
```

```output for=ex5.c args="" input="" exit=2
Usage: ex5 NAME
```

The large headers of the makers come into being in just this way, only that the input is an SVD file. Whoever generates code from a table makes a mistake only once, and repairs it only once.
:::
:::

## Quiz [Core]

```quiz
Q: What is the greatest advantage of a structure for a peripheral?
- [ ] It is faster than macros :: The machine code is the same.
- [x] One function can work with all copies of the peripheral :: Yes. It gets a pointer, and does not need to know the address.
- [ ] It needs less memory :: Neither of the two needs any.
why: Describe once, use for each address.

Q: In the manual, there is a gap between 0x10 and 0x40. What do you write into the structure?
- [x] an array of reserved members :: Yes. Otherwise, everything behind it moves up.
- [ ] nothing, the compiler leaves the gap :: It does not know the manual.
- [ ] `__attribute__((packed))` :: This removes gaps, and does not create any.
why: And check the last member with `offsetof`.

Q: `FLAGS.received = 1;` with a bit-field on a `w1c` register. What happens?
- [ ] Only this flag is deleted :: That is what one would like.
- [ ] a compiler error :: It is permitted, and that is the danger.
- [x] All flags that are set are deleted :: Yes. The compiler reads, changes one bit, and writes everything back.
why: Bit-fields hide read-modify-write.

Q: The bytes 0x12 0x34 arrive, the large end first. What does `*(uint16_t *)bytes` give on a Cortex-M3?
- [ ] 0x1234 :: This would need the other byte order.
- [x] 0x3412 :: Yes, if it works at all. The small end stands first in its memory.
- [ ] 0x0012 :: Two bytes are read.
why: Better to calculate: `bytes[0] << 8 | bytes[1]`. This is right everywhere.

Q: What does `__IO` mean in a header from a chip maker?
- [ ] input and output of files :: There are none here.
- [ ] an instruction of the processor :: It is only a macro.
- [x] `volatile` :: Yes. `__I` is `volatile const`, and `__O` also `volatile`.
why: The letters only say what the register is meant for.
```

::: summary
- A structure with `volatile uint32_t` members describes a peripheral. A pointer puts it onto an address.
- Fill gaps with reserved members, and let the compiler check the places with `offsetof`.
- No bit-fields for registers: they hide reading and writing.
- Put numbers from outside together byte by byte. The compiler makes one or two instructions out of it.
- The headers of all makers for Cortex-M have the same form: `PERIPHERAL->REGISTER`, `_Pos`, `_Msk`.

| Task | Code |
|---|---|
| describe | `struct uart { volatile uint32_t data; ... };` |
| put onto an address | `#define UART0 ((struct uart *)0x40004000)` |
| use | `UART0->control = UART_SENDER;` |
| fill a gap | `uint32_t reserved[6];` |
| check | `_Static_assert(offsetof(struct uart, divider) == 0x10, "...");` |
| large end first | `(uint16_t)(b[0] << 8 \| b[1])` |
| never | `struct uart copy = *UART0;` |
:::

All the tables in these chapters came from a manual. We have simply believed them. Now it is time to open such a document yourself: how to find in 1000 pages the three that you need, what the drawing with the pins means, and why a button often needs a resistor. This is the subject of [Datasheets and pins](16-06-datasheets-and-pins.md).
