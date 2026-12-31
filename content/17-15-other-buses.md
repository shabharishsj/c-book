# Other buses

Look at a phone, and count how many ways it has to talk to something else: the socket at the bottom, the memory card, the loudspeaker, the headphones without a cable, the camera, the network at home. Behind each of them, there is a different kind of connection, with its own thick manual. The one for USB alone has several thousand pages in all its versions.

Nobody can learn all of this in one chapter, and nobody has to. If you need one of them some day, you will take a ready-made library, and read for some weeks. But one thing helps enormously before that: knowing what it is about. What is it made for? What does it consist of? Which part does the hardware do, and which part do you do?

This chapter is a map. You get to know six connections, each with one picture, one small program, and the traps at which most people stumble first. You will notice something on the way: nearly everything in them, you already know.

::: goals
- Say for each of the six connections what it is made for
- Recognise the building blocks that you know: clock, frame, address, DMA, checksum
- Take apart the first bytes of each one yourself
- Decide which of them a device needs, and which would be too much
:::

## Two questions for every bus [Core]

There are dozens of connections. But two questions tell you much about each of them:

1. **Who gives the beat?** Either there is one wire for the clock, as with SPI and I2C. Or there is none, and the receiver has to find it out from the data, as with UART and CAN.
2. **How does one find out what is at the other end?** With SPI, not at all: one has to know it. With I2C, one asks an address. And there is a third way, which is new: the other side *describes itself*. This is the great difference between a sensor and a USB stick: you can plug in something that your program has never seen before.

Here are the six of this chapter, with the answers to both questions:

```layers alt="Six connections, each with its purpose, who gives the beat, and how one learns what is there."
**I2S** | sound between chips | clock wire | one has to know it
**SDIO** | memory cards | clock wire | the card answers questions
**USB** | what a person plugs in | from the data | describes itself
**Ethernet** | networks with cables | from the data | addresses
**BLE** | small devices without a cable | from the radio signal | describes itself
**PCIe** | cards and SSDs in the PC | from the data | describes itself
```

::: mental-model Six kinds of delivery
I2S is a water pipe: always the same amount, without a pause. SDIO is a lorry: always whole pallets of 512 bytes. USB is a waiter, who asks each table in turn: "would you like something?" Ethernet is the post: everybody can write to everybody, with sender and receiver on the envelope, and without a guarantee. BLE is somebody who calls out their name on the market square now and then, so that those who are interested can come. And PCIe is a door between two rooms: one simply reaches through.

**Where this breaks down:** in reality, these connections are layered on top of each other. The post can arrive through USB, and the lorry can carry music.
:::

## I2S: sound [Core]

**I2S** (*inter-IC sound*) connects a chip with a sound converter. It is SPI with a small addition. There are three wires: the bit clock (**BCK**), the data (**SD**), and one more, **WS** (*word select*): low means "left ear", and high "right ear". The two take turns, for ever:

```c file=i2s.c std=gnu17
#include <stdint.h>
#include <stdio.h>

enum { BITS = 16 };

int main(void)
{
    const int16_t left = 0x1234;
    const int16_t right = -2;
    const uint16_t words[2] = {(uint16_t)left, (uint16_t)right};
    char ws[2 * BITS + 1] = "";
    char sd[2 * BITS + 1] = "";

    for (int i = 0; i < 2 * BITS; i++) {
        int bit = BITS - 1 - i % BITS;                  /* the highest one first */

        sd[i] = words[i / BITS] >> bit & 1 ? '1' : '0';
        ws[i] = (i + 1) / BITS % 2 ? '1' : '0';         /* one beat earlier */
    }
    printf("WS %s\nSD %s\n", ws, sd);
    printf("bit clock for 48 kHz: %d Hz\n", 48000 * 2 * BITS);
    return 0;
}
```

```output for=i2s.c
WS 00000000000000011111111111111110
SD 00010010001101001111111111111110
bit clock for 48 kHz: 1536000 Hz
```

The strange thing about it is that WS changes one beat *before* the first bit of the new word. If your sound is distorted, or only half as loud as it should be, everything is often shifted by just this one bit.

A UART or an SPI may make a pause. I2S may not: every pause is a crackling in the ear. So I2S without [DMA](17-13-dma.md) with two halves is practically impossible. And there is a second trap: both sides must take their beat from the *same* clock. If the converter has its own clock source, one of the two is a little faster. After some minutes, one side has sent one value more than the other one has used.

## SDIO: memory cards [Core]

A memory card can talk in two ways: slowly over SPI, which every chip can do, and quickly over **SDIO**, with a clock, one wire for commands, and four for data. In both cases, one gives it commands of 6 bytes:

- byte 0: `0x40` plus the number of the command
- bytes 1 to 4: an argument, for example which block to read, the highest byte first
- byte 5: a checksum with 7 bits (*CRC-7*), and behind it always a 1

The first command after switching on is number 0, "go back to the beginning". Number 8 asks the card which voltage it can work with. (`0x1AA` stands for 3.3 volts, as laid down in the manual.) Number 17 reads a block. How a CRC works comes in Part 18. Here, only the result is interesting:

```c file=sdcard.c std=gnu17
#include <stdint.h>
#include <stdio.h>

/* The checksum of the commands. More about CRC in Part 18. */
static uint8_t crc7(const uint8_t *bytes, int count)
{
    unsigned int crc = 0;

    for (int i = 0; i < count; i++) {
        for (int bit = 7; bit >= 0; bit--) {
            unsigned int top = crc >> 6 & 1;

            crc = crc << 1 & 0x7F;
            if (top != (bytes[i] >> bit & 1u)) {
                crc ^= 0x09;
            }
        }
    }
    return (uint8_t)(crc << 1 | 1);
}

static void command(uint8_t number, uint32_t argument)
{
    uint8_t c[6] = {
        (uint8_t)(0x40 | number), (uint8_t)(argument >> 24), (uint8_t)(argument >> 16),
        (uint8_t)(argument >> 8), (uint8_t)argument
    };

    c[5] = crc7(c, 5);
    printf("CMD%-2d", number);
    for (int i = 0; i < 6; i++) {
        printf(" %02X", (unsigned)c[i]);
    }
    printf("\n");
}

int main(void)
{
    command(0, 0);
    command(8, 0x1AA);
    command(17, 1234);                          /* read block 1234 */
    return 0;
}
```

```output for=sdcard.c
CMD0  40 00 00 00 00 95
CMD8  48 00 00 01 AA 87
CMD17 51 00 00 04 D2 51
```

The first line, `40 00 00 00 00 95`, is known to everybody who has ever started a memory card. You find it in thousands of programs.

One reads and writes only whole **blocks** of 512 bytes. What is *in* them, files and folders, is not the business of the card. If a PC is to read the card as well, your program needs a file system, such as the ready-made library *FatFs*. And the card itself is a small computer that spreads the writes over its flash, as in [Flash and EEPROM](17-14-flash-and-eeprom.md). When it does this, it can suddenly be busy for a quarter of a second. So keep a large buffer, and never write directly from an interrupt.

## USB: whoever is plugged in introduces itself [Core]

With **USB**, there is one **host** (the PC) and up to 127 **devices**. Only the host begins to speak. It asks each device regularly: "do you have something?" Even a mouse may not simply report that it was moved. It has to wait until it is asked, usually every 8 milliseconds or more often.

A device consists of up to 30 **endpoints**. These are small mailboxes, each of one of four kinds. All of them have one direction, to the PC or from the PC, except for the kind *control*, which works both ways:

| Kind | Promise | For example |
|---|---|---|
| control | always there, for questions about the device | setting up |
| interrupt | is asked regularly, small amounts (this has nothing to do with the interrupts of a chip) | mouse, keyboard |
| bulk | large amounts, without a mistake, but no time is promised | memory stick, printer |
| isochronous | a fixed time, but lost is lost | microphone, camera |

When a device is plugged in, the host asks for its **descriptors**. These are small structures of bytes in which it describes itself. The first one has 18 bytes. Byte 0 is its length, byte 1 its kind. Bytes 2 and 3 are the version of USB, `0x0200` for 2.0. Byte 4 is the class, bytes 8 to 11 are the numbers of maker and product:

```c file=usb.c std=gnu17
#include <stdint.h>
#include <stdio.h>

/* USB always sends the lower byte first. */
static unsigned int u16(const uint8_t *b)
{
    return b[0] | (unsigned)b[1] << 8;
}

int main(void)
{
    const uint8_t d[18] = {
        18, 1, 0x00, 0x02, 2, 0, 0, 64, 0x83, 0x04, 0x40, 0x57, 0x00, 0x02, 1, 2, 3, 1
    };

    if (d[0] != sizeof d || d[1] != 1) {
        printf("no device descriptor\n");
        return 1;
    }
    printf("USB %u.%u, class %u\n", u16(d + 2) >> 8, u16(d + 2) >> 4 & 15, d[4]);
    printf("maker %04X, product %04X\n", u16(d + 8), u16(d + 10));
    printf("packets of up to %u bytes\n", d[7]);
    return 0;
}
```

```output for=usb.c
USB 2.0, class 2
maker 0483, product 5740
packets of up to 64 bytes
```

The PC now looks for a driver. The **class** says what kind of device it is. For the usual classes (keyboard, memory, serial port, sound), every PC already has a driver. Only if the class is an unknown one does the PC need a special driver for exactly this maker and product. So if you build a device, write a known class into its descriptor, for example class 2, *CDC*. Then it appears as a serial port, and nobody has to install anything.

You would never program USB from the registers up. Take the library of the chip maker, or *TinyUSB*. Your part is the descriptors, and two functions that the library calls: "something has arrived", and "there is room again". And with Linux, `lsusb -v` shows the descriptors of all devices that are plugged in.

::: mistake The device that disappears during debugging
**What you see:** you stop your USB device at a breakpoint. When you let it go on, the PC says "device not recognised".

**Why:** the host asks all the time. For a while, the hardware can say "not ready yet" by itself. But the questions of the host about the device have to be answered by your program, and it stands still at the breakpoint. If no answer comes in time (depending on the question, between some milliseconds and a few seconds), the host takes the device for dead.

**How to avoid it:** do not stop with a debugger while USB is running. Let the program write short messages into a ring buffer in the RAM, and look at them afterwards. The handler for USB must always come quickly, so do not lock interrupts for long.
:::

## Ethernet and lwIP [Core]

**Ethernet** you know from the other side: sockets, TCP and UDP. In the chip, one sees what is below. A network chip delivers **frames** of up to 1518 bytes. Each one begins with the address of the receiver, that of the sender (6 bytes each, the *MAC address*), and a number of 2 bytes that says what is in it. So the content begins at byte 14. With `0x0800`, this is an IP packet. In its header, byte 9 says what is in *it* (17 is UDP, 6 is TCP), and bytes 12 to 15 are the IP address of the sender:

```c file=ethernet.c std=gnu17
#include <stdint.h>
#include <stdio.h>

/* In the network, the higher byte comes first. */
static unsigned int be16(const uint8_t *b)
{
    return (unsigned)b[0] << 8 | b[1];
}

static void print_mac(const char *name, const uint8_t *mac)
{
    printf("%s", name);
    for (int i = 0; i < 6; i++) {
        printf("%c%02X", i == 0 ? ' ' : ':', (unsigned)mac[i]);
    }
    printf("\n");
}

int main(void)
{
    const uint8_t frame[] = {
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x02, 0x00, 0x00, 0x12, 0x34, 0x56, 0x08, 0x00,
        0x45, 0x00, 0x00, 0x1C, 0x00, 0x01, 0x00, 0x00, 0x40, 0x11, 0x00, 0x00,
        192, 168, 1, 50, 192, 168, 1, 255,
        0x13, 0x88, 0x13, 0x89, 0x00, 0x08, 0x00, 0x00
    };
    const uint8_t *ip = frame + 14;

    print_mac("to  ", frame);
    print_mac("from", frame + 6);
    if (be16(frame + 12) == 0x0800 && sizeof frame >= 14 + 20) {
        printf("IPv4 from %u.%u.%u.%u, protocol %u (%s)\n", ip[12], ip[13], ip[14], ip[15],
               ip[9], ip[9] == 17 ? "UDP" : ip[9] == 6 ? "TCP" : "other");
    }
    return 0;
}
```

```output for=ethernet.c
to   FF:FF:FF:FF:FF:FF
from 02:00:00:12:34:56
IPv4 from 192.168.1.50, protocol 17 (UDP)
```

A receiver address with only ones means "to everybody".

Under Linux, the kernel does everything above this: answering questions, repeating lost TCP packets, putting the pieces in order. On a chip, there is no kernel. This work is done by a library called a **network stack**. The best-known small one is **lwIP** (*lightweight IP*). It gets along with about 40 KB of flash and 20 to 30 KB of RAM.

Your part consists of three things:

1. **A driver below it:** "here is a frame that has arrived", and "send this frame". Between the network chip and the memory, DMA carries the data.
2. **A regular call:** lwIP has to do some things after a certain time, for example repeat a packet that nobody has confirmed. So in the main loop, one calls `sys_check_timeouts()`.
3. **Functions above it:** without an operating system, there is no `read` that waits. In place of it, you register functions that lwIP calls: "somebody has connected", "data have arrived". With an RTOS, lwIP also offers the sockets that you know from [TCP sockets](15-09-tcp-sockets.md).

And a chip in a network can be reached by everybody in this network. Everything from [Inside the kernel](15-14-inside-the-kernel.md) about data that one may not trust applies here as well: check each length *before* you use it.

## Bluetooth Low Energy [Core]

**BLE** is made for devices that have to live from a button cell for a year. The most important idea: the radio is *off* nearly all the time.

A thermometer calls out its name once per second, for about a millisecond: "I am here, my name is Room 5." This is called **advertising**. A phone that is interested listens for it. If it wants to know more, it connects. Then both agree on a rhythm, for example every 100 milliseconds, meet briefly at each of these moments, and sleep in between.

An advertising message has at most 31 bytes. It consists of pieces, and each has the same form: length, kind, content. (This form is called **TLV**, *type, length, value*. You will meet it in many protocols.)

```c file=ble.c std=gnu17
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t message[] = {
        2, 0x01, 0x06, 7, 0x09, 'R', 'o', 'o', 'm', ' ', '5', 3, 0x03, 0x1A, 0x18
    };
    const int size = sizeof message;

    for (int i = 0; i < size && message[i] > 0; i += 1 + message[i]) {
        int length = message[i];

        if (i + 1 + length > size) {
            printf("cut off\n");                /* never trust a length */
            break;
        }
        printf("kind %02X:", (unsigned)message[i + 1]);
        for (int k = 2; k <= length; k++) {
            if (message[i + 1] == 0x09) {
                putchar(message[i + k]);
            } else {
                printf(" %02X", (unsigned)message[i + k]);
            }
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ble.c
kind 01: 06
kind 09:Room 5
kind 03: 1A 18
```

Kind `01` says in some bits what the device can do. Kind `09` is the name. Kind `03` contains numbers of *services* that the device offers, here `181A` (the lower byte comes first), "environment". After connecting, one finds the values below it: *characteristics*, such as "temperature", each with a number of its own. So a device contains services, and a service contains characteristics. One can read them, write them, or have oneself informed when they change. This tree is called **GATT**.

BLE is also something that nobody programs from the radio up. The makers deliver a finished part of the software, often without the source code. Your part is the tree of services, and the question how often the radio is switched on. This decides about the battery.

::: fun-fact A king with a bad tooth
In the 1990s, several companies worked on a radio connection between phones and computers. Jim Kardach of Intel was just reading a novel about Vikings. In it, there was King Harald of Denmark, who lived in the 10th century, and had united quarrelling tribes under one crown. His nickname was *Blåtand*, "blue tooth", perhaps because of a dead tooth.

The new radio was to unite something as well: devices of companies that competed with each other. So Kardach suggested "Bluetooth" for the time being, until somebody from marketing found a better name. But the better one was not ready when the technology was presented. And the sign on your phone consists of the two runes for H and B, the first letters of the king's name.
:::

```quiz
Q: You are building a small weather station with a USB plug. It is to send its values to the PC, and nobody should have to install a driver. What do you choose?
- [ ] a class of your own, and write a driver for each operating system :: This would be three drivers, and much trouble.
- [x] the class CDC, so it appears as a serial port :: Yes. Every PC knows it, and every program can open it.
- [ ] isochronous endpoints, because they are the fastest :: They are for sound and pictures, and data may get lost.
why: The descriptors decide what the PC takes your device for.
```

::: in-firmware Take the smallest one that is enough
Each of these connections brings a library with it, and each library brings its mistakes. A device that sends 20 bytes per hour needs neither Ethernet nor USB. If a UART is enough, take a UART. If you need a network, think first of a *ready-made module*: a small chip with WLAN or Bluetooth, to which you talk over UART or SPI. Then the difficult part is in it, already tested and approved. For everything that sends by radio, there are laws, and the approval of a device of your own costs a lot of money.
:::

::: tip Watch before you write
For each of these, there are programs that listen in and take the messages apart: *Wireshark* for Ethernet and USB, *nRF Connect* on the phone for BLE, a cheap logic analyser for I2S and SDIO. Look at how a finished device does it, and compare it with yours. This saves more time than any manual.
:::

::: wondering
**Why does USB need so many versions and plugs?** It began in 1996 with 12 Mbit/s for mice and printers. Today, it charges notebooks, and carries pictures to monitors. The basic idea, one host that asks and devices that describe themselves, has remained the same.

**And WLAN?** For your program, it looks like Ethernet: frames go in and out, and above it, lwIP is running. Below it, the radio is so complicated that there is always a ready-made chip for it, usually connected by SDIO or SPI.
:::

## PCIe: a door in the wall [Deeper]

**PCIe** (*PCI Express*) is in every PC, and in larger chips with Linux. In small microcontrollers, you will not find it. Its idea is different from all the others: the device appears *in the memory map of the processor*. One reads and writes at an address, and the hardware makes messages out of it, which travel to the card and back. So a driver uses it like the registers that you know since Part 16, although they are on a card of its own.

At the start, the PC looks into every slot in which a card could be. Each card has an area of 256 bytes or more in which it introduces itself (*configuration space*). It begins with the numbers of maker and device, lower byte first. Further behind, there are registers with the name **BAR** (*base address register*). Into each of them, the PC later writes the address at which the card should answer.

But how much room does the card need there? The PC asks in a clever way: it writes only ones into the BAR, and reads it back. A card that needs 128 KB can only begin at multiples of 128 KB. So the lowest 17 bits of its address are always 0, and cannot be changed. The PC reads back `FFFE0000`. If one inverts this and adds 1, one has the size. (The lowest 4 bits have another meaning, so one deletes them first.)

```c file=pcie.c std=gnu17
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t space[8] = {0x86, 0x80, 0x3E, 0x15, 0x06, 0x04, 0x10, 0x00};
    const uint32_t read_back = 0xFFFE0000;      /* after writing FFFFFFFF */

    printf("maker %02X%02X, device %02X%02X\n", (unsigned)space[1], (unsigned)space[0],
           (unsigned)space[3], (unsigned)space[2]);
    printf("wants %u KB\n", (unsigned)((~(read_back & 0xFFFFFFF0u) + 1) / 1024));
    return 0;
}
```

```output for=pcie.c
maker 8086, device 153E
wants 128 KB
```

`8086` is the number of Intel. This is a small joke: the 8086 was the processor of theirs from which those in today's PCs descend. With `lspci -v`, you can see all cards in your Linux PC, with these numbers and areas. Large amounts are not fetched by the processor. The card itself has a DMA, and writes directly into the memory of the PC (*bus master*).

The wires are pairs, as with USB and CAN, and each pair goes in one direction. One pair for each direction is a **lane**. A graphics card has 16 of them, and an SSD usually 4.

## Exercises [Core]

They run on the PC. Save your answers in `my-work/17-15/`.

::: exercise 1 Is it fast enough?
What does this program print? Calculate the first two lines by hand.

```c file=ex1.c std=gnu17
#include <stdio.h>

int main(void)
{
    const long sound = 44100L * 2 * 16;                 /* bits per second */
    const long picture = 320L * 240 * 16 * 25;

    printf("sound %ld kbit/s\n", sound / 1000);
    printf("picture %ld kbit/s\n", picture / 1000);
    printf("%s\n", sound < 12000000 * 8 / 10 ? "fits" : "does not fit");
    printf("%s\n", picture < 12000000 * 8 / 10 ? "fits" : "does not fit");
    return 0;
}
```

The last two lines ask whether it fits through USB with 12 Mbit/s, if 80 percent of it can be used.

::: hint
Left and right, 16 bits each, 44,100 times per second. And 25 pictures per second, with 16 bits for each dot.
:::

::: solution
```output for=ex1.c
sound 1411 kbit/s
picture 30720 kbit/s
fits
does not fit
```

Sound easily fits. The moving picture would need three times as much as there is. That is why simple cameras with USB compress their pictures first.
:::
:::

::: exercise 2 Looking for a piece
Complete `find`. It looks for a piece with a certain kind in a message made of pieces of the form "length, kind, content", as in BLE. It returns a pointer to the content and stores its length, or `NULL` if the kind does not occur. A length of 0 ends the message. If a piece reaches beyond the end, `NULL` as well.

```c file=ex2-start.c std=gnu17 starter
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static const uint8_t *find(const uint8_t *message, size_t size, uint8_t kind, size_t *length)
{
    /* TODO */
    (void)message;
    (void)size;
    (void)kind;
    *length = 0;
    return NULL;
}

int main(void)
{
    const uint8_t message[] = {2, 0x01, 0x06, 5, 0x09, 'L', 'a', 'm', 'p', 1, 0x0A, 9, 0xFF, 1};
    const uint8_t kinds[] = {0x01, 0x09, 0x0A, 0xFF, 0x33};

    for (int i = 0; i < 5; i++) {
        size_t length = 0;
        const uint8_t *content = find(message, sizeof message, kinds[i], &length);

        if (content == NULL) {
            printf("%02X: not there\n", (unsigned)kinds[i]);
        } else {
            printf("%02X: %zu bytes\n", (unsigned)kinds[i], length);
        }
    }
    return 0;
}
```

::: hint
The length counts the kind as well. So the content has `length - 1` bytes, and the next piece begins at `i + 1 + length`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static const uint8_t *find(const uint8_t *message, size_t size, uint8_t kind, size_t *length)
{
    size_t i = 0;

    while (i < size && message[i] > 0) {
        size_t piece = message[i];

        if (piece > size - i - 1) {
            return NULL;                                /* reaches beyond the end */
        }
        if (message[i + 1] == kind) {
            *length = piece - 1;
            return message + i + 2;
        }
        i += 1 + piece;
    }
    return NULL;
}

int main(void)
{
    const uint8_t message[] = {2, 0x01, 0x06, 5, 0x09, 'L', 'a', 'm', 'p', 1, 0x0A, 9, 0xFF, 1};
    const uint8_t kinds[] = {0x01, 0x09, 0x0A, 0xFF, 0x33};

    for (int i = 0; i < 5; i++) {
        size_t length = 0;
        const uint8_t *content = find(message, sizeof message, kinds[i], &length);

        if (content == NULL) {
            printf("%02X: not there\n", (unsigned)kinds[i]);
        } else {
            printf("%02X: %zu bytes\n", (unsigned)kinds[i], length);
        }
    }
    return 0;
}
```

```output for=ex2.c
01: 1 bytes
09: 4 bytes
0A: 0 bytes
FF: not there
33: not there
```

The piece with the kind `FF` says that it has 9 bytes, but only 2 are left. Whoever believes this length reads foreign memory. Serious security holes in Bluetooth and network devices consisted of exactly this one missing comparison.
:::
:::

::: exercise 3 Two orders
This program reads a number from a USB descriptor and one from a network packet. Both should be 1156, but one of them is wrong. Repair the *call*, and not the functions.

```c file=ex3-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static unsigned int low_first(const uint8_t *b)
{
    return b[0] | (unsigned)b[1] << 8;
}

static unsigned int high_first(const uint8_t *b)
{
    return (unsigned)b[0] << 8 | b[1];
}

int main(void)
{
    const uint8_t from_usb[2] = {0x84, 0x04};
    const uint8_t from_network[2] = {0x04, 0x84};

    printf("%u\n", low_first(from_usb));
    printf("%u\n", low_first(from_network));
    (void)high_first;
    return 0;
}
```

::: hint
Which byte comes first in the network?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static unsigned int low_first(const uint8_t *b)
{
    return b[0] | (unsigned)b[1] << 8;
}

static unsigned int high_first(const uint8_t *b)
{
    return (unsigned)b[0] << 8 | b[1];
}

int main(void)
{
    const uint8_t from_usb[2] = {0x84, 0x04};
    const uint8_t from_network[2] = {0x04, 0x84};

    printf("%u\n", low_first(from_usb));
    printf("%u\n", high_first(from_network));
    return 0;
}
```

```output for=ex3.c
1156
1156
```

USB, BLE and PCIe: low byte first. Ethernet, IP and TCP: high byte first. Good names such as `le16` and `be16` (*little* and *big endian*) in the call help more than any comment.
:::
:::

::: exercise 4 Taking a frame apart
Write `ex4.c`. Each line of standard input is an Ethernet frame as hexadecimal digits without spaces (at most 1518 bytes). For each frame, print one line:

- `too short`, if it has fewer than 14 bytes
- `ARP`, for the type `0806`
- `IPv4 192.168.1.50 -> 192.168.1.255 UDP 5000 -> 5001, 4 bytes`, for the type `0800` with protocol 17. Behind the IP header comes the one of UDP: 2 bytes port of the sender, 2 bytes port of the receiver, 2 bytes length. The last number is this length minus 8
- the same with `TCP` for protocol 6, but without `, 4 bytes`
- `IPv4 192.168.1.50 -> 192.168.1.255 protocol 1`, for all other protocols
- `type 86DD`, for everything else (4 hexadecimal digits)

The type is at bytes 12 and 13. In all numbers, the higher byte comes first. The IP header begins at byte 14. The lower 4 bits of its first byte are its length in steps of 4 bytes (at least 5), and the upper ones must be 4. Protocol: byte 9 of the header. Addresses: bytes 12 to 15 and 16 to 19. Print `broken IPv4` if one of these is true: there are not enough bytes for the IP header; its version is not 4 or its length below 5; with UDP or TCP, there are fewer than 8 bytes behind it; the length of UDP is below 8.

At the first line with other characters, with an odd number of digits, that is empty or too long, the program stops: `line N: wrong` on stderr and exit status 2.

::: hint
Check first, then read. Ask before each access: how many bytes do I need up to here?
:::

::: solution
```c file=ex4.c std=gnu17 input="FFFFFFFFFFFF02000012345G\n" exit=2
#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 1518, HEADER = 14, UDP = 17, TCP = 6 };

static unsigned int be16(const uint8_t *b)
{
    return (unsigned)b[0] << 8 | b[1];
}

/* The number of bytes, or -1. */
static int parse(const char *line, uint8_t *bytes)
{
    size_t digits = 0;

    while (isxdigit((unsigned char)line[digits])) {
        digits++;
    }
    if (digits == 0 || digits % 2 != 0 || digits > 2 * MOST
        || (line[digits] != '\n' && line[digits] != '\0')) {
        return -1;
    }
    for (size_t i = 0; i < digits / 2; i++) {
        unsigned int byte = 0;

        sscanf(line + 2 * i, "%2x", &byte);
        bytes[i] = (uint8_t)byte;
    }
    return (int)(digits / 2);
}

static void print_address(const uint8_t *a)
{
    printf("%u.%u.%u.%u", a[0], a[1], a[2], a[3]);
}

static void print_ipv4(const uint8_t *ip, int size)
{
    int header = size >= 20 ? (ip[0] & 15) * 4 : 0;
    const uint8_t *inner = ip + header;

    if (size < 20 || ip[0] >> 4 != 4 || header < 20 || header > size
        || ((ip[9] == UDP || ip[9] == TCP) && size - header < 8)
        || (ip[9] == UDP && be16(inner + 4) < 8)) {
        printf("broken IPv4\n");
        return;
    }
    printf("IPv4 ");
    print_address(ip + 12);
    printf(" -> ");
    print_address(ip + 16);
    if (ip[9] == UDP) {
        printf(" UDP %u -> %u, %u bytes\n", be16(inner), be16(inner + 2), be16(inner + 4) - 8);
    } else if (ip[9] == TCP) {
        printf(" TCP %u -> %u\n", be16(inner), be16(inner + 2));
    } else {
        printf(" protocol %u\n", ip[9]);
    }
}

int main(void)
{
    static char line[2 * MOST + 10];
    static uint8_t frame[MOST];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        int size = parse(line, frame);

        number++;
        if (size == -1) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        if (size < HEADER) {
            printf("too short\n");
            continue;
        }

        unsigned int type = be16(frame + 12);

        if (type == 0x0800) {
            print_ipv4(frame + HEADER, size - HEADER);
        } else if (type == 0x0806) {
            printf("ARP\n");
        } else {
            printf("type %04X\n", type);
        }
    }
    return 0;
}
```

```output for=ex4.c exit=2
FFFFFFFFFFFF02000012345G
line 1: wrong
```

```output for=ex4.c stream=stdout input="FFFFFFFFFFFF0200001234560800450000200001000040110000C0A80132C0A801FF13881389000C000001020304\nFFFFFFFFFFFF0200001234560800450000200001000040060000C0A80132C0A801FF0050C0010000000100000000\nFFFFFFFFFFFF0200001234560800450000200001000040010000C0A80132C0A801FF0800\nFFFFFFFFFFFF02000012345608060001080006040001\nFFFFFFFFFFFF02000012345686DD60000000\nFFFFFFFFFFFF0200001234560800450000200001000040110000C0A80132C0A801FF1388\n0102\n" exit=0
IPv4 192.168.1.50 -> 192.168.1.255 UDP 5000 -> 5001, 4 bytes
IPv4 192.168.1.50 -> 192.168.1.255 TCP 80 -> 49153
IPv4 192.168.1.50 -> 192.168.1.255 protocol 1
ARP
type 86DD
broken IPv4
too short
```

This is the beginning of a program such as Wireshark. It looks harmless, but count the checks: about half of the code only makes sure that nothing is read that is not there.
:::
:::

::: challenge 5 The family of descriptors
A USB device can do several things at once. A headset, for example, plays sound, records sound, and has buttons. Each of these tasks is called an **interface**, and has its own class and its own endpoints. All interfaces together are the **configuration** of the device.

After the device descriptor, the host asks for this configuration. It gets many descriptors one behind the other, and each begins with its length and its kind: first the configuration, then an interface with its endpoints, then the next interface. Write `ex5.c`. It reads the bytes as hexadecimal numbers from standard input, with spaces or new lines between them (at most 1000), and prints a tree:

- Kind 2 (configuration, at least 9 bytes): `configuration: N interfaces, N mA`. The number of interfaces is byte 4. Byte 8 is the current in steps of 2 mA.
- Kind 4 (interface, at least 9 bytes): two spaces, `interface N: class N`. Byte 2 is the number, byte 5 the class. For the classes 2, 3, 8 and 10, append ` (communication)`, ` (input device)`, ` (memory)`, ` (data)`.
- Kind 5 (endpoint, at least 7 bytes): four spaces, `endpoint 1 in, bulk, 64 bytes`. Byte 2: the lower 4 bits are the number, bit 7 set means `in`, otherwise `out`. The lower 2 bits of byte 3: 0 `control`, 1 `isochronous`, 2 `bulk`, 3 `interrupt`. Bytes 4 and 5: the size, lower byte first, and of it only the lowest 11 bits.
- All other kinds are skipped.

At the end, compare the number of interfaces that were found with the one in the configuration. (If the same interface number occurs several times, count it once.) Print `ok`, or `N interfaces promised, N found` and exit status 1.

If a length is below 2 or reaches beyond the end, or if a known kind is too short: `broken at byte N` on stderr (the place at which the descriptor begins, counted from 0), and 1. If the first descriptor is not of kind 2: `no configuration` on stderr and 1. Something that is not a byte: `wrong` on stderr and 2.

::: hint
First read everything into an array. Then a loop as in `ble.c`, only that here, the length counts itself as well.
:::

::: solution
```c file=ex5.c std=gnu17 input="09 02 3E 00 02 01 00 80 32\n09 04 00 00 01 02 02 01 00\n05 24 00 10 01\n07 05 82 03 08 00 10\n09 04 01 00 02 0A 00 00 00\n07 05 01 02 40 00 00\n07 05 81 02 40 00 00\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 1000, CONFIGURATION = 2, INTERFACE = 4, ENDPOINT = 5 };

static const char *class_name(unsigned int class)
{
    switch (class) {
    case 2:
        return " (communication)";
    case 3:
        return " (input device)";
    case 8:
        return " (memory)";
    case 10:
        return " (data)";
    default:
        return "";
    }
}

/* So long must a descriptor of this kind be at least. */
static unsigned int least_length(unsigned int kind)
{
    return kind == CONFIGURATION || kind == INTERFACE ? 9 : kind == ENDPOINT ? 7 : 2;
}

static void print_endpoint(const unsigned int *d)
{
    static const char *const kinds[4] = {"control", "isochronous", "bulk", "interrupt"};

    printf("    endpoint %u %s, %s, %u bytes\n", d[2] & 15, d[2] & 0x80 ? "in" : "out",
           kinds[d[3] & 3], (d[4] | d[5] << 8) & 0x7FF);
}

int main(void)
{
    static unsigned int bytes[MOST];
    bool seen[256] = {false};
    char word[10];
    int count = 0;
    unsigned int promised = 0;
    unsigned int found = 0;

    while (scanf("%9s", word) == 1) {
        char *end = NULL;
        unsigned long n = strtoul(word, &end, 16);

        if (*end != '\0' || n > 0xFF || word[0] == '-' || count == MOST) {
            fprintf(stderr, "wrong\n");
            return 2;
        }
        bytes[count] = (unsigned int)n;
        count++;
    }
    for (int i = 0; i < count; i += (int)bytes[i]) {
        const unsigned int *d = bytes + i;

        if (count - i < 2 || d[0] < least_length(d[1]) || d[0] > (unsigned)(count - i)) {
            fprintf(stderr, "broken at byte %d\n", i);
            return 1;
        }
        if (i == 0 && d[1] != CONFIGURATION) {
            break;
        }
        if (d[1] == CONFIGURATION) {
            promised = d[4];
            printf("configuration: %u interfaces, %u mA\n", promised, d[8] * 2);
        } else if (d[1] == INTERFACE) {
            printf("  interface %u: class %u%s\n", d[2], d[5], class_name(d[5]));
            found += !seen[d[2]];
            seen[d[2]] = true;
        } else if (d[1] == ENDPOINT) {
            print_endpoint(d);
        }
    }
    if (count == 0 || bytes[1] != CONFIGURATION) {
        fprintf(stderr, "no configuration\n");
        return 1;
    }
    if (found != promised) {
        printf("%u interfaces promised, %u found\n", promised, found);
        return 1;
    }
    printf("ok\n");
    return 0;
}
```

```output for=ex5.c stream=stdout
configuration: 2 interfaces, 100 mA
  interface 0: class 2 (communication)
    endpoint 2 in, interrupt, 8 bytes
  interface 1: class 10 (data)
    endpoint 1 out, bulk, 64 bytes
    endpoint 1 in, bulk, 64 bytes
ok
```

```output for=ex5.c input="09 02 09 00 01 01 00 80 32 09 04 00\n" exit=1
09 02 09 00 01 01 00 80 32 09 04 00
configuration: 1 interfaces, 100 mA
broken at byte 9
```

```output for=ex5.c input="12 01 00 02 02 00 00 40 83 04 40 57 00 02 01 02 03 01\n" exit=1
12 01 00 02 02 00 00 40 83 04 40 57 00 02 01 02 03 01
no configuration
```

These are the descriptors of a serial port over USB, so of class CDC. It has two interfaces: one for control messages, and one with two bulk endpoints for the data. The kind `24` in between is an addition of this class. A host that does not know it simply skips it, and this is only possible because each descriptor begins with its length.
:::
:::

## Quiz [Core]

```quiz
Q: Which connection must never make a pause?
- [ ] USB :: Between the packets, there are always pauses.
- [x] I2S :: Yes. Each missing value is a crackling in the ear.
- [ ] SDIO :: A card may even be busy for a while.
why: That is why it needs DMA with two halves.

Q: A mouse is moved. How does the PC learn about it?
- [ ] The mouse sends an interrupt over the cable :: This is what the endpoint is called, but a device never begins by itself.
- [x] The PC asks regularly, and the mouse answers :: Yes. Only the host begins to speak.
- [ ] The mouse writes into the memory of the PC :: This could be done by a PCIe card.
why: The kind "interrupt" only means: is asked regularly and quickly.

Q: What is the task of lwIP?
- [ ] It controls the network chip :: You write or take a driver for this.
- [x] It does what the kernel does on a PC: IP, UDP, TCP :: Yes. Your program is above it, and the driver below.
- [ ] It encrypts the connection :: This is done by a further library (TLS).
why: Without a kernel, somebody has to repeat lost packets.

Q: Why does a BLE sensor live on a button cell for a year?
- [x] Its radio is off nearly all the time, and both sides agree on when they meet :: Yes.
- [ ] Bluetooth needs no current :: While sending, it needs thousands of times more than while sleeping.
- [ ] The phone supplies it with power :: This is done by NFC, over a few centimetres.
why: How often the radio wakes up decides about the lifetime.

Q: In a protocol, each piece begins with its length. What must every reader do?
- [ ] read the piece, and see whether it makes sense :: Then it may already be too late.
- [ ] assume that the sender is right :: The sender can be broken, or malicious.
- [x] compare the length with the number of bytes that are still there, before using it :: Yes.
why: This single comparison has been forgotten in many well-known security holes.
```

::: summary
- Ask for every bus: who gives the beat, and how does one find out what is at the other end?
- I2S: sound, left and right in turn, without a pause, with DMA.
- SDIO: memory cards, commands of 6 bytes, blocks of 512, and a file system above it.
- USB: the host asks, the device describes itself with descriptors. Use a known class.
- Ethernet: frames with two addresses. lwIP does the work of the kernel.
- BLE: calls out its name now and then, sleeps in between. PCIe: a card appears as memory.
- Take a finished library, understand its limits, and check every length.

| You need | Take |
|---|---|
| a sensor on the same board | I2C or SPI |
| many devices in a machine | CAN, or RS-485 (see [UART with interrupts](17-09-uart-with-interrupts.md)) |
| sound | I2S |
| gigabytes of recordings | SD card |
| a plug for the PC | USB as a serial port |
| the network in the house | a ready-made module, or Ethernet with lwIP |
| a phone as a display | BLE |
:::

Now you have the parts: pins, timers, converters, and connections to nearly everything. In the [wrap-up](17-99-wrap-up.md), some of them come together in your thermostat. It gets a real thermometer, a button, and a memory that survives when somebody pulls the plug.
