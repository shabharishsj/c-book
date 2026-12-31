# UART with interrupts

At the beginning of the 1980s, PCs talked to each other over the telephone, with a *modem*, a box that turned characters into sounds. It was connected to the serial port. The chip in this port, a UART with the number 8250, had room for exactly one received character. When it came, the processor had to fetch it before the next one was there. As long as the modems were slow, this was no problem. But they became faster and faster, and the PC had more and more to do at the same time. So characters got lost.

The maker of the chip, National Semiconductor, developed a successor with the number 16550. It had room for 16 characters in a row, a small queue in hardware. If the processor came a little late, they were all still there. It was exactly what was needed.

Only: it did not work. There was a mistake in the queue, and the programs had to leave it switched off. So the new chip behaved like the old one. In 1987, a corrected version came, the 16550A. A program can see the difference in one of its registers. So for years, programs looked there first, and used the queue only with the right version. The number 16550 still lives on. Many UARTs in today's chips are "16550-compatible".

Your UART has room for one single character, too. In this chapter, you give it the queue that it does not have. You build it yourself, out of an interrupt and a ring buffer. And this one will work.

::: goals
- Receive in the background, without losing anything while `main` is busy
- Send in the background, so that `main` does not have to wait
- Know who sends the first byte, and what happens after the last one
- Calculate how large the ring buffers have to be
- Say how RS-485 connects many devices with two wires
:::

## Receiving in the background [Core]

The idea is a division of work. The handler does only the urgent part: it fetches the byte, and puts it into a ring buffer. `main` does the rest, whenever it has time.

```flow alt="A byte arrives at the UART. The interrupt handler takes it out of the register and puts it into the ring buffer. If the ring is full, it counts a lost byte. Later, main takes it out of the ring."
A byte arrives -> Handler: read `DATA` -> Is there room in the ring?
Is there room in the ring? -no-> Count it as lost [bad]
Is there room in the ring? -yes-> Put it in -> Later: `main` takes it out [good]
```

You know the ring buffer from [Ring buffer](14-06-ring-buffer.md). There, you learned something that is very useful now: if only *one* side writes `in`, and only the *other* side writes `out`, both can work without locking each other. The handler is the one, and `main` the other.

::: mental-model The letter box
Without a letter box, you would have to be at home when the postman comes. If you are not, the letter goes back. With a letter box, he throws it in, and you empty it in the evening. Neither has to wait for the other. The box only has to be large enough for the longest time that you are away.

**Where this breaks down:** a postman sees that the box is full, and comes back tomorrow. The UART simply goes on receiving, and what does not fit is gone.
:::

## Sending in the background [Core]

`uart_write` from the [last chapter](17-08-uart.md) waits until everything is handed over. With a line of 40 characters at 115,200 baud, these are 3.5 milliseconds. With an interrupt, `main` puts the whole line into a second ring, and goes on at once. Each time the UART is ready for the next byte, its handler fetches one from the ring.

But here is a difficulty that does not exist when receiving: **who sends the first byte?** The interrupt says "I have *finished* sending a byte". If nothing is being sent, it never comes. So `main` has to start the chain:

- If the sender is idle, `main` writes the first byte into `DATA` itself. All others are fetched by the handler.
- When the ring is empty, the handler notes that the sender is idle again.

And exactly in this place, `main` and the handler can get in each other's way. Suppose that `main` first looks at whether something is being sent, and only then puts its byte into the ring:

| Step | `main` | Handler | Ring |
|---|---|---|---|
| 1 | looks: "still sending, so I need not start" | | empty |
| 2 | | comes, finds the ring empty, and stops sending | empty |
| 3 | puts its byte into the ring | | 1 byte |

Now a byte lies in the ring, nothing is being sent, and nobody will start the chain. So the order must be the other way round: **first put the byte in, then look.** If the handler comes in between, it finds the byte, and sends it. In addition, we lock the interrupts while looking and starting. With this order, it would not even be necessary for our small driver. But as soon as somebody calls `serial_write` from another handler as well, it is.

## The driver [Core]

Our UART has two interrupts: number 0 for "a byte has arrived", and number 1 for "a byte was sent". For this, there are some new things in its registers:

| Register | Bits | Meaning |
|---|---|---|
| `CONTROL` | 2 and 3 | permit the interrupt for sending (2) and receiving (3) |
| `INTERRUPT` (`0x0C`) | 0 and 1 | the flags: sent (0), arrived (1). Write 1 to clear |

As with the [timers](17-03-timers.md), each handler deletes its flag first.

```c file=serial.h
#ifndef SERIAL_H
#define SERIAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void serial_start(uint32_t clock, uint32_t baud);

/* Puts the text into the ring, and returns at once. The return value says
   how many characters had room. */
size_t serial_write(const char *text, size_t length);

/* Takes out one received character. false: there is none. */
bool serial_read(char *c);

/* So many received characters were lost because the ring was full. */
uint32_t serial_lost(void);

/* Waits until everything has been handed over to the UART. */
void serial_flush(void);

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

```c file=serial.c std=gnu17 part
#include "serial.h"

struct uart {
    volatile uint32_t data;
    volatile uint32_t state;
    volatile uint32_t control;
    volatile uint32_t interrupts;       /* bit 0: sent, bit 1: received. w1c */
    volatile uint32_t divider;
};

#define UART0 ((struct uart *)0x40004000)
#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)

enum { FULL = 1u << 0 };                                /* state */
enum { SENT = 1u << 0, RECEIVED = 1u << 1 };            /* interrupts */
enum { SENDER_ON = 1u << 0, RECEIVER_ON = 1u << 1, SENDER_INTERRUPT = 1u << 2,
       RECEIVER_INTERRUPT = 1u << 3 };                  /* control */
enum { SIZE = 64 };                                     /* a power of two */

struct ring {
    volatile char bytes[SIZE];
    volatile uint32_t in;               /* only the side that puts in */
    volatile uint32_t out;              /* only the side that takes out */
};

static struct ring received;            /* handler puts in, main takes out */
static struct ring to_send;             /* main puts in, handler takes out */
static volatile uint32_t lost;
static volatile bool sending;

static bool put(struct ring *r, char c)
{
    uint32_t in = r->in;

    if (in - r->out == SIZE) {
        return false;
    }
    r->bytes[in % SIZE] = c;
    r->in = in + 1;                     /* only now can the other side see it */
    return true;
}

static bool take(struct ring *r, char *c)
{
    uint32_t out = r->out;

    if (out == r->in) {
        return false;
    }
    *c = r->bytes[out % SIZE];
    r->out = out + 1;
    return true;
}

void uart0_receive(void);
void uart0_receive(void)
{
    UART0->interrupts = RECEIVED;       /* delete the flag first */
    if (!put(&received, (char)UART0->data)) {
        lost++;
    }
}

/* The next byte, or the end. Only with interrupts locked, or in the handler. */
static void send_next(void)
{
    char c = 0;

    sending = take(&to_send, &c);
    if (sending) {
        UART0->data = (unsigned char)c;
    }
}

void uart0_send(void);
void uart0_send(void)
{
    UART0->interrupts = SENT;
    send_next();
}

void serial_start(uint32_t clock, uint32_t baud)
{
    UART0->control = 0;
    UART0->divider = (clock + baud / 2) / baud;
    UART0->control = SENDER_ON | RECEIVER_ON | SENDER_INTERRUPT | RECEIVER_INTERRUPT;
    NVIC_ISER = 1u << 0 | 1u << 1;      /* the numbers of both interrupts */
}

size_t serial_write(const char *text, size_t length)
{
    size_t done = 0;
    uint32_t locked = 0;

    while (done < length && put(&to_send, text[done])) {
        done++;
    }
    __asm__ volatile ("mrs %0, primask\n\tcpsid i" : "=r" (locked) : : "memory");
    if (!sending) {
        send_next();                    /* start the chain */
    }
    __asm__ volatile ("msr primask, %0" : : "r" (locked) : "memory");
    return done;
}

bool serial_read(char *c)
{
    return take(&received, c);
}

uint32_t serial_lost(void)
{
    return lost;
}

void serial_flush(void)
{
    while (sending) {
        /* the handler works */
    }
}
```

Look at the three places in which the two sides meet:

- **`put` writes the byte first, and `in` only afterwards.** So the other side never sees a place that is not filled yet. All of it is `volatile`, so the compiler keeps this order.
- **`serial_write` puts everything in first, and looks at `sending` only afterwards.**
- **`send_next` is called from two sides**, by the handler and by `main`. So here, `main` changes `out`, which normally only the handler changes. This is the one exception from the rule "one writer for each counter". It is allowed because the interrupts are locked at this moment. This takes only a few instructions, and not the whole time of sending.

Now a test on the emulated chip. `main` is busy, and does not look at the serial port for a while. Meanwhile, somebody types:

```c file=busy.c part
#include "say.h"
#include "serial.h"
#include "systick.h"

static volatile uint32_t ms;

void systick(void);
void systick(void)
{
    ms++;
}

static void be_busy(uint32_t duration)
{
    uint32_t start = ms;

    while (ms - start < duration) {
        /* draw a display, for example */
    }
}

static size_t length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

static void print(const char *text)
{
    serial_write(text, length(text));
}

int main(void)
{
    uint32_t before = 0;
    char c = 0;

    systick_start(1000);
    serial_start(CLOCK, 115200);

    before = ms;
    print("this line is put into the ring\n");
    if (ms - before <= 1) {
        print("and main does not wait\n");
    }
    be_busy(500);                               /* nobody asks for characters */
    print("arrived meanwhile: ");
    while (serial_read(&c)) {
        serial_write(&c, 1);
    }
    print(serial_lost() == 0 ? "nothing lost\n" : "something lost\n");
    serial_flush();
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build busy.c serial.c -o busy.elf
$ (echo "status"; sleep 1) | board -kernel busy.elf
this line is put into the ring
and main does not wait
arrived meanwhile: status
nothing lost
```

(Both lines together have 54 characters, so they fit into the ring with its 64 places. If there is no room, `serial_write` returns a smaller number, and the rest is missing.)

`status` and its end of line, seven characters, came while `main` was not looking. The UART itself has room for only one of them. So with the driver from the last chapter, six would have been lost.

::: mistake The chain that breaks off
**What you see:** the output stops in the middle of a line. As soon as you print something else, the rest appears.

**Why:** the driver does it in the wrong order. These are the three steps from the table above: `main` looks, the handler comes and stops, `main` puts its byte in. Now it waits there until somebody starts the chain again.

**How to avoid it:** first put it in, then look, and do the looking and starting with locked interrupts. This mistake appears perhaps once in ten thousand lines. So do not try to find it by testing, but by reading: which variables do both sides change?
:::

## How large must the ring be? [Core]

This is not a matter of taste. One can calculate it: **size = bytes per second x the longest time in which nobody empties it.**

At 115,200 baud, 11,520 bytes come per second at most. If `main` sometimes needs 5 milliseconds for one round, these are 57.6 bytes. So 64 are just enough, and 128 are safe. And if a device only gets short commands of at most 20 characters, and nobody sends the next one before the answer has come, 32 are enough, no matter how slow `main` is.

::: tip Measure the highest level
Let the driver remember how full the ring has ever been, and show this number in a test command. If it says 60 of 64 after a week, you know that it was close, before anything is lost. The same trick helps with the stack.
:::

And what does one do if the ring is full anyway?

- **When receiving:** throw the new byte away, and *count* it. A counter that is not 0 tells you later what was wrong.
- **When sending:** either tell the caller that not everything had room (as here), or wait. For debug messages, it is best to throw away the rest. A device must not stand still because nobody reads its messages.
- **Flow control:** there are two more wires. Each side has an output `RTS` (*request to send*), which is connected to the input `CTS` (*clear to send*) of the other one. With its RTS, a side says "I still have room" or "stop, please". The other side looks at its CTS before each byte. Many UARTs do this in hardware.

```quiz
Q: At 9600 baud, a device receives without a pause. `main` empties the ring at least every 100 ms. How large must it be at least?
- [ ] 16 bytes :: They are full after 17 ms.
- [x] 96 bytes, so 128 in practice :: Yes. 960 bytes per second, times 0.1 seconds.
- [ ] 960 bytes :: This would be for a whole second.
why: 10 bits per byte, so 960 bytes per second.
```

## Two wires for many devices: RS-485 [Core]

The UART connects exactly two devices, and with 3.3 volts, only over a metre or two. In factories, buildings and trains, dozens of devices hang on one cable that is hundreds of metres long. For this, there is **RS-485**. The frames are the same as with every UART. Only the wires are different:

- **Two wires, A and B, for one signal.** They always carry opposite levels, and the receiver looks only at the *difference*. If a motor disturbs the cable, both wires become higher or lower together, and the difference between them stays the same.
- **Everybody hangs on the same pair.** So only one may send at a time, and all others listen (*half duplex*). Each device has a small converter chip between its UART and the two wires. It has an input called **DE** (*driver enable*). High means: put my signal on the wires. Low means: let go of the wires, and only listen.
- **At both ends** of the cable, there is a resistor of 120 ohms. Without it, a quick signal would be thrown back at the end of a long cable, like an echo, and disturb the following bits.

Because all share one pair, they need rules. Usually, there is one *master*. It calls a device by its number, for example "number 5, how warm is it?", and only number 5 may answer. The best-known protocol of this kind, **Modbus**, comes from 1979, and is still used in heating systems, solar plants and machines everywhere.

::: mistake The answer that cuts itself off
**What you see:** the last one or two characters of each answer are missing or damaged, but only with RS-485. Directly at the UART, everything is all right.

**Why:** after the last byte, the program sets DE to low, so that others can speak. It did so when the UART said "ready for the next byte". But this only means that the *data register* is empty. Behind it, the UART has a second place, the *shift register*, from which the bits go onto the wire one after the other. The last byte is still there. So the converter chip lets go of the wires in the middle of it.

**How to avoid it:** many UARTs have two different flags for this. *TXE*: the register is empty, the next byte may come. *TC* (*transmission complete*): the last stop bit has really been sent. For switching DE, one needs the second one. (Look into the manual for what your flag really means. Ours, "sent", is of the first kind.) Many chips can also switch DE by themselves in hardware.
:::

::: in-firmware Where does a message end?
Bytes arrive one after the other. But when is a *command* complete? There are three usual answers: at a certain character, such as `\n` (good for text). After a certain number of bytes, which is either always the same, or is sent at the beginning (good for binary data). Or after a pause: Modbus says that a silence of 3.5 characters ends a message. Some UARTs can report such a pause as an interrupt of its own (*idle line*).

You know the first two ways from [When reads come up short](15-02-when-reads-come-up-short.md). Nothing has changed: a serial line is a stream, too, and has no borders.
:::

::: wondering
**Does an interrupt for each byte not cost too much time?** At 115,200 baud, 11,520 interrupts come per second. Suppose that each of them takes 2 microseconds. Then this is 2.3 percent of the time. At 3 million baud, it would be more than half. Then one lets another part of the hardware carry the bytes, as you will see in [DMA](17-13-dma.md). Or one takes a UART with a queue in hardware, as in the 16550A. It can be set so that it reports only when 14 of its 16 places are full.

**Why `% SIZE` with a power of two?** Because `in` and `out` run on for ever, and overflow at some time. With a power of two, the place is still right after the overflow. In addition, the compiler makes a single AND out of it.
:::

## Two handlers, one register [Deeper]

On many other chips, the UART has only *one* interrupt for everything: received, sent, error. Then the handler has to look at the flags, and there may be several at once. The usual form is this one. (The names are different on every chip, and this does not fit our board.)

```c
void uart_handler(void)
{
    uint32_t state = UART->state;

    if (state & (OVERRUN | FRAMING | NOISE)) {
        errors++;
        UART->clear = OVERRUN | FRAMING | NOISE;
    }
    if (state & RECEIVED) {
        put(&received, (char)UART->data);
    }
    if ((state & SENDER_EMPTY) && (UART->control & SENDER_INTERRUPT)) {
        send_next();
    }
}
```

Two traps are in it. The first: if the error flags are not deleted, the interrupt comes again without end. The second: with these chips, the flag "sender is empty" is *always* set when nothing is being sent. So one must not permit its interrupt all the time, but switch it on when there is something to send, and off in the handler when the ring is empty. Then the question "who sends the first byte?" answers itself: as soon as one permits the interrupt, it comes at once.

## Exercises [Core]

They run on the PC. Save your answers in `my-work/17-09/`.

::: exercise 1 Who is lost?
In this simulation, `R` means that a byte arrives (they are numbered from 1 on), and `M` that `main` takes *one* out. The ring has room for 3. (This is not a power of two. It works here because the counters stay small.) What does it print?

```c file=ex1.c std=gnu17
#include <stdio.h>

enum { SIZE = 3 };

int main(void)
{
    const char *story = "RRMRRRMMRMMM";
    int ring[SIZE];
    unsigned int in = 0;
    unsigned int out = 0;
    int number = 0;

    for (; *story != '\0'; story++) {
        if (*story == 'R') {
            number++;
            if (in - out == SIZE) {
                printf("(%d lost) ", number);
            } else {
                ring[in % SIZE] = number;
                in++;
            }
        } else if (in != out) {
            printf("%d ", ring[out % SIZE]);
            out++;
        } else {
            printf("- ");
        }
    }
    printf("\n");
    return 0;
}
```

::: hint
Write down what is in the ring after each letter.
:::

::: solution
```output for=ex1.c
1 (5 lost) 2 3 4 6 -
```

After `RRM`, only 2 is in it. Then 3 and 4 fit, and 5 does not. In a real device, the counters would overflow after 4,294,967,296 bytes, and with a size of 3, the places would suddenly be wrong.
:::
:::

::: exercise 2 Starting the chain
Complete `serial_write` and `handler`. `hardware_send` plays the register: it may only be called when nothing is being sent. `main` lets the hardware finish a byte now and then, and then the handler is called, as on the chip.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

enum { SIZE = 16 };

static char ring[SIZE];
static unsigned int in;
static unsigned int out;
static bool sending;

static bool hardware_busy;

static void hardware_send(char c)
{
    printf("%s%c", hardware_busy ? "(too early!)" : "", c);
    hardware_busy = true;
}

/* Called when the hardware has finished a byte. */
static void handler(void)
{
    /* TODO */
}

static void serial_write(const char *text)
{
    /* TODO */
    (void)text;
    (void)ring;
    (void)in;
    (void)out;
    (void)hardware_send;
}

static void time_passes(int bytes)
{
    for (int i = 0; i < bytes && hardware_busy; i++) {
        hardware_busy = false;
        handler();
    }
}

int main(void)
{
    serial_write("one ");
    time_passes(2);
    serial_write("two ");
    time_passes(100);
    serial_write("three");
    time_passes(100);
    printf("\n%s\n", sending || hardware_busy ? "still busy" : "idle");
    return 0;
}
```

::: hint
Write one function that both use: "if there is something in the ring, send it and note `sending = true`, otherwise `false`".
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { SIZE = 16 };

static char ring[SIZE];
static unsigned int in;
static unsigned int out;
static bool sending;

static bool hardware_busy;

static void hardware_send(char c)
{
    printf("%s%c", hardware_busy ? "(too early!)" : "", c);
    hardware_busy = true;
}

static void send_next(void)
{
    sending = in != out;
    if (sending) {
        hardware_send(ring[out % SIZE]);
        out++;
    }
}

/* Called when the hardware has finished a byte. */
static void handler(void)
{
    send_next();
}

static void serial_write(const char *text)
{
    for (; *text != '\0' && in - out < SIZE; text++) {
        ring[in % SIZE] = *text;
        in++;
    }
    if (!sending) {                     /* on the chip: with interrupts locked */
        send_next();
    }
}

static void time_passes(int bytes)
{
    for (int i = 0; i < bytes && hardware_busy; i++) {
        hardware_busy = false;
        handler();
    }
}

int main(void)
{
    serial_write("one ");
    time_passes(2);
    serial_write("two ");
    time_passes(100);
    serial_write("three");
    time_passes(100);
    printf("\n%s\n", sending || hardware_busy ? "still busy" : "idle");
    return 0;
}
```

```output for=ex2.c
one two three
idle
```

If you forget `if (!sending)`, the message `(too early!)` appears at "two". If you never start the chain, nothing appears at all.
:::
:::

::: exercise 3 Switched off too early
This program sends an answer over RS-485. The last character is damaged, because DE is switched off too early. `hardware_step` plays one step of the UART: data register, then shift register, then wire. Repair only `answer`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

static bool driver_enable;
static char data_register;                      /* '\0': empty */
static char shift_register;                     /* '\0': empty */

static bool register_empty(void)                /* TXE */
{
    return data_register == '\0';
}

static bool complete(void)                      /* TC */
{
    return data_register == '\0' && shift_register == '\0';
}

/* One byte time passes. */
static void hardware_step(void)
{
    if (shift_register != '\0') {
        printf("%c", driver_enable ? shift_register : '?');
    }
    shift_register = data_register;
    data_register = '\0';
}

static void answer(const char *text)
{
    driver_enable = true;
    for (; *text != '\0'; text++) {
        data_register = *text;
        while (!register_empty()) {
            hardware_step();
        }
    }
    driver_enable = false;
}

int main(void)
{
    answer("22.5");
    while (!complete()) {
        hardware_step();
    }
    printf("\n%s\n", driver_enable ? "still blocking the wire" : "the wire is free");
    return 0;
}
```

::: hint
There are two questions: "is the register empty?" and "is everything sent?".
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

static bool driver_enable;
static char data_register;                      /* '\0': empty */
static char shift_register;                     /* '\0': empty */

static bool register_empty(void)                /* TXE */
{
    return data_register == '\0';
}

static bool complete(void)                      /* TC */
{
    return data_register == '\0' && shift_register == '\0';
}

/* One byte time passes. */
static void hardware_step(void)
{
    if (shift_register != '\0') {
        printf("%c", driver_enable ? shift_register : '?');
    }
    shift_register = data_register;
    data_register = '\0';
}

static void answer(const char *text)
{
    driver_enable = true;
    for (; *text != '\0'; text++) {
        data_register = *text;
        while (!register_empty()) {
            hardware_step();
        }
    }
    while (!complete()) {
        hardware_step();
    }
    driver_enable = false;
}

int main(void)
{
    answer("22.5");
    while (!complete()) {
        hardware_step();
    }
    printf("\n%s\n", driver_enable ? "still blocking the wire" : "the wire is free");
    return 0;
}
```

```output for=ex3.c
22.5
the wire is free
```

The other mistake is just as bad: whoever leaves DE switched on "to be on the safe side" blocks the wire for all others.
:::
:::

::: exercise 4 How large must it be?
Write `ex4.c`. `./ex4 BAUD SIZE` simulates a receive ring. In standard input, there is one line per event, in rising order of time (in microseconds):

- `TIME burst N`: from this time on, N bytes (1 to 100,000) arrive without a pause. The first one is complete after one byte time (10 bits). If the burst before it is not finished yet, the new one begins directly after that one.
- `TIME read`: `main` takes out everything that is there at this moment. A byte that is complete at exactly this time is already there.

For each `read`, print `TIME: N bytes`, and at the end `most N, lost N`: how full the ring was at most (it is never fuller than SIZE), and how many bytes were lost. After the last line, the bytes that are still on the way arrive as well, and nobody reads them.

For example, with `./ex4 100000 16` and the lines `0 burst 10`, `500 read` and `2000 read`, a byte takes 100 microseconds, and the output is

```text
500: 5 bytes
2000: 5 bytes
most 5, lost 0
```

The time of a byte is `10,000,000 / BAUD` microseconds. Calculate with `double`, and treat a difference of less than a millionth as equal. BAUD from 300 to 10,000,000, SIZE from 1 to 65,536, TIME from 0 to 1,000,000,000. Wrong use: `Usage: ex4 BAUD SIZE` on stderr and exit status 2. Lines with another form or with numbers outside of these limits, and times that go backwards: `line N: wrong` on stderr and 2.

::: hint
Remember when the next byte is complete, and how many are still to come. A function `advance(time)` lets all bytes arrive that are complete up to then.
:::

::: solution
```c file=ex4.c std=gnu17 flags="-lm" args="100000 16" input="0 burst 10\n500 read\n2000 read\n3000 burst 30\n5000 read\n7000 read\n"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct line_state {
    double byte_time;
    double free_at;                             /* when the wire is free again */
    double next;                                /* when the next byte is complete */
    long coming;
    long size;
    long in_ring;
    long most;
    long lost;
};

/* All bytes arrive that are complete up to this time. */
static void advance(struct line_state *s, double time)
{
    while (s->coming > 0 && s->next <= time + 1e-6) {
        if (s->in_ring == s->size) {
            s->lost++;
        } else {
            s->in_ring++;
        }
        if (s->in_ring > s->most) {
            s->most = s->in_ring;
        }
        s->coming--;
        s->next += s->byte_time;
    }
}

static bool parse(const char *text, long least, long most, long *n)
{
    char *end = NULL;

    *n = strtol(text, &end, 10);
    return end != text && *end == '\0' && *n >= least && *n <= most;
}

int main(int argc, char *argv[])
{
    struct line_state s = {0};
    long baud = 0;
    char line[100];
    long before = 0;
    int number = 0;

    if (argc != 3 || !parse(argv[1], 300, 10000000, &baud)
        || !parse(argv[2], 1, 65536, &s.size)) {
        fprintf(stderr, "Usage: ex4 BAUD SIZE\n");
        return 2;
    }
    s.byte_time = 1e7 / (double)baud;
    while (fgets(line, sizeof line, stdin) != NULL) {
        char word[8] = "";
        char rest[2] = "";
        long time = 0;
        long n = 0;
        int count = sscanf(line, "%ld %7s %ld %1s", &time, word, &n, rest);
        bool burst = count == 3 && strcmp(word, "burst") == 0 && n >= 1 && n <= 100000;
        bool take = count == 2 && strcmp(word, "read") == 0;

        number++;
        if ((!burst && !take) || time < before || time > 1000000000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        before = time;
        advance(&s, (double)time);
        if (take) {
            printf("%ld: %ld bytes\n", time, s.in_ring);
            s.in_ring = 0;
        } else {
            if (s.coming == 0) {
                s.next = fmax((double)time, s.free_at) + s.byte_time;
            }
            s.coming += n;
            s.free_at = s.next + (double)(s.coming - 1) * s.byte_time;
        }
    }
    advance(&s, INFINITY);
    printf("most %ld, lost %ld\n", s.most, s.lost);
    return 0;
}
```

```output for=ex4.c stream=stdout
500: 5 bytes
2000: 5 bytes
5000: 16 bytes
7000: 10 bytes
most 16, lost 4
```

```output for=ex4.c stream=stdout args="100000 32" input="0 burst 10\n500 read\n2000 read\n3000 burst 30\n5000 read\n7000 read\n" exit=0
500: 5 bytes
2000: 5 bytes
5000: 20 bytes
7000: 10 bytes
most 20, lost 0
```

```output for=ex4.c args="100000 16" input="0 write 5\n" exit=2
0 write 5
line 1: wrong
```

With 16 places, 4 bytes are lost during the long pause of `main`. With 32, none are. The value `most` is worth recording in a real device as well. If it comes close to the size, one learns about the problem *before* something is lost.
:::
:::

::: challenge 5 One master, many devices
Write `ex5.c`, the receiving side of a device at an RS-485 cable. `./ex5 NUMBER` gets its own number (1 to 99). It reads everything that is said on the cable from standard input, character by character.

A request looks like this: `:NNxxxx*SS` and `\n`. NN is the number of the device (two digits), xxxx the command (1 to 20 characters from `a` to `z`, `0` to `9`, `.` and a space), and SS the checksum: the sum of all characters between `:` and `*` (so also of the two digits of the number), lowest 8 bits, as two hexadecimal digits (capital letters). A complete example, for device 5: `:05status*09`.

- A `:` always begins a new message, also in the middle of another one. Everything outside of a message is ignored.
- Messages with a wrong form or a wrong checksum are counted, and otherwise ignored. (No device is allowed to answer to them, because perhaps the number was the damaged part.) A message that was broken off by a new `:` also counts as wrong.
- Messages for others are ignored. Number 00 is for everybody (*broadcast*). Everybody executes them, but nobody answers.
- For its own number, the device prints `answer: ` and the command, for number 00 `execute: ` and the command.

At the end: `wrong N`. A message that is not finished at the end of the input does not count. Wrong use: `Usage: ex5 NUMBER` on stderr and exit status 2.

::: hint
Collect the characters after `:` in an array, up to the `\n`. Only then check everything at once.
:::

::: hint
With `sscanf(text, "%2u%20[a-z0-9. ]*%2X%n", ...)` you can take the message apart. `%n` tells you how many characters were used. This must be the whole text, otherwise there is something superfluous.
:::

::: solution
```c file=ex5.c std=gnu17 args="5" input=":05status*09\n:07status*0B\n:00all off*F4\n:05status*00\nnoise:05tar:05target 21.5*D2\n:05bad\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 2 + 20 + 1 + 2 };                 /* NN, command, *, SS */

struct message {
    char text[MOST + 1];
    int length;
    bool active;                                /* there was a ':' */
    bool too_long;
};

/* The command, or NULL if something is wrong. Changes the text. */
static const char *check(char *text, int *number)
{
    static const char allowed[] = "abcdefghijklmnopqrstuvwxyz0123456789. ";
    static const char hex[] = "0123456789ABCDEF";
    char *star = strchr(text, '*');
    unsigned int sum = 0;
    char expected[3] = "";

    if (star == NULL || strspn(text, "0123456789") < 2 || star - text < 3
        || strspn(text + 2, allowed) != (size_t)(star - text - 2) || strlen(star + 1) != 2) {
        return NULL;
    }
    for (const char *c = text; c < star; c++) {
        sum += (unsigned char)*c;
    }
    expected[0] = hex[sum >> 4 & 15];
    expected[1] = hex[sum & 15];
    if (strcmp(star + 1, expected) != 0) {
        return NULL;
    }
    *star = '\0';
    *number = (text[0] - '0') * 10 + (text[1] - '0');
    return text + 2;
}

static void finish(struct message *m, int own, int *wrong)
{
    int number = 0;
    const char *command = NULL;

    m->text[m->length] = '\0';
    if (!m->too_long) {
        command = check(m->text, &number);
    }
    if (command == NULL) {
        (*wrong)++;
    } else if (number == own) {
        printf("answer: %s\n", command);
    } else if (number == 0) {
        printf("execute: %s\n", command);
    }
    m->active = false;
}

int main(int argc, char *argv[])
{
    struct message m = {0};
    char *end = NULL;
    long own = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int wrong = 0;
    int c = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || own < 1 || own > 99) {
        fprintf(stderr, "Usage: ex5 NUMBER\n");
        return 2;
    }
    while ((c = getchar()) != EOF) {
        if (c == ':') {
            wrong += m.active;                  /* the old one was broken off */
            m = (struct message){.active = true};
        } else if (!m.active) {
            continue;
        } else if (c == '\n') {
            finish(&m, (int)own, &wrong);
        } else if (m.length == MOST) {
            m.too_long = true;
        } else {
            m.text[m.length] = (char)c;
            m.length++;
        }
    }
    printf("wrong %d\n", wrong);
    return 0;
}
```

```output for=ex5.c stream=stdout
answer: status
execute: all off
answer: target 21.5
wrong 3
```

```output for=ex5.c args="100" input="" exit=2
Usage: ex5 NUMBER
```

Real Modbus in its text form looks nearly like this, also with a colon at the beginning and a checksum at the end. It is a good example of a protocol that can find its way back after any disturbance: the next `:` is always a fresh start.
:::
:::

## Quiz [Core]

```quiz
Q: What does the receive handler do?
- [ ] It executes the command as soon as it is complete :: This can take long, and meanwhile, bytes would be lost.
- [x] It fetches one byte, and puts it into the ring :: Yes. Nothing else.
- [ ] It waits for the next byte :: Nobody waits in a handler.
why: Note it, and go.

Q: Why does the interrupt "byte sent" not begin a transmission by itself?
- [x] It only comes when a byte has been *finished* :: Yes. If nothing is being sent, nothing gets finished.
- [ ] The NVIC forbids it :: The NVIC passes on what comes.
- [ ] The ring is too small :: Its size has nothing to do with it.
why: So `main` must push the first byte into the register.

Q: `in` is only written by the handler, `out` only by `main`. What is this good for?
- [ ] It saves memory :: It needs the same two numbers.
- [ ] It makes the ring larger :: The size remains.
- [x] No locking is necessary when putting in and taking out :: Yes. Nobody overwrites the number of the other.
why: One writer for each variable. This is the simplest form of cooperation.

Q: 57,600 baud, and `main` is busy for up to 20 ms. How many bytes can come during this time?
- [ ] about 1150 :: Those are the bits.
- [x] about 115 :: Yes. 5760 bytes per second, times 0.02.
- [ ] about 20 :: This would be one byte per millisecond.
why: So take 128, or better 256.

Q: With RS-485, the last character of an answer is always damaged. What is the reason?
- [ ] The resistor at the end is missing :: Then errors would be everywhere.
- [ ] The baud rate is wrong :: Then all characters would be wrong.
- [x] DE is switched off when the register is empty, and not when everything is sent :: Yes. TXE instead of TC.
why: The last byte is still in the shift register at this time.
```

::: summary
- Receiving: the handler puts each byte into a ring, `main` takes them out later.
- Sending: `main` fills a second ring, and starts the chain. The handler sends the rest.
- One writer for each counter. Only the start of the chain needs locked interrupts.
- Size of the ring: bytes per second x the longest pause of `main`. Count what is lost.
- RS-485: two wires with opposite levels, many devices, only one speaks. Switch DE off only after the very last bit.

| You see | Look at |
|---|---|
| gaps in received text | size of the ring, `serial_lost` |
| output stops, and goes on at the next `print` | locking when starting the chain |
| handler comes without end | error flags, "sender empty" permitted all the time |
| last character damaged with RS-485 | TC instead of TXE |
:::

With a UART, both sides have to agree on a speed, and are never quite equally fast. What if one simply runs one more wire, on which the beat itself is sent? Then there is no error any more, and it can be a hundred times faster. This is the idea of [SPI](17-10-spi.md).
