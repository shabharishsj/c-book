# Driver layers

Here is a small driver for a thermometer. It is one single file. We build it twice: once for the PC, with an invented thermometer, and once for the chip, with a real sensor on a real I2C bus:

```c file=bus.h
#ifndef BUS_H
#define BUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* A bus to which several chips are connected, such as I2C. First sends
   out_size bytes to the address, then reads in_size bytes. Either may be 0.
   false: nobody has answered. */
struct bus {
    bool (*exchange)(void *context, uint8_t address, const uint8_t *out, size_t out_size,
                     uint8_t *in, size_t in_size);
    void *context;                      /* belongs to whoever has built the bus */
};

#endif
```

```c file=thermometer.h
#ifndef THERMOMETER_H
#define THERMOMETER_H

#include "bus.h"

/* A TMP105, or one that is compatible with it. */
struct thermometer {
    const struct bus *bus;
    uint8_t address;
};

/* In tenths of a degree. false: it does not answer. */
bool thermometer_read(const struct thermometer *t, int *tenths);

#endif
```

```c file=thermometer.c std=gnu17 part
#include "thermometer.h"

enum { REGISTER_TEMPERATURE = 0 };

bool thermometer_read(const struct thermometer *t, int *tenths)
{
    const uint8_t number = REGISTER_TEMPERATURE;
    uint8_t raw[2] = {0};
    int sixteenths = 0;

    if (!t->bus->exchange(t->bus->context, t->address, &number, 1, raw, sizeof raw)) {
        return false;
    }
    sixteenths = (int16_t)(raw[0] << 8 | raw[1]) / 16;  /* the upper 12 bits */
    *tenths = sixteenths * 10 / 16;
    return true;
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

```c file=i2c.h hidden
#ifndef I2C_H
#define I2C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* address: 7 bits. false: nobody answered, or the bus is blocked.
   size may be 0: then only the address is sent, to see whether anybody is there. */
bool i2c_write(uint8_t address, const uint8_t *data, size_t size);
bool i2c_read(uint8_t address, uint8_t *data, size_t size);

/* First writes, then reads, without a stop in between. */
bool i2c_write_read(uint8_t address, const uint8_t *out, size_t out_size, uint8_t *in,
                    size_t in_size);

/* Frees a bus that is blocked by a slave. false: it did not work. */
bool i2c_recover(void);

#endif
```

```c file=i2c.c hidden part std=gnu17
#include "i2c.h"
#include "wires.h"

enum { PATIENCE = 1000, WRITE = 0, READ = 1 };

/* Lets go of SCL, and waits until it is really high. A slave may hold it. */
static bool raise_clock(void)
{
    scl(true);
    for (int i = 0; i < PATIENCE; i++) {
        if (scl_is_high()) {
            wires_wait();
            return true;
        }
        wires_wait();
    }
    return false;
}

static bool start(void)
{
    sda(true);
    wires_wait();
    if (!raise_clock() || !sda_is_high()) {
        return false;                           /* blocked */
    }
    sda(false);                                 /* falls while SCL is high */
    wires_wait();
    scl(false);
    wires_wait();
    return true;
}

static bool stop(void)
{
    bool ok = false;

    scl(false);                                 /* only now may SDA change */
    wires_wait();
    sda(false);
    wires_wait();
    ok = raise_clock();
    sda(true);                                  /* rises while SCL is high */
    wires_wait();
    return ok;
}

/* One beat. Writes a bit (1 also means: only listen), and returns what was
   on the wire. ok becomes false if SCL is blocked. */
static bool beat(bool bit, bool *ok)
{
    bool seen = false;

    sda(bit);
    wires_wait();
    if (!raise_clock()) {
        *ok = false;
    }
    seen = sda_is_high();
    scl(false);
    wires_wait();
    return seen;
}

/* true if somebody has acknowledged the byte. */
static bool send_byte(uint8_t byte)
{
    bool ok = true;

    for (int i = 7; i >= 0; i--) {
        beat((byte >> i & 1) != 0, &ok);
    }
    return !beat(true, &ok) && ok;              /* low means ACK */
}

static bool receive_byte(uint8_t *byte, bool more)
{
    bool ok = true;
    unsigned int value = 0;

    for (int i = 0; i < 8; i++) {
        value = value << 1 | beat(true, &ok);
    }
    beat(!more, &ok);                           /* ACK if we want another one */
    *byte = (uint8_t)value;
    return ok;
}

static bool send_all(uint8_t address, const uint8_t *data, size_t size)
{
    if (!start() || !send_byte((uint8_t)(address << 1 | WRITE))) {
        return false;
    }
    for (size_t i = 0; i < size; i++) {
        if (!send_byte(data[i])) {
            return false;
        }
    }
    return true;
}

static bool receive_all(uint8_t address, uint8_t *data, size_t size)
{
    if (!start() || !send_byte((uint8_t)(address << 1 | READ))) {
        return false;
    }
    for (size_t i = 0; i < size; i++) {
        if (!receive_byte(&data[i], i + 1 < size)) {
            return false;
        }
    }
    return true;
}

bool i2c_write(uint8_t address, const uint8_t *data, size_t size)
{
    bool ok = send_all(address, data, size);

    return stop() && ok;                        /* always stop, also after an error */
}

bool i2c_read(uint8_t address, uint8_t *data, size_t size)
{
    bool ok = receive_all(address, data, size);

    return stop() && ok;
}

bool i2c_write_read(uint8_t address, const uint8_t *out, size_t out_size, uint8_t *in,
                    size_t in_size)
{
    bool ok = send_all(address, out, out_size) && receive_all(address, in, in_size);

    return stop() && ok;
}

bool i2c_recover(void)
{
    sda(true);                                  /* let go: also means "no ACK" */
    for (int i = 0; i < 9; i++) {
        scl(false);
        wires_wait();
        raise_clock();
    }
    return stop() && sda_is_high();
}
```

```c file=wires.h hidden
#ifndef WIRES_H
#define WIRES_H

#include <stdbool.h>

/* true: let go, the pull-up makes it high. false: pull it down. */
void scl(bool high);
void sda(bool high);

/* What is really on the wire. */
bool scl_is_high(void);
bool sda_is_high(void);

/* About a third of a beat: 3 microseconds at 100 kHz. */
void wires_wait(void);

#endif
```

```c file=chip-wires.c hidden part std=gnu17
#include <stdint.h>
#include "wires.h"

#define LET_GO (*(volatile uint32_t *)0x4002A000)       /* reading: the level of SDA */
#define PULL   (*(volatile uint32_t *)0x4002A004)

enum { SCL = 1u << 0, SDA = 1u << 1 };

void scl(bool high)
{
    *(high ? &LET_GO : &PULL) = SCL;
}

void sda(bool high)
{
    *(high ? &LET_GO : &PULL) = SDA;
}

/* This board cannot see the real level of SCL. So nobody may hold it here. */
bool scl_is_high(void)
{
    return true;
}

bool sda_is_high(void)
{
    return (LET_GO & SDA) != 0;
}

void wires_wait(void)
{
    for (volatile int i = 0; i < 5; i++) {
        /* a few microseconds */
    }
}
```

```c file=chip-bus.h
#ifndef CHIP_BUS_H
#define CHIP_BUS_H

#include "bus.h"

/* The I2C bus of the board. Call chip_bus_start once before using it. */
extern const struct bus chip_bus;

void chip_bus_start(void);

#endif
```

```c file=chip-bus.c std=gnu17 part
#include "chip-bus.h"
#include "i2c.h"

static bool exchange(void *context, uint8_t address, const uint8_t *out, size_t out_size,
                     uint8_t *in, size_t in_size)
{
    (void)context;                      /* there is only this one */
    if (in_size == 0) {
        return i2c_write(address, out, out_size);
    }
    return i2c_write_read(address, out, out_size, in, in_size);
}

const struct bus chip_bus = {.exchange = exchange, .context = NULL};

void chip_bus_start(void)
{
    i2c_recover();                      /* in case a chip still blocks the bus */
}
```

```c file=on-chip.c part
#include "chip-bus.h"
#include "say.h"

#include "thermometer.h"

int main(void)
{
    const struct thermometer rooms[] = {{&chip_bus, 0x48}, {&chip_bus, 0x49}, {&chip_bus, 0x4A}};

    chip_bus_start();
    for (unsigned int i = 0; i < 3; i++) {
        int tenths = 0;

        say_number("room", i);
        if (thermometer_read(&rooms[i], &tenths)) {
            say_number("  tenths of a degree:", (uint32_t)tenths);
        } else {
            say("  no answer\n");
        }
    }
    return 0;
}
```

```console needs="qemu-system-arm" setup="build() { arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -ffreestanding -nostdlib -T placement.ld startup.c say.c $@ -lgcc; }; board() { timeout 10 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ build on-chip.c thermometer.c chip-bus.c i2c.c chip-wires.c -o rooms.elf
$ cat > temperatures <<'END'
> qom-set /machine/peripheral/first temperature 21500
> qom-set /machine/peripheral/second temperature 7500
> cont
> END
$ (cat temperatures; sleep 1; echo quit) | qemu-system-arm -M mps2-an385 -display none -monitor stdio -serial file:out.txt -semihosting -S -device tmp105,address=0x48,id=first -device tmp105,address=0x49,id=second -kernel rooms.elf > /dev/null
$ cat out.txt
room 0
  tenths of a degree: 215
room 1
  tenths of a degree: 75
room 2
  no answer
```

(QEMU connects two thermometers to the simulated bus. `-S` lets it wait at the start. Meanwhile, we set the temperatures over its monitor, in thousandths of a degree: 21.5 and 7.5. `cont` starts the program. The third room has no thermometer.)

(`thermometer_read` works as in [I2C](17-11-i2c.md): it sends the number of the register, and gets two bytes back, the upper one first. The sensor counts in sixteenths of a degree, and the last line turns them into tenths. The version for the PC follows a little later in this chapter.)

Three rooms, one driver, and `thermometer.c` contains no register, no address of the chip, and no `#ifdef`. It knows only one thing: "I have been given a bus, and I can ask it." How to divide a program so that every part becomes like this is the topic of this chapter.

::: goals
- Divide a device into layers, and say what each one may know
- Describe a border with a structure of function pointers
- Swap real hardware for a fake one in three ways, and choose between them
- Write a fake that can also fail
- Report news upwards without depending on what is above
:::

## Who may know what? [Core]

A **layer** is a part of the program that has its own language. The thermostat says "warmer", the thermometer says "register 0", the bus says "start, address, bit", and the pin says "high" and "low". The trouble begins when one part speaks two languages:

```layers alt="Application, module drivers, bus and peripheral drivers, registers. Each layer uses only the one directly below."
**Application** | "is it too cold?" | degrees, minutes, modes
**Drivers for external chips** | thermometer, EEPROM, display | their registers and units
**Drivers for the peripherals** | I2C, SPI, UART, GPIO, timers | bytes, pins, baud
**Registers** | addresses and bits of *this* chip
```

In our example, `on-chip.c` is the application. `thermometer.c` is a driver for an external chip. `chip-bus.c` and `i2c.c` are drivers for a peripheral, and `chip-wires.c` contains the registers. `bus.h` is the border between the thermometer and the bus.

Three rules hold this together:

1. **A call goes only downwards.** The thermometer calls the bus. The bus never calls the thermometer.
2. **Each layer translates.** Upwards, there are tenths of a degree. The fact that the sensor counts in sixteenths remains hidden inside.
3. **Nobody skips a layer.** If the application writes to a register directly "just this once", it can no longer run on the PC.

The two lowest layers together are often called a **HAL**, *hardware abstraction layer*. Whoever stands on it does not know what chip is below.

::: mental-model The restaurant
The guest says: "A mushroom soup, please." The waiter writes "2 x soup" and gives it to the kitchen. The cook takes mushrooms from the store. The store orders them from a farmer.

The guest does not know the farmer. If the farmer changes, no guest has to learn anything new. And if a guest went into the store and took a mushroom himself, the numbers of the storekeeper would no longer be right.

**Where this breaks down:** in a restaurant, a missing waiter is noticed at once. In a program, one can skip a layer at any time, and at first, everything still works. The compiler does not object. Only rules, and people who look at the `#include` lines, protect you.
:::

::: tip Read the include lines
A file knows what it includes. So look at the first lines of each file. If `app.c` includes `i2c.h` or the header of the chip, the border has a hole. This takes a minute for the whole project: `grep '#include "' *.c`.
:::

::: fun-fact One program, a hundred computers
In 1976, there was a maker of small computers with the name IMSAI. It had already sold many disk drives, and had promised its customers an operating system for them. Gary Kildall had written one, CP/M. But it was made for the drives of another maker. These were controlled in a different way, so CP/M could not read anything from the drives of IMSAI. And Kildall had no wish to rewrite his whole system for one more device.

Glenn Ewing of IMSAI pressed him to do it. So Kildall found another way. He went through his program, and moved everything that had to do with the hardware into one single piece: read a block from the disk, write a block, print a character, fetch a character from the keyboard. This piece was called the BIOS. Ewing only had to write a new BIOS for the drives of IMSAI. Everything above it remained unchanged.

It did not remain at IMSAI. CP/M ran on machines of many makers in the end, because each of them could write the small lower part themselves. What it teaches: the best borders are found when the second device arrives. And a *small* border, with few functions, is the one that others are glad to fill in.
:::

## Three ways to swap [Core]

At some point, it must be decided which implementation stands behind the border: the real one or a fake one. In C, there are three moments for it.

### 1. While compiling

```c
#ifdef ON_PC
    printf("%c", c);
#else
    UART_DATA = c;
#endif
```

It is quickly written, and costs nothing on the chip. But the two versions are mixed in the same file. With each new device, one more `#elif` comes in, and nobody ever compiles all variants. Use it only for small differences, in *one* header.

### 2. While linking

There is one header, and several `.c` files that contain the same functions. The build decides which one is linked. The thermostat has worked like this since Part 16: `board.h`, and then `chip.c` *or* `sim.c`.

It costs nothing, and the files remain clean. But in one program, there can be only *one* implementation. One bus on real hardware and a second one simulated is not possible.

### 3. While running

This is the structure of function pointers from the beginning of the chapter. Whoever uses the bus gets the address of a `struct bus`, and calls what is in it. So the program can have several at the same time.

The functions get a `context` as well: a pointer to the data of *this* bus. You know this pattern from [Function pointers](06-08-function-pointers.md). The driver passes it on without looking into it.

| | `#ifdef` | linking | function pointers |
|---|---|---|---|
| Several at the same time | no | no | **yes** |
| Cost for each call | none | none | loading an address, a few cycles |
| A mistake is noticed | when somebody builds the variant | by the linker | possibly only while running |
| Good for | tiny differences | the border to the board | drivers for external chips, several buses |

You can mix them. A frequent form: linking for the board as a whole, and function pointers where there are several of the same kind.

The large systems do it in the third way, too. In Linux, each driver fills in a structure with function pointers for "open", "read" and "write". In Zephyr, a well-known operating system for small chips, each device has a pointer to such a table.

## A fake that can do more than the real one [Core]

Now the other side: a bus on the PC. It is more than a placeholder. It can do things that you cannot order from a real one: failing at exactly the third access, or measuring minus 40 degrees.

```c file=fake-bus.h
#ifndef FAKE_BUS_H
#define FAKE_BUS_H

#include "bus.h"

enum { FAKE_REGISTERS = 256 };

/* One simulated chip with registers of one byte each, and a protocol of what
   has happened. The two bytes of the temperature are registers 0 and 1 here. */
struct fake_chip {
    uint8_t address;
    uint8_t registers[FAKE_REGISTERS];
    uint8_t pointer;                    /* the register that comes next */
    int exchanges;                      /* so many were tried */
    int fails_at;                       /* this one fails (1 is the first). 0: none */
};

/* The bus to which this chip is connected. */
struct bus fake_bus(struct fake_chip *chip);

#endif
```

```c file=fake-bus.c std=gnu17 part
#include "fake-bus.h"

static bool exchange(void *context, uint8_t address, const uint8_t *out, size_t out_size,
                     uint8_t *in, size_t in_size)
{
    struct fake_chip *chip = context;

    chip->exchanges++;
    if (address != chip->address || chip->exchanges == chip->fails_at) {
        return false;                   /* nobody acknowledges */
    }
    if (out_size > 0) {
        chip->pointer = out[0];         /* the first byte is always the register */
        for (size_t i = 1; i < out_size; i++) {
            chip->registers[chip->pointer] = out[i];
            chip->pointer++;
        }
    }
    for (size_t i = 0; i < in_size; i++) {
        in[i] = chip->registers[chip->pointer];
        chip->pointer++;
    }
    return true;
}

struct bus fake_bus(struct fake_chip *chip)
{
    return (struct bus){.exchange = exchange, .context = chip};
}
```

The test uses the same `thermometer.c` that has just run on the chip:

```c file=test-thermometer.c std=gnu17 with="thermometer.c fake-bus.c"
#include <assert.h>
#include <stdio.h>
#include "fake-bus.h"
#include "thermometer.h"

/* What does the driver make of these two bytes? */
static int tenths_of(uint8_t high, uint8_t low)
{
    struct fake_chip chip = {.address = 0x48, .registers = {high, low}};
    struct bus bus = fake_bus(&chip);
    struct thermometer t = {&bus, 0x48};
    int tenths = 0;

    assert(thermometer_read(&t, &tenths));
    return tenths;
}

static void test_failures(void)
{
    struct fake_chip chip = {.address = 0x48, .registers = {0x15, 0x80}, .fails_at = 2};
    struct bus bus = fake_bus(&chip);
    struct thermometer right = {&bus, 0x48};
    struct thermometer wrong = {&bus, 0x4F};
    int tenths = 999;

    assert(thermometer_read(&right, &tenths) && tenths == 215);
    tenths = 999;
    assert(!thermometer_read(&right, &tenths) && tenths == 999);        /* the 2nd one */
    assert(thermometer_read(&right, &tenths) && tenths == 215);
    assert(!thermometer_read(&wrong, &tenths));
}

int main(void)
{
    assert(tenths_of(0x15, 0x80) == 215);       /* 21.5 */
    assert(tenths_of(0x00, 0x00) == 0);
    assert(tenths_of(0x7F, 0xF0) == 1279);      /* 127.9, the highest */
    assert(tenths_of(0xFF, 0x80) == -5);        /* -0.5 */
    assert(tenths_of(0xD8, 0x00) == -400);      /* -40.0 */
    test_failures();
    printf("all tests passed\n");
    return 0;
}
```

```output for=test-thermometer.c
all tests passed
```

Minus 40 degrees, and an error at exactly the second access: with a real sensor, you would need a deep freezer, and somebody who cuts the cable at the right moment. And one thing can be checked here that is otherwise often forgotten: after a failure, `tenths` still has its old value. The driver has not written any nonsense into it.

What a fake cannot do is tell you whether you have understood the manual correctly. If you believe that the upper byte comes second, you build this into the driver *and* into the fake, and the test passes. So each driver also needs one test with the real chip, or at least an emulator, as at the beginning.

::: mistake The border that lets the hardware through
**What you see:** there is a layer, but with the next sensor, the application has to be changed all the same.

**Why:** the border speaks the language of the hardware:

```c
/* BROKEN - do not copy */
uint16_t sensor_read_register_0(void);      /* in sixteenths, shifted by 4 */
void led_write_gpioa_bit5(int value);
```

**How to avoid it:** write the border from *above*. Ask: "what does the application want to say?" It wants to say "the temperature in tenths, please" and "lamp on". So the functions are called `bool temperature_read(int *tenths)` and `void lamp(bool on)`. A good test: could you fill in the same border with a completely different sensor, for example an analog one? If the names or the units prevent it, the hardware is shining through.
:::

::: mistake A layer that only passes on
**What you see:** `app_set_led` calls `device_set_led`, which calls `hal_set_led`, which calls `driver_set_led`, which writes to a register. Nobody finds anything.

**Why:** somebody has learned that layers are good, and so five must be better than two. But each layer must *translate* something: a unit, a protocol, a chip. If a function only calls another one with the same parameters, it explains nothing, and hides nothing.

**How to avoid it:** introduce a border when there is a second user or a second implementation. The test on the PC counts as one. That is why for most small devices, two or three layers are enough.
:::

## News that goes upwards [Core]

Calls go downwards. But what if something happens *below*, and somebody above must know about it? The button driver notices a press. It must not call `thermostat_warmer()`, because then it could be used only in a thermostat.

There are two ways out, and you know both:

1. **Being asked.** The upper layer asks: `button_update` returns `BUTTON_PRESSED`. This is the simplest way, and it fits well into a super loop.
2. **A callback.** The upper layer passes on a function *beforehand*. The driver only knows: "in this case, I call what I was given."

```c file=callback.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

/* ---- the driver: knows nothing about thermostats ---- */

struct button {
    bool down;
    void (*on_press)(void *context);
    void *context;
};

static void button_update(struct button *b, bool level)
{
    if (level && !b->down && b->on_press != NULL) {
        b->on_press(b->context);
    }
    b->down = level;
}

/* ---- the application: knows the driver ---- */

struct thermostat {
    int target;                                 /* in tenths */
};

static void warmer(void *context)
{
    struct thermostat *t = context;

    t->target += 5;
    printf("target %d.%d\n", t->target / 10, t->target % 10);
}

int main(void)
{
    struct thermostat kitchen = {.target = 200};
    struct button b = {.on_press = warmer, .context = &kitchen};

    for (const char *level = "0011100110"; *level != '\0'; level++) {
        button_update(&b, *level == '1');
    }
    return 0;
}
```

```output for=callback.c
target 20.5
target 21.0
```

The arrow of *knowledge* still points downwards: the application includes the header of the driver, and not the other way round. Only the *call* goes up, and to an address that the driver does not understand.

One question belongs into the comment of every callback: **from where is it called?** If it comes out of an interrupt handler, all rules for handlers hold for the function above as well: short, no waiting, protect shared data. This is a frequent trap with vendor libraries. In one of them, a function with the name `HAL_UART_RxCpltCallback` is called when characters have been received ("reception complete"). It looks like a normal function, but it runs in the interrupt.

::: in-firmware The HAL of the chip maker
Nearly every maker delivers a finished HAL with the chip. You can begin at once, and the difficult parts, such as the clock tree or USB, have been tried by many people. The price: it is large, it can do more than you need, and it is made for the chips of *this* maker only. A program that calls `HAL_I2C_Master_Transmit` everywhere is tied to them.

So the usual form is: use the vendor's HAL, but only *below* your own border. `chip-bus.c` then contains the call of the HAL in place of our `i2c_write`. If you change the maker, you write this one file anew. (It has about 20 lines.)
:::

::: wondering
**How large should an interface be?** As small as possible. `struct bus` has one function. So a fake is written in ten minutes. If yours has 25 functions, nobody will ever write a second implementation.

**Do the function pointers cost too much?** An indirect call costs a few cycles more, and the compiler cannot insert the function directly. For a bus that needs 25 microseconds per byte, you cannot even measure this. For setting a pin 100,000 times per second, take the other ways.

**Where do I put `struct bus chip_bus`: into flash or RAM?** With `const`, into the flash. This also has the advantage that no wrong pointer elsewhere in the program can damage the function pointers.
:::

## Initialised, used, closed [Deeper]

Many drivers have a state: configured or not, busy or not. Two patterns have proved themselves:

**The caller brings the memory.** `struct uart port; uart_start(&port, 115200);`. No `malloc`, any number of them, and in the map file you see what they cost. The disadvantage: the members are visible in the header, and somebody will use them. A comment "only for the driver" helps a little.

**An incomplete type.** The header only says `struct uart;`, and `struct uart *uart_open(int number);`. The members are hidden in the `.c` file, where there is also a small array for the two or three that the chip has. You know this from [Hiding the details](08-08-hiding-the-details.md). It is the cleanest form, and it needs no `malloc` either.

And what about errors? `bool` is enough as long as the caller has only one answer ("no thermometer"). If it wants to react differently, for example trying again after "busy", but not after "wrong address", return an `enum`. The rule from [Errno and reporting errors](09-15-errno-and-reporting-errors.md) holds here as well: the *lowest* layer that knows what to do deals with it. All others pass it on.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-07/`.

::: exercise 1 Two implementations
What does this program print?

```c file=ex1.c std=gnu17
#include <stdio.h>

struct output {
    void (*put)(void *context, char c);
    void *context;
};

static void put_plain(void *context, char c)
{
    (void)context;
    putchar(c);
}

static void put_counted(void *context, char c)
{
    int *count = context;

    (*count)++;
    putchar(*count % 2 == 0 ? '.' : c);
}

static void write_text(const struct output *o, const char *text)
{
    for (; *text != '\0'; text++) {
        o->put(o->context, *text);
    }
}

int main(void)
{
    int a = 0;
    int b = 1;
    struct output outputs[] = {{put_plain, NULL}, {put_counted, &a}, {put_counted, &b}};

    for (int i = 0; i < 3; i++) {
        write_text(&outputs[i], "abc");
        putchar(' ');
    }
    printf("%d %d\n", a, b);
    return 0;
}
```

Then add an implementation that writes everything twice, without changing `write_text`.

::: hint
The second and the third one use the same function, but different counters.
:::

::: solution
```output for=ex1.c
abc a.c .b. 3 4
```

`static void put_twice(void *context, char c) { (void)context; putchar(c); putchar(c); }`, and `{put_twice, NULL}` in the array. This is the point of the whole thing: `write_text` was finished before anybody had thought of `put_twice`.
:::
:::

::: exercise 2 A clock that one can set
A lamp should go off 5 seconds after the last movement. The module must not know where the time comes from. Complete `lamp_is_on` and `lamp_movement`. They ask the clock through the interface.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct clock {
    uint32_t (*now)(void *context);             /* in ms */
    void *context;
};

struct lamp {
    const struct clock *clock;
    bool ever;                                  /* was there any movement? */
    uint32_t last;
};

enum { ON_MS = 5000 };

static void lamp_movement(struct lamp *l)
{
    (void)l;                                    /* TODO */
}

static bool lamp_is_on(const struct lamp *l)
{
    (void)l;                                    /* TODO */
    return false;
}

static uint32_t fake_now(void *context)
{
    return *(uint32_t *)context;
}

int main(void)
{
    uint32_t time = 0u - 2000;                  /* overflows soon */
    const struct clock clock = {fake_now, &time};
    struct lamp lamp = {.clock = &clock};

    printf("%d", lamp_is_on(&lamp));
    lamp_movement(&lamp);
    for (int i = 0; i < 8; i++) {
        printf("%d", lamp_is_on(&lamp));
        time += 1000;
    }
    printf("\n");
    (void)ON_MS;
    return 0;
}
```

::: hint
`l->clock->now(l->clock->context)` is the present time.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct clock {
    uint32_t (*now)(void *context);             /* in ms */
    void *context;
};

struct lamp {
    const struct clock *clock;
    bool ever;                                  /* was there any movement? */
    uint32_t last;
};

enum { ON_MS = 5000 };

static uint32_t now(const struct lamp *l)
{
    return l->clock->now(l->clock->context);
}

static void lamp_movement(struct lamp *l)
{
    l->ever = true;
    l->last = now(l);
}

static bool lamp_is_on(const struct lamp *l)
{
    return l->ever && now(l) - l->last < ON_MS;
}

static uint32_t fake_now(void *context)
{
    return *(uint32_t *)context;
}

int main(void)
{
    uint32_t time = 0u - 2000;                  /* overflows soon */
    const struct clock clock = {fake_now, &time};
    struct lamp lamp = {.clock = &clock};

    printf("%d", lamp_is_on(&lamp));
    lamp_movement(&lamp);
    for (int i = 0; i < 8; i++) {
        printf("%d", lamp_is_on(&lamp));
        time += 1000;
    }
    printf("\n");
    return 0;
}
```

```output for=ex2.c
011111000
```

The test runs through eight seconds in no time, and even across the overflow. Time is hardware, too: whoever calls `board_ms` in the middle of a module has tied it to the board.
:::
:::

::: exercise 3 The unit that leaks out
The old thermometer of a device is replaced by a new one, and suddenly it is always "too cold". The application compares with 200 tenths. The new sensor counts in eighths of a degree, and somebody has simply passed on its number. Repair the layer, and not the application: `main` must stay as it is.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

/* The border: temperature in tenths of a degree. */
struct sensor {
    bool (*read)(int *tenths);
};

static bool old_read(int *tenths)
{
    int raw = 215;                              /* counts in tenths by itself */

    *tenths = raw;
    return true;
}

static bool new_read(int *tenths)
{
    int raw = 172;                              /* counts in eighths of a degree */

    *tenths = raw;
    return true;
}

int main(void)
{
    static const struct sensor sensors[] = {{old_read}, {new_read}};

    for (int i = 0; i < 2; i++) {
        int t = 0;

        if (sensors[i].read(&t)) {
            printf("%d.%d %s\n", t / 10, t % 10, t < 200 ? "too cold" : "warm enough");
        }
    }
    return 0;
}
```

::: hint
Eighths to tenths: times 10, divided by 8. In which order?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

/* The border: temperature in tenths of a degree. */
struct sensor {
    bool (*read)(int *tenths);
};

static bool old_read(int *tenths)
{
    int raw = 215;                              /* counts in tenths by itself */

    *tenths = raw;
    return true;
}

static bool new_read(int *tenths)
{
    int raw = 172;                              /* counts in eighths of a degree */

    *tenths = raw * 10 / 8;
    return true;
}

int main(void)
{
    static const struct sensor sensors[] = {{old_read}, {new_read}};

    for (int i = 0; i < 2; i++) {
        int t = 0;

        if (sensors[i].read(&t)) {
            printf("%d.%d %s\n", t / 10, t % 10, t < 200 ? "too cold" : "warm enough");
        }
    }
    return 0;
}
```

```output for=ex3.c
21.5 warm enough
21.5 warm enough
```

First multiply, then divide. `raw / 8 * 10` would give 210. The unit is part of the border, just as the type is. That is why it is in the *name* of the parameter here, `tenths`, and not only in a comment.
:::
:::

::: exercise 4 Who skips a layer?
Write `ex4.c`, which checks the structure of a project. Standard input contains lines of two kinds:

- `layer N NAME`: the file NAME belongs to layer N. 1 is the lowest one (registers).
- `uses A B`: the file A includes something from B.

For each `uses` line, there is a verdict: `A uses B: ok` if B is in the same layer or exactly one below. `A uses B: upwards` if B is in a higher layer. `A uses B: skips N` if N layers are skipped (at least 1). At the end: `N problems`. The exit status is 1 if there are any, otherwise 0.

`layer` lines may also come after the `uses` lines that need them. So first read everything. N is from 1 to 9, names have at most 15 characters, at most 50 files and 200 `uses` lines. A wrong line, too many, or a file with two `layer` lines: `line N: wrong` on stderr and exit status 2. A name in `uses` that has no layer: `unknown: NAME` on stderr and 2 (the program ends at the first one).

For the lines `layer 3 app.c`, `layer 2 i2c.c`, `layer 1 registers.h`, `uses app.c i2c.c` and `uses app.c registers.h`:

```text
app.c uses i2c.c: ok
app.c uses registers.h: skips 1
1 problems
```

::: hint
Store the `uses` lines in an array, and judge them only at the end.
:::

::: solution
```c file=ex4.c std=gnu17 input="layer 4 app.c\nlayer 3 thermometer.c\nlayer 2 i2c.c\nuses app.c thermometer.c\nuses thermometer.c i2c.c\nuses app.c registers.h\nuses i2c.c app.c\nlayer 1 registers.h\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { FILES = 50, USES = 200, NAME = 16 };

struct file {
    char name[NAME];
    int layer;
};

struct use {
    char who[NAME];
    char what[NAME];
};

/* 0 if there is no such file. */
static int layer_of(const struct file *files, int count, const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(files[i].name, name) == 0) {
            return files[i].layer;
        }
    }
    return 0;
}

int main(void)
{
    static struct file files[FILES];
    static struct use uses[USES];
    char line[100];
    int file_count = 0;
    int use_count = 0;
    int number = 0;
    int problems = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct file f = {0};
        struct use u = {0};
        char rest[2] = "";

        number++;
        if (sscanf(line, "layer %d %15s %1s", &f.layer, f.name, rest) == 2 && f.layer >= 1
            && f.layer <= 9 && file_count < FILES && layer_of(files, file_count, f.name) == 0) {
            files[file_count] = f;
            file_count++;
        } else if (sscanf(line, "uses %15s %15s %1s", u.who, u.what, rest) == 2
                   && use_count < USES) {
            uses[use_count] = u;
            use_count++;
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    for (int i = 0; i < use_count; i++) {
        int from = layer_of(files, file_count, uses[i].who);
        int to = layer_of(files, file_count, uses[i].what);

        if (from == 0 || to == 0) {
            fprintf(stderr, "unknown: %s\n", from == 0 ? uses[i].who : uses[i].what);
            return 2;
        }
        printf("%s uses %s: ", uses[i].who, uses[i].what);
        if (to > from) {
            printf("upwards\n");
            problems++;
        } else if (from - to > 1) {
            printf("skips %d\n", from - to - 1);
            problems++;
        } else {
            printf("ok\n");
        }
    }
    printf("%d problems\n", problems);
    return problems > 0;
}
```

```output for=ex4.c stream=stdout
app.c uses thermometer.c: ok
thermometer.c uses i2c.c: ok
app.c uses registers.h: skips 2
i2c.c uses app.c: upwards
2 problems
```

```output for=ex4.c stream=stdout input="layer 2 a\nlayer 1 b\nuses a b\n" exit=0
a uses b: ok
0 problems
```

```output for=ex4.c stream=stderr input="layer 2 a\nuses a c\n" exit=2
unknown: c
```

```output for=ex4.c stream=stderr input="layer 0 a\n" exit=2
line 1: wrong
```

With `grep '#include "'` and a little `sed`, you get the `uses` lines out of a real project. If such a check runs at every build, no layer gets a hole any more without anybody noticing.
:::
:::

::: challenge 5 A memory behind the border
Write a driver for the EEPROM from [I2C](17-11-i2c.md) that uses only a `struct bus`, and a fake chip on the PC that behaves like the real one, with its special habit. (`bus.h` from this chapter may be used, but `fake-bus.c` does not have the habit.)

- The chip has the address `0x50`, and 256 bytes, all `FF` at the beginning. Writing: the place, then the data. Reading: the place, then read any number.
- **The habit:** it has pages of 8 bytes. If one write goes beyond the end of a page, the chip continues at the *beginning of the same page*, and overwrites what is there.
- Your driver has the functions `bool eeprom_write(const struct bus *bus, unsigned int place, const uint8_t *data, size_t size)` and `eeprom_read` with the same form. It must work for every place and size, so it divides a write into several. If `place + size` is more than 256: `false`, without any access.

The program reads commands from standard input: `write PLACE TEXT` and `read PLACE COUNT`. After a write, print `ok, N transfers`, where N is how many times the bus was used for it. After a read, print the bytes, with `.` for each one that is not a printable character. If the driver returns `false`: `failed`.

(The real chip needs a pause after each write. Leave this out here. It is discussed in the solution.)

PLACE from 0 to 1000, COUNT from 1 to 256, TEXT at most 40 characters without spaces. A wrong line: `line N: wrong` on stderr and exit status 2.

::: hint
The room up to the end of the page: `8 - place % 8`. In each round of the loop, write the smaller of this and what is left.
:::

::: hint
Test your fake first, without the driver: a single transfer with 10 bytes from place 6 on must damage the beginning of the page. Otherwise, your fake is kinder than the real chip.
:::

::: solution
```c file=ex5.c std=gnu17 input="write 6 HELLO-WORLD\nread 0 20\nwrite 8 12345678\nread 4 16\nwrite 250 TOOLONG\nread 255 1\n"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "bus.h"

enum { ADDRESS = 0x50, SIZE = 256, PAGE = 8 };

/* ---- the driver ---- */

static bool eeprom_write(const struct bus *bus, unsigned int place, const uint8_t *data,
                         size_t size)
{
    if (place > SIZE || size > SIZE - place) {
        return false;
    }
    while (size > 0) {
        uint8_t message[1 + PAGE] = {(uint8_t)place};
        size_t part = PAGE - place % PAGE;

        if (part > size) {
            part = size;
        }
        memcpy(message + 1, data, part);
        if (!bus->exchange(bus->context, ADDRESS, message, 1 + part, NULL, 0)) {
            return false;
        }
        place += (unsigned int)part;
        data += part;
        size -= part;
    }
    return true;
}

static bool eeprom_read(const struct bus *bus, unsigned int place, uint8_t *data, size_t size)
{
    const uint8_t from = (uint8_t)place;

    if (place > SIZE || size > SIZE - place) {
        return false;
    }
    return bus->exchange(bus->context, ADDRESS, &from, 1, data, size);
}

/* ---- the fake chip ---- */

struct fake_eeprom {
    uint8_t memory[SIZE];
    uint8_t place;
    int transfers;
};

static bool exchange(void *context, uint8_t address, const uint8_t *out, size_t out_size,
                     uint8_t *in, size_t in_size)
{
    struct fake_eeprom *e = context;

    e->transfers++;
    if (address != ADDRESS) {
        return false;
    }
    if (out_size > 0) {
        e->place = out[0];
    }
    for (size_t i = 1; i < out_size; i++) {
        e->memory[e->place] = out[i];
        /* the habit: only the place within the page goes on */
        e->place = (uint8_t)(e->place / PAGE * PAGE + (e->place + 1) % PAGE);
    }
    for (size_t i = 0; i < in_size; i++) {
        in[i] = e->memory[e->place];
        e->place++;
    }
    return true;
}

/* ---- the commands ---- */

int main(void)
{
    struct fake_eeprom chip = {0};
    const struct bus bus = {exchange, &chip};
    char line[100];
    int number = 0;

    memset(chip.memory, 0xFF, sizeof chip.memory);
    while (fgets(line, sizeof line, stdin) != NULL) {
        char text[42] = "";
        char rest[2] = "";
        uint8_t data[SIZE] = {0};
        unsigned int place = 0;
        unsigned int count = 0;

        number++;
        if (sscanf(line, "write %u %41s %1s", &place, text, rest) == 2 && place <= 1000
            && strlen(text) <= 40) {
            int before = chip.transfers;

            if (eeprom_write(&bus, place, (const uint8_t *)text, strlen(text))) {
                printf("ok, %d transfers\n", chip.transfers - before);
            } else {
                printf("failed\n");
            }
        } else if (sscanf(line, "read %u %u %1s", &place, &count, rest) == 2 && place <= 1000
                   && count >= 1 && count <= SIZE) {
            if (!eeprom_read(&bus, place, data, count)) {
                printf("failed\n");
                continue;
            }
            for (unsigned int i = 0; i < count; i++) {
                putchar(isprint(data[i]) ? data[i] : '.');
            }
            putchar('\n');
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
ok, 3 transfers
......HELLO-WORLD...
ok, 1 transfers
..HE12345678D...
failed
.
```

```output for=ex5.c stream=stderr input="read 0 0\n" exit=2
line 1: wrong
```

11 characters from place 6 on need three transfers: 2 up to the end of the page, then 8, then 1. The real chip also needs a pause after each write, up to 5 milliseconds. Where does it belong? Into the driver, because it is a property of *this* chip. For it, the driver needs a clock, and it should get this one as an interface, too, as in exercise 2.
:::
:::

## Quiz [Core]

```quiz
Q: A thermometer driver for an external chip includes the header with the registers of your microcontroller. What is wrong?
- [ ] nothing, it needs the hardware :: It needs a bus. Which registers belong to it is not its business.
- [x] It skips a layer, and works only on this one microcontroller :: Yes. It should be given a bus.
- [ ] The header must be included last :: The order does not change anything about it.
why: Look at the `#include` lines, and you see the layers.

Q: Two sensors of the same kind are on two different buses. Which kind of border fits?
- [ ] `#ifdef` :: There, only one version is compiled.
- [ ] two files with the same functions, chosen while linking :: There can be only one of them in the program.
- [x] a structure with function pointers and a context :: Yes. Then there can be any number of them.
why: Several at the same time are possible only while running.

Q: What is the `context` in `struct bus` for?
- [x] So that the function knows which bus is meant, without the driver having to understand it :: Yes. The driver only passes it on.
- [ ] It contains the address of the sensor :: This is an extra parameter.
- [ ] It makes the call faster :: It costs a register.
why: One function, many objects.

Q: All tests with the fake are green, but the real sensor delivers nonsense. What is the most probable reason?
- [ ] The compiler for the chip has a mistake :: This is very rare.
- [x] Driver and fake contain the same wrong idea about the manual :: Yes. Both were written by the same person.
- [ ] Fakes are useless :: They have proved everything else.
why: Test each driver once with the real chip.

Q: A button driver should report a press to the application. What does it do?
- [ ] It includes `app.h`, and calls `app_warmer()` :: Then it is of no use in any other device.
- [ ] It writes into a global variable of the application :: This is the same dependency, only better hidden.
- [x] It calls a function that it was given before, or it waits to be asked :: Yes.
why: Knowledge points downwards, news goes up.
```

::: summary
- Each layer has its own language and translates. Calls go down, and nobody skips a layer.
- Write the border from above: small, with units that the application understands.
- Swapping: `#ifdef` for tiny things, linking for the board, function pointers with context for several of one kind.
- A fake can fail at will, and deliver every value. But it shares your mistakes about the manual.
- News upwards: be asked, or call a callback. Say whether it comes from an interrupt.
- Put the HAL of the maker below your own border.

| Question about a file | Good answer |
|---|---|
| which `#include` lines? | only its own layer and the one below |
| can it run on the PC? | everything that does not touch registers |
| what does it translate? | one unit, one protocol, or one chip |
:::

Layers are rules for people. The compiler does not enforce them, and a stray pointer does not keep to them anyway. But the core can do something of this kind itself: it can forbid a part of the program to touch certain registers. How this works, and why there are two stack pointers, is explained in [Privilege and two stacks](18-08-privilege-and-two-stacks.md).
