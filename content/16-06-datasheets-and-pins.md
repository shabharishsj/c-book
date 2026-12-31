# Datasheets and pins

You have built your first own circuit. A button hangs on a pin of the chip, and your program switches on a lamp as long as the button is pressed. The code is simple, and in the simulation, it was right.

On the table, something strange happens. The lamp flickers, although nobody is touching the button. If your hand comes near the wire, it flickers more. If you touch the table, it stays on. In the evening, when the ceiling light is on, it behaves differently from the morning.

The chip is right. The button, too, is right. And the program does exactly what it says. Only one thing is missing: a tiny resistor. One can solder it onto the board, for less than a cent. Or one can switch on the one that is already built into the chip, with a single line in the program. But one has to know about it. In the documents for the chip, it is on one of 1100 pages.

This chapter is about how to find this page, how to read a drawing of a circuit, and what a pin can do besides 0 and 1. You need no soldering iron for it. The programs simulate the electricity.

::: goals
- Know which document answers which question
- Find your way in a manual with 1000 pages
- Read simple circuit drawings with buttons and LEDs
- Say what pull-up, pull-down and open-drain are, and when one needs them
- Give a pin another function, and avoid conflicts
:::

## Three documents [Core]

For each chip, there are at least three documents. Many beginners look for a register in the data sheet, or for a current in the reference manual, and find nothing:

| Document | Pages | Answers questions such as |
|---|---|---|
| **data sheet** (*datasheet*) | about 100 | How many pins? Which pin can do what? How much current is permitted? |
| **reference manual** | about 1000 | Which registers does the timer have? What does bit 7 mean? |
| **errata sheet** | about 20 | What does not work as in the manual? |

In addition, there is the manual of the core from Arm (interrupts, SysTick, instructions), and for a board, the *user manual* with the **schematic**, the drawing of the circuit.

So: *electricity and pins* are in the data sheet, *registers* in the reference manual.

### How to read 1000 pages

Not at all. One looks things up, like in a dictionary. This order has proven itself:

1. **Search for the chapter of the peripheral**, for example "GPIO". The table of contents is enough.
2. **Read the first two pages of it**, the *functional description*. There, it says in words what the thing can do.
3. **Look for a section such as "Procedure" or "Configuration"**: numbered steps in the right order. This is the most valuable half page of the whole chapter.
4. **Only then go to the register tables** at the end of the chapter, and look up the bits from the steps.
5. **Look into the errata sheet**, whether the name of the peripheral occurs there.

Three words in such texts have an exact meaning. *Must* or *shall*: otherwise, it does not work. *Should*: it is better this way. *Typical* (typ.): most copies are like this, but nobody guarantees it. In a table with the columns *min*, *typ* and *max*, a careful developer only calculates with min and max.

```flow alt="Do you ask about electricity or about bits? Current, voltage, pins: data sheet. A register or a sequence of steps: reference manual. Something behaves differently from the manual: errata sheet. What hangs on the pin: schematic of the board."
Is it about the board? -yes-> the schematic of the board
Is it about the board? -no-> Is it about voltage, current or pins? -yes-> the data sheet
Is it about voltage, current or pins? -no-> Is it about registers? -yes-> the reference manual
Is it about registers? -no-> the errata sheet, and then the forum of the maker
```

::: tip Search with the names of the registers
The search function of the PDF program is your best tool. Do not search for "blink", but for the names from the header: `GPIOx_ODR`. And make bookmarks for the memory map, the table with the pin functions, and the clock tree. You will need these three pages every day.
:::

## Reading a circuit drawing [Core]

A schematic does not show where the parts lie, but what is connected with what. Lines are wires. A dot where two lines meet means: connected. These are the most important signs:

| Sign | Meaning |
|---|---|
| `VCC`, `3V3` | the supply voltage, here 3.3 volts |
| `GND` | ground, 0 volts. All `GND` signs are connected with each other |
| `R1  330` | a resistor. It limits the current. Its size is given in *ohms*: here 330. `10k` means 10,000 |
| `D1` | a diode, often an LED. It lets the current pass in only one direction |
| `C1  100n` | a capacitor, a tiny storage for electricity. It smooths the voltage |
| `S1` | a switch or a button |
| `PA5` | a name on a wire. Everywhere with the same name, there is the same wire |

An LED on a pin can be connected in two ways:

```
way A (on with 1)                 way B (on with 0)

PA5 ----[ R1 330 ]----|>|---- GND        3V3 ----[ R1 330 ]----|>|---- PA5
                       D1                                       D1
```

Current flows from the higher voltage to the lower one. In way A, it flows if the pin has 3.3 volts, so with a 1. In way B, the LED hangs between 3.3 volts and the pin. If the pin has 3.3 volts as well, there is no difference, and nothing flows. Only with a 0 does the LED go on. This is called **active low**, and it is very common.

So before you write `LEDS |= ...`, look at the drawing. A program for way A switches way B exactly the wrong way round.

**Why the resistor?** Voltage is measured in volts (V), current in amperes (A), and *milli* means a thousandth: 4 mA are 0.004 A. For a resistor, there is a simple rule, *Ohm's law*: resistance = voltage / current.

An LED hardly limits the current itself. Without a resistor, too much would flow, and the LED or the pin would be destroyed. How large must it be? A red LED always takes about 2 volts for itself. (This number is in the data sheet of the LED, as *forward voltage*.) So of the 3.3 volts, 1.3 are left for the resistor. If 4 milliamperes are to flow: 1.3 V / 0.004 A = 325 ohms. Resistors only exist in certain sizes. The next larger one is 330.

(A pin of a usual chip can deliver at most 20 to 25 milliamperes. This number is in the data sheet, under *absolute maximum ratings*. These are limits beyond which the chip can be damaged. So stay well below them.)

::: mental-model Water in pipes
Voltage is the pressure in the pipe, current the amount of water that flows. `VCC` is the water tower on the hill, `GND` the river at the bottom. A resistor is a narrow place. A pin set to 1 is connected with the tower, and a pin set to 0 with the river.

**Where this breaks down:** if a pipe is open at the end, water runs out. With an open wire, nothing flows out. Its voltage is simply undefined. And this is exactly the problem of our button.
:::

## The pin that hangs in the air [Core]

Here is the circuit with the ghost:

```
PA0 ------ S1 ------ GND
```

If the button is pressed, the pin is connected with ground: the program reads 0. And if it is *not* pressed? Then the pin is connected with nothing. It "floats". An input needs practically no current, so even the smallest influence from outside is enough to change the voltage of the wire: a hand, a mobile phone, the electric cable in the wall. The pin then reads 0 or 1, as it likes.

The remedy is one resistor between the pin and 3.3 volts:

```
3V3 ----[ R 10k ]----+---- PA0
                     |
                     S1
                     |
                    GND
```

Without pressing, the resistor pulls the pin gently up to 3.3 volts, so to 1. It is called a **pull-up**. If one presses the button, the pin is connected *directly* with ground, and this is much stronger than the resistor. So the pin is 0. Through the resistor, a tiny current then flows: 3.3 V / 10,000 ohms = 0.33 milliamperes.

The opposite exists as well: a **pull-down** pulls to ground, and the button hangs on 3.3 volts.

Because nearly everybody needs this, the resistors are already built into most chips. One switches them on with a few bits, usually in a register for each pin. In the program below, the simulated chip has this register. Bits 0 and 1 belong to pin 0, bits 2 and 3 to pin 1, and so on: 00 nothing, 01 pull-up, 10 pull-down.

```c file=pins.h
#ifndef PINS_H
#define PINS_H

#include <stdbool.h>
#include <stdint.h>

/* A simulated port with 8 pins. */
struct port {
    uint32_t mode;              /* 2 bits per pin: 0 input, 1 output, 2 function */
    uint32_t out;               /* 1 bit per pin */
    uint32_t open_drain;        /* 1 bit per pin: 1 only pulls down */
    uint32_t pull;              /* 2 bits per pin: 0 none, 1 up, 2 down */
};

enum { PULL_NONE = 0, PULL_UP = 1, PULL_DOWN = 2 };
enum { MODE_INPUT = 0, MODE_OUTPUT = 1, MODE_FUNCTION = 2 };

/* What presses on the wire from outside. */
enum outside { NOTHING, TO_GROUND, TO_SUPPLY };

/* reg with a new number in the 2 bits of this pin. */
uint32_t with_pin(uint32_t reg, int pin, uint32_t value);

/* What the program reads at a pin. If nobody determines it, the result is
   as random as in reality: noise decides. */
int read_pin(const struct port *p, int pin, enum outside o);

#endif
```

```c file=pins.c std=gnu17 part hidden
#include "pins.h"

uint32_t with_pin(uint32_t reg, int pin, uint32_t value)
{
    return (reg & ~(3u << (pin * 2))) | (value & 3u) << (pin * 2);
}

/* A small generator: the ghost in the wire. */
static int noise(void)
{
    static uint32_t state = 12345;

    state = state * 1103515245u + 12345u;
    return state >> 16 & 1;
}

int read_pin(const struct port *p, int pin, enum outside o)
{
    if ((p->mode >> (pin * 2) & 3u) == MODE_OUTPUT) {
        bool high = p->out >> pin & 1u;

        if (!high) {
            return 0;
        }
        if ((p->open_drain >> pin & 1u) == 0) {
            return 1;
        }
    }
    if (o != NOTHING) {
        return o == TO_SUPPLY;
    }
    switch (p->pull >> (pin * 2) & 3u) {
    case PULL_UP:
        return 1;
    case PULL_DOWN:
        return 0;
    default:
        return noise();
    }
}
```

```c file=ghost.c std=gnu17 with="pins.c"
#include <stdio.h>
#include "pins.h"

static void watch(const struct port *p, const char *title, enum outside button)
{
    printf("%-22s", title);
    for (int i = 0; i < 20; i++) {
        printf("%d", read_pin(p, 0, button));
    }
    printf("\n");
}

int main(void)
{
    struct port a = {0};                /* pin 0: input */

    watch(&a, "no pull, released", NOTHING);
    watch(&a, "no pull, pressed", TO_GROUND);
    a.pull = with_pin(a.pull, 0, PULL_UP);
    watch(&a, "pull-up, released", NOTHING);
    watch(&a, "pull-up, pressed", TO_GROUND);
    return 0;
}
```

```output for=ghost.c
no pull, released     00101110010101101010
no pull, pressed      00000000000000000000
pull-up, released     11111111111111111111
pull-up, pressed      00000000000000000000
```

The first line is the ghost. With the pull-up, it has gone.

Notice the last two lines: released is **1**, and pressed is **0**. So here, too, *active low*. For a program that asks `if (button)`, this is the wrong way round. So hide this fact in one single place:

```c
/* PORT_IN: a register with the state of all pins. BUTTON: the mask of ours */
static bool button_pressed(void)
{
    return (PORT_IN & BUTTON) == 0;     /* active low: S1 pulls to ground */
}
```

```quiz
Q: A button connects the pin with 3.3 volts when it is pressed. Which resistor do you switch on?
- [ ] the pull-up :: Then the pin would be 1 in both cases.
- [x] the pull-down :: Yes. Released, it pulls to 0, and pressed, the button wins with 1.
- [ ] none :: Then the pin floats when the button is released.
why: The resistor pulls to the side to which the button does *not* connect.
```

## Outputs that only pull down [Core]

A normal output is called **push-pull**: with a 1, it pushes the wire to 3.3 volts, and with a 0, it pulls it to ground. In both cases, strongly.

What happens if one connects *two* such outputs with the same wire, and one of them says 1 and the other one 0? Then there is a direct connection from 3.3 volts to ground, through both chips. This is a short circuit. In the worst case, both pins are dead.

But sometimes, several devices should share one wire. For this, there is the second kind, **open-drain**: such an output can only pull down. With a 0, it pulls to ground. With a 1, it simply *lets go*. So that the wire then becomes 1, there must be a pull-up somewhere.

```
3V3 ----[ 4.7k ]----+-----------+-----------+---- wire
                    |           |           |
                  chip A      chip B      chip C
              (open-drain)  (open-drain)  (open-drain)
```

If all let go, the wire is 1. If even a single one pulls, it is 0. Nobody can harm anybody. So the wire is only 1 if the first *and* the second *and* the third say 1. Therefore it is called *wired AND*. In the following simulation, the pull-up is the one that is built into chip A. What chip B does arrives at A from outside:

```c file=wire.c std=gnu17 with="pins.c"
#include <stdio.h>
#include "pins.h"

int main(void)
{
    /* two chips with open-drain at the same wire */
    struct port a = {.mode = MODE_OUTPUT, .open_drain = 1, .pull = PULL_UP};
    struct port b = {.mode = MODE_OUTPUT, .open_drain = 1};

    printf("A B | wire\n");
    for (uint32_t i = 0; i < 4; i++) {
        a.out = i >> 1;
        b.out = i & 1;
        /* b pulls from outside, seen from a */
        printf("%u %u | %d\n", (unsigned)a.out, (unsigned)b.out,
               read_pin(&a, 0, b.out == 0 ? TO_GROUND : NOTHING));
    }
    return 0;
}
```

```output for=wire.c
A B | wire
0 0 | 0
0 1 | 0
1 0 | 0
1 1 | 1
```

The connection I²C, with which one talks to sensors, works exactly like this. Each device can pull the wire, also in order to say "wait, I am not ready yet". If the pull-up is forgotten, the wire never becomes 1, and nothing works. This is the most frequent mistake with I²C.

::: mistake Two outputs on one wire
**What you see:** the chip gets hot. Or a pin has worked for a week, and is now always 0.

**Why:** two push-pull outputs were connected with each other. Often, this does not happen in the drawing, but in the program: a pin that is connected with the output of a sensor was set up as an *output* by mistake.

**How to avoid it:** first look into the schematic who drives a wire. At the start of the program, all pins are inputs, and this is safe. Make a pin an output only if you are sure. On test boards, a resistor of some hundred ohms in the wire protects against the worst.
:::

## One pin, many functions [Core]

A chip has perhaps 48 pins, but peripherals for 100. So most pins can do several things. Which ones they are is in a table in the data sheet. A part of it could look like this. (UART is the serial port, TX its output for sending and RX its input for receiving. You need not know the others yet. They come in Part 17.)

| Pin | after reset | function 1 | function 2 | function 3 |
|---|---|---|---|---|
| PA0 | input | TIMER2 channel 1 | UART2 CTS | ADC input 0 |
| PA2 | input | TIMER2 channel 3 | UART2 TX | ADC input 2 |
| PA3 | input | TIMER2 channel 4 | UART2 RX | ADC input 3 |
| PA5 | input | SPI1 clock | TIMER2 channel 1 | ADC input 5 |
| PA9 | input | TIMER1 channel 2 | UART1 TX | I²C1 clock |

This is called **alternate function**. If a pin should belong to a serial port, one has to do three things:

1. Set the mode of the pin to "function", and not to "output". (Otherwise, your OUT register goes on driving it.)
2. Choose the number of the function in another register. For UART2 TX at PA2, this is 2. (Our small simulation has no such register.)
3. Switch on the clocks of *both*: that of the port, and that of the serial port.

A serial port that "sends" and whose data never reaches the pin nearly always suffers from one of these three points.

When planning a board, this table is a puzzle. UART2 needs PA2 and PA3. But if you also need channel 3 of TIMER2, it is on PA2, too. Then one of them must move to another pin, or you take a different timer. One solves this *before* the board is ordered. Exercise 5 is a small program for it.

::: under-the-hood How fast may a pin be?
Many chips have an additional setting for outputs: the *speed*, better called *steepness*. It says how quickly the voltage changes from 0 to 3.3 volts. A steeper edge permits faster signals, but it also creates disturbances like a small radio transmitter. So choose the slowest one that is enough. For an LED, this is always the lowest.
:::

::: in-firmware Before the first program for a new board
Make a table with one line for each pin: name in the schematic, direction, what hangs on it, active high or low, pull resistor, function, state at the start. It takes one hour. After that, `board.h` can be typed directly from it. And when something does not work, you look into this table, and not into five documents.
:::

::: wondering What happens to the pins while the chip is starting?
During the reset, nearly all pins are inputs without a pull resistor, so they float. If such a pin switches a motor, the motor can start for a moment. For everything dangerous, one puts a real resistor on the board that holds the wire in the safe position. A built-in one does not help here, because no program is running yet that could switch it on.
:::

## Levels, and what is a 1 [Deeper]

A pin does not see 0 and 1, but a voltage. In the data sheet, two limits stand under *input levels*:

| Name | Typical with 3.3 V | Meaning |
|---|---|---|
| V_IL max | 0.3 × VCC, so about 1.0 V | everything below is certainly a 0 |
| V_IH min | 0.7 × VCC, so about 2.3 V | everything above is certainly a 1 |

In between, there is no-man's-land: the chip may read what it likes. So a signal must go through this area quickly. If it changes slowly, for example with a capacitor at the button, the pin can jump several times between 0 and 1. Therefore, most inputs have a *Schmitt trigger*: they only change to 1 above one limit, and only back to 0 below another, lower one. This is the same idea as in your thermostat, which switches on below 19.5 and off above 20.5 degrees.

This also explains why a chip with 3.3 volts often understands a 1 from a chip with 1.8 volts badly: 1.8 is less than 2.3. For this, there are *level shifters*. And in the opposite direction, 5 volts can destroy a pin for 3.3 volts, unless the data sheet marks it as *5 V tolerant* (often with the letters `FT`).

## The small print [Expert]

- **The sum counts, too:** a pin may perhaps deliver 25 milliamperes, but all pins together only 150. Ten LEDs with 20 milliamperes each are too much, although each one alone is permitted.
- **Unused pins** should not float, because an input at half voltage needs unnecessary current. Set them up as the maker recommends, usually as outputs with 0, or in the mode for the converter (ADC).
- **Capacitors at the supply:** beside each supply pin of a chip, there should be a capacitor of 100 nanofarads, as near as possible. If a board crashes for no reason when many outputs switch at the same time, look for this first.
- **The power of a pull-up:** the built-in ones have 30 to 50 kilohms, and are too weak for fast wires. For I²C, one takes external ones with 1 to 10 kilohms.
- **Pins for the debugger** (SWDIO, SWCLK) can also be used for other purposes. If a program does this in its first line, the debugger can no longer connect. The way out: hold the reset button, connect the debugger, and only then let the chip run ("connect under reset").

## Exercises [Core]

Copy `pins.h` and `pins.c` from `code/16-06-datasheets-and-pins/`. Compile with `gcc -std=gnu17 ex1.c pins.c -o ex1`.

::: exercise 1 What does the pin say?
Which six numbers does this program print? Think for each line: who determines the wire?

```c file=ex1.c std=gnu17 with="pins.c"
#include <stdio.h>
#include "pins.h"

int main(void)
{
    struct port p = {0};

    p.pull = with_pin(p.pull, 0, PULL_DOWN);
    printf("%d\n", read_pin(&p, 0, NOTHING));
    printf("%d\n", read_pin(&p, 0, TO_SUPPLY));

    p.mode = with_pin(p.mode, 1, MODE_OUTPUT);
    p.out = 1u << 1;
    printf("%d\n", read_pin(&p, 1, NOTHING));

    p.open_drain = 1u << 1;
    p.pull = with_pin(p.pull, 1, PULL_UP);
    printf("%d\n", read_pin(&p, 1, NOTHING));
    printf("%d\n", read_pin(&p, 1, TO_GROUND));
    p.out = 0;
    printf("%d\n", read_pin(&p, 1, NOTHING));
    return 0;
}
```

::: hint
An open-drain output with a 1 does nothing at all. Then the pull resistor and the outside world decide.
:::

::: solution
```output for=ex1.c
0
1
1
1
0
0
```

- Pin 0: the pull-down gives 0. The button to 3.3 volts is stronger, so 1.
- Pin 1, push-pull with 1: it is 1.
- (The simulation does not show it, but with push-pull, a connection to ground from outside would be a short circuit now.) As open-drain with 1, it lets go. The pull-up makes 1. If somebody outside pulls to ground, 0. This is a normal situation here, and no short circuit.
- With 0, it pulls down itself.
:::
:::

::: exercise 2 The button driver
Complete `button_init` and `button_pressed` for buttons on pins 0 to 7. There are two kinds of wiring: to ground (active low) and to 3.3 volts (active high). `button_init` makes the pin an input, and switches on the right pull resistor, without changing the other pins. `button_pressed` returns `true` if it is pressed, no matter which wiring.

```c file=ex2-start.c std=gnu17 starter with="pins.c"
#include <stdio.h>
#include "pins.h"

struct button {
    int pin;
    bool active_low;            /* true: connects to ground */
};

static void button_init(struct port *p, const struct button *b)
{
    /* TODO */
    (void)p;
    (void)b;
}

static bool button_pressed(const struct port *p, const struct button *b, enum outside o)
{
    /* TODO */
    return read_pin(p, b->pin, o);
}

int main(void)
{
    struct port p = {.mode = 0x5555, .pull = 0xAAAA};       /* some old settings */
    const struct button left = {2, true};
    const struct button right = {5, false};

    button_init(&p, &left);
    button_init(&p, &right);
    printf("%d %d\n", button_pressed(&p, &left, NOTHING),
           button_pressed(&p, &left, TO_GROUND));
    printf("%d %d\n", button_pressed(&p, &right, NOTHING),
           button_pressed(&p, &right, TO_SUPPLY));
    printf("0x%04X 0x%04X\n", (unsigned)p.mode, (unsigned)p.pull);
    return 0;
}
```

::: hint
The resistor pulls to the opposite side of the button.
:::

::: solution
```c file=ex2.c std=gnu17 with="pins.c"
#include <stdio.h>
#include "pins.h"

struct button {
    int pin;
    bool active_low;            /* true: connects to ground */
};

static void button_init(struct port *p, const struct button *b)
{
    p->pull = with_pin(p->pull, b->pin, b->active_low ? PULL_UP : PULL_DOWN);
    p->mode = with_pin(p->mode, b->pin, MODE_INPUT);
}

static bool button_pressed(const struct port *p, const struct button *b, enum outside o)
{
    return read_pin(p, b->pin, o) == (b->active_low ? 0 : 1);
}

int main(void)
{
    struct port p = {.mode = 0x5555, .pull = 0xAAAA};       /* some old settings */
    const struct button left = {2, true};
    const struct button right = {5, false};

    button_init(&p, &left);
    button_init(&p, &right);
    printf("%d %d\n", button_pressed(&p, &left, NOTHING),
           button_pressed(&p, &left, TO_GROUND));
    printf("%d %d\n", button_pressed(&p, &right, NOTHING),
           button_pressed(&p, &right, TO_SUPPLY));
    printf("0x%04X 0x%04X\n", (unsigned)p.mode, (unsigned)p.pull);
    return 0;
}
```

```output for=ex2.c
0 1
0 1
0x5145 0xAA9A
```

The rest of the program never has to know how a button is wired. If the board is changed, only one line in the table of buttons changes.
:::
:::

::: exercise 3 The LED is on when it should be off
On this board, three LEDs hang on pins 0 to 2, all of them *active low* (way B). The function `show` should display a number from 0 to 7 in binary, where a lit LED means 1. But it shows exactly the opposite, and it also destroys the settings of the other five pins. Repair `show`.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static uint32_t out = 0xA8;             /* pins 3, 5 and 7 are 1: leave them */

static void show(uint32_t number)
{
    out = number;
}

/* What one sees: # is on. An LED is on if its pin is 0. */
static void look(void)
{
    for (int pin = 2; pin >= 0; pin--) {
        putchar(out >> pin & 1u ? '.' : '#');
    }
    printf("  others: 0x%02X\n", (unsigned)(out & ~7u));
}

int main(void)
{
    show(5);
    look();
    show(0);
    look();
    show(7);
    look();
    return 0;
}
```

::: hint
First invert the number with `~`, then cut off everything that does not belong to the three pins.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static uint32_t out = 0xA8;             /* pins 3, 5 and 7 are 1: leave them */

static void show(uint32_t number)
{
    const uint32_t leds = 7u;

    out = (out & ~leds) | (~number & leds);     /* active low */
}

/* What one sees: # is on. An LED is on if its pin is 0. */
static void look(void)
{
    for (int pin = 2; pin >= 0; pin--) {
        putchar(out >> pin & 1u ? '.' : '#');
    }
    printf("  others: 0x%02X\n", (unsigned)(out & ~7u));
}

int main(void)
{
    show(5);
    look();
    show(0);
    look();
    show(7);
    look();
    return 0;
}
```

```output for=ex3.c
#.#  others: 0xA8
...  others: 0xA8
###  others: 0xA8
```
:::
:::

::: exercise 4 Which resistor?
Write `ex4.c`. `./ex4 SUPPLY LED CURRENT` gets the supply voltage and the voltage of the LED in *millivolts*, and the wanted current in *milliamperes*, all as whole numbers from 1 to 100,000. It prints the calculated resistance in ohms, rounded *up*, and then the usual value from the series E12 that is equal or the next larger one: 10, 12, 15, 18, 22, 27, 33, 39, 47, 56, 68, 82, and all of these times 10, 100, 1000 and so on. Then the current that really flows with it, in microamperes, rounded down:

`./ex4 3300 2000 4` prints `325 ohms, take 330: 3939 uA`.

If the supply is not larger than the voltage of the LED, print `the LED stays dark`, and return 1. Below 10 ohms, take 10. Wrong use: `Usage: ex4 SUPPLY LED CURRENT` on stderr and 2.

::: hint
Millivolts divided by milliamperes gives ohms. Rounding up: `(a + b - 1) / b`.
:::

::: solution
```c file=ex4.c std=gnu17 args="3300 2000 4"
#include <stdio.h>
#include <stdlib.h>

enum { LARGEST = 100000, VALUES = 12 };

/* A whole number from 1 to LARGEST, or 0. */
static long parse(const char *text)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= 1 && n <= LARGEST ? n : 0;
}

/* The smallest value of the series that is not below this one. */
static long next_e12(long ohms)
{
    static const long series[VALUES] = {10, 12, 15, 18, 22, 27, 33, 39, 47, 56, 68, 82};

    for (long factor = 1; ; factor *= 10) {
        for (int i = 0; i < VALUES; i++) {
            if (series[i] * factor >= ohms) {
                return series[i] * factor;
            }
        }
    }
}

int main(int argc, char *argv[])
{
    long supply = argc == 4 ? parse(argv[1]) : 0;
    long led = argc == 4 ? parse(argv[2]) : 0;
    long current = argc == 4 ? parse(argv[3]) : 0;

    if (supply == 0 || led == 0 || current == 0) {
        fprintf(stderr, "Usage: ex4 SUPPLY LED CURRENT\n");
        return 2;
    }

    long rest = supply - led;                   /* mV at the resistor */

    if (rest <= 0) {
        printf("the LED stays dark\n");
        return 1;
    }

    long ohms = (rest + current - 1) / current;
    long usual = next_e12(ohms);

    printf("%ld ohms, take %ld: %ld uA\n", ohms, usual, rest * 1000 / usual);
    return 0;
}
```

```output for=ex4.c
325 ohms, take 330: 3939 uA
```

```output for=ex4.c args="5000 3200 20"
90 ohms, take 100: 18000 uA
```

```output for=ex4.c args="1800 2000 5" exit=1
the LED stays dark
```

```output for=ex4.c args="3300 2000" exit=2
Usage: ex4 SUPPLY LED CURRENT
```

One always rounds up: a larger resistor makes the LED a little darker, and a smaller one could be too much for it.
:::
:::

::: challenge 5 The pin planner
Write `ex5.c`. It checks whether a set of functions fits onto the pins. The program contains this table:

| Pin | functions |
|---|---|
| PA0 | TIM2_1 UART2_CTS ADC0 |
| PA2 | TIM2_3 UART2_TX ADC2 |
| PA3 | TIM2_4 UART2_RX ADC3 |
| PA5 | SPI1_CLK TIM2_1 ADC5 |
| PA9 | TIM1_2 UART1_TX I2C1_CLK |

The arguments are the wanted functions. Find a distribution in which each function gets a pin that can do it, and no pin is used twice. If there are several, the first function gets the first pin of the table with which the others can still be distributed. After that, the same holds for the second function, and so on. Print `FUNCTION -> PIN` for each, in the order of the arguments. If there is no solution, `no solution` and 1. A function that is not in the table at all: `unknown: NAME` on stderr and 2, just as without arguments: `Usage: ex5 FUNCTION...`.

For example, `./ex5 TIM2_1 ADC0` must *not* put TIM2_1 onto PA0, although this would be possible at first.

::: hint
Recursion with going back: try a pin for the first function, solve the rest, and if this does not work, try the next pin.
:::

::: solution
```c file=ex5.c std=gnu17 args="TIM2_1 ADC0 UART2_TX"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { FUNCTIONS = 3 };

static const struct {
    const char *name;
    const char *functions[FUNCTIONS];
} pins[] = {
    {"PA0", {"TIM2_1", "UART2_CTS", "ADC0"}},
    {"PA2", {"TIM2_3", "UART2_TX", "ADC2"}},
    {"PA3", {"TIM2_4", "UART2_RX", "ADC3"}},
    {"PA5", {"SPI1_CLK", "TIM2_1", "ADC5"}},
    {"PA9", {"TIM1_2", "UART1_TX", "I2C1_CLK"}}
};

enum { PINS = sizeof pins / sizeof pins[0] };

static bool can_do(int pin, const char *function)
{
    for (int i = 0; i < FUNCTIONS; i++) {
        if (strcmp(pins[pin].functions[i], function) == 0) {
            return true;
        }
    }
    return false;
}

/* used: one bit per pin. chosen[i] gets the pin for wanted[i]. */
static bool solve(char *wanted[], int count, unsigned int used, int chosen[])
{
    if (count == 0) {
        return true;
    }
    for (int pin = 0; pin < PINS; pin++) {
        if ((used >> pin & 1u) != 0 || !can_do(pin, wanted[0])) {
            continue;
        }
        chosen[0] = pin;
        if (solve(wanted + 1, count - 1, used | 1u << pin, chosen + 1)) {
            return true;
        }
    }
    return false;
}

int main(int argc, char *argv[])
{
    int chosen[PINS] = {0};
    int count = argc - 1;

    if (count < 1) {
        fprintf(stderr, "Usage: ex5 FUNCTION...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        bool known = false;

        for (int pin = 0; pin < PINS; pin++) {
            known = known || can_do(pin, argv[i]);
        }
        if (!known) {
            fprintf(stderr, "unknown: %s\n", argv[i]);
            return 2;
        }
    }
    if (count > PINS || !solve(argv + 1, count, 0, chosen)) {
        printf("no solution\n");
        return 1;
    }
    for (int i = 0; i < count; i++) {
        printf("%s -> %s\n", argv[i + 1], pins[chosen[i]].name);
    }
    return 0;
}
```

```output for=ex5.c
TIM2_1 -> PA5
ADC0 -> PA0
UART2_TX -> PA2
```

```output for=ex5.c args="ADC2 UART2_TX" exit=1
no solution
```

```output for=ex5.c args="USB" exit=2
unknown: USB
```

`count > PINS` is checked first. Otherwise, `chosen` could overflow with too many arguments. For a real chip with 100 pins, the makers offer a graphical tool, but the idea inside is the same.
:::
:::

## Quiz [Core]

```quiz
Q: You want to know how much current a pin may deliver. In which document do you look?
- [x] in the data sheet :: Yes. Everything electrical is there.
- [ ] in the reference manual :: It describes the registers.
- [ ] in the header of the maker :: It contains only addresses and bits.
why: Data sheet for electricity and pins, reference manual for registers.

Q: What does a pin read that is connected with nothing, and has no pull resistor?
- [ ] always 0 :: This would be so with a pull-down.
- [ ] always 1 :: This would be so with a pull-up.
- [x] nobody knows :: Yes. It floats, and the smallest disturbance decides.
why: Every input needs somebody who determines it at each moment.

Q: Why do devices on an I²C wire use open-drain outputs?
- [ ] They are faster :: Because of the pull-up, they are even slower.
- [x] so that several can share the wire without a short circuit :: Yes. Everybody can only pull down or let go.
- [ ] so that no pull-up is needed :: On the contrary, one is absolutely necessary.
why: One pulls, all others let go, and nobody pushes against it.

Q: An LED hangs between 3.3 volts and the pin. When is it on?
- [ ] with a 1 :: Then both ends have the same voltage, and nothing flows.
- [x] with a 0 :: Yes, active low.
- [ ] always :: Only if the pin is permanently 0.
why: Current flows only if there is a difference in voltage.

Q: UART1 sends, says the state register. But at pin PA9, nothing can be measured. What do you check?
- [ ] the pull-up :: An output does not need any.
- [ ] the crystal :: Then the speed would be wrong, but something would come.
- [x] whether the pin is set to the function of the serial port, and the clock of the port is on :: Yes. The peripheral works, but it is not connected with the pin.
why: A peripheral and its pin must both be set up.
```

::: summary
- Data sheet: pins and electricity. Reference manual: registers. Errata sheet: known mistakes.
- In the manual, first the description, then the steps, then the registers.
- An input must never float. A pull-up or a pull-down determines it if nobody else does.
- Push-pull drives in both directions, open-drain only pulls down and needs a pull-up. So several can share a wire.
- Many things are *active low*. Hide this in one single function.
- Pins have several functions. Mode, number of the function, and both clocks must be right.

| Observation | First suspicion |
|---|---|
| input changes without a reason | no pull resistor |
| LED exactly the wrong way round | active low |
| I²C wire always 0 | pull-up is missing |
| peripheral works, pin does nothing | alternate function or clock of the port |
| chip gets hot | two outputs against each other |
| debugger no longer connects | the program uses its pins |
:::

So you know what the hardware looks like. Until now, we have used `arm-none-eabi-gcc` with a long line of options, copied from the first chapter of this part. What does each of them mean? What exactly comes out in the end, and how can one look into it? This is what [Cross compiling](16-07-cross-compiling.md) is about.
