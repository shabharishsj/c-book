# Wide characters

For many years, one could play a trick on friends who used Windows. Open the program Notepad, type exactly these words, save the file, close it, and open it again: `this app can break`. In place of the sentence, there were nine Chinese characters.

Nothing was broken. The file contained the right 18 bytes. But no file says in which encoding it was written. So Notepad had to guess. It looked for patterns that are typical for the different encodings, and with this sentence, it guessed wrongly. It took each *two* bytes for one character: `t` is `74` and `h` is `68`, and together they became the character with the number 6874. (Windows puts the lower byte first, as your processor does.)

```layers alt="The first six bytes: 74, 68, 69, 73, 20, 61. In ASCII, they are t, h, i, s, a space and a. Notepad took them in pairs: 74 and 68 became 6874, 69 and 73 became 7369, and 20 and 61 became 6120, one Chinese character each."
Bytes in the file | 74 68 | 69 73 | 20 61
In ASCII | t h | i s | space a
Taken as pairs | 6874 | 7369 | 6120
Shown as | 桴 | 獩 | 愠
```

You can do the same:

```c file=notepad.c
#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

int main(void)
{
    const char *text = "this app can break";
    wchar_t wide[20] = L"";
    size_t n = strlen(text) / 2;

    for (size_t i = 0; i < n; i++) {
        unsigned int low = (unsigned char)text[2 * i];
        unsigned int high = (unsigned char)text[2 * i + 1];

        wide[i] = (wchar_t)(high << 8 | low);
    }
    wide[n] = L'\0';

    setlocale(LC_ALL, "");
    printf("%s\n%ls\n", text, wide);
    return 0;
}
```

```output for=notepad.c
this app can break
桴獩愠灰挠湡戠敲歡
```

In this program, there are some things that you have not seen yet: `wchar_t`, `L""`, `%ls` and `setlocale`. They belong to a second world of texts in C, in which a character may be *wider* than a byte. You will write such code only rarely. But you will meet it, especially in programs for Windows. This chapter is therefore short, and its aim is that you can read it.

::: goals
- Say what a `wchar_t` is, and why it is different on Linux and Windows
- Convert between UTF-8 and wide characters
- Recognise the wide relatives of the functions that you know
- Know the types from `uchar.h`
:::

## wchar_t: wider elements [Core]

In [UTF-8](06-14-unicode-and-utf-8.md), a character has one to four bytes. The idea of the *wide* characters is a different one: take a type that is large enough for *every* character. Then each element of the array is exactly one character again, and counting and cutting are easy.

This type is called `wchar_t`. Texts of this kind have an `L` in front:

```c file=wide.c
#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

int main(void)
{
    const char *narrow = "Zoë";
    const wchar_t *wide = L"Zoë";

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    printf("narrow: %zu elements of %zu byte\n", strlen(narrow), sizeof narrow[0]);
    printf("wide:   %zu elements of %zu bytes\n", wcslen(wide), sizeof wide[0]);
    printf("%ls, third character: %lc\n", wide, (wint_t)wide[2]);
    return 0;
}
```

```output for=wide.c
narrow: 4 elements of 1 byte
wide:   3 elements of 4 bytes
Zoë, third character: ë
```

This is the same name in both forms:

```layers alt="Zoë in UTF-8: the bytes 5a, 6f, c3 and ab, four elements. As wchar_t on Linux: 5a, 6f and eb, three elements of 4 bytes each."
Letters | Z | o | ë
`char` (UTF-8) | 5a | 6f | c3 ab: two elements
`wchar_t` on Linux | 0000005a | 0000006f | 000000eb: one element
```

`wcslen` counts 3, and `wide[2]` is a whole `ë`. (For a single character, `%lc` expects the type `wint_t`. That is the reason for the cast. It is for wide characters what `int` is for `getchar`.) That is the advantage. The price: four times as much memory for English texts.

And there is a second price, which is much higher:

| | Linux, macOS | Windows |
|---|---|---|
| size of `wchar_t` | 4 bytes | 2 bytes |
| content | the code point itself, in 4 bytes (called UTF-32) | the code point in 2 bytes, or in a pair of 2 + 2 bytes for large numbers (called UTF-16) |

When Windows was developed, one thought that 65,536 characters would be enough for the whole world. So 2 bytes were chosen. Then Unicode grew. Today, a `😀` needs *two* elements on Windows, and so the beautiful idea "one element, one character" is lost there. On Linux, it still holds, but hardly any program uses it, because UTF-8 has won.

::: mental-model Parcels in boxes of equal size
UTF-8 packs each character into a parcel that is as small as possible. That saves room, but to find the tenth parcel, you have to go past the first nine. `wchar_t` puts each character into a box of the same size. The tenth box is exactly at place ten, but most of the boxes are nearly empty.

**Where this breaks down:** in Windows, the boxes were made too small. For large parcels, one takes two boxes that belong together. So one has the disadvantages of both systems.
:::

## The locale [Core]

Why does the program call `setlocale(LC_ALL, "")`? The **locale** is the collection of all settings that depend on the language and the country: the encoding of texts, the decimal comma, the names of the months. When a C program starts, it knows nothing about languages. It is in the setting `"C"`, and only ASCII is certain. To *print* a wide character, the library must turn it into the bytes that the terminal expects. For that, it has to know which encoding this is.

`setlocale(LC_ALL, "")` says: "take over all (`LC_ALL`) settings of the user." On a normal Linux today, that means UTF-8. Without this line, printing goes wrong at the first character outside of ASCII:

```c file=no-locale.c broken
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    int result = printf("%ls\n", L"Zoë");

    printf("result: %d\n", result);
    return 0;
}
```

```output for=no-locale.c
result: -1
```

Normally, `printf` hands back the number of bytes that it has printed. Here, it hands back -1, which means an error, and the name is missing. Most programs do not look at the result of `printf`, and so the text simply disappears.

`setlocale` itself can fail, too, for example on a system without the right language files. Then it hands back `NULL`, and the setting stays as it was. (What else the locale changes, such as the decimal comma, comes in [Part 10](10-09-locale-and-wide-text.md).)

## The relatives [Core]

For nearly every function that you know, there is one for wide texts. The names follow a pattern, and you only have to recognise it:

| Narrow | Wide | Header |
|---|---|---|
| `"text"`, `'c'` | `L"text"`, `L'c'` | |
| `strlen`, `strcmp`, `strcpy` | `wcslen`, `wcscmp`, `wcscpy` | `wchar.h` |
| `memcpy`, `memset` | `wmemcpy`, `wmemset` (they count *elements*) | `wchar.h` |
| `isalpha`, `toupper` | `iswalpha`, `towupper` | `wctype.h` |
| `printf`, `fgets` | `wprintf`, `fgetws` | `wchar.h` |
| `strtol` | `wcstol` | `wchar.h` |
| `%s`, `%c` in `printf` | `%ls`, `%lc` | |

`wcs` stands for "wide character string", and the `w` in the other names for "wide".

`towupper` knows more letters than `toupper`. (And `towlower` turns them into small ones.)

```c file=upper.c
#include <locale.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>

int main(void)
{
    wchar_t word[] = L"crêpe жук";

    setlocale(LC_ALL, "");
    for (size_t i = 0; word[i] != L'\0'; i++) {
        word[i] = (wchar_t)towupper((wint_t)word[i]);
    }
    printf("%ls\n", word);
    return 0;
}
```

```output for=upper.c
CRÊPE ЖУК
```

Changing letters like this is the most frequent reason to use wide characters on Linux at all. Normally, the text is there in UTF-8. So one converts it to wide characters, changes the letters, and converts it back. That comes next.

## There and back [Core]

Two functions from `stdlib.h` convert whole texts between the encoding of the locale and `wchar_t`. So `setlocale(LC_ALL, "")` must come first, and then the encoding is normally UTF-8. A text in which a character may have several bytes is called *multibyte* here:

- `mbstowcs(wide, narrow, n)`: "multibyte string to wide character string"
- `wcstombs(narrow, wide, n)`: the way back

`n` is the room in the target, in elements of the target: `wchar_t`s for the first function, and bytes for the second one. Both hand back how many elements they have written, without the end mark, or `(size_t)-1` if the text is not valid:

```c file=convert.c
#include <locale.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

enum { MAX = 64 };

/* Writes text with a capital first letter into to. */
bool capitalise(char *to, size_t size, const char *text)
{
    wchar_t wide[MAX] = L"";
    char narrow[MAX * 4] = "";    /* at most 4 bytes for each character */
    size_t n = mbstowcs(wide, text, MAX);

    if (n == (size_t)-1 || n == MAX) {
        return false;    /* not valid, or too long */
    }
    wide[0] = (wchar_t)towupper((wint_t)wide[0]);

    size_t written = wcstombs(narrow, wide, sizeof narrow);

    if (written == (size_t)-1 || written >= size) {
        return false;    /* no room in the target */
    }
    strcpy(to, narrow);
    return true;
}

int main(void)
{
    const char *words[] = {"élan", "über", "plain", "bad\xff"};
    char result[32] = "";

    setlocale(LC_ALL, "");
    for (size_t i = 0; i < 4; i++) {
        if (capitalise(result, sizeof result, words[i])) {
            printf("%s\n", result);
        } else {
            printf("word %zu cannot be converted\n", i);
        }
    }
    return 0;
}
```

```output for=convert.c
Élan
Über
Plain
word 3 cannot be converted
```

What if the target is too small?

- **`mbstowcs`** fills all `n` elements and hands back `n`. So a result that is equal to `n` means: there was no room for the end mark, and perhaps something was cut off.
- **`wcstombs`** is more difficult. Suppose that there is room for 5 bytes, 4 are already written, and the next character needs 2. Only one byte is free, so the function stops and hands back 4. There is no end mark, and since 4 is smaller than 5, it looks as if everything had fitted.

That is why `capitalise` first converts into the array `narrow`, which is certainly large enough, and only then compares with the room in `to`.

```flow alt="UTF-8 text comes in. mbstowcs makes wide characters out of it. The program changes them. wcstombs makes UTF-8 out of them again. In case of invalid bytes, the conversion fails."
A text in UTF-8 comes in -> Can `mbstowcs` turn it into wide characters? -yes-> Change the wide characters, for example with `towupper` -> `wcstombs` turns them into UTF-8 again -> The text goes out in UTF-8 [good]
Can `mbstowcs` turn it into wide characters? -no-> The bytes are not valid: report an error [bad]
```

```quiz
Q: Why should a program not write `wchar_t` directly into a file that is to be read on another system?
- [x] Its size and its content are different on Linux and Windows :: Yes. 4 bytes with UTF-32 on one side, and 2 bytes with UTF-16 on the other.
- [ ] Wide characters cannot be stored in files :: They are bytes like all others.
- [ ] Because the locale is missing in the file :: For raw `wchar_t` values, the locale plays no role.
why: For files and networks, take UTF-8. It is the same everywhere.
```

## Which one should I use? [Core]

For your own programs: **UTF-8 in `char`**, everywhere. With the functions of the last chapter, you can count and cut. Convert to `wchar_t` only at the places where you really need it:

- if you want to change or classify letters outside of ASCII (`towupper`, `iswalpha`),
- if you call functions of Windows. They expect `wchar_t` with UTF-16. In such programs, you will also find names such as `LPCWSTR`, which is nothing but a `const wchar_t *`.

Some tasks need more than that, whether you use UTF-8 or `wchar_t`: sorting names by the rules of a language, drawing Arabic letters, whose form depends on their neighbours, or finding the words in Thai, which is written without spaces between them. For these, take a library such as ICU.

::: in-firmware Rather not
On a chip, one hardly ever uses `wchar_t`. An array of 20 characters would need 80 bytes in place of 20, and the functions for it bring along large tables. Texts are stored in UTF-8. For the display, one decodes one character after the other, as in [the last chapter](06-14-unicode-and-utf-8.md), and looks up its picture by its code point.
:::

## Mistakes everyone makes [Core]

::: mistake Mixing the two worlds
```c file=mix.c broken
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    const wchar_t *name = L"Ada";

    printf("%s\n", name);
    return 0;
}
```

```output for=mix.c
A
```

```output for=mix.c tool=compiler
mix.c: In function ‘main’:
mix.c:8:14: warning: format ‘%s’ expects argument of type ‘char *’, but argument 2 has type ‘const wchar_t *’ {aka ‘const int *’} [-Wformat=]
    8 |     printf("%s\n", name);
      |             ~^     ~~~~
      |              |     |
      |              |     const wchar_t * {aka const int *}
      |              char *
      |             %ls
```

**What you see:** only the `A`.

**Why:** the wide `A` consists of the bytes `41 00 00 00`. `%s` takes the first zero for the end mark.

**Fixed:** `%ls`

**How to avoid it:** `L` in front of the text means `l` in the format. GCC warns.
:::

::: mistake Counting bytes in place of elements
```c file=elements.c broken
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    wchar_t name[8] = L"";

    printf("room for %zu characters?\n", sizeof name);
    printf("no, for %zu\n", sizeof name / sizeof name[0]);
    return 0;
}
```

```output for=elements.c
room for 32 characters?
no, for 8
```

**What you see:** 32 in place of 8. If you hand over this number as the limit, the function writes far beyond the end.

**Why:** `sizeof` counts bytes, and the wide functions count elements. For `char`, the two were the same, and so many people have got used to `sizeof name`.

**Fixed:** `sizeof name / sizeof name[0]`

**How to avoid it:** for wide arrays, always divide.
:::

Some shorter ones:

- **Forgetting `setlocale`.** Then everything outside of ASCII fails.
- **`printf` and `wprintf` in the same program.** The first call decides whether the output is narrow or wide. After that, all calls of the other kind fail. Stay with `printf` and `%ls`.
- **`wchar_t c = getchar();`.** `getchar` reads a *byte*. The wide relative is called `getwchar`.
- **Relying on "one element, one character".** On Windows, this is wrong for `😀`. And an `ë` that consists of an `e` and two separate dots has two elements everywhere.

::: wondering
**Is `wchar_t` a type of its own?** In C, it is a second name for a whole-number type, on Linux for `int`. In the related language C++, it is a type of its own.

**Why does Windows still use it?** Because all its functions were built with it in the 1990s, and old programs must go on working. Newer versions of Windows also accept UTF-8 if a program asks for it.

**Is there also an `EOF` for wide characters?** Yes, it is called `WEOF`. Store it in a `wint_t`, because a `wchar_t` may be too small for it.
:::

::: tip Convert at the border
If you have to deal with both worlds, convert as far out as possible: directly when a text comes in, and directly before it goes out. Inside your program, there is then only *one* kind of text. This also applies to numbers, dates and units.
:::

::: fun-fact Two bytes that shaped a decade
In 1991, the first version of Unicode was published, with the firm belief that 16 bits would be enough for all writings. Those who began early built their texts with 16 bits: the system Windows NT and the programming languages Java and JavaScript. Then, in 1996, Unicode was extended to more than a million places. All of them had to add pairs of 16 bits for the new characters, and they still work in this way. If you ask JavaScript for the length of the text "😀", it says 2.

The Unix systems, and later Linux, changed over more slowly. When they had to decide, UTF-8 was already there. So those who had been slower got the simpler solution.
:::

## uchar.h: characters with a fixed width [Deeper]

Because the size of `wchar_t` is not certain, C11 brought two types whose width is known: `char16_t` for UTF-16, and `char32_t` for UTF-32. They stand in `uchar.h`:

| Literal | Type of the elements | Encoding |
|---|---|---|
| `"text"` | `char` | depends on the compiler, with GCC normally UTF-8 |
| `u8"text"` | `char` (C23: `char8_t`) | always UTF-8 |
| `u"text"` | `char16_t` | UTF-16 |
| `U"text"` | `char32_t` | UTF-32 |
| `L"text"` | `wchar_t` | depends on the system |

```c file=uchar.c
#include <stdio.h>
#include <uchar.h>

int main(void)
{
    const char16_t sixteen[] = u"a😀";
    const char32_t thirty_two[] = U"a😀";

    printf("UTF-16: %zu elements:", sizeof sixteen / sizeof sixteen[0] - 1);
    for (size_t i = 0; sixteen[i] != 0; i++) {
        printf(" %04x", (unsigned int)sixteen[i]);
    }
    printf("\nUTF-32: %zu elements:", sizeof thirty_two / sizeof thirty_two[0] - 1);
    for (size_t i = 0; thirty_two[i] != 0; i++) {
        printf(" %x", (unsigned int)thirty_two[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=uchar.c
UTF-16: 3 elements: 0061 d83d de00
UTF-32: 2 elements: 61 1f600
```

There you see the pair of UTF-16 with your own eyes: `d83d de00` for one single face.

The library has hardly anything for these types: no `strlen`, and no output. There are only functions that convert single characters.

## Converting character by character [Expert]

`mbstowcs` converts a whole text at once. If the text arrives in pieces, for example from a network, a character may be cut in the middle: its first byte is in one piece, and its second one in the next. For that, there are functions that convert only one character per call, and that can go on where they have stopped. They remember this in a variable of the type `mbstate_t`. At the start, all its bytes must be zero, which means "nothing has been read yet". One of these functions is `mbrtoc32`: "multibyte, restartable, to `char32_t`":

```c file=mbrtoc32.c
#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <uchar.h>

int main(void)
{
    const char *text = "aë€";
    size_t left = strlen(text);
    mbstate_t state;

    setlocale(LC_ALL, "");
    memset(&state, 0, sizeof state);

    while (left > 0) {
        char32_t c = 0;
        size_t used = mbrtoc32(&c, text, left, &state);

        if (used == (size_t)-1 || used == (size_t)-2) {
            printf("not valid, or incomplete\n");
            return 1;
        }
        printf("U+%04X from %zu byte(s)\n", (unsigned int)c, used);
        text += used;
        left -= used;
    }
    return 0;
}
```

```output for=mbrtoc32.c
U+0061 from 1 byte(s)
U+00EB from 2 byte(s)
U+20AC from 3 byte(s)
```

- The arguments are: where the character goes, where the bytes are, how many bytes there still are, and the state. The result is the number of bytes used.
- `(size_t)-1` means "not valid", and `(size_t)-2` means "correct so far, but more bytes are missing". Here, the whole text is there from the beginning, so this is an error. With a text in pieces, you would call the function again with the next piece and the same `state`. It has remembered the first bytes of the character.
- The relative `mbrtoc16` stores UTF-16. If a character needs a pair, the first call stores the first half. The next call stores the second half, uses no bytes, and hands back `(size_t)-3`.
- These functions use the encoding of the *locale*, and not UTF-8 in any case. C23 has added two such functions for `char8_t`, `mbrtoc8` and, for the way back, `c8rtomb`.
- The standard does not say that a `wchar_t` contains Unicode code points. If it does, the macro `__STDC_ISO_10646__` is defined, as with GCC on Linux.
- `mbstowcs` is not guaranteed to be safe if several parts of a program run at the same time. `mbsrtowcs` does the same with an `mbstate_t` of your own, and then it is safe.

## Exercises [Core]

Save your answers in `my-work/06-15/`, and check them from there with
`python3 ../../tools/try.py 06-15 1`.

::: exercise 1 Predict, then change
What does this program print on Linux? (`wchar_t` has 4 bytes, and `é` has 2 bytes in UTF-8.)

```c file=ex1-start.c
#include <stdio.h>
#include <string.h>
#include <wchar.h>

int main(void)
{
    const char a[] = "née";
    const wchar_t b[] = L"née";

    printf("%zu %zu\n", strlen(a), sizeof a);
    printf("%zu %zu\n", wcslen(b), sizeof b);
    printf("%d\n", b[2] == L'e');
    printf("%d\n", a[2] == 'e');
    return 0;
}
```

```output for=ex1-start.c predict
4 5
3 16
1
0
```

Save it as `ex1.c`, and change only one number, so that the last line is 1.

::: hint
`sizeof` counts the end mark as well. How many bytes does it have in the wide text?
:::

::: hint
At which index does the second `e` begin in the narrow text?
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <string.h>
#include <wchar.h>

int main(void)
{
    const char a[] = "née";
    const wchar_t b[] = L"née";

    printf("%zu %zu\n", strlen(a), sizeof a);
    printf("%zu %zu\n", wcslen(b), sizeof b);
    printf("%d\n", b[2] == L'e');
    printf("%d\n", a[3] == 'e');
    return 0;
}
```

```output for=ex1.c
4 5
3 16
1
1
```
:::
:::

::: exercise 2 Complete the counting of letters
`count_letters` should count the letters in a UTF-8 text, also those outside of ASCII, but no digits, spaces or signs. If the text cannot be converted, it hands back -1. Save the program as `ex2.c`, and complete the function.

```c file=ex2-starter.c starter
#include <assert.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

int count_letters(const char *text)
{
    return 0;
}

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    assert(count_letters("") == 0);
    assert(count_letters("Zoë, 42!") == 3);
    assert(count_letters("жук + ß") == 4);
    assert(count_letters("\xff") == -1);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
First `mbstowcs` into an array of, say, 128 elements. Which two results mean that it did not work?
:::

::: hint
Then a loop up to the number of elements, with `iswalpha((wint_t)wide[i])`.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

int count_letters(const char *text)
{
    wchar_t wide[128] = L"";
    size_t n = mbstowcs(wide, text, 128);
    int letters = 0;

    if (n == (size_t)-1 || n == 128) {
        return -1;
    }
    for (size_t i = 0; i < n; i++) {
        if (iswalpha((wint_t)wide[i])) {
            letters++;
        }
    }
    return letters;
}

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    assert(count_letters("") == 0);
    assert(count_letters("Zoë, 42!") == 3);
    assert(count_letters("жук + ß") == 4);
    assert(count_letters("\xff") == -1);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the greeting
This program should print `Hello, José!` and below it `4 letters`. It has three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <string.h>
#include <wchar.h>

int main(void)
{
    const wchar_t *name = L"José";

    printf("Hello, %s!\n", name);
    printf("%zu letters\n", strlen((const char *)name));
    return 0;
}
```

::: hint
GCC finds one mistake. The second one was silenced with a cast.
:::

::: hint
The third one is something that is missing, and it shows only when the format is right.
:::

::: solution
```c file=ex3.c
#include <locale.h>
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    const wchar_t *name = L"José";

    setlocale(LC_ALL, "");
    printf("Hello, %ls!\n", name);
    printf("%zu letters\n", wcslen(name));
    return 0;
}
```

```output for=ex3.c
Hello, José!
4 letters
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads a line in UTF-8 and prints it so that each word begins with a capital letter and goes on with small ones. Words are separated by spaces.

```
émile ZOLA und ändere
Émile Zola Und Ändere
```

(The first line is typed by the user.) If the line is not valid, or if there is none, print `Not valid.` and return 1.

::: hint
`fgets`, remove the end of the line, `mbstowcs`, go through it, and print with `%ls`.
:::

::: hint
A letter is at the beginning of a word if it is the first one, or if there is a space in front of it.
:::

::: solution
```c file=ex4.c input="émile ZOLA und ändere\n"
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

enum { MAX = 200 };

int main(void)
{
    char line[MAX] = "";
    wchar_t wide[MAX] = L"";

    setlocale(LC_ALL, "");
    if (fgets(line, sizeof line, stdin) == NULL) {
        printf("Not valid.\n");
        return 1;
    }
    line[strcspn(line, "\r\n")] = '\0';

    size_t n = mbstowcs(wide, line, MAX);

    if (n == (size_t)-1) {
        printf("Not valid.\n");
        return 1;
    }
    for (size_t i = 0; i < n; i++) {
        wint_t c = (wint_t)wide[i];

        if (i == 0 || iswspace((wint_t)wide[i - 1])) {
            wide[i] = (wchar_t)towupper(c);
        } else {
            wide[i] = (wchar_t)towlower(c);
        }
    }
    printf("%ls\n", wide);
    return 0;
}
```

```output for=ex4.c
émile ZOLA und ändere
Émile Zola Und Ändere
```

```output for=ex4.c input="" exit=1
Not valid.
```

There can never be more wide characters than bytes. So with two arrays of the same length, there is always room for the end mark.
:::
:::

::: challenge 5 The Notepad detector
The sentence at the beginning was misread because its bytes also made sense as 16-bit characters. Write a function that guesses better:

`const char *guess(const unsigned char *data, size_t size)`

It gets the raw bytes of a file and hands back one of these texts:

1. `"UTF-8 with BOM"` if it begins with `ef bb bf`
2. `"UTF-16 little endian"` if it begins with `ff fe`, and `"UTF-16 big endian"` for `fe ff`
3. `"ASCII"` if all bytes are below 128
4. `"UTF-8"` if it is valid UTF-8 (check whether the right number of continuations follows each first byte)
5. `"something else"`

(A *BOM* is a mark at the beginning of a file that tells the encoding. "Little endian" means that the lower byte of each pair comes first, and "big endian" that it comes second.) The order of the questions is important. Print the guess for these six arrays of bytes, one per line, in this order: the sentence `this app can break`, `Zoë`, `ef bb bf 61`, `ff fe 61 00`, `fe ff 00 61`, and `5a 6f eb`.

::: hint
For question 4, you need `bytes_in_character` from exercise 2 of [the last chapter](06-14-unicode-and-utf-8.md). It gets the first byte of a character and hands back how many bytes the character has, or 0 if none can begin with this byte. It must not go beyond the end: does a character that needs three bytes still have two after it?
:::

::: hint
Why does this function get a size and no end mark? Because a file in UTF-16 is full of zeros.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static size_t bytes_in_character(unsigned char first)
{
    if (first < 0x80U) {
        return 1;
    }
    if ((first & 0xE0U) == 0xC0U) {
        return 2;
    }
    if ((first & 0xF0U) == 0xE0U) {
        return 3;
    }
    return (first & 0xF8U) == 0xF0U ? 4 : 0;
}

static bool is_ascii(const unsigned char *data, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        if (data[i] >= 0x80U) {
            return false;
        }
    }
    return true;
}

static bool is_utf8(const unsigned char *data, size_t size)
{
    size_t i = 0;

    while (i < size) {
        size_t n = bytes_in_character(data[i]);

        if (n == 0 || n > size - i) {
            return false;
        }
        for (size_t k = 1; k < n; k++) {
            if ((data[i + k] & 0xC0U) != 0x80U) {
                return false;
            }
        }
        i += n;
    }
    return true;
}

static bool begins_with(const unsigned char *data, size_t size, const char *mark, size_t length)
{
    return size >= length && memcmp(data, mark, length) == 0;
}

const char *guess(const unsigned char *data, size_t size)
{
    if (begins_with(data, size, "\xef\xbb\xbf", 3)) {
        return "UTF-8 with BOM";
    }
    if (begins_with(data, size, "\xff\xfe", 2)) {
        return "UTF-16 little endian";
    }
    if (begins_with(data, size, "\xfe\xff", 2)) {
        return "UTF-16 big endian";
    }
    if (is_ascii(data, size)) {
        return "ASCII";
    }
    return is_utf8(data, size) ? "UTF-8" : "something else";
}

int main(void)
{
    const unsigned char app[] = "this app can break";
    const unsigned char zoe[] = "Zoë";
    const unsigned char bom[] = {0xEF, 0xBB, 0xBF, 'a'};
    const unsigned char little[] = {0xFF, 0xFE, 'a', 0};
    const unsigned char big[] = {0xFE, 0xFF, 0, 'a'};
    const unsigned char old[] = {'Z', 'o', 0xEB};

    printf("%s\n", guess(app, sizeof app - 1));
    printf("%s\n", guess(zoe, sizeof zoe - 1));
    printf("%s\n", guess(bom, sizeof bom));
    printf("%s\n", guess(little, sizeof little));
    printf("%s\n", guess(big, sizeof big));
    printf("%s\n", guess(old, sizeof old));
    assert(strcmp(guess(zoe, 3), "something else") == 0);    /* cut off */
    return 0;
}
```

```output for=ex5.c
ASCII
UTF-8
UTF-8 with BOM
UTF-16 little endian
UTF-16 big endian
something else
```

It remains a guess. But since UTF-8 has such a strict pattern, a text of another encoding hardly ever looks like it by accident. UTF-16 does not have this property, and that was the reason for the Chinese characters.
:::
:::

## Quiz [Core]

```quiz
Q: What is a `wchar_t`?
- [x] A whole-number type for a character that may need more than one byte :: Yes, with 4 bytes on Linux and 2 on Windows.
- [ ] Two `char`s in a row :: On Windows, it has the size of two, but it is one number.
- [ ] A pointer to a UTF-8 text :: This is a `const char *`.
why: Wide means: more bits per element.

Q: A program prints wide texts, but nothing appears as soon as there is an `é` in them. What is missing?
- [x] `setlocale(LC_ALL, "")` at the beginning :: Yes. Without it, only ASCII is certain.
- [ ] An `L` in front of the text :: Then GCC would complain.
- [ ] A larger array :: The size has nothing to do with it.
why: To print it, the library must know the encoding of the terminal.

Q: `wchar_t s[10];` What is the right limit for `mbstowcs(s, text, ...)`?
- [ ] `sizeof s` :: This is 40 on Linux, and it would write far too much.
- [x] `sizeof s / sizeof s[0]` :: Yes, 10 elements.
- [ ] `strlen(text)` :: This says something about the source, and nothing about the room in the target.
why: The wide functions count elements, not bytes.

Q: Which kind of text do you choose for a new program on Linux?
- [ ] `wchar_t` everywhere, because then each character is one element :: You would have to convert at every border, and on Windows, it is not even true.
- [ ] UTF-16, because Windows uses it :: Only the functions of Windows need it.
- [x] UTF-8 in `char` arrays :: Yes. Files, terminal and network expect it, too.
why: Convert only where it is really necessary.
```

## Summary [Core]

::: summary
- On Linux, a `wchar_t` has 4 bytes and holds every character. On Windows, it has 2 bytes with UTF-16, and some characters need two elements.
- `setlocale(LC_ALL, "")` at the start of the program, otherwise only ASCII works.
- The relatives have a `w` in their names (`wcslen`, `iswalpha`, `towupper`), and count elements, not bytes.
- `mbstowcs` and `wcstombs` convert. `(size_t)-1` means "not valid".
- For new programs, UTF-8 in `char` is the right choice.

| To do this | Write this |
|---|---|
| wide text | `const wchar_t *s = L"Zoë";` |
| print it | `printf("%ls\n", s);` |
| length in characters | `wcslen(s)` |
| from UTF-8 | `size_t n = mbstowcs(wide, text, count);` |
| capital letter | `towupper((wint_t)c)` |
| fixed width | `u"..."` for `char16_t`, `U"..."` for `char32_t` |
:::

That was Part 6, the longest one so far. You can follow pointers, read declarations, hand over functions, and deal with texts in all languages. In the wrap-up, you use it for a tool that people really use every day: a program that counts words.
