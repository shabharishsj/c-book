# Part 13 wrap-up

In autumn 1996, one could crash other people's computers with a single command. One did not need a password, and the other computer did not have to do anything wrong. It only had to be connected to the network.

The command was `ping`. It sends a small message to another computer, "are you there?", and the other one sends it back. With an option, one could make the message larger, and `ping` on some systems did not stop at the permitted size. In the network, large messages travel in pieces. Each piece says at which position it belongs in the whole message. The receiver puts them together again. The whole message may have at most 65,535 bytes, and many systems had an array of this size ready.

The position is stored in a field with 13 bits, and it counts in steps of 8 bytes. So the largest position that can be written there is 8191 · 8 = 65,528. Now somebody sent a last piece with this position, and with more than 7 bytes in it. Position plus length was larger than 65,535, and the receiver wrote past the end of its array. Each field was correct on its own. Nobody had checked the *sum*.

On 21 October 1996, somebody began a web page that collected reports about it. Soon, more than 18 operating systems were on the list, and also printers and routers. The attack got the name **ping of death**. For Linux, there was a repair after less than three hours.

What was missing was one comparison. The task of this wrap-up is to do it better: you write a program that takes messages apart, bit by bit, and that believes nothing that stands in them.

::: goals
- Pack fields of any width into bytes, and take them out again
- Write a decoder that no message can crash
- Test it with a million pieces of rubbish
- Find seven mistakes that only show on other computers or with other input
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| tell apart undefined, unspecified and implementation-defined? | [Portability](13-01-portability.md) |
| check for an overflow *before* it happens? | [Undefined behaviour in depth](13-02-undefined-behaviour-in-depth.md) |
| read the bytes of a `float` without undefined behaviour? | [Bytes behind the values](13-03-bytes-behind-the-values.md) |
| explain why a cast to `uint32_t *` can break with `-O2`? | [Strict aliasing](13-04-strict-aliasing.md) |
| write a macro that chooses by type? | [Compatible types and _Generic](13-05-compatible-types-and-generic.md) |
| take a signed field out of a register? | [Advanced bitwise work](13-06-advanced-bitwise-work.md) |
| say what `volatile` does not do? | [Volatile](13-07-volatile.md) |
| keep the promise of `restrict`? | [Restrict and inline rules](13-08-restrict-and-inline-rules.md) |
| say what a signal handler is allowed to do? | [Signals](13-09-signals.md) |
| say which variables survive a `longjmp`? | [Long jumps](13-10-long-jumps.md) |
| find a data race with a tool? | [Threads](13-11-threads.md) |
| avoid a deadlock with two locks? | [Threads working together](13-12-threads-working-together.md) |
| add to a counter from two threads without a lock? | [Atomics](13-13-atomics.md) |
| say what release and acquire promise each other? | [Memory ordering](13-14-memory-ordering.md) |
| recognise a loop in machine code? | [Reading assembly](13-15-reading-assembly.md) |
| say what stands behind the colons of an `__asm__`? | [Inline assembly](13-16-inline-assembly.md) |
| make a C header that C++ can read? | [C and C++ together](13-17-c-and-cpp-together.md) |
| use what is new in C23? | [New keywords](13-18-c23-new-keywords.md), [types](13-19-c23-types.md), [attributes](13-20-c23-attributes-and-preprocessor.md), [library](13-21-c23-library.md), [changed rules](13-22-c23-changed-rules.md) |
| take `static const volatile uint32_t *const p` apart, word by word? | [All types and specifiers](13-23-all-types-and-specifiers.md) |

## Project: messages by radio [Core]

This project stands alone. Your thermostat takes a break until Part 14.

In a house, there are small sensors with batteries. They send their readings by radio. Sending costs far more electricity than calculating, so every byte counts. For this reason, the fields of a message are not stored in whole bytes. They lie directly one behind the other, each with exactly the number of bits that it needs.

And radio is open to everybody. The receiver gets messages that were damaged on the way, messages of other devices, and perhaps messages that somebody has built on purpose. So the program needs two halves: a **packer** for the bits, and a **decoder** that checks everything.

### How a message is built

What is sent is called a **frame**:

```layers alt="A frame: the start byte A5, one byte with the length of the content, the content with 1 to 32 bytes, and one checksum byte."
start | length | content | checksum
1 byte, always `a5` | 1 byte | 1 to 32 bytes | 1 byte
```

The content is a row of bits. In each byte, we begin with the highest bit. In each number too, the highest bit comes first. The first three fields are the same for all messages:

| Field | Bits | Values |
|---|---|---|
| kind | 4 | 1 temperature, 2 door, 3 text |
| sensor | 6 | 0 to 63 |
| number | 6 | 0 to 63, one more for each message |

Then it depends on the kind:

| Kind | Fields |
|---|---|
| temperature | tenths of a degree: 12 bits, *signed* (-2048 to 2047). Battery: 4 bits (0 to 15) |
| door | open: 1 bit (1 means open). How often it was opened: 10 bits (0 to 1023) |
| text | length: 5 bits (1 to 31). Then 7 bits for each character. Only printable characters, 32 to 126 |

If the last byte is not full, the remaining bits are 0.

As an example, sensor 5 sends its message number 12: -8.3 degrees, battery 9. -8.3 degrees are -83 tenths. In 12 bits, this is 4096 - 83 = 4013, or `1111 1010 1101`:

```layers alt="The 32 bits of the content. Kind 1: 0001. Sensor 5: 000101. Number 12: 001100. Temperature minus 83: 111110101101. Battery 9: 1001."
kind | sensor | number | tenths | battery
`0001` | `000101` | `001100` | `111110101101` | `1001`
1 | 5 | 12 | -83 | 9
```

Now cut the row of bits into pieces of eight: `00010001`, `01001100`, `11111010`, `11011001`. These are the bytes `11 4c fa d9`. With whole bytes for each field, the content would have needed six bytes. With an `int` for each of the five, it would be 20.

### The checksum

In [Saving data that travels](09-19-saving-data-that-travels.md), the checksum was a simple sum. It has a weakness: if two bytes change places, the sum stays the same. In radio and on cables, one takes a **CRC** (*cyclic redundancy check*). It mixes each bit into the result by shifting and XOR, so that the *position* counts as well. You do not have to invent it. Here it is:

```c
/* CRC-8 with the polynomial 0x07. */
static uint8_t crc8(const uint8_t *bytes, size_t size)
{
    uint8_t crc = 0;

    for (size_t i = 0; i < size; i++) {
        crc ^= bytes[i];
        for (int bit = 0; bit < 8; bit++) {
            unsigned int shifted = (unsigned int)crc << 1;

            crc = (uint8_t)((crc & 0x80U) != 0 ? shifted ^ 0x07U : shifted);
        }
    }
    return crc;
}
```

For each bit, the value is shifted to the left. If a 1 falls out at the top, a fixed pattern (here `0x07`) is mixed in. (Mathematicians read such a pattern as a *polynomial*, and that is what it is called in descriptions.) Sender and receiver do the same. It is calculated over the length byte *and* the content.

A CRC with 8 bits finds every single flipped bit in our short frames. But if everything is random, the checksum of one message in 256 is right by chance. And it protects only against chance: whoever builds a message on purpose calculates the right checksum as well. So the checks of the content remain necessary.

### Three layers

```layers alt="Three layers. The program reads lines and prints. The module message knows fields and frames. The module bits knows only bits."
`ex1.c` | reads lines, prints results | knows words and hex digits
`message` | builds and checks frames | knows kinds, fields and limits
`bits` | packs numbers of any width | knows nothing about messages
```

The lowest layer has one idea that makes everything above it simpler. When a field reaches beyond the end, `bits_get` returns 0 and remembers `failed = true`. From then on, *every* further call does nothing. `bits_put` works in the same way when the array is full, or when a value is too large for its field. So the decoder can fetch all fields one after the other, and ask only **once** at the end whether everything went well. If one had to check after each field, one of these checks would be forgotten some day.

These are the two headers. You may take them as they are, or design your own. Here is the lowest layer:

```c file=bits.h
#ifndef BITS_H
#define BITS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Writes fields of 1 to 32 bits into an array, the highest bit first.
   After the first failure, nothing more is written, and failed stays true. */
struct bit_writer {
    uint8_t *bytes;
    size_t room;                /* in bits */
    size_t used;                /* in bits */
    bool failed;
};

struct bit_writer bits_write_to(uint8_t *bytes, size_t size);
void bits_put(struct bit_writer *w, uint32_t value, int width);
void bits_put_signed(struct bit_writer *w, int32_t value, int width);
size_t bits_bytes_used(const struct bit_writer *w);

/* Reads them again. After the first failure, every field is 0. */
struct bit_reader {
    const uint8_t *bytes;
    size_t size;                /* in bits */
    size_t used;                /* in bits */
    bool failed;
};

struct bit_reader bits_read_from(const uint8_t *bytes, size_t size);
uint32_t bits_get(struct bit_reader *r, int width);
int32_t bits_get_signed(struct bit_reader *r, int width);
size_t bits_left(const struct bit_reader *r);

#endif
```

The `struct message` can hold each of the three kinds. The union is called `as`, so that one can read it aloud: `m.as.door.count`, "m, as a door, count". The reason for a refusal is the return value of `message_decode`:

```c file=message.h
#ifndef MESSAGE_H
#define MESSAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    TEXT_MAX = 31,
    PAYLOAD_MAX = 32,
    FRAME_MAX = PAYLOAD_MAX + 3
};

enum message_kind { MESSAGE_TEMPERATURE = 1, MESSAGE_DOOR = 2, MESSAGE_TEXT = 3 };

struct message {
    enum message_kind kind;
    int sensor;                         /* 0 to 63 */
    int number;                         /* 0 to 63 */
    union {
        struct {
            int tenths;                 /* -2048 to 2047 */
            int battery;                /* 0 to 15 */
        } temperature;
        struct {
            bool open;
            int count;                  /* 0 to 1023 */
        } door;
        char text[TEXT_MAX + 1];        /* 1 to 31 printable characters */
    } as;
};

enum decode_result {
    DECODE_OK,
    DECODE_SHORT,
    DECODE_START,
    DECODE_LENGTH,
    DECODE_DAMAGED,
    DECODE_CONTENT
};

/* The number of bytes, or 0 if the message is not possible or does not fit. */
size_t message_encode(const struct message *m, uint8_t *frame, size_t size);

/* Writes to *m only if the result is DECODE_OK. */
enum decode_result message_decode(struct message *m, const uint8_t *frame, size_t size);

#endif
```

::: mental-model A customs officer
A parcel arrives at a border. The officer does not begin by opening it. First the outside: is this a parcel of ours (start byte)? Is it as heavy as the paper says (length)? Is the seal unbroken (checksum)? Only then is it opened, and each thing inside is compared with the list. At the end, the officer looks whether there is something left that is *not* on the list.

Nothing is handed over before all questions are answered. A parcel that is refused is not "half accepted".

**Where this breaks down:** an officer can ask the sender. A decoder has only the bytes. If in doubt, it says no.
:::

::: project 1 The message tool
Write the program in the folder `my-work/13-99/ex1/`, with the files `bits.h`, `bits.c`, `message.h`, `message.c` and `ex1.c`. It reads lines until the end of the input. There are four kinds:

| Line | Prints |
|---|---|
| `temperature SENSOR NUMBER TENTHS BATTERY` | the frame in hex |
| `door SENSOR NUMBER open COUNT`, or with `closed` | the frame in hex |
| `text SENSOR NUMBER WORDS ...` | the frame in hex |
| `decode HEX ...` | what the frame means, or why it is refused. The bytes are pairs of hex digits, with or without spaces between the pairs. |

If a value does not fit into its field, or if the line has another form, it prints `not possible`. The program itself must decide this, and must not simply cut off bits.

`decode` prints one of these three forms:

```
sensor 5, number 12: -8.3 degrees, battery 9
sensor 3, number 13: door open, opened 250 times
sensor 7, number 14: "all is well"
```

or `refused: ` with the *first* reason that is true, in this order:

| Reason | When |
|---|---|
| `too short` | fewer than 4 bytes |
| `no start byte` | the first byte is not `a5` |
| `wrong length` | the length byte is 0 or more than 32, or the whole frame does not have exactly this many bytes plus 3 |
| `damaged` | the checksum is wrong |
| `content not understood` | unknown kind, a field is missing, a text with length 0 or with a character that cannot be printed, more than 7 bits left over, or remaining bits that are not 0 |

If the hex digits themselves are wrong (a single digit without a partner, other letters), it prints `not understood`. The same holds for more than 36 bytes. (The longest correct frame has 35. With room for one more, a frame that is too long can still be recognised as `wrong length`.)

These are the steps. Each one can be tested before the next:

1. **`bits`**: write fields of 1 to 32 bits, and read them. With and without a sign. With `failed`.
2. **`message_encode`**: turns a structure into a frame. Compare with the example above: `a5 04 11 4c fa d9 15`.
3. **`message_decode`**: the other way. It writes into the structure of the caller only if everything is right.
4. **`ex1.c`**: the lines.
5. **A test program**, `test-frames.c`, in `my-work/13-99/`, so outside of the folder `ex1`, because there may be only one `main` in it. Build it there with `gcc ... -Iex1 test-frames.c ex1/bits.c ex1/message.c`. It should do four things: test the limits of `bits`; send all 4096 temperatures there and back; flip each single bit of a frame, and expect "refused"; and decode a million frames of random bytes, with ASan and UBSan.

For the last step, there is a rule that finds many mistakes at once: **whatever the decoder accepts, encoded again, must give exactly the same bytes.**

Use C17, and no bit-fields: their order in memory is implementation-defined. Then the program also runs on a chip.

::: hint
For `bits`, a structure with four members is enough: the address, the size in bits, the position in bits, and `failed`. The byte is `position / 8`, and the bit in it is `7 - position % 8`.
:::

::: hint
One bit at a time is slow, but simple and right. Make it faster only if somebody needs it.
:::

::: hint
Signed fields: a value of 12 bits is negative if it is larger than 2047. Then subtract 4096. For 32 bits, a calculation as `int` would overflow. Think about how to get there without it.
:::

::: hint
For the encoder: `(uint32_t)-1` is 4294967295. So for the fields without a sign, one single check, "is it too large for this field?", also refuses negative numbers. The temperature has a sign, and needs a check at both ends.
:::

::: hint
In the decoder, fill a structure of your own first, and copy it to the caller at the end. A union in the structure saves space for the three kinds.
:::

::: solution
The headers stand above. `bits.c`:

```c file=bits.c part
#include "bits.h"

enum { BYTE = 8, WIDEST = 32 };

struct bit_writer bits_write_to(uint8_t *bytes, size_t size)
{
    return (struct bit_writer){.bytes = bytes, .room = size * BYTE};
}

/* The largest value with this number of bits. */
static uint32_t largest(int width)
{
    return UINT32_MAX >> (WIDEST - width);
}

void bits_put(struct bit_writer *w, uint32_t value, int width)
{
    if (w->failed || width < 1 || width > WIDEST || value > largest(width)
        || (size_t)width > w->room - w->used) {
        w->failed = true;
        return;
    }
    for (int i = width - 1; i >= 0; i--) {
        uint8_t mask = (uint8_t)(0x80U >> (w->used % BYTE));
        uint8_t *byte = &w->bytes[w->used / BYTE];

        if ((value >> i & 1U) != 0) {
            *byte = (uint8_t)(*byte | mask);
        } else {
            *byte = (uint8_t)(*byte & ~mask);
        }
        w->used++;
    }
}

void bits_put_signed(struct bit_writer *w, int32_t value, int width)
{
    if (width < 2 || width > WIDEST) {
        w->failed = true;
        return;
    }

    int32_t highest = (int32_t)largest(width - 1);

    if (value > highest || value < -highest - 1) {
        w->failed = true;
        return;
    }
    bits_put(w, (uint32_t)value & largest(width), width);
}

size_t bits_bytes_used(const struct bit_writer *w)
{
    return (w->used + BYTE - 1) / BYTE;
}

struct bit_reader bits_read_from(const uint8_t *bytes, size_t size)
{
    return (struct bit_reader){.bytes = bytes, .size = size * BYTE};
}

uint32_t bits_get(struct bit_reader *r, int width)
{
    uint32_t value = 0;

    if (r->failed || width < 1 || width > WIDEST || (size_t)width > bits_left(r)) {
        r->failed = true;
        return 0;
    }
    for (int i = 0; i < width; i++) {
        uint32_t byte = r->bytes[r->used / BYTE];

        value = value << 1 | (byte >> (BYTE - 1 - r->used % BYTE) & 1U);
        r->used++;
    }
    return value;
}

int32_t bits_get_signed(struct bit_reader *r, int width)
{
    if (width < 2) {
        r->failed = true;
        return 0;
    }

    uint32_t value = bits_get(r, width);

    if (r->failed || value <= largest(width - 1)) {
        return (int32_t)value;
    }
    /* negative: the distance to the largest value, without any overflow */
    return -(int32_t)(largest(width) - value) - 1;
}

size_t bits_left(const struct bit_reader *r)
{
    return r->size - r->used;
}
```

`bits_get_signed` needs a second look. For 12 bits and the value 4013, `largest(12)` is 4095. The distance is 82, and `-82 - 1` is -83. In this way, there is no overflow even for 32 bits, and no conversion of a value that is too large.

`message.c`:

```c file=message.c part
#include "message.h"

#include <string.h>
#include "bits.h"

enum { START = 0xA5, HEAD = 2, TAIL = 1, PRINTABLE_FIRST = 32, PRINTABLE_LAST = 126 };

/* CRC-8 with the polynomial 0x07. */
static uint8_t crc8(const uint8_t *bytes, size_t size)
{
    uint8_t crc = 0;

    for (size_t i = 0; i < size; i++) {
        crc ^= bytes[i];
        for (int bit = 0; bit < 8; bit++) {
            unsigned int shifted = (unsigned int)crc << 1;

            crc = (uint8_t)((crc & 0x80U) != 0 ? shifted ^ 0x07U : shifted);
        }
    }
    return crc;
}

static bool is_printable(int c)
{
    return c >= PRINTABLE_FIRST && c <= PRINTABLE_LAST;
}

/* Fails for a negative value as well: as uint32_t, it is far too large. */
static void put(struct bit_writer *w, int value, int width)
{
    bits_put(w, (uint32_t)value, width);
}

static void put_text(struct bit_writer *w, const char *text)
{
    size_t length = strlen(text);

    if (length < 1 || length > TEXT_MAX) {
        w->failed = true;
        return;
    }
    put(w, (int)length, 5);
    for (size_t i = 0; i < length; i++) {
        if (!is_printable((unsigned char)text[i])) {
            w->failed = true;
        }
        put(w, (unsigned char)text[i] & 0x7F, 7);
    }
}

size_t message_encode(const struct message *m, uint8_t *frame, size_t size)
{
    uint8_t payload[PAYLOAD_MAX] = {0};
    struct bit_writer w = bits_write_to(payload, sizeof payload);

    put(&w, (int)m->kind, 4);
    put(&w, m->sensor, 6);
    put(&w, m->number, 6);
    switch (m->kind) {
    case MESSAGE_TEMPERATURE:
        bits_put_signed(&w, m->as.temperature.tenths, 12);
        put(&w, m->as.temperature.battery, 4);
        break;
    case MESSAGE_DOOR:
        put(&w, m->as.door.open, 1);
        put(&w, m->as.door.count, 10);
        break;
    case MESSAGE_TEXT:
        put_text(&w, m->as.text);
        break;
    default:
        return 0;
    }

    size_t length = bits_bytes_used(&w);

    if (w.failed || size < HEAD + length + TAIL) {
        return 0;
    }
    frame[0] = START;
    frame[1] = (uint8_t)length;
    memcpy(frame + HEAD, payload, length);
    frame[HEAD + length] = crc8(frame + 1, 1 + length);
    return HEAD + length + TAIL;
}

static void get_text(struct bit_reader *r, char *text)
{
    uint32_t length = bits_get(r, 5);

    if (length < 1) {
        r->failed = true;
    }
    for (uint32_t i = 0; i < length; i++) {
        uint32_t c = bits_get(r, 7);

        if (!is_printable((int)c)) {
            r->failed = true;
            return;
        }
        text[i] = (char)c;
    }
    text[length] = '\0';
}

enum decode_result message_decode(struct message *m, const uint8_t *frame, size_t size)
{
    struct message result = {.kind = MESSAGE_TEMPERATURE};

    if (size < HEAD + 1 + TAIL) {
        return DECODE_SHORT;
    }
    if (frame[0] != START) {
        return DECODE_START;
    }

    size_t length = frame[1];

    if (length < 1 || length > PAYLOAD_MAX || size != HEAD + length + TAIL) {
        return DECODE_LENGTH;
    }
    if (frame[HEAD + length] != crc8(frame + 1, 1 + length)) {
        return DECODE_DAMAGED;
    }

    struct bit_reader r = bits_read_from(frame + HEAD, length);
    uint32_t kind = bits_get(&r, 4);

    result.sensor = (int)bits_get(&r, 6);
    result.number = (int)bits_get(&r, 6);
    switch (kind) {
    case MESSAGE_TEMPERATURE:
        result.as.temperature.tenths = bits_get_signed(&r, 12);
        result.as.temperature.battery = (int)bits_get(&r, 4);
        break;
    case MESSAGE_DOOR:
        result.as.door.open = bits_get(&r, 1) != 0;
        result.as.door.count = (int)bits_get(&r, 10);
        break;
    case MESSAGE_TEXT:
        get_text(&r, result.as.text);
        break;
    default:
        return DECODE_CONTENT;
    }
    result.kind = (enum message_kind)kind;

    /* Only filling bits may be left: fewer than 8, and all of them 0. */
    size_t rest = bits_left(&r);

    if (r.failed || rest >= 8 || (rest > 0 && bits_get(&r, (int)rest) != 0)) {
        return DECODE_CONTENT;
    }
    *m = result;
    return DECODE_OK;
}
```

And the program:

```c file=ex1.c with="message.c bits.c" flags="-Wshadow -Wconversion" input="temperature 5 12 -83 9\ndoor 3 13 open 250\ntext 7 14 all is well\ntemperature 5 12 9000 9\ndoor 64 0 open 1\ndecode a5 04 11 4c fa d9 15\n"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "message.h"

enum { LINE = 200 };

static void print_frame(const uint8_t *frame, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        printf("%s%02x", i > 0 ? " " : "", (unsigned int)frame[i]);
    }
    printf("\n");
}

static void print_message(const struct message *m)
{
    printf("sensor %d, number %d: ", m->sensor, m->number);
    switch (m->kind) {
    case MESSAGE_TEMPERATURE: {
        int tenths = m->as.temperature.tenths;
        int size = tenths < 0 ? -tenths : tenths;

        printf("%s%d.%d degrees, battery %d\n", tenths < 0 ? "-" : "",
               size / 10, size % 10, m->as.temperature.battery);
        break;
    }
    case MESSAGE_DOOR:
        printf("door %s, opened %d times\n", m->as.door.open ? "open" : "closed",
               m->as.door.count);
        break;
    case MESSAGE_TEXT:
        printf("\"%s\"\n", m->as.text);
        break;
    }
}

static const char *reason(enum decode_result result)
{
    switch (result) {
    case DECODE_OK:      return "ok";
    case DECODE_SHORT:   return "too short";
    case DECODE_START:   return "no start byte";
    case DECODE_LENGTH:  return "wrong length";
    case DECODE_DAMAGED: return "damaged";
    case DECODE_CONTENT: return "content not understood";
    }
    return "?";
}

/* Reads pairs of hex digits, with or without spaces between them.
   false if there is anything else, or too much. */
static bool read_hex(const char *text, uint8_t *bytes, size_t room, size_t *size)
{
    *size = 0;
    while (true) {
        unsigned int value = 0;

        text += strspn(text, " ");
        if (*text == '\0') {
            return true;
        }
        if (*size == room || !isxdigit((unsigned char)text[0])
            || !isxdigit((unsigned char)text[1]) || sscanf(text, "%2x", &value) != 1) {
            return false;
        }
        bytes[*size] = (uint8_t)value;
        (*size)++;
        text += 2;
    }
}

static void decode_line(const char *hex)
{
    uint8_t frame[FRAME_MAX + 1];
    size_t size = 0;
    struct message m;

    if (!read_hex(hex, frame, sizeof frame, &size)) {
        printf("not understood\n");
        return;
    }

    enum decode_result result = message_decode(&m, frame, size);

    if (result != DECODE_OK) {
        printf("refused: %s\n", reason(result));
        return;
    }
    print_message(&m);
}

/* Turns a line into a message. false if it has another form. */
static bool read_message(const char *line, struct message *m)
{
    char word[8] = "";
    int text_at = 0;

    if (sscanf(line, "temperature %d %d %d %d", &m->sensor, &m->number,
               &m->as.temperature.tenths, &m->as.temperature.battery) == 4) {
        m->kind = MESSAGE_TEMPERATURE;
        return true;
    }
    if (sscanf(line, "door %d %d %7s %d", &m->sensor, &m->number, word,
               &m->as.door.count) == 4) {
        m->kind = MESSAGE_DOOR;
        m->as.door.open = strcmp(word, "open") == 0;
        return m->as.door.open || strcmp(word, "closed") == 0;
    }
    if (sscanf(line, "text %d %d %n", &m->sensor, &m->number, &text_at) == 2
        && text_at > 0 && strlen(line + text_at) <= TEXT_MAX) {
        m->kind = MESSAGE_TEXT;
        strcpy(m->as.text, line + text_at);
        return true;
    }
    return false;
}

int main(void)
{
    char line[LINE] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct message m = {.kind = MESSAGE_TEMPERATURE};
        uint8_t frame[FRAME_MAX];

        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "decode ", 7) == 0) {
            decode_line(line + 7);
            continue;
        }

        size_t size = read_message(line, &m) ? message_encode(&m, frame, sizeof frame) : 0;

        if (size == 0) {
            printf("not possible\n");
        } else {
            print_frame(frame, size);
        }
    }
    return 0;
}
```

```output for=ex1.c
temperature 5 12 -83 9
a5 04 11 4c fa d9 15
door 3 13 open 250
a5 04 20 cd 9f 40 b8
text 7 14 all is well
a5 0d 31 ce 5e 1d 9b 10 69 e6 83 be 5d 9b 00 78
temperature 5 12 9000 9
not possible
door 64 0 open 1
not possible
decode a5 04 11 4c fa d9 15
sensor 5, number 12: -8.3 degrees, battery 9
```

```output for=ex1.c input="decode a5 04 20 cd 9f 40 b8\ndecode a50d31ce5e1d9b1069e683be5d9b0078\ndecode a5 04\ndecode 00 04 11 4c fa d9 15\ndecode a5 05 11 4c fa d9 15\ndecode a5 04 11 4c fb d9 15\ndecode a5 0\nhello\n"
decode a5 04 20 cd 9f 40 b8
sensor 3, number 13: door open, opened 250 times
decode a50d31ce5e1d9b1069e683be5d9b0078
sensor 7, number 14: "all is well"
decode a5 04
refused: too short
decode 00 04 11 4c fa d9 15
refused: no start byte
decode a5 05 11 4c fa d9 15
refused: wrong length
decode a5 04 11 4c fb d9 15
refused: damaged
decode a5 0
not understood
hello
not possible
```

```output for=ex1.c input="decode a5 04 91 41 00 00 22\ndecode a5 04 31 41 08 70 22\ndecode a5 04 21 41 80 61 2c\ndecode a5 04 31 41 fc 10 45\ntext 1 1 1234567890123456789012345678901\ntext 1 1 12345678901234567890123456789012\n"
decode a5 04 91 41 00 00 22
refused: content not understood
decode a5 04 31 41 08 70 22
refused: content not understood
decode a5 04 21 41 80 61 2c
refused: content not understood
decode a5 04 31 41 fc 10 45
refused: content not understood
text 1 1 1234567890123456789012345678901
a5 1e 30 41 fb 16 4c da 35 6c dd c3 96 0c 59 33 68 d5 b3 77 0e 58 31 64 cd a3 56 cd dc 39 60 c4 68
text 1 1 12345678901234567890123456789012
not possible
```

In the last test, the first four frames have a *correct* checksum. The kind is 9, a text contains the character 7 (which makes a terminal beep), a bit is set in the part that should be empty, and a text says that it has 31 characters although the frame ends after 4 bytes. All of them are refused because of their content.

The test program:

```c file=test-frames.c with="message.c bits.c" flags="-Wshadow -Wconversion"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bits.h"
#include "message.h"

static uint32_t next_random(void)
{
    static uint32_t state = 2463534242U;

    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

/* 1. The packer alone, at its limits. */
static void test_bits(void)
{
    uint8_t bytes[8] = {0};
    struct bit_writer w = bits_write_to(bytes, sizeof bytes);

    bits_put(&w, 5, 3);
    bits_put_signed(&w, -1, 5);
    bits_put(&w, UINT32_MAX, 32);
    bits_put_signed(&w, INT32_MIN, 24);
    assert(w.failed);                   /* does not fit into 24 bits */
    assert(bytes[0] == 0xBF && bytes[4] == 0xFF);

    struct bit_reader r = bits_read_from(bytes, 5);

    assert(bits_get(&r, 3) == 5);
    assert(bits_get_signed(&r, 5) == -1);
    assert(bits_get(&r, 32) == UINT32_MAX && !r.failed);
    assert(bits_get(&r, 1) == 0 && r.failed);

    w = bits_write_to(bytes, sizeof bytes);
    bits_put_signed(&w, INT32_MIN, 32);
    bits_put_signed(&w, INT32_MAX, 32);
    assert(!w.failed);
    r = bits_read_from(bytes, sizeof bytes);
    assert(bits_get_signed(&r, 32) == INT32_MIN);
    assert(bits_get_signed(&r, 32) == INT32_MAX);
}

/* 2. What goes in comes out again. */
static void test_there_and_back(void)
{
    uint8_t frame[FRAME_MAX];

    for (int tenths = -2048; tenths <= 2047; tenths++) {
        struct message in = {.kind = MESSAGE_TEMPERATURE, .sensor = 63, .number = 1,
                             .as.temperature = {.tenths = tenths, .battery = 15}};
        struct message out;
        size_t size = message_encode(&in, frame, sizeof frame);

        assert(size == 7);
        assert(message_decode(&out, frame, size) == DECODE_OK);
        assert(out.sensor == 63 && out.number == 1);
        assert(out.as.temperature.tenths == tenths && out.as.temperature.battery == 15);
    }

    struct message bad = {.kind = MESSAGE_TEMPERATURE, .as.temperature.tenths = 2048};

    assert(message_encode(&bad, frame, sizeof frame) == 0);
    bad.as.temperature.tenths = 0;
    bad.sensor = -1;
    assert(message_encode(&bad, frame, sizeof frame) == 0);
}

/* 3. Each single flipped bit is noticed. */
static void test_one_bit(void)
{
    struct message m = {.kind = MESSAGE_TEXT, .sensor = 7, .as.text = "pump 2 is running"};
    uint8_t frame[FRAME_MAX];
    size_t size = message_encode(&m, frame, sizeof frame);

    assert(size > 0);
    for (size_t i = 0; i < size * 8; i++) {
        frame[i / 8] ^= (uint8_t)(1U << i % 8);
        assert(message_decode(&m, frame, size) != DECODE_OK);
        frame[i / 8] ^= (uint8_t)(1U << i % 8);
    }
    assert(message_decode(&m, frame, size) == DECODE_OK);
}

/* 4. Rubbish. Whatever is accepted must give the same bytes again. */
static int test_rubbish(int rounds)
{
    int accepted = 0;

    for (int i = 0; i < rounds; i++) {
        uint8_t frame[FRAME_MAX];
        uint8_t again[FRAME_MAX];
        struct message m;
        size_t length = 1 + next_random() % 6;
        size_t size = length + 3;

        for (size_t k = 0; k < size; k++) {
            frame[k] = (uint8_t)next_random();
        }
        frame[0] = 0xA5;
        frame[1] = (uint8_t)length;
        frame[2] &= 0x3F;               /* a kind from 0 to 3 */
        if (message_decode(&m, frame, size) == DECODE_OK) {
            accepted++;
            assert(message_encode(&m, again, sizeof again) == size);
            assert(memcmp(frame, again, size) == 0);
        }
    }
    return accepted;
}

int main(void)
{
    test_bits();
    test_there_and_back();
    test_one_bit();
    printf("%d of 1000000 pieces of rubbish accepted\n", test_rubbish(1000000));
    printf("all tests passed\n");
    return 0;
}
```

```output for=test-frames.c
146 of 1000000 pieces of rubbish accepted
all tests passed
```

A few of the million pieces were accepted. That is no mistake: by chance, they were correct messages. For each of them, encoding gave the same bytes again.
:::
:::

### Why no structure with bit-fields?

One could write the content as a structure, with `unsigned int kind : 4;` and so on, and copy it with `memcpy`. On your PC, that might even work. But the standard does not say in which order bit-fields lie in memory. So the PC and the chip could see the same bytes differently. In [Portability](13-01-portability.md), this was "implementation-defined". Shifting and masking gives the same result everywhere.

::: in-firmware The same module on both sides
`bits.c` and `message.c` do not use `printf`, `malloc` or files. So they can be translated for the chip without a change:

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -Wall -Wextra -Wpedantic -Os -mcpu=cortex-m3 -mthumb -c bits.c message.c
$ arm-none-eabi-size bits.o message.o
   text	   data	    bss	    dec	    hex	filename
    316	      0	      0	    316	    13c	bits.o
    624	      0	      0	    624	    270	message.o
```

The column `text` is what they need in flash: together, it is about one kilobyte. The sensor uses only the encoder, and the receiver only the decoder. But the tests run on the PC, with all sanitizers. This is the great advantage of modules without a connection to the hardware.
:::

## Seven mistakes in twenty lines [Core]

A colleague has written a small decoder for another device. It sends its status as bytes: two for its number, four for the seconds since it was switched on, and one for the count of temperatures. Then come the temperatures, one byte each, from -128 to 127. All numbers have the highest byte first.

The colleague has tested it with one message, `00 01 00 00 00 64 02 14 15`: device 1, up 100 s, 20 and 21 degrees. The program printed `device 256` in place of `device 1`. "Only a small thing", says the colleague, "the rest is right." It is not. In the function `print_status`, there are **seven** mistakes, and all of them belong to this part of the book.

::: exercise 2 Find all seven
Repair `print_status`. The rest of the program is right. Save the whole program as `my-work/13-99/ex2.c`.

```c file=ex2-starter.c starter
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { HEAD = 7, SIZE = 300 };

/* bytes 0, 1: device. 2 to 5: seconds. 6: count. Then count temperatures. */
static bool print_status(const uint8_t *bytes, size_t size)
{
    uint8_t needed = HEAD + bytes[6];

    if (size != needed) {
        return false;
    }

    uint16_t device = *(const uint16_t *)bytes;
    long seconds = bytes[2] << 24 | bytes[3] << 16 | bytes[4] << 8 | bytes[5];

    printf("device %d, up %ld s,", device, seconds);
    for (char i = 0; i < bytes[6]; i++) {
        printf(" %d", bytes[HEAD + i]);
    }
    printf("\n");
    return true;
}

/* Reads pairs of hex digits. Returns their number, or 0 if something is wrong. */
static size_t read_hex(const char *text, uint8_t *bytes, size_t room)
{
    size_t size = 0;
    unsigned int value = 0;

    for (; isxdigit((unsigned char)text[0]) && isxdigit((unsigned char)text[1]); text += 2) {
        if (size == room || sscanf(text, "%2x", &value) != 1) {
            return 0;
        }
        bytes[size] = (uint8_t)value;
        size++;
    }
    return *text == '\0' ? size : 0;
}

int main(void)
{
    static char line[2 * SIZE + 2];
    static uint8_t bytes[SIZE];

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';

        size_t size = read_hex(line, bytes, sizeof bytes);

        if (!print_status(bytes, size)) {
            printf("refused\n");
        }
    }
    return 0;
}
```

For the input

```
000100000064021415
0002ee6b280002fb64
000300000064031415
0004
```

it should print

```
device 1, up 100 s, 20 21
device 2, up 4000000000 s, -5 100
refused
refused
```

It also has to work with 255 temperatures, and on a chip on which `char` has no sign and `long` has 32 bits.

Before you change anything, make a list: the line, what is wrong, and in which chapter you have read about it.

::: hint
Which values are read before it is certain that they exist?
:::

::: hint
Look at the type of each variable, and ask: what is the largest value that must fit into it? There are three variables for which the answer is unpleasant: `needed`, `seconds` and `i`.
:::

::: hint
What is the type of `bytes[2]` in the moment in which it is shifted?
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion" input="000100000064021415\n0002ee6b280002fb64\n000300000064031415\n0004\n"
#include <ctype.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { HEAD = 7, SIZE = 300 };

/* bytes 0, 1: device. 2 to 5: seconds. 6: count. Then count temperatures. */
static bool print_status(const uint8_t *bytes, size_t size)
{
    if (size < HEAD || size != (size_t)HEAD + bytes[6]) {
        return false;
    }

    unsigned int device = (unsigned int)bytes[0] << 8 | bytes[1];
    uint32_t seconds = (uint32_t)bytes[2] << 24 | (uint32_t)bytes[3] << 16
                       | (uint32_t)bytes[4] << 8 | bytes[5];

    printf("device %u, up %" PRIu32 " s,", device, seconds);
    for (size_t i = HEAD; i < size; i++) {
        int value = bytes[i];

        printf(" %d", value < 128 ? value : value - 256);
    }
    printf("\n");
    return true;
}

/* Reads pairs of hex digits. Returns their number, or 0 if something is wrong. */
static size_t read_hex(const char *text, uint8_t *bytes, size_t room)
{
    size_t size = 0;
    unsigned int value = 0;

    for (; isxdigit((unsigned char)text[0]) && isxdigit((unsigned char)text[1]); text += 2) {
        if (size == room || sscanf(text, "%2x", &value) != 1) {
            return 0;
        }
        bytes[size] = (uint8_t)value;
        size++;
    }
    return *text == '\0' ? size : 0;
}

int main(void)
{
    static char line[2 * SIZE + 2];
    static uint8_t bytes[SIZE];

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';

        size_t size = read_hex(line, bytes, sizeof bytes);

        if (!print_status(bytes, size)) {
            printf("refused\n");
        }
    }
    return 0;
}
```

```output for=ex2.c
000100000064021415
device 1, up 100 s, 20 21
0002ee6b280002fb64
device 2, up 4000000000 s, -5 100
000300000064031415
refused
0004
refused
```

| No. | Line | Mistake | Chapter |
|---|---|---|---|
| 1 | `HEAD + bytes[6]` at the beginning | `bytes[6]` is read although the message may be shorter. An old value stands there. | check first, then read: 13-02 |
| 2 | `uint8_t needed` | from 249 temperatures on, `HEAD + bytes[6]` does not fit into 8 bits. Correct messages are refused. | 13-02 |
| 3 | `*(const uint16_t *)bytes` | wrong order of the bytes on a PC, strict aliasing, and perhaps an address that is not aligned | 13-03, 13-04 |
| 4 | `bytes[2] << 24` | `bytes[2]` becomes a signed `int`. From 128 on, the shift is undefined. | 13-02 |
| 5 | `long seconds` | with 32 bits, as on a chip or in Windows, it cannot hold 4 billion. | 13-01 |
| 6 | `char i` | if `char` has a sign, `i` never gets larger than 127. With 200 temperatures, the loop does not end. | 13-01 |
| 7 | `bytes[HEAD + i]` | is never negative. -5 was sent, and 251 is printed. | 13-06 |

Which tool finds what? UBSan reports number 4, but only if the second message is among the tests. The others are not found by any sanitizer with these four lines. For numbers 2 and 6, one needs a long message:

```console setup="gcc -std=c17 -g -fsanitize=address,undefined ex2.c -o ex2"
$ { printf '00050000003cff'; for i in $(seq 255); do printf '07'; done; echo; } > long.txt
$ ./ex2 < long.txt | cut -c1-40
device 5, up 60 s, 7 7 7 7 7 7 7 7 7 7 7
$ ./ex2 < long.txt | wc -w
260
```

255 temperatures and the five words before them.
:::
:::

::: mistake The tests contain only messages that the program itself has built
The encoder and the decoder are written by the same person, on the same day. The tests send messages there and back, and all of them pass.

**What you see:** together, both work perfectly. With the device of another manufacturer, nothing works.

**Why:** if you have understood a rule wrongly, for example the order of the bits, you have built it in wrongly *twice*. Both mistakes cancel each other out.

**How to avoid it:** at least one test needs bytes that do not come from your own program: an example from the description, calculated by hand, or recorded from a real device. That is why `a5 04 11 4c fa d9 15` stands in the task.
:::

::: tip Make it yours
- **Faster packing.** `bits_get` takes one bit at a time. Change it so that it takes as many bits as possible from each byte. The tests tell you at once whether it is still right.
- **A fourth kind.** For example wind, with speed and direction. How many places in the program must be changed? With `-Wall`, does the compiler find a forgotten `case`?
- **A stream.** In reality, no lines arrive, but single bytes without an end. Write a function that gets one byte at a time, and reports when a frame is complete. What does it do if `a5` also occurs in the middle of the content?
- **C23.** Rewrite it with `enum message_kind : uint8_t`, `[[nodiscard]]`, `nullptr` and `static_assert`. What has become clearer?
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 13.

```quiz
Q: Two threads execute `count++` a million times each, without a lock. `count` is a `volatile int`. What is the result?
- [ ] 2,000,000, because of `volatile` :: `volatile` makes each access happen. But reading, adding and writing are still three steps.
- [x] It is undefined behaviour, a data race :: Yes. Take an `atomic_int` or a mutex.
- [ ] 1,000,000 :: This could happen, but nothing promises it.
why: `volatile` is for registers and signal handlers, not for threads.

Q: `int values[5]; int *p = &values[2];` What is `p[-1]`?
- [ ] undefined behaviour in any case :: Only if one leaves the array.
- [x] `values[1]` :: Yes. `p[-1]` is `*(p - 1)`, and this is still inside the array.
- [ ] a compiler error :: Negative indices are allowed for pointers.
why: What counts is whether the address belongs to the array.

Q: What is the safest way to look at the 4 bytes of a `float` as a `uint32_t`?
- [ ] `*(uint32_t *)&f` :: This breaks the rules of strict aliasing.
- [ ] `(uint32_t)f` :: This converts the *value*. 1.5 becomes 1.
- [x] `memcpy(&bits, &f, sizeof bits)` :: Yes. And the compiler makes a single instruction out of it.
why: `memcpy` copies bytes, and does not care about types.

Q: `if (a + b < a)` should find an overflow of two `int`. What does GCC do with `-O2`?
- [x] It may remove the check for a positive `b` :: Yes. A signed overflow is undefined, so the compiler assumes that there is none.
- [ ] It stops the program at an overflow :: Only with UBSan or `-ftrapv`.
- [ ] The check works, because C23 prescribes two's complement :: Only for storing. The overflow is still undefined.
why: Check before you calculate, or use `ckd_add`.

Q: A function in a header is `static inline`. Ten `.c` files include it. What does the linker say?
- [ ] multiple definition :: This would be so without `static` and `inline`.
- [x] nothing :: Yes. Each file has its own copy, or none at all if it was inserted everywhere.
- [ ] undefined reference :: Each file contains the definition.
why: `static` keeps the name inside its own file.

Q: What is allowed in a signal handler?
- [ ] `printf` :: It could have been interrupted in the middle, and would then be called a second time.
- [ ] `malloc` :: The notes of the heap could be half finished.
- [x] writing to a `volatile sig_atomic_t` :: Yes. The main program looks at it later.
why: Do as little as possible, and do the rest in the main loop.

Q: One thread sets `ready` with `memory_order_release`. What must the other one do, so that it sees everything that was written before?
- [ ] read `ready` with `memory_order_relaxed` :: Then it may see `ready`, but old data.
- [x] read `ready` with `memory_order_acquire`, and see the new value :: Yes. The two belong together.
- [ ] wait for a short time :: Time gives no guarantee.
why: Without special reasons, use the default order. It contains both.

Q: A file was written with `fwrite` of a whole structure. On another computer, the numbers are wrong. What is *not* a possible reason?
- [ ] another order of the bytes :: This is possible.
- [ ] other padding bytes :: This is possible, too.
- [x] `fwrite` rounds the numbers :: Yes, this never happens. It copies bytes.
why: Write each field on its own, in a fixed order.

Q: `make` prints `undefined reference to 'encode(int)'`. What is the cause?
- [ ] A header is missing :: Then the *compiler* would complain, and earlier.
- [x] A C++ file calls a C function without `extern "C"` :: Yes. The type in brackets shows a name from C++.
- [ ] `-lm` is missing :: Then a name such as `sqrt` would stand there, without a type.
why: A C compiler puts no types into the names.

Q: In inline assembly, a template writes into the memory at the address in `%0`. What must the form contain?
- [ ] `"cc"` :: These are the flags.
- [x] `"memory"`, or the variable as an output with `m` :: Yes. Otherwise, the compiler goes on using old values.
- [ ] nothing, GCC sees that :: GCC cannot read the template.
why: What is not in the form does not exist for GCC.

Q: What does `unsigned _BitInt(12) a = 4095; a++;` give in C23?
- [ ] 4096 :: This needs 13 bits.
- [x] 0 :: Yes. Unsigned types wrap around at their width.
- [ ] undefined behaviour :: That would be so for a signed type.
why: It is the same rule as for `uint8_t`, only with 12 bits.

Q: `static const char *const names[] = {"off", "on"};` stands outside of functions. Which statement is true?
- [ ] `static` protects the texts against changes :: That is the task of `const`. `static` says that only this file sees the name.
- [ ] The second `const` could be left out without any effect :: Then `names[0] = "new";` would be allowed.
- [x] Neither the texts nor the list can be changed through `names` :: Yes. The first `const` protects the texts, and the second one the pointers in the list.
why: To the left of the star, a qualifier belongs to what is pointed to, and to the right of it, to the pointer.

Q: Your decoder accepts a frame, encodes the message again, and gets *other* bytes. What does this mean?
- [ ] Nothing, as long as the message is right :: Then there are two forms for the same message, and one of them was not checked.
- [ ] The checksum is too short :: It was right.
- [x] The decoder has overlooked something, for example bits left over that are not 0 :: Yes. So this is a good test with random input.
why: For each message, there should be exactly one correct frame.
```

## Summary [Core]

::: summary
- Every field can be correct, and the *sum* wrong. Check combinations, too.
- First the length, then the checksum, then the content, and at the end: is something left over?
- A checksum protects against chance, and not against intention.
- A mark such as `failed` that remains set makes many checks into one.
- Nothing is handed over before everything has been checked.
- Test with rubbish, and with at least one example that you have not built yourself.

| Building block | Where it is in the solution |
|---|---|
| fields of any width | `bits_put`, `bits_get` in `bits.c` |
| a sign without overflow | `bits_get_signed` |
| all checks in one place | `message_decode` in `message.c` |
| only complete results | `struct message result`, copied at the end |
| a million random frames | `test_rubbish` in `test-frames.c` |
:::

This was a long part, and a difficult one. You have seen where the ground of the language is firm, and where it only looks firm. In Part 14, something quite different comes: how to arrange data so that a program is still fast with a million entries. It begins with a question that needs no computer at all: how does one *count* work?
