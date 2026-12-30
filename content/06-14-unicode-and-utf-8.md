# Unicode and UTF-8

How many letters does the name `Zoë` have? Ask three people, and all of them will say: three. Ask C:

```c file=zoe.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *names[] = {"Zoe", "Zoë", "李", "😀"};

    for (size_t i = 0; i < 4; i++) {
        printf("%s: %zu bytes:", names[i], strlen(names[i]));
        for (const char *p = names[i]; *p != '\0'; p++) {
            printf(" %02x", (unsigned int)(unsigned char)*p);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=zoe.c
Zoe: 3 bytes: 5a 6f 65
Zoë: 4 bytes: 5a 6f c3 ab
李: 3 bytes: e6 9d 8e
😀: 4 bytes: f0 9f 98 80
```

`Zoë` has 4 bytes, and a single Chinese character 3. The little face has 4. `strlen` counts correctly. It just does not count letters. It never did. It counts `char`s, and a `char` is a byte.

As long as you write only English, the two are the same. As soon as a customer is called Zoë, Müller, Nguyễn or 李, programs that mix them up cut off names in the middle of a letter, or show `ZoÃ«`. In this chapter, you learn what is behind it. You will see that it is less difficult than its reputation.

::: goals
- Say what the difference is between Unicode and an encoding such as UTF-8
- Read the bytes of a character in UTF-8
- Count characters, and cut a text without damaging it
- Deal with line endings from Windows
:::

## From ASCII to Unicode [Core]

[ASCII](02-06-characters.md) gives a number to 128 characters. That is enough for English. A byte can hold 256 values, so 128 are left. In the 1980s, everybody used them as they liked: in Western Europe for `é` and `ß`, in Greece for Greek letters, in Russia for Russian ones. The same byte meant something different in each country, and a text did not say which table it had been written with. If somebody opened it with the wrong one, they saw nonsense. For Chinese, with its many thousands of characters, it was not enough at all.

**Unicode** solves this with *one* table for all writings of the world. Each character gets a number of its own, called its **code point**. One writes it as `U+` with the number in hex:

| Character | Code point | Decimal |
|---|---|---|
| `A` | U+0041 | 65, the same as in ASCII |
| `ë` | U+00EB | 235 |
| `€` | U+20AC | 8364 |
| `李` | U+674E | 26446 |
| `😀` | U+1F600 | 128512 |

There is room for 1,114,112 code points. About 160,000 are in use up to now.

But that is only half of the solution. Unicode says which *number* a character has. The other half is: how does one store numbers up to a million in *bytes*? That is the task of an **encoding**. One table, but several ways to write it down.

## UTF-8 [Core]

The most important encoding today is **UTF-8**. Nearly all web pages use it, and so does Linux. Its idea: small numbers get one byte, and larger ones two, three or four. The first byte says how many there are:

| Code points | Bytes | Pattern (x = bits of the number) |
|---|---|---|
| up to U+007F | 1 | `0xxxxxxx` |
| up to U+07FF | 2 | `110xxxxx 10xxxxxx` |
| up to U+FFFF | 3 | `1110xxxx 10xxxxxx 10xxxxxx` |
| up to U+10FFFF | 4 | `11110xxx 10xxxxxx 10xxxxxx 10xxxxxx` |

Work it out once for `ë`, U+00EB. In binary, that is `11101011`. The pattern for two bytes has 5 and 6 places with an x, so there is room for 11 bits. We put three zeros in front, and then cut the number into 5 and 6 bits: `00011 101011`. Put into the pattern: `110`**`00011`** and `10`**`101011`**. In hex, that is `c3 ab`. Look at the output above: there it is.

```layers alt="The code point U+00EB in binary is 11101011. It is split into 00011 and 101011. With the marks 110 and 10 in front, the bytes are 11000011 and 10101011, or c3 ab in hex."
code point U+00EB | 00011101011
split into 5 and 6 bits | 00011 | 101011
with marks in front | 110 00011 | 10 101011
in hex | c3 | ab
```

This design has remarkable properties:

- **Every ASCII text is already valid UTF-8.** For 0 to 127, the byte is the same. Billions of old files did not have to be changed.
- **All bytes of longer characters are 128 or more.** So the byte for `;` or `/` never appears in the middle of another character. `strchr(text, ';')` works, and so do `strcmp`, `strcpy` and `strstr`.
- **There is no byte 0**, except for the character with the number 0. So the end mark of C still works.
- **You can see where a character begins.** If a byte begins with `10`, it is a *continuation*. If you land in the middle of a character, you need to go back at most three bytes.

::: mental-model A train with a label on the engine
Each character is a small train. On the engine, there is a label with the number of wagons: "110: one more wagon follows." Each wagon has a label "10: I am a wagon, not an engine." Letters of ASCII are engines without wagons. If you stand anywhere next to a long line of trains, you see at once whether you are looking at an engine or at a wagon. If it is a wagon, walk towards the front, and after at most three steps, you reach its engine.

**Where this breaks down:** in a real station, somebody would notice if a train were cut in two. If you cut a text by writing an end mark into it, for example `s[3] = '\0'`, and place 3 is a wagon, nobody notices.
:::

```quiz
Q: The bytes `e2 82 ac 21` are UTF-8. How many characters are that?
- [ ] 4 :: Every byte is one `char`, but not every byte is a character.
- [x] 2 :: Yes. `e2` begins with `1110`, so it is a character of 3 bytes (the euro sign). `21` is an exclamation mark.
- [ ] 1 :: `21` is below 128. So it is a character of its own.
why: The first byte tells you the length.
```

## Working with it in C [Core]

The good news: for most programs, you do not have to do anything. You read bytes, copy them and print them, and if the other side also expects UTF-8, everything is right. The terminal in Linux does.

You have to think only when you **count**, **cut** or **look at single characters**.

### Counting

Count only the bytes that are *not* a continuation. These begin with `10`, so with a [mask](04-12-bitwise-basics.md): `(byte & 0xC0) == 0x80`.

```c file=count.c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool is_continuation(char c)
{
    return ((unsigned char)c & 0xC0U) == 0x80U;
}

size_t count_code_points(const char *text)
{
    size_t count = 0;

    for (; *text != '\0'; text++) {
        if (!is_continuation(*text)) {
            count++;
        }
    }
    return count;
}

int main(void)
{
    const char *texts[] = {"Zoe", "Zoë", "李白", "5 €"};

    for (size_t i = 0; i < 4; i++) {
        printf("%zu bytes, %zu characters: %s\n",
               strlen(texts[i]), count_code_points(texts[i]), texts[i]);
    }
    return 0;
}
```

```output for=count.c
3 bytes, 3 characters: Zoe
4 bytes, 3 characters: Zoë
6 bytes, 2 characters: 李白
5 bytes, 3 characters: 5 €
```

### Cutting

If a text has to fit into a field of 5 bytes, it must not be cut in the middle of a character. If you keep `max` bytes, `text[max]` is the first one that is thrown away. If this one is a continuation, its character has been cut in two. So go back until `text[max]` is the *beginning* of a character:

```layers alt="The bytes of Café au lait: C, a, f, c3, a9, space. The é consists of the bytes at places 3 and 4. If at most 4 bytes are allowed, text[4] is a9, a continuation. So the function goes back to place 3."
Place | 0 | 1 | 2 | 3 | 4 | 5
Byte | 43 | 61 | 66 | c3 | a9 | 20
Belongs to | C | a | f | é | é | space
Begins a character? | yes | yes | yes | yes | no | yes
```

Suppose that at most 4 bytes are allowed. `text[4]` does not begin a character. So the function goes back one place. `text[3]` begins one, so 3 bytes are kept: "Caf".

```c file=cut.c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool is_continuation(char c)
{
    return ((unsigned char)c & 0xC0U) == 0x80U;
}

/* How many bytes of text fit into max bytes, without splitting a character? */
size_t fitting_bytes(const char *text, size_t max)
{
    size_t length = strlen(text);

    if (length <= max) {
        return length;
    }
    while (max > 0 && is_continuation(text[max])) {
        max--;
    }
    return max;
}

int main(void)
{
    const char *text = "Café au lait";

    for (size_t max = 3; max <= 6; max++) {
        size_t n = fitting_bytes(text, max);

        printf("at most %zu: %zu bytes [%.*s]\n", max, n, (int)n, text);
    }
    return 0;
}
```

```output for=cut.c
at most 3: 3 bytes [Caf]
at most 4: 3 bytes [Caf]
at most 5: 5 bytes [Café]
at most 6: 6 bytes [Café ]
```

With 4 bytes, half of the `é` would have been left over. The function does without it.

Never forget this when you use `snprintf`, `strncpy` or `fgets` with a limit: they cut by bytes, and pay no attention to characters.

### Single characters

`'ë'` in single quotes is no useful `char`. The character has two bytes, and a `char` has room for one. GCC warns about it. So you cannot look for it with `strchr` either. Take a text in double quotes, and `strstr(text, "ë")`.

`toupper` and `isalpha` do not help, because they get only one byte at a time. For each of the two bytes of the `ë`, `isalpha` says no, and `toupper` changes nothing. If you have to change letters of all languages into capitals, sort names or compare texts correctly, take a library, for example ICU. The rules for this fill thick books: in German, `ß` becomes `SS`, and in Turkish, the capital form of `i` is `İ`.

::: in-firmware A display that knows only some letters
Small displays have a table with pictures for perhaps 100 characters. For an `é` from a phone, there is none. If you send the two bytes, two wrong signs appear. So one decides in advance: which code points are supported? Everything else is replaced by one `?`. For that, the program must recognise whole characters. Otherwise, `李` becomes three question marks.
:::

## Line endings: Linux and Windows [Core]

There is a second difference between texts, and it has nothing to do with letters. How does a line end?

| System | At the end of a line | Bytes |
|---|---|---|
| Linux, macOS | `\n` | `0a` |
| Windows | `\r\n` | `0d 0a` |

This comes from the time of typewriters. At the end of a line, one had to do two things: push the part with the paper back to the beginning of the line (`\r`, "carriage return"), and move the paper up by one line (`\n`, "new line"). So if you open a file from Windows on Linux, there is an invisible additional character at the end of each line:

```c file=crlf.c broken
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[] = "quit\r\n";    /* a line from a Windows file */

    line[strcspn(line, "\n")] = '\0';
    printf("%s\n", strcmp(line, "quit") == 0 ? "goodbye" : "unknown command");
    printf("%zu characters\n", strlen(line));
    return 0;
}
```

```output for=crlf.c
unknown command
5 characters
```

On the screen, `line` looks exactly like "quit". The remedy is small: write `strcspn(line, "\r\n")`. It finds the first of the two, whichever comes first. Get used to this form. It works with files from both worlds.

To see what is really in a file, there is the program `od` in the terminal. With `-c`, it shows each byte as a character. The first line here creates a small file for trying it out. (In the terminal, there is a command `printf` as well, and `>` sends its output into a file.)

```console
$ printf 'one\r\ntwo\n' > mixed.txt
$ od -c mixed.txt
0000000   o   n   e  \r  \n   t   w   o  \n
0000011
```

The numbers on the left are not part of the file. They say how many bytes come before this line, written in octal: `11` is 9 in the decimal system, and the file has 9 bytes. If you prefer the bytes in hex, write `od -An -tx1 mixed.txt`.

On Windows itself, a C program normally does not notice anything of it: when reading a text file, the library turns `\r\n` into `\n`, and back again when writing. More about it in [Part 9](09-18-binary-files-and-positions.md).

## Mistakes everyone makes [Core]

::: mistake Changing a text byte by byte
```c file=reverse.c broken
#include <stdio.h>
#include <string.h>

int main(void)
{
    char word[] = "né";
    size_t length = strlen(word);

    for (size_t i = 0; i < length / 2; i++) {
        char kept = word[i];

        word[i] = word[length - 1 - i];
        word[length - 1 - i] = kept;
    }
    for (size_t i = 0; i < length; i++) {
        printf("%02x ", (unsigned int)(unsigned char)word[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=reverse.c
a9 c3 6e
```

**What you see:** the bytes `a9 c3 6e`. It begins with a wagon without an engine. That is not valid UTF-8, and a terminal shows a sign such as `�` for it, which means "I cannot read this".

**Why:** the two bytes of the `é` were exchanged as well.

**Fixed:** turn whole characters round. (That is challenge 5.)

**How to avoid it:** ask with every access `text[i]`: is it all right if this is only *half* a character?
:::

::: mistake Reading with the wrong table
You see `ZoÃ«` in place of `Zoë`.

**Why:** the text was written in UTF-8, as `c3 ab`. The other program took each byte for a character of its own, following an old table for Western Europe. There, `c3` is `Ã`, and `ab` is `«`.

**Fixed:** tell the other program that it is UTF-8. Editors and other programs have a setting for this, often called "encoding". *Do not* repair the text by replacing `Ã«` by `ë`. The bytes in the file are right, and by changing them, you would damage it.

**How to avoid it:** use UTF-8 everywhere: for the source code, for files, for the database and for the web page. If you see `Ã`, you know at once what has happened.
:::

Some shorter ones:

- **Using a `char` as the index of an array**, for example `count[text[i]]++` for counting how often each byte occurs. The bytes from 128 on are negative on a PC, so you would write in front of the array. Convert to `unsigned char`.
- **An array that is too small.** 20 characters can need up to 80 bytes, and one more for the end mark.
- **`%-10s` for columns.** `printf` counts bytes. With `Zoë`, the column is one place too narrow.
- **A file that begins with `ef bb bf`.** Some Windows programs put these three bytes at the start of UTF-8 files. They are called BOM ("byte order mark"), and you do not see them on the screen. But if you compare the first word of the file with `strcmp`, it is not equal, although it looks right. So if a file begins with them, skip them.

::: wondering
**How wide is a character on the screen?** It is not always one place. `李` takes two in the terminal, and some characters take none at all. For this, there is a function called `wcwidth`, and it is a science of its own.

**Is `count_code_points` always right?** It counts code points, and for most texts, that is what people call a character. But the `ë` can also be written as an ordinary `e`, followed by U+0308, "put two dots on the letter before". Then it is one letter on the screen, and two code points. And the single picture 👨‍👩‍👧‍👦, a family with four faces, consists of seven code points.

**Is my source code UTF-8 as well?** Yes, with VS Code and Linux by default. That is why `"Zoë"` in the quotes works. In a source file, you can also write `"Zo\u00eb"`: behind `\u` stand the four hex digits of the code point.
:::

::: tip Take bytes for bytes
Call it `size` or `bytes` in your programs if you mean bytes, and `characters` if you mean characters. If a variable is only called `length`, sooner or later somebody will use it wrongly.
:::

::: fun-fact Designed on a placemat
In September 1992, Ken Thompson and Rob Pike from Bell Labs got a call. A committee was looking for a way to write Unicode in bytes, and there was a proposal that they did not like. In the evening, they went to eat in a diner in New Jersey. There, Thompson worked out something better, the patterns `110`, `1110` and so on that you know from the table above, and wrote them on a paper placemat. Pike watched.

At that time, the two were working on a new operating system with the name Plan 9. Within a few days, they had changed all of it to the new encoding. Then they sent their own proposal to the committee, and it was accepted. Ken Thompson had already created Unix and the predecessor of C. Today, nearly every text on the internet is stored in the way that was drawn on that placemat. Pike later wrote that he wished they had kept the placemat.
:::

::: bug-story The message that switched off phones
In May 2015, a strange text message went round. Whoever got it on an iPhone saw the phone crash and start again. It contained a few English words and some Arabic and other characters. There was no virus in it, only text.

As far as one knows, this happened:

1. The phone wanted to show the message in a small window at the edge of the screen.
2. There, it was too long. So the phone shortened it.
3. It cut the text at a place where several *characters* belong together. (So this is one level above our cutting of bytes: each single character was probably still whole.) In Arabic, for example, the form of a letter depends on its neighbours. So a shortened text must be drawn differently, and can even become wider.
4. The part of the program that draws the text had not been prepared for such a case, and it crashed. It was a part of the system that the whole phone needs, so the phone started again.

Apple itself never explained the details.

Shortening a text sounds like the easiest thing in the world.
:::

## Decoding [Deeper]

To get the *number* of a character out of the bytes, you collect the bits: first those of the first byte, and then six from each continuation. The masks come from the table of patterns. `p[0] & 0xE0` keeps the upper three bits, and if they are `110`, one more byte follows. Then `p[0] & 0x1F` keeps the lower five bits, the ones with the x. For each continuation, `code << 6` makes room for six more bits.

On the way, a careful program checks whether the bytes are valid at all. If the first byte fits no pattern, `code` keeps its first value, U+FFFD. And the function never reads beyond the end of the text, because the end mark is no continuation, so it stops there:

```c file=decode.c
#include <stdint.h>
#include <stdio.h>

/* Reads one character at *position and moves behind it.
   Hands back its code point, or U+FFFD for bytes that are not valid. */
uint32_t next_code_point(const char **position)
{
    const unsigned char *p = (const unsigned char *)*position;
    uint32_t code = 0xFFFDU;
    int more = 0;
    uint32_t smallest = 0;

    if (p[0] < 0x80U) {
        code = p[0];
    } else if ((p[0] & 0xE0U) == 0xC0U) {
        code = p[0] & 0x1FU;
        more = 1;
        smallest = 0x80U;
    } else if ((p[0] & 0xF0U) == 0xE0U) {
        code = p[0] & 0x0FU;
        more = 2;
        smallest = 0x800U;
    } else if ((p[0] & 0xF8U) == 0xF0U) {
        code = p[0] & 0x07U;
        more = 3;
        smallest = 0x10000U;
    }
    *position += 1;

    for (int i = 1; i <= more; i++) {
        if ((p[i] & 0xC0U) != 0x80U) {
            return 0xFFFDU;    /* cut off in the middle */
        }
        code = (code << 6) | (p[i] & 0x3FU);
        *position += 1;
    }
    if (code < smallest || code > 0x10FFFFU || (code >= 0xD800U && code <= 0xDFFFU)) {
        return 0xFFFDU;
    }
    return code;
}

int main(void)
{
    const char *text = "Zoë €😀";

    while (*text != '\0') {
        printf("U+%04X ", (unsigned int)next_code_point(&text));
    }
    printf("\n");

    text = "a\xC3" "b";
    while (*text != '\0') {
        printf("U+%04X ", (unsigned int)next_code_point(&text));
    }
    printf("\n");
    return 0;
}
```

```output for=decode.c
U+005A U+006F U+00EB U+0020 U+20AC U+1F600
U+0061 U+FFFD U+0062
```

(`"a\xC3" "b"` are two texts that the compiler joins. They are separated so that the `b` is not taken for a hex digit. The numbers from D800 to DFFF are set aside for another encoding, UTF-16, and are never characters.)

U+FFFD is the official *replacement character*, `�`. It means: "here was something that could not be read."

The check with `smallest` is important for security. `smallest` is the first code point that really needs this number of bytes. The character `/` is the single byte `2f`. But one could also write it with the pattern for two bytes, `c0 af`. Such *overlong* forms are forbidden.

Why? Imagine a program that hands out files over the internet, but only from one folder. So it refuses every name with a `/` in it. If it looks only for the byte `2f`, it does not see the `c0 af`. If a later part of the program then decodes it, it becomes a `/` after all, and an attacker gets files from other folders. That has really happened.

## Other encodings [Expert]

- **UTF-16** uses 2 bytes for each code point up to U+FFFF, and 4 for the others (*surrogate pairs*, U+D800 to U+DFFF, which is why these numbers are not characters). Windows, Java and JavaScript work with it internally. And since a number of 2 bytes can be stored with the lower or with the higher byte first, one also has to agree on the order.
- **UTF-32** uses 4 bytes for every code point. It is simple, and it wastes memory.
- In C, the encoding of the source file and that of the running program can be different. GCC takes UTF-8 for both, and `-finput-charset` and `-fexec-charset` change that. The standard calls it implementation-defined.
- `u8"text"` is UTF-8 in any case, whatever the settings are. In C17, its elements are `char`. In C23, they are `char8_t`, an `unsigned char`.
- A text can be written in several ways, as with the two forms of `ë`. Before comparing, a library such as ICU can bring both to the same form. This is called *normalisation*. `strcmp` knows nothing of this.
- The Microsoft compiler takes source files for the old table of the respective country, unless they begin with a BOM or one uses the option `/utf-8`. (This was not tried out for this book.)

## Exercises [Core]

Save your answers in `my-work/06-14/`, and check them from there with
`python3 ../../tools/try.py 06-14 1`.

::: exercise 1 Predict, then change
What does this program print? (`é` has 2 bytes, `€` has 3, and `李` has 3.)

```c file=ex1-start.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char menu[40] = "Café 3 €";

    printf("%zu\n", strlen(menu));
    printf("%s\n", strchr(menu, '3'));
    printf("%td\n", strstr(menu, "€") - menu);
    printf("%d\n", (unsigned char)menu[3] > 127);
    return 0;
}
```

```output for=ex1-start.c predict
11
3 €
8
1
```

Save it as `ex1.c`, and change only the text, so that the first line is 10 and the third one is 7. The text must still contain a 3 and a `€`.

::: hint
Count: C, a, f, two bytes, a space, the 3, a space, and three bytes.
:::

::: hint
How many bytes become free if you write "Cafe" without the accent?
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char menu[40] = "Cafe 3 €";

    printf("%zu\n", strlen(menu));
    printf("%s\n", strchr(menu, '3'));
    printf("%td\n", strstr(menu, "€") - menu);
    printf("%d\n", (unsigned char)menu[3] > 127);
    return 0;
}
```

```output for=ex1.c
10
3 €
7
0
```
:::
:::

::: exercise 2 Complete the length of a character
`bytes_in_character` gets the *first* byte of a character and says how many bytes it has in total: 1 to 4, or 0 if a character cannot begin with this byte. Save the program as `ex2.c`, and complete the function.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

int bytes_in_character(char first)
{
    return 0;
}

int main(void)
{
    const char *text = "aë€😀";

    assert(bytes_in_character('A') == 1);
    assert(bytes_in_character('\0') == 1);
    assert(bytes_in_character(text[1]) == 2);
    assert(bytes_in_character(text[2]) == 0);
    assert(bytes_in_character(text[3]) == 3);
    assert(bytes_in_character(text[6]) == 4);
    assert(bytes_in_character('\xff') == 0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
First convert to `unsigned char`. Then the table with the patterns becomes four questions.
:::

::: hint
"Begins with 110" means: the upper three bits are `110`. So `(b & 0xE0) == 0xC0`. For `1110`, the mask is `0xF0`, and for `11110`, it is `0xF8`.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

int bytes_in_character(char first)
{
    unsigned int b = (unsigned char)first;

    if (b < 0x80U) {
        return 1;
    }
    if ((b & 0xE0U) == 0xC0U) {
        return 2;
    }
    if ((b & 0xF0U) == 0xE0U) {
        return 3;
    }
    if ((b & 0xF8U) == 0xF0U) {
        return 4;
    }
    return 0;
}

int main(void)
{
    const char *text = "aë€😀";

    assert(bytes_in_character('A') == 1);
    assert(bytes_in_character('\0') == 1);
    assert(bytes_in_character(text[1]) == 2);
    assert(bytes_in_character(text[2]) == 0);
    assert(bytes_in_character(text[3]) == 3);
    assert(bytes_in_character(text[6]) == 4);
    assert(bytes_in_character('\xff') == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the columns
This program should print a price list in columns. The columns are crooked, because `printf` counts bytes. It should look like this:

```
Tee      |  2
Café     |  3
Crêpe    |  5
```

There are two mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int count_characters(const char *text)
{
    int count = 0;

    for (; *text != '\0'; text++) {
        if ((*text & 0xC0) != 0xC0) {
            count++;
        }
    }
    return count;
}

int main(void)
{
    const char *names[] = {"Tee", "Café", "Crêpe"};
    const int prices[] = {2, 3, 5};

    for (int i = 0; i < 3; i++) {
        printf("%-9s| %2d\n", names[i], prices[i]);
    }
    return 0;
}
```

::: hint
`count_characters` is there, but nobody uses it. How many spaces must stand behind a name with `n` characters, so that the column is 9 wide?
:::

::: hint
Which bytes should *not* be counted? Those that begin with `10`. The test in the function asks for `11`. For the spaces: `printf("%s%*s| %2d\n", name, width, "", price)`. With `%*s`, the width comes from an argument, and the text here is empty. So exactly `width` spaces are printed. (The missing `unsigned char` does no harm in this case, because `& 0xC0` looks only at two bits.)
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int count_characters(const char *text)
{
    int count = 0;

    for (; *text != '\0'; text++) {
        if ((*text & 0xC0) != 0x80) {
            count++;
        }
    }
    return count;
}

int main(void)
{
    const char *names[] = {"Tee", "Café", "Crêpe"};
    const int prices[] = {2, 3, 5};

    for (int i = 0; i < 3; i++) {
        printf("%s%*s| %2d\n", names[i], 9 - count_characters(names[i]), "", prices[i]);
    }
    return 0;
}
```

```output for=ex3.c
Tee      |  2
Café     |  3
Crêpe    |  5
```

The wrong test counted *all but the engines*. For `é`, with one engine and one wagon, the result is the same. For the `€` with its two wagons, it would be wrong. Such a mistake is discovered only with the right test case.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with the function

`size_t encode(uint32_t code, char *to)`

It writes the character with this code point as UTF-8 into `to`, with an end mark, and hands back the number of bytes. `to` must have at least 5 places. For numbers that are not characters (above 0x10FFFF, and from 0xD800 to 0xDFFF, which are reserved for UTF-16), it writes nothing except the end mark, and hands back 0.

Test it with `assert` for U+0041, U+00EB, U+20AC, U+1F600, and for one that is not allowed. Then print the Greek alphabet, U+03B1 to U+03C9, in one line:

```
αβγδεζηθικλμνξοπρςστυφχψω
```

::: hint
For two bytes: the first one is `0xC0 | (code >> 6)`, and the second one is `0x80 | (code & 0x3F)`. To store them in a `char`, put a cast in front: `(char)(...)`. The bits stay the same.
:::

::: hint
With three bytes, the middle one is `0x80 | ((code >> 6) & 0x3F)`. Compare your result with a text in quotes: `strcmp(s, "€") == 0`.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

size_t encode(uint32_t code, char *to)
{
    size_t n = 0;

    if (code < 0x80U) {
        to[n++] = (char)code;
    } else if (code < 0x800U) {
        to[n++] = (char)(0xC0U | (code >> 6));
        to[n++] = (char)(0x80U | (code & 0x3FU));
    } else if (code < 0x10000U && !(code >= 0xD800U && code <= 0xDFFFU)) {
        to[n++] = (char)(0xE0U | (code >> 12));
        to[n++] = (char)(0x80U | ((code >> 6) & 0x3FU));
        to[n++] = (char)(0x80U | (code & 0x3FU));
    } else if (code >= 0x10000U && code <= 0x10FFFFU) {
        to[n++] = (char)(0xF0U | (code >> 18));
        to[n++] = (char)(0x80U | ((code >> 12) & 0x3FU));
        to[n++] = (char)(0x80U | ((code >> 6) & 0x3FU));
        to[n++] = (char)(0x80U | (code & 0x3FU));
    }
    to[n] = '\0';
    return n;
}

int main(void)
{
    char s[5] = "";
    size_t n = 0;

    n = encode(0x41U, s);
    assert(n == 1 && strcmp(s, "A") == 0);
    n = encode(0xEBU, s);
    assert(n == 2 && strcmp(s, "ë") == 0);
    n = encode(0x20ACU, s);
    assert(n == 3 && strcmp(s, "€") == 0);
    n = encode(0x1F600U, s);
    assert(n == 4 && strcmp(s, "😀") == 0);
    n = encode(0xD800U, s);
    assert(n == 0 && s[0] == '\0');
    n = encode(0x110000U, s);
    assert(n == 0);

    for (uint32_t code = 0x3B1U; code <= 0x3C9U; code++) {
        encode(code, s);
        printf("%s", s);
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c
αβγδεζηθικλμνξοπρςστυφχψω
```
:::
:::

::: challenge 5 Turning it round, properly
Write `void reverse_text(char *text)`, which turns a UTF-8 text round character by character, *in the same array*. `"né 李!"` becomes `"!李 én"`.

There is an elegant way with two steps. First turn the *whole* text round, byte by byte. After that, the characters are in the right order, but the bytes of each one are the wrong way round. Then turn the bytes of each character round once more.

Test it with an empty text, pure ASCII, and the example above. If you turn a text round twice, the original must come out.

::: hint
Write a helper `void reverse_bytes(char *first, char *end)`, as in [Pointer arithmetic](06-03-pointer-arithmetic.md). You need it for both steps.
:::

::: hint
After the first step, each character begins with its *continuations*, and its first byte comes at the end. So go on until you find a byte that is not a continuation. This one still belongs to the group.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool is_continuation(char c)
{
    return ((unsigned char)c & 0xC0U) == 0x80U;
}

static void reverse_bytes(char *first, char *end)
{
    while (first < end) {
        char kept = *first;

        end--;
        *first = *end;
        *end = kept;
        first++;
    }
}

void reverse_text(char *text)
{
    reverse_bytes(text, text + strlen(text));

    while (*text != '\0') {
        char *end = text;

        while (is_continuation(*end)) {
            end++;
        }
        if (*end != '\0') {
            end++;    /* the first byte of the character, now at its end */
        }
        reverse_bytes(text, end);
        text = end;
    }
}

int main(void)
{
    char empty[] = "";
    char plain[] = "abc";
    char mixed[] = "né 李!";

    reverse_text(empty);
    assert(strcmp(empty, "") == 0);
    reverse_text(plain);
    assert(strcmp(plain, "cba") == 0);

    reverse_text(mixed);
    printf("%s\n", mixed);
    reverse_text(mixed);
    assert(strcmp(mixed, "né 李!") == 0);
    return 0;
}
```

```output for=ex5.c
!李 én
```
:::
:::

## Quiz [Core]

```quiz
Q: What is the difference between Unicode and UTF-8?
- [x] Unicode gives each character a number, and UTF-8 says how one writes this number in bytes :: Yes.
- [ ] Unicode is the newer version of UTF-8 :: They are not two versions of the same thing.
- [ ] UTF-8 has only 8 bits, and so only 256 characters :: UTF-8 can write every character of Unicode, with 1 to 4 bytes.
why: One table, and several ways to write it down.

Q: Which function works with UTF-8 texts without any problem?
- [ ] `toupper` :: It can only deal with single bytes.
- [x] `strstr` :: Yes. A whole character is never found in the middle of another one.
- [ ] `strlen`, to count the characters :: It counts bytes.
why: Copying, comparing for equality and searching work. Counting, cutting and changing do not.

Q: A program shows `MÃ¼ller`. What has happened?
- [ ] The file is damaged :: The bytes are right. Only the interpretation is wrong.
- [x] UTF-8 was read as if each byte were a character :: Yes, with an old table for Western Europe.
- [ ] An `ü` cannot be stored in a file :: It can, in two bytes.
why: An `Ã` followed by a strange sign is the typical trace of this mistake.

Q: How do you remove the end of the line, so that it also works with files from Windows?
- [ ] `line[strlen(line) - 1] = '\0'` :: This leaves the `\r`, and with an empty text, it goes wrong completely.
- [ ] `line[strcspn(line, "\n")] = '\0'` :: This leaves an invisible `\r` at the end.
- [x] `line[strcspn(line, "\r\n")] = '\0'` :: Yes. It cuts at the first of the two.
why: Windows ends lines with two characters.
```

## Summary [Core]

::: summary
- A `char` is a byte, and not a character. In UTF-8, a character has 1 to 4 bytes.
- Unicode is the table with the numbers. UTF-8 is the way to write them in bytes.
- Bytes that begin with `10` continue a character. All others begin one.
- Copying, printing, searching and `strcmp` for equality work. Think when you count, cut and change.
- Lines from Windows end with `\r\n`.

| To do this | Write this |
|---|---|
| is it a continuation? | `((unsigned char)c & 0xC0) == 0x80` |
| count characters | count all bytes that are not a continuation |
| cut | go back until the place is no continuation |
| remove the end of a line | `s[strcspn(s, "\r\n")] = '\0';` |
| look at the bytes of a file | `od -c file` or `od -An -tx1 file` |
:::

There is also a completely different way, and C has offered it for a long time: characters that are *wider* than a byte. You will hardly write them yourself. But you will meet them, above all on Windows. So the next chapter is a short one, about `wchar_t` and its relatives.
