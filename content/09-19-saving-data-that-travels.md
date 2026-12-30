# Saving data that travels

Somebody sends you a file with one single number in it. It is four bytes long. You open it with a tool that shows bytes in hex, such as the one from [Part 7](07-99-wrap-up.md), and see:

`00 00 03 e8`

Which number is it? 1000, says one colleague: `03e8` is 1000. 3,892,510,720, says the other one, and shows you their program, which reads the four bytes with `fread` into a `uint32_t`:

```c file=which.c
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const unsigned char file_content[4] = {0x00, 0x00, 0x03, 0xe8};
    uint32_t number = 0;

    memcpy(&number, file_content, sizeof number);       /* the same as fread */
    printf("%u\n", (unsigned int)number);
    return 0;
}
```

```output for=which.c
3892510720
```

Both have calculated correctly. (`memcpy` and `fread` only copy the bytes. But when the program then uses them as a `uint32_t`, a PC takes the first byte as the lowest one. A computer that does it the other way round would print 1000 here.) The bytes in the file do not say in which *order* they are meant to be read. Whoever wrote the file knew it. And if they have not told anybody, the file is a riddle.

Data that stays in your program can look however it likes. But as soon as it *travels*, to another computer, through a cable, or simply into the future, it needs a written agreement. This is called a **format**.

::: goals
- Write numbers so that every computer reads them the same way
- Design a small file format with an identification, a version and lengths
- Read a file with suspicion, because it may be damaged or malicious
- Change a format later, without making old files unreadable
:::

## What can be different [Core]

In [Struct layout](08-06-struct-layout.md), you have seen that a structure looks different in memory from computer to computer. Here is the complete list of what may differ if you simply write memory into a file:

| What | Example |
|---|---|
| the order of the bytes | 1000 is `e8 03 00 00` or `00 00 03 e8` |
| the size of the types | `long` has 4 or 8 bytes |
| the gaps in structures | 0, 3 or 7 bytes of padding |
| what is in the gaps | anything at all |
| the size and the numbers of an `enum` | somebody inserts a new name in front of `ERROR_FULL`, and now it is a different number |

The remedy is always the same: **do not store memory, but values.** This is called **serialising**: you take each value by itself, and turn it into a fixed sequence of bytes that you have laid down in writing.

There are two orders for this. **Little-endian**: the lowest byte first. This is how PCs, most telephones and most microcontrollers have it in their memory. **Big-endian**: the highest byte first, as one writes numbers on paper. This is usual in the protocols of the internet, and is therefore called *network byte order*. Which one you choose does not matter. But you must write it down.

## Writing and reading, byte by byte [Core]

These four small functions are enough for nearly everything. (They are so short that they stand in the header file, as [`static inline`](09-06-inline-functions.md).) They store numbers in little-endian order, and work on *every* computer:

```c file=bytes.h
#ifndef BYTES_H
#define BYTES_H

#include <stdint.h>

static inline void put_u16(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)(value & 0xff);
    out[1] = (uint8_t)(value >> 8);
}

static inline void put_u32(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value & 0xff);
    out[1] = (uint8_t)(value >> 8 & 0xff);
    out[2] = (uint8_t)(value >> 16 & 0xff);
    out[3] = (uint8_t)(value >> 24);
}

static inline uint16_t get_u16(const uint8_t *in)
{
    return (uint16_t)(in[0] | (uint32_t)in[1] << 8);
}

static inline uint32_t get_u32(const uint8_t *in)
{
    return in[0] | (uint32_t)in[1] << 8 | (uint32_t)in[2] << 16 | (uint32_t)in[3] << 24;
}

#endif
```

```c file=round-trip.c
#include <assert.h>
#include <stdio.h>
#include "bytes.h"

int main(void)
{
    uint8_t buffer[6] = {0};

    put_u32(buffer, 1000);
    put_u16(buffer + 4, 0xABCD);
    for (int i = 0; i < 6; i++) {
        printf("%02x ", buffer[i]);
    }
    printf("\n");
    assert(get_u32(buffer) == 1000);
    assert(get_u16(buffer + 4) == 0xABCD);
    return 0;
}
```

```output for=round-trip.c
e8 03 00 00 cd ab
```

Follow the number 1000 through `put_u32`. In hex, it is `0x000003e8`:

| Code | Result | Why |
|---|---|---|
| `value & 0xff` | `e8` | the mask keeps the lowest 8 bits |
| `value >> 8 & 0xff` | `03` | `000003e8` moved by two hex digits is `00000003` |
| `value >> 16 & 0xff` | `00` | only zeros are left |
| `value >> 24` | `00` | only 8 bits are left, so no mask is needed |

`get_u32` goes the other way. It pushes each byte back to its place and joins them with `|`. The bytes that are shifted are first converted to `uint32_t`, so that there is room for the result. `in[0]` stays where it is, and needs no conversion.

Why does this work everywhere? Because `value >> 8` calculates with the *number*, and not with its bytes in memory. The number 1000 is the same on every computer. Only its picture in the memory is different.

How your own computer does it is therefore of no importance at all. You need no `#if` for it, and no question "am I little-endian?". Whoever writes such a question into their program has usually chosen the wrong way.

Negative numbers go through the unsigned type: `put_u32(out, (uint32_t)value)`, and back with `(int32_t)get_u32(in)`. As you know, -1 becomes the largest number, `ffffffff`, and on the way back, it becomes -1 again.

For a `double`, copy its bits into a `uint64_t` with `memcpy`, and store that number in eight bytes, in the same way. Is this `memcpy` not the mistake from the beginning? No, because both variables are in the *same* computer. It keeps a `double` and a `uint64_t` in the same byte order. So the number is the same everywhere, and only the function that writes its eight bytes decides how it looks in the file. You will do this in exercise 2.

::: mental-model A letter abroad
Within your family, you say: "Come at half past six on the third." Everybody knows which month, which part of the day, and where. If you write to a stranger in another country, you write: "2027-02-03, 18:30, Berlin time." You leave nothing open that could be understood in two ways there.

Memory is the family conversation. A format is the letter abroad.

**Where this breaks down:** a stranger can write back and ask. A file cannot be asked. And perhaps you yourself are the stranger, in ten years.
:::

```quiz
Q: Why is `value >> 8 & 0xff` independent of the byte order of the computer?
- [ ] Because the compiler reverses it if necessary :: It has nothing to reverse.
- [ ] Because all computers are little-endian :: Most of them are, but not all.
- [x] Because it calculates with the value, and not with its bytes in memory :: Yes.
why: 1000 divided by 256 is 3 everywhere.
```

## A format of your own [Core]

A good format is described completely before the first line of code. Here is one for the readings of a thermometer. It begins with a *head*, which describes the rest. After it come the *records*, one for each reading. (`u16` and `u32` are the usual short names for whole numbers without a sign, with 16 and 32 bits. `i16` has a sign.)

| Place | Size | Content |
|---|---|---|
| 0 | 4 | the letters `THRM` |
| 4 | 2 | version, at the moment 1 |
| 6 | 2 | number of readings, n |
| 8 | n × 6 | the readings: minute (u32), tenths of a degree (i16) |
| at the end | 4 | checksum: the sum of all bytes before it |

All numbers are little-endian. This table is the format, and not the program. With it, somebody could write a reader in Python, without having seen your source text.

Each part has its purpose:

- **Identification** at the front. So the program recognises a wrong file at once.
- **Version.** If something changes, an old program can say "I do not know this" in place of reading nonsense.
- **Number before the data.** So the reader knows how much is to come.
- **Checksum.** It recognises files that were damaged or are incomplete. The simple sum here finds many errors, but not all (swapped bytes, for example). Real formats often use a CRC, a checksum in which the *position* of each bit counts too. See [Part 17](17-08-uart.md).

```c file=thermo.c
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "bytes.h"

enum { HEAD = 8, RECORD = 6, TAIL = 4, MAX_READINGS = 100, VERSION = 1 };
enum { MAX_BYTES = HEAD + MAX_READINGS * RECORD + TAIL };

struct reading {
    uint32_t minute;
    int16_t tenths;
};

enum load_error { LOAD_OK, LOAD_SHORT, LOAD_NOT_OURS, LOAD_VERSION, LOAD_COUNT, LOAD_CHECKSUM };

static uint32_t checksum(const uint8_t *bytes, size_t size)
{
    uint32_t sum = 0;

    for (size_t i = 0; i < size; i++) {
        sum += bytes[i];
    }
    return sum;
}

/* out must have room for MAX_BYTES. Hands back how many were used. */
static size_t encode(const struct reading *r, uint16_t count, uint8_t *out)
{
    size_t used = HEAD;

    memcpy(out, "THRM", 4);
    put_u16(out + 4, VERSION);
    put_u16(out + 6, count);
    for (uint16_t i = 0; i < count; i++) {
        put_u32(out + used, r[i].minute);
        put_u16(out + used + 4, (uint16_t)r[i].tenths);
        used += RECORD;
    }
    put_u32(out + used, checksum(out, used));
    return used + TAIL;
}

/* Trusts nothing. r must have room for MAX_READINGS. */
static enum load_error decode(const uint8_t *in, size_t size, struct reading *r, uint16_t *count)
{
    if (size < HEAD + TAIL) {
        return LOAD_SHORT;
    }
    if (memcmp(in, "THRM", 4) != 0) {
        return LOAD_NOT_OURS;
    }
    if (get_u16(in + 4) != VERSION) {
        return LOAD_VERSION;
    }

    uint16_t n = get_u16(in + 6);

    if (n > MAX_READINGS || size != (size_t)HEAD + (size_t)n * RECORD + TAIL) {
        return LOAD_COUNT;
    }
    if (get_u32(in + size - TAIL) != checksum(in, size - TAIL)) {
        return LOAD_CHECKSUM;
    }
    for (uint16_t i = 0; i < n; i++) {
        const uint8_t *p = in + HEAD + (size_t)i * RECORD;

        r[i].minute = get_u32(p);
        r[i].tenths = (int16_t)get_u16(p + 4);
    }
    *count = n;
    return LOAD_OK;
}

int main(void)
{
    const struct reading readings[] = {{0, 201}, {10, -35}};
    struct reading back[MAX_READINGS] = {{0, 0}};
    uint8_t bytes[MAX_BYTES] = {0};
    uint16_t count = 0;
    size_t size = encode(readings, 2, bytes);

    for (size_t i = 0; i < size; i++) {
        printf("%02x%s", bytes[i], i + 1 == size || i % 8 == 7 ? "\n" : " ");
    }
    printf("result %d", (int)decode(bytes, size, back, &count));
    printf(", %d readings, the second one: %d\n", count, back[1].tenths);

    bytes[9]++;                                 /* one byte is damaged */
    printf("damaged: %d\n", (int)decode(bytes, size, back, &count));
    printf("cut off: %d\n", (int)decode(bytes, size - 1, back, &count));
    return 0;
}
```

```output for=thermo.c
54 48 52 4d 01 00 02 00
00 00 00 00 c9 00 0a 00
00 00 dd ff ed 03 00 00
result 0, 2 readings, the second one: -35
damaged: 5
cut off: 4
```

The numbers are the places in `enum load_error`, counted from 0. So 0 is `LOAD_OK`, 5 is `LOAD_CHECKSUM`, and 4 is `LOAD_COUNT`: the file that was cut off still has a complete head, but the head says that there should be more.

`encode` and `decode` only work with memory. The file comes in only at the end. For writing, it is `fwrite(bytes, 1, size, file)`. For reading:

```c part
uint8_t bytes[MAX_BYTES + 1] = {0};     /* one more than the largest good file */
size_t size = fread(bytes, 1, sizeof bytes, file);
```

`fread` says how many bytes there really were. If the file is too large, `size` is `MAX_BYTES + 1`, and `decode` refuses it, because this length is never right.
 That `encode` and `decode` know nothing about files has two advantages. One can test them without files. And exactly the same bytes can also be sent through a cable.

## Reading with suspicion [Core]

Look at `decode` once more. It reads *nothing* that it has not checked before. That is not politeness. A file can be broken, cut off, or built by somebody who wants to attack your program. These are the checks, in this order:

1. **Is there enough for the head?** Before that, one may not even look at byte 4.
2. **Is it our format, and a version that we know?**
3. **Do the numbers in it fit together?** The number of readings says how long the file must be. Is it really that long? And does it fit into *our* array?
4. **Is the checksum right?**
5. Only then use the data. And even then, ask whether the values make sense. A temperature of 3000 degrees is not possible in a kitchen. (`decode` leaves this to its caller, who knows where the thermometer is.)

The third point is the most important one. "Number of elements: 60000", but the file has only 20 bytes: whoever believes this reads far beyond the end of the buffer. Many security holes in programs that open pictures, fonts or documents are of exactly this kind. You remember Heartbleed from [Arrays](05-02-arrays.md): there, too, a program believed a length that somebody else had written into the message.

The rule: **every length that comes from outside is a claim, and not a fact.**

```flow alt="Data from outside. Is it long enough for the head? Is the identification right? Is the version known? Do the lengths fit the real size and our memory? Is the checksum right? If any answer is no, refuse with a reason."
Is it long enough for the head? -yes-> Do you know the identification and the version? -yes-> Do the lengths fit the real size? -yes-> Is the checksum right? -yes-> Use the data [good]
Is it long enough for the head? -no-> Refuse: "too short" [bad]
Do you know the identification and the version? -no-> Refuse: "not one of our files", or "too new" [bad]
Do the lengths fit the real size? -no-> Refuse: "wrong length" [bad]
Is the checksum right? -no-> Refuse: "damaged" [bad]
```

## When the format changes [Core]

In a year, you also want to store the humidity. There are two questions. Can the *new* program read *old* files? And can an *old* program, which somebody still uses, read *new* files?

The first one is easy, and you should always do it:

- **Raise the version**, and read both. `if (version == 1) ... else if (version == 2) ...`. What is missing in the old one gets a sensible default value. One always *writes* the newest version.

The second one is possible only if you have thought of it in the first version. Without that, an old program must refuse a new version, and this is all right. These are the ways to prepare for it:

- **Leave something free from the beginning.** A few reserved bytes, which must be 0 at the moment.
- **Store the size of a record** in the head. Then an old program can skip the new part at the end of each record.
- **Blocks with a kind and a length.** Whoever does not know a kind skips it. PNG and many network protocols are built like this.

And one thing you may *never* do: change the meaning of a field without raising the version. Then an old program reads the new file without complaint, and wrongly.

**Text formats** have it easier here. `humidity = 45` is one more line, and an old program passes over it. For settings and small amounts of data, text is therefore nearly always the better choice: readable, repairable by hand, without questions about the byte order. What you have to agree on there are the characters (UTF-8), the line ends, and the decimal point.

::: in-firmware Four bytes that live for ten years
A device stores its settings in a memory that keeps its content without power. After an update, the *new* program finds the data of the *old* one there. Suppose that in the new version, there is one more member in front of the volume. If the program reads the old bytes with its new structure, it takes other bytes for the volume, and suddenly the volume is 48000. That is why at the front of every such area there is a version, and a checksum at the end. At the start: is the checksum right? Which version is it? If it is older, convert it. If nothing is right, take the default values. The first start of a new device is exactly this last case: in such a memory, all bytes are `ff` at the beginning.
:::

## Mistakes everyone makes [Core]

::: mistake Believing the number in the file
```c file=believe.c broken
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    /* the first byte says how many letters follow */
    const uint8_t message[] = {9, 'H', 'i', '!'};

    for (int i = 1; i <= message[0]; i++) {
        printf("%c", message[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=believe.c tool=sanitizer match="believe\.c:10:\d+: runtime error: index 4 out of bounds"
believe.c:10:29: runtime error: index 4 out of bounds for type 'uint8_t [4]'
```

**What you see:** the sanitizer stops the program as soon as it asks for a fifth byte. There are only four.

**Why:** the message claims to have 9 letters, but there are only 3. The length was written by the sender, and they can write whatever they like. Without the sanitizer, this is undefined behaviour. What often happens is that the program prints whatever lies in memory behind the message. A server would send it to a stranger: with bad luck, a password.

**Fixed:** ask how many bytes have *really* arrived, and refuse if the claim does not fit.

```c file=believe-fixed.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t message[] = {9, 'H', 'i', '!'};
    const size_t arrived = sizeof message;

    if (arrived < 1 || message[0] != arrived - 1) {
        printf("refused: the length is wrong\n");
        return 0;
    }
    for (int i = 1; i <= message[0]; i++) {
        printf("%c", message[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=believe-fixed.c
refused: the length is wrong
```

**How to avoid it:** compare every length with what has *really* arrived, before you use it.
:::

::: mistake Writing a number with too few digits
```c file=decimal.c broken
#include <stdio.h>

int main(void)
{
    double value = 0.1 + 0.2;
    double back = 0.0;
    char text[40] = "";

    snprintf(text, sizeof text, "%f", value);
    if (sscanf(text, "%lf", &back) == 1) {
        printf("%s: %s\n", text, back == value ? "the same" : "changed");
    }
    snprintf(text, sizeof text, "%.17g", value);
    if (sscanf(text, "%lf", &back) == 1) {
        printf("%s: %s\n", text, back == value ? "the same" : "changed");
    }
    return 0;
}
```

```output for=decimal.c
0.300000: changed
0.30000000000000004: the same
```

**What you see:** after storing and reading with `%f`, the number is a slightly different one.

**Why:** `%f` writes only six digits after the point. The rest is lost.

**Fixed:** `%.17g` for `double`, and `%.9g` for `float`. (`%g` counts *all* the digits from the first one that is not 0, and not only those after the point. 17 of them are enough for each `double`.) With this, every value survives the journey.

**How to avoid it:** test the way there *and back*, with awkward values: 0.1, very large ones, very small ones, negative ones.
:::

Some shorter ones:

- **`fwrite` of a whole structure** for a file that is to travel. The gaps, the order and the sizes can be different on another computer.
- **`long` or `int` in the description of a format.** Write "32 bits, without a sign, little-endian".
- **No version**, "because it is so simple". It is exactly the simple formats that live longest.
- **Testing only with your own files.** Cut one off in the middle, change one byte, take an empty one. A good test tries *every* length from 0 to the full one.

::: wondering
**Are there ready-made functions for the byte order?** For the network order, `htonl` and `ntohl` (POSIX), and in C23 a header `stdbit.h` with which one can ask for the order. The small functions with shifts are not slower: with `-O2`, the GCC of this book turns the four lines of `put_u32` into one single instruction on a PC.

**Should I invent a format of my own at all?** Often not. For settings, take simple text. For tables, take CSV (one line for each row, with commas between the values). For data that contains other data, there is the text format JSON. For a lot of data that has to be searched, take a small database such as SQLite. A format of your own is worthwhile for small devices and for protocols.

**What about compressing?** This comes on top, with a library such as zlib. First serialise, and then compress.
:::

::: tip Keep an old file
As soon as a version of your format has gone out to other people, put an example file of it into your project, and write a test that reads it. Never change this file again. In five years, it will tell you within a second whether your new program can still understand the old customers.
:::

::: fun-fact The war of the eggs
Why do these words sound so strange, *big-endian* and *little-endian*? They come from the novel *Gulliver's Travels* of 1726. There, two countries fight a long war over the question at which end a boiled egg must be opened: at the big one, or at the little one. The reader sees that the question is not worth a war.

On 1 April 1980, the computer scientist Danny Cohen wrote a paper with the title "On Holy Wars and a Plea for Peace". At that time, the makers of computers were quarrelling about whether the first or the last byte of a number should be sent first. Cohen took the story of the eggs, called the two parties "Big-Endians" and "Little-Endians", and showed that both ways have good reasons.

His conclusion: which end one takes is much less important than that everybody takes the *same* one. On 1 April, people like to publish jokes. But Cohen's question was a serious one. The names have remained to this day.
:::

## Skipping what one does not know [Deeper]

This is the pattern for formats that are allowed to grow: a series of blocks, each with a kind, a length and the content. (It is often called TLV: *type, length, value*.) Here, the kind is one byte, and the length has two bytes. In the program, `%.*s` prints a text with a given number of characters: first comes the number, and then the text.

```c file=blocks.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "bytes.h"

/* Returns false if a block claims more than there is. */
static bool read_blocks(const uint8_t *in, size_t size)
{
    size_t place = 0;

    while (size - place >= 3) {
        uint8_t kind = in[place];
        uint16_t length = get_u16(in + place + 1);
        const uint8_t *content = in + place + 3;

        if (length > size - place - 3) {
            return false;
        }
        if (kind == 'T' && length == 2) {
            printf("temperature %d\n", (int16_t)get_u16(content));
        } else if (kind == 'N') {
            printf("name %.*s\n", (int)length, (const char *)content);
        } else {
            printf("unknown block '%c', skipped %d bytes\n", kind, length);
        }
        place += 3 + (size_t)length;
    }
    return place == size;
}

int main(void)
{
    const uint8_t data[] = {
        'T', 2, 0, 0xC9, 0x00,
        'H', 1, 0, 45,                      /* from a newer version */
        'N', 5, 0, 'c', 'e', 'l', 'l', 'a'
    };

    printf("%s\n", read_blocks(data, sizeof data) ? "ok" : "damaged");
    return 0;
}
```

```output for=blocks.c
temperature 201
unknown block 'H', skipped 1 bytes
name cella
ok
```

This program does not know any humidity. And yet it reads the new file, because the block says itself how long it is. Look at the comparison `length > size - place - 3`. `size - place` is what is left, and because of the condition of the loop, this is at least 3. So the subtraction can never go below 0. With `place + 3 + length > size`, on the other hand, a very large length could make the sum so large that it no longer fits into its type, and starts again at 0. Then the check would say "all right".

## The exact rules [Expert]

- The C standard does not fix the byte order. There can even be mixed forms.
- `(int16_t)value` for a `uint16_t` above 32767 is implementation-defined, and so is `(int32_t)value` for a large `uint32_t`. GCC promises the expected result. C23 prescribes two's complement for storing signed numbers, but leaves this conversion implementation-defined.
- `in[3] << 24` without a cast is dangerous. The `uint8_t` is first promoted to `int`, and from 128 on, the result no longer fits into an `int` of 32 bits. This is undefined. That is why `bytes.h` converts to `uint32_t` *before* shifting. On chips whose `int` has 16 bits, the same happens with `in[1] << 8`.
- The number of digits with which a `double` survives the way through text is called `DBL_DECIMAL_DIG` (17). `%a` writes it exactly in hexadecimal.
- In some countries, one writes a comma in place of the decimal point. If a program switches to the habits of a country with the function `setlocale`, `printf` and `strtod` can use a comma, too. Then other programs cannot read the file. See Part 10.

## Exercises [Core]

Save your answers in `my-work/09-19/`, and check them from there with
`python3 ../../tools/try.py 09-19 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t b[4] = {1, 2, 0, 1};
    unsigned int first = b[0] + b[1] * 256u;
    unsigned int second = b[0] * 256u + b[1];
    unsigned int third = b[2] + b[3] * 256u;

    printf("%u %u %u\n", first, second, third);
    return 0;
}
```

```output for=ex1-start.c predict
513 258 256
```

Save it as `ex1.c`. Change only the four bytes so that the output is `1000 59395 0`.

::: hint
1000 = 3 × 256 + 232.
:::

::: hint
Which of the first two lines reads in little-endian order?
:::

::: solution
```c file=ex1.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t b[4] = {232, 3, 0, 0};
    unsigned int first = b[0] + b[1] * 256u;
    unsigned int second = b[0] * 256u + b[1];
    unsigned int third = b[2] + b[3] * 256u;

    printf("%u %u %u\n", first, second, third);
    return 0;
}
```

```output for=ex1.c
1000 59395 0
```
:::
:::

::: exercise 2 Complete the network order
Complete the functions for *big-endian* numbers with 64 bits, and with their help those for `double`. (The tests also send a negative number through them.) Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* The highest byte first. */
static void put_be64(uint8_t *out, uint64_t value)
{
    /* your code here: with a loop */
}

static uint64_t get_be64(const uint8_t *in)
{
    /* your code here */
}

static void put_double(uint8_t *out, double value)
{
    /* your code here: the bits of the double, as a uint64_t */
}

static double get_double(const uint8_t *in)
{
    /* your code here */
}

int main(void)
{
    const uint8_t expected[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const uint8_t one[8] = {0x3f, 0xf0, 0, 0, 0, 0, 0, 0};
    uint8_t b[8] = {0};

    put_be64(b, 0x0102030405060708u);
    assert(memcmp(b, expected, 8) == 0);
    assert(get_be64(b) == 0x0102030405060708u);
    put_be64(b, (uint64_t)-2);
    assert((int64_t)get_be64(b) == -2);
    put_double(b, 1.0);
    assert(memcmp(b, one, 8) == 0);
    put_double(b, -0.1);
    assert(!(get_double(b) < -0.1) && !(get_double(b) > -0.1));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Byte `i` contains the bits from `56 - 8 * i` on.
:::

::: hint
When reading: `value = value << 8 | in[i];` in a loop.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(double) == 8, "double must have 64 bits");

/* The highest byte first. */
static void put_be64(uint8_t *out, uint64_t value)
{
    for (int i = 0; i < 8; i++) {
        out[i] = (uint8_t)(value >> (56 - 8 * i) & 0xff);
    }
}

static uint64_t get_be64(const uint8_t *in)
{
    uint64_t value = 0;

    for (int i = 0; i < 8; i++) {
        value = value << 8 | in[i];
    }
    return value;
}

static void put_double(uint8_t *out, double value)
{
    uint64_t bits = 0;

    memcpy(&bits, &value, sizeof bits);
    put_be64(out, bits);
}

static double get_double(const uint8_t *in)
{
    uint64_t bits = get_be64(in);
    double value = 0.0;

    memcpy(&value, &bits, sizeof value);
    return value;
}

int main(void)
{
    const uint8_t expected[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const uint8_t one[8] = {0x3f, 0xf0, 0, 0, 0, 0, 0, 0};
    uint8_t b[8] = {0};

    put_be64(b, 0x0102030405060708u);
    assert(memcmp(b, expected, 8) == 0);
    assert(get_be64(b) == 0x0102030405060708u);
    put_be64(b, (uint64_t)-2);
    assert((int64_t)get_be64(b) == -2);
    put_double(b, 1.0);
    assert(memcmp(b, one, 8) == 0);
    put_double(b, -0.1);
    assert(!(get_double(b) < -0.1) && !(get_double(b) > -0.1));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the reader
A message consists of an identification `M`, a length (1 byte), and the text. `read_message` should accept the first one, and refuse the other three. At the moment, it is much too trusting. There are three mistakes. Save it as `ex3.c`.

In the tests, `\x05` inside a string is one single byte with the value 5. So `"M\x05Hello"` is 7 bytes long: `M`, the length 5, and five letters.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* text must have room for text_size characters. */
static bool read_message(const uint8_t *in, size_t size, char *text, size_t text_size)
{
    size_t length = in[1];

    if (in[0] != 'M') {
        return false;
    }
    if (length > size) {
        return false;
    }
    memcpy(text, in + 2, length);
    text[length] = '\0';
    return true;
}

static void test(const char *name, const void *data, size_t size)
{
    char text[8] = "";

    if (read_message(data, size, text, sizeof text)) {
        printf("%s: \"%s\"\n", name, text);
    } else {
        printf("%s: refused\n", name);
    }
}

int main(void)
{
    test("good", "M\x05Hello", 7);
    test("empty", "", 0);
    test("too short", "M\x05Hel", 5);
    test("too long for us", "M\x0aHelloHello", 12);
    return 0;
}
```

The output should be:

```
good: "Hello"
empty: refused
too short: refused
too long for us: refused
```

::: hint
What may one read if `size` is 0?
:::

::: hint
The length counts only the text. How many bytes does the head have? And how much room does the target have, with the end mark?
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* text must have room for text_size characters. */
static bool read_message(const uint8_t *in, size_t size, char *text, size_t text_size)
{
    if (size < 2 || in[0] != 'M') {
        return false;
    }

    size_t length = in[1];

    if (length != size - 2 || length >= text_size) {
        return false;
    }
    memcpy(text, in + 2, length);
    text[length] = '\0';
    return true;
}

static void test(const char *name, const void *data, size_t size)
{
    char text[8] = "";

    if (read_message(data, size, text, sizeof text)) {
        printf("%s: \"%s\"\n", name, text);
    } else {
        printf("%s: refused\n", name);
    }
}

int main(void)
{
    test("good", "M\x05Hello", 7);
    test("empty", "", 0);
    test("too short", "M\x05Hel", 5);
    test("too long for us", "M\x0aHelloHello", 12);
    return 0;
}
```

```output for=ex3.c
good: "Hello"
empty: refused
too short: refused
too long for us: refused
```

The three: reading before checking the size, comparing the length with the whole message in place of the rest, and no look at the room in the target.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with two versions of a format for the settings of a radio:

- Version 1: `RADI`, version (u16) = 1, volume (u8, 0 to 10)
- Version 2: `RADI`, version (u16) = 2, volume (u8, 0 to 10), station (u32, in kilohertz)

All numbers are little-endian. Use `bytes.h` from this chapter: copy it into the same folder. Start with these declarations:

```c
struct radio {
    uint8_t volume;             /* 0 to 10 */
    uint32_t station;           /* kilohertz */
};

static void encode(const struct radio *r, uint8_t out[11]);
static bool decode(const uint8_t *in, size_t size, struct radio *r);
```

`encode` always writes version 2. `decode` reads both versions, and stores the result in `*r`. If the station is missing, it is 100000. `decode` returns `false` for everything else: a wrong length, identification or version, a volume above 10.

Test with `assert`: the way there and back; an old file with version 1; every shortened form of a version 2 file is refused; version 3 is refused. Then print the bytes of volume 7, station 98500:

```
52 41 44 49 02 00 07 c4 80 01 00
```

::: hint
The length is fixed for each version: 7 and 11 bytes.
:::

::: hint
The test for all shortened forms is a loop: `for (size_t n = 0; n < size; n++) assert(!decode(bytes, n, &r));`
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "bytes.h"

enum { SIZE_V1 = 7, SIZE_V2 = 11, DEFAULT_STATION = 100000 };

struct radio {
    uint8_t volume;             /* 0 to 10 */
    uint32_t station;           /* kilohertz */
};

/* Always writes version 2. */
static void encode(const struct radio *r, uint8_t out[SIZE_V2])
{
    memcpy(out, "RADI", 4);
    put_u16(out + 4, 2);
    out[6] = r->volume;
    put_u32(out + 7, r->station);
}

/* Reads versions 1 and 2. *r is changed only for a good file. */
static bool decode(const uint8_t *in, size_t size, struct radio *r)
{
    struct radio result = {.station = DEFAULT_STATION};

    if (size < SIZE_V1 || memcmp(in, "RADI", 4) != 0) {
        return false;
    }

    uint16_t version = get_u16(in + 4);

    if (!(version == 1 && size == SIZE_V1) && !(version == 2 && size == SIZE_V2)) {
        return false;
    }
    result.volume = in[6];
    if (version == 2) {
        result.station = get_u32(in + 7);
    }
    if (result.volume > 10) {
        return false;
    }
    *r = result;
    return true;
}

int main(void)
{
    const struct radio original = {.volume = 7, .station = 98500};
    const uint8_t old_file[] = {'R', 'A', 'D', 'I', 1, 0, 4};
    struct radio r = {0};
    uint8_t bytes[SIZE_V2] = {0};

    encode(&original, bytes);
    assert(decode(bytes, sizeof bytes, &r));
    assert(r.volume == 7 && r.station == 98500);

    assert(decode(old_file, sizeof old_file, &r));
    assert(r.volume == 4 && r.station == DEFAULT_STATION);

    for (size_t n = 0; n < sizeof bytes; n++) {
        assert(!decode(bytes, n, &r));
    }
    for (size_t i = 0; i < sizeof bytes; i++) {
        printf("%02x%s", bytes[i], i + 1 < sizeof bytes ? " " : "\n");
    }
    bytes[4] = 3;
    assert(!decode(bytes, sizeof bytes, &r));
    return 0;
}
```

```output for=ex4.c
52 41 44 49 02 00 07 c4 80 01 00
```
:::
:::

::: challenge 5 Fault-finding by machine
Take `encode` and `decode` from the thermometer (`thermo.c`), and attack them automatically. Your program takes a good file with the 3 readings (0, 201), (10, 205) and (20, 198), and does the following:

1. It cuts it off at every length from 0 to the full size − 1. How many are accepted? (It must be 0.)
2. For each byte, it tries out all 255 other values. How many of these damaged files are accepted?
3. It swaps two neighbouring bytes: first byte 0 with byte 1, then (in a new copy) byte 1 with byte 2, and so on. If the two are different: how many of these files are accepted?

```
cut off: 0 accepted
one byte changed: 0 accepted
swapped: ... accepted
```

In the third line, you will find a weakness of the checksum. How many damaged files does it accept? Then replace it by a better one, for example this: `sum = sum * 31 + byte`, beginning with 1. How does the third line change?

::: hint
Work on a copy for each attempt: `memcpy(copy, good, size)`.
:::

::: hint
A simple sum does not notice an exchange, because a + b = b + a. If the position plays a role, it does.
:::

::: solution
```c file=ex5.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "bytes.h"

enum { HEAD = 8, RECORD = 6, TAIL = 4, READINGS = 3, VERSION = 1 };
enum { SIZE = HEAD + READINGS * RECORD + TAIL };

typedef uint32_t Checksum(const uint8_t *bytes, size_t size);

static uint32_t simple_sum(const uint8_t *bytes, size_t size)
{
    uint32_t sum = 0;

    for (size_t i = 0; i < size; i++) {
        sum += bytes[i];
    }
    return sum;
}

static uint32_t better_sum(const uint8_t *bytes, size_t size)
{
    uint32_t sum = 1;

    for (size_t i = 0; i < size; i++) {
        sum = sum * 31 + bytes[i];
    }
    return sum;
}

static void build(uint8_t *out, Checksum *checksum)
{
    static const uint32_t minutes[READINGS] = {0, 10, 20};
    static const uint16_t tenths[READINGS] = {201, 205, 198};

    memcpy(out, "THRM", 4);
    put_u16(out + 4, VERSION);
    put_u16(out + 6, READINGS);
    for (int i = 0; i < READINGS; i++) {
        put_u32(out + HEAD + i * RECORD, minutes[i]);
        put_u16(out + HEAD + i * RECORD + 4, tenths[i]);
    }
    put_u32(out + SIZE - TAIL, checksum(out, SIZE - TAIL));
}

static bool accepts(const uint8_t *in, size_t size, Checksum *checksum)
{
    return size >= HEAD + TAIL && memcmp(in, "THRM", 4) == 0
           && get_u16(in + 4) == VERSION
           && size == (size_t)HEAD + (size_t)get_u16(in + 6) * RECORD + TAIL
           && get_u32(in + size - TAIL) == checksum(in, size - TAIL);
}

static void attack(const char *title, Checksum *checksum)
{
    uint8_t good[SIZE] = {0};
    uint8_t copy[SIZE] = {0};
    int cut = 0;
    int changed = 0;
    int swapped = 0;

    build(good, checksum);
    for (size_t n = 0; n < SIZE; n++) {
        cut += accepts(good, n, checksum);
    }
    for (size_t i = 0; i < SIZE; i++) {
        for (int add = 1; add < 256; add++) {
            memcpy(copy, good, SIZE);
            copy[i] = (uint8_t)(copy[i] + add);
            changed += accepts(copy, SIZE, checksum);
        }
    }
    for (size_t i = 0; i + 1 < SIZE; i++) {
        memcpy(copy, good, SIZE);
        copy[i] = good[i + 1];
        copy[i + 1] = good[i];
        swapped += good[i] != good[i + 1] && accepts(copy, SIZE, checksum);
    }
    printf("%s\n", title);
    printf("  cut off: %d accepted\n", cut);
    printf("  one byte changed: %d accepted\n", changed);
    printf("  swapped: %d accepted\n", swapped);
}

int main(void)
{
    attack("simple sum", simple_sum);
    attack("better sum", better_sum);
    return 0;
}
```

```output for=ex5.c
simple sum
  cut off: 0 accepted
  one byte changed: 0 accepted
  swapped: 10 accepted
better sum
  cut off: 0 accepted
  one byte changed: 0 accepted
  swapped: 0 accepted
```

To feed a program with damaged data automatically is called *fuzzing*. The tools for it (see Part 12) try out millions of them, and have found thousands of security holes in well-known programs.
:::
:::

## Quiz [Core]

```quiz
Q: Why should one not write a structure with `fwrite` into a file that others will read?
- [x] Sizes, gaps and byte order can be different at the other end :: Yes. So store each value by itself.
- [ ] `fwrite` is too slow for it :: It is the fastest way.
- [ ] Structures cannot be written :: They can, but only for your own use on the same system.
why: The layout in memory is a private matter.

Q: What belongs at the beginning of every binary format of your own?
- [ ] The name of the author :: Nice, but not necessary for reading.
- [x] An identification and a version number :: Yes. So wrong and newer files are recognised.
- [ ] The date :: It does not help to interpret the data.
why: First: is it mine? Then: which kind is it?

Q: In the head of a file, it says "50000 records". What do you do?
- [ ] Request memory for 50000 and read :: And if it is a lie?
- [x] Check whether the file is long enough for it, and whether it fits into your limits :: Yes.
- [ ] Trust it, because the identification was right :: The identification can be copied by anybody.
why: A length from outside is a claim.

Q: You add a field to your format. What else must you do?
- [ ] Nothing, old programs do not notice it :: They would read nonsense, or misinterpret the length.
- [ ] Ask all users to delete their old files :: They will rather delete your program.
- [x] Raise the version, and still be able to read the old one :: Yes.
why: Files live longer than programs.
```

## Summary [Core]

::: summary
- Do not store memory, but values: byte by byte, in a fixed order.
- With shifts and masks, the functions are right on every computer. No question about its own order is needed.
- A format has an identification, a version, lengths, the data and a checksum. It is described in a table, and not in the code.
- Check everything that comes from outside *before* using it. Lengths are claims.
- When something changes: raise the version, and continue to read old files.
- For settings, text is mostly the better choice. `double` as text: `%.17g`.

| To do this | Write this |
|---|---|
| store a u16 | `out[0] = v & 0xff; out[1] = v >> 8;` |
| read a u32 | `in[0] \| (uint32_t)in[1] << 8 \| ...` |
| negative numbers | `(uint16_t)value`, and back `(int16_t)get_u16(in)` |
| check a length | `if (length > bytes_left)` |
| test the reader | cut off at every length, change every byte |
:::

Your programs can store data now, and read it again after years. One more way in which a program gets information is there from the first moment, before a single file is opened: the arguments on the command line. You know them, but real programs do more with them, such as options like `-v`. And there is a second, invisible one: the environment in which the program was started.
