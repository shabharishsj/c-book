# Testing characters and text

A program should read a list of colours. Somebody has typed it in a hurry:

`  red,  green ;blue,,  dark grey `

There are too many spaces, two different separators, and an empty place between two commas. What would you like to have? Four neat entries without the spaces around them: `red`, `green`, `blue` and `dark grey`. How many lines of code does it take to get them?

With loops of your own, about thirty, and at least one mistake at the end of the text. With two functions that you hardly know yet, it takes about ten. You will see them in this chapter: `strspn` and `strcspn`. Before that, you get to know the family of functions for single characters completely, and the one rule that nearly everybody forgets.

::: goals
- Choose the right question from `ctype.h` for a character
- Say why a `char` has to become an `unsigned char` first
- Take a text apart with `strspn`, `strcspn` and `strpbrk`, without changing it
- Check a whole text in one line
:::

## The whole family [Core]

`ctype.h` has twelve questions and two changes. You know the most important ones from [String functions](06-10-string-functions.md). This program asks all twelve questions about some typical characters:

```c file=family.c
#include <ctype.h>
#include <stdio.h>

struct question {
    const char *name;
    int (*ask)(int c);
};

static const struct question questions[] = {
    {"isalpha", isalpha}, {"isupper", isupper}, {"islower", islower},
    {"isdigit", isdigit}, {"isxdigit", isxdigit}, {"isalnum", isalnum},
    {"isspace", isspace}, {"isblank", isblank}, {"ispunct", ispunct},
    {"isprint", isprint}, {"isgraph", isgraph}, {"iscntrl", iscntrl}
};

enum { QUESTIONS = sizeof questions / sizeof questions[0] };

int main(void)
{
    const unsigned char samples[] = {'A', 'g', '7', '_', ' ', '\t', '\n'};
    const char *const names[] = {"A", "g", "7", "_", "' '", "\\t", "\\n"};
    const int count = sizeof samples / sizeof samples[0];

    printf("%-9s", "");
    for (int i = 0; i < count; i++) {
        printf("%4s", names[i]);
    }
    printf("\n");
    for (int q = 0; q < QUESTIONS; q++) {
        printf("%-9s", questions[q].name);
        for (int i = 0; i < count; i++) {
            printf("%4s", questions[q].ask(samples[i]) ? "yes" : ".");
        }
        printf("\n");
    }
    return 0;
}
```

```output for=family.c
            A   g   7   _ ' '  \t  \n
isalpha   yes yes   .   .   .   .   .
isupper   yes   .   .   .   .   .   .
islower     . yes   .   .   .   .   .
isdigit     .   . yes   .   .   .   .
isxdigit  yes   . yes   .   .   .   .
isalnum   yes yes yes   .   .   .   .
isspace     .   .   .   . yes yes yes
isblank     .   .   .   . yes yes   .
ispunct     .   .   . yes   .   .   .
isprint   yes yes yes yes yes   .   .
isgraph   yes yes yes yes   .   .   .
iscntrl     .   .   .   .   . yes yes
```

Read the table line by line:

- **`isalpha`, `isupper`, `islower`, `isdigit`, `isalnum`** ask about letters and digits. `isalnum` is "letter or digit".
- **`isxdigit`** asks about hexadecimal digits: `0` to `9`, `a` to `f`, `A` to `F`. So `g` is none.
- **`isspace`** is true for everything that makes a gap, also for `\n` and `\t`. **`isblank`** is true only for the space and the tab, so for gaps *within* a line.
- **`ispunct`** is true for signs that can be seen, but are neither letters nor digits. `_` is one of them.
- **`isprint`** means "takes up a place on the screen", and includes the space. **`isgraph`** is the same without the space.
- **`iscntrl`** asks about control characters. They are commands for the terminal, and not signs.

Look at the array `questions` in the program, too. It contains each function by its *name*, without brackets. All twelve have the same form, `int f(int)`, and so they fit into one array of function pointers.

::: tip Make a text harmless before you print it
If a text comes from outside, it can contain control characters that change the colours of the terminal or delete lines. Before printing, replace everything for which `isprint` says no, for example with a dot. You did exactly this in the right column of your hex dump.
:::

### Building your own questions

The names in a C program begin with a letter or an underscore, and go on with letters, digits or underscores. There is no function for this. But you can put it together:

```c file=names.c
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

static bool starts_name(char c)
{
    return isalpha((unsigned char)c) || c == '_';
}

static bool is_name(const char *text)
{
    if (!starts_name(text[0])) {
        return false;                       /* also for the empty text */
    }
    for (int i = 1; text[i] != '\0'; i++) {
        if (!starts_name(text[i]) && !isdigit((unsigned char)text[i])) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    const char *const samples[] = {"room_2", "2nd_room", "_", "", "a-b"};

    for (int i = 0; i < 5; i++) {
        printf("%-10s %s\n", samples[i], is_name(samples[i]) ? "yes" : "no");
    }
    return 0;
}
```

```output for=names.c
room_2     yes
2nd_room   no
_          yes
           no
a-b        no
```

The small function `starts_name` has a `char` as its parameter, and takes care of the conversion itself. Whoever calls it can no longer forget it. What it is that one can forget here is the next topic.

## The unsigned char rule [Core]

All functions of `ctype.h` take an `int`. The standard allows exactly these values: 0 to 255 (more precisely, whatever fits into an `unsigned char`), and `EOF`. Everything else is undefined behaviour.

`EOF` is included so that you can hand over the result of `getchar` directly. On practically all systems, it is -1.

Now look at what happens to a byte above 127, for example the first byte of `é` in UTF-8. On your PC, `char` has a sign:

```c file=negative.c
#include <stdio.h>

int main(void)
{
    const char *word = "\xC3\xA9t\xC3\xA9";         /* "été" in UTF-8 */

    for (int i = 0; word[i] != '\0'; i++) {
        printf("%4d %4d\n", word[i], (unsigned char)word[i]);
    }
    return 0;
}
```

```output for=negative.c
 -61  195
 -87  169
 116  116
 -61  195
 -87  169
```

In the left column are the values that `isalpha(word[i])` would get. -61 is not allowed. The right column shows the same bytes after the conversion, and all of them are in the permitted range.

What happens without the conversion? Often nothing that you could see. The library of Linux has made its table larger on purpose, so that negative values do not read outside of it. Another library reads somewhere in memory. No tool warns you reliably: neither the compiler with `-Wall -Wextra` nor the sanitizers say anything here on Linux. So only the habit helps:

> **Between `ctype.h` and a `char`, there is always `(unsigned char)`.**

The conversion does not turn an `é` into a letter, by the way. The two bytes are now *allowed*, but `isalpha` answers "no" to both, as long as the program has not chosen a language with `setlocale`. `ctype.h` looks at single bytes, and an `é` consists of two. For real letters in all languages, you need the wide functions from [Wide characters](06-15-wide-characters.md).

::: mental-model A row of 256 numbered hooks
Imagine a cloakroom with 256 hooks, numbered from 0 to 255. On each hook hangs a card: "letter", "digit", "space". `isalpha(65)` goes to hook 65 and reads the card. That is all that such a function does, and why it is so fast.

A number of -61 has no hook. Whoever goes there anyway ends up in the room next door and reads whatever is lying around. The conversion to `unsigned char` gives each byte its proper number.

**Where this breaks down:** there is one special hook for -1, because `EOF` is allowed. And this one is dangerous: the byte 255 in a `char` with a sign also has the value -1. Without the conversion, a real character and "end of the file" cannot be told apart.
:::

::: bug-story The letter that was no letter
In March 2003, the makers of Sendmail published an urgent correction. Sendmail was one of the most widely used programs for delivering e-mail. The security researcher Michal Zalewski had found a mistake in the function that takes e-mail addresses apart.

It read the address character by character into an `int`. For "there is no character at the moment", the programmers had chosen a special value: -1. This seemed safe, because no letter has the number -1.

But the characters came from a `char`. On the usual computers, it has a sign. The byte 255 therefore became exactly -1. Whoever put this byte into an address made the program believe that there was no character. In this case, a check of the length was skipped, and the function wrote beyond the end of its buffer. A specially made message was enough for this. Nobody on the server had to click on anything.

What was missing was a conversion to `unsigned char`. Then 255 would have remained 255.
:::

```quiz
Q: `char c = '\xFF';` What does `isspace(c)` get on a PC, without a conversion?
- [ ] 255 :: This is what it gets after the conversion to `unsigned char`.
- [x] -1, the same value as `EOF` :: Yes. The byte and the end of the file cannot be told apart.
- [ ] 0, because the character does not exist :: Each byte has a value.
why: When a `char` with a sign becomes an `int`, the value is kept, and so is the sign.
```

## Taking a text apart: strspn and strcspn [Core]

Now to the hurried list of colours. You need two questions, again and again:

1. How many characters from here on are *gaps*? (Skip them.)
2. How many characters from here on are *not* gaps? (That is the word.)

For this, `string.h` has a pair of functions. Both get a text and a **set** of characters, written as a string. Both hand back a number.

| Call | Reads as | Example | Result |
|---|---|---|---|
| `strspn(s, set)` | how long is the piece at the start that consists *only* of characters from the set? | `strspn("  red", " ")` | 2 |
| `strcspn(s, set)` | how long is the piece at the start *without* any character from the set? | `strcspn("red, blue", " ,")` | 3 |

`spn` stands for *span*, a stretch. The `c` stands for *complement*, everything else.

```c file=words.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *p = "  red,  green ;blue";
    const char *gaps = " ,;";

    p += strspn(p, gaps);
    while (*p != '\0') {
        size_t length = strcspn(p, gaps);

        printf("[%.*s]\n", (int)length, p);
        p += length;
        p += strspn(p, gaps);
    }
    return 0;
}
```

```output for=words.c
[red]
[green]
[blue]
```

```flow alt="Skip the gaps. Is there something left? If yes: measure the word, use it, jump over it, and skip the gaps again. If no: finished."
strspn: skip the gaps -> anything left? -yes-> strcspn: measure the word -> use it, jump over it -> strspn: skip the gaps
anything left? -no-> finished
```

Watch how `p` walks through the text:

```step-through for=words.c vars="p, length"
9 | jump over the first two spaces | p = 0x555555556004 "  red,  green ;blue" ; length = -
10 | is there still something? Yes | p = 0x555555556006 "red,  green ;blue" ; length = -
13 | three characters without a gap | p = 0x555555556006 "red,  green ;blue" ; length = 3
14 | from here to behind the word | p = 0x555555556006 "red,  green ;blue" ; length = 3
15 | over the gap: a comma and two spaces | p = 0x555555556009 ",  green ;blue" ; length = 3
13 | the next word | p = 0x55555555600c "green ;blue" ; length = 5
15 | over a space and a semicolon | p = 0x555555556011 " ;blue" ; length = 5
13 | the last word | p = 0x555555556013 "blue" ; length = 4
15 | nothing left: here, both functions give 0 | p = 0x555555556017 "" ; length = 4
```

Two things make this pattern so reliable:

- **There is no special case.** At the end of the text, both functions hand back 0. If the character is not in the text at all, `strcspn` gives the length up to the end. There is no `NULL` that you could forget.
- **The text is not changed.** `strtok`, which you know from [Building and splitting strings](06-12-building-and-splitting-strings.md), writes `'\0'` into it, and remembers the place in a hidden variable. Here, the text may be a `const char *`, and you can take apart two texts at the same time.

### The hurried list

This pattern is right if a word ends at a space. But in the list at the start, `dark grey` is *one* entry, and only commas and semicolons separate. And what about the empty place between two commas? So now the program goes from separator to separator, and jumps over exactly one each time:

```c file=colours.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *p = "  red,  green ;blue,,  dark grey ";

    for (;;) {
        p += strspn(p, " ");                    /* spaces in front */

        size_t length = strcspn(p, ",;");       /* up to the separator */
        size_t end = length;

        while (end > 0 && p[end - 1] == ' ') {  /* spaces behind */
            end--;
        }
        printf("[%.*s]\n", (int)end, p);
        p += length;
        if (*p == '\0') {
            break;
        }
        p++;                                    /* exactly one separator */
    }
    return 0;
}
```

```output for=colours.c
[red]
[green]
[blue]
[]
[dark grey]
```

`dark grey` stays together, because the space is not in the set `",;"`. The spaces around it are gone. And the empty entry is visible. In a table, you need it: otherwise, the fifth column would suddenly be the fourth. In a list of colours, you do not. Then write `if (end > 0)` in front of the `printf`.

### Checking a whole text in one line

`strspn` can also answer the question "does this text consist *only* of permitted characters?" If the piece goes up to the end, then yes:

```c file=only.c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool only_from(const char *text, const char *set)
{
    return text[0] != '\0' && text[strspn(text, set)] == '\0';
}

int main(void)
{
    printf("%d\n", only_from("2027-02-03", "0123456789-"));
    printf("%d\n", only_from("3. Feb. 2027", "0123456789-"));
    printf("%d\n", only_from("", "0123456789-"));
    return 0;
}
```

```output for=only.c
1
0
0
```

`strspn` gives the index of the first character that does *not* fit. If this is the end mark, everything was fine. Note that the empty text is checked separately. Such a list of what is *allowed* is safer than one of what is forbidden: you never think of everything.

### strpbrk: where is the first one?

`strpbrk(s, set)` hands back the *address* of the first character from the set, or `NULL` if there is none. It is `strchr` for several characters at the same time:

```c file=first.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *formula = "width*height+2";
    const char *found = strpbrk(formula, "+-*/");

    if (found != NULL) {
        printf("first operator '%c' at index %td\n", *found, found - formula);
    }
    return 0;
}
```

```output for=first.c
first operator '*' at index 5
```

When do you take which one? If you want to *go on*, take `strcspn`, because a length is always usable. If the question is "is there one at all?", take `strpbrk`.

::: in-firmware Commands over a cable
A device gets a line such as `SET  LED 1` over a serial cable. The pattern with `strspn` and `strcspn` is made for this: no memory is requested, nothing is changed, and there is no hidden variable. The last point matters as soon as a second part of the program takes a line apart *in between*. On a chip, this can happen at any moment (Part 16 shows how). `strtok` would confuse the two.

`isprint` is useful there, too. When a plug is pulled in or out, there is often a handful of random bytes on the line. A receiver that throws away everything except for printable characters and the end of the line is much calmer.
:::

## Mistakes everyone makes [Core]

::: mistake Taking the set for a word
```c file=set-not-word.c broken
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text = "Every day until the END of May";

    /* up to the word END? */
    printf("[%.*s]\n", (int)strcspn(text, "END"), text);
    return 0;
}
```

```output for=set-not-word.c
[]
```

**What you see:** the result is empty. The function has stopped at the very first letter.

**Why:** `"END"` is not a word here, but a set of three single characters: `E`, `N` or `D`. `Every` begins with an `E`.

**Fixed:** for a word, there is `strstr(text, "END")`. It hands back the address of the place, or `NULL`.

**How to avoid it:** read the second parameter aloud as "one of". `strcspn(text, "END")`: how many characters until *one of* E, N, D?
:::

::: mistake A special value that is also a character
```c file=marker.c broken
#include <stdio.h>

enum { NO_CHARACTER = -1 };

int main(void)
{
    const char data[] = {'a', 'b', '\xFF', 'c', 'd'};
    int count = 0;

    for (int i = 0; i < 5; i++) {
        int c = data[i];

        if (c == NO_CHARACTER) {
            continue;
        }
        count++;
    }
    printf("%d of 5 characters were counted\n", count);
    return 0;
}
```

```output for=marker.c
4 of 5 characters were counted
```

**What you see:** one character has got lost, and no tool complains. On a system whose `char` has no sign, the result would be 5.

**Why:** this is the mistake of the story above. `'\xFF'` in a `char` with a sign is -1.

**Fixed:** `int c = (unsigned char)data[i];`

**How to avoid it:** when a `char` becomes an `int`, go through `unsigned char`. `getchar` and `fgetc` do the same: they hand back 0 to 255, or `EOF`.
:::

Some shorter ones:

- **`if (isdigit(c) == 1)`** or `== true`. "Yes" is any number except for 0.
- **`isdigit("7")`** with double quotes. This hands over an address.
- **`toupper(text)`** for a whole text. The function changes one single character, and hands the result back: `text[i] = (char)toupper((unsigned char)text[i]);`
- **`c >= 'a' && c <= 'z'`** for "is it a small letter?" With ASCII, this works. The standard does not guarantee that the letters lie next to each other. Only for the digits `'0'` to `'9'` is this guaranteed.
- **`isblank` in place of `isspace` at the end of a line.** The `\n` stays there.

::: wondering
**Why do the functions take an `int`, and not a `char`?** Because of `EOF`. There must be one value more than there are characters, and no `char` has room for it.

**Is `(unsigned char)` also necessary for `strchr` or `strspn`?** No. The functions of `string.h` take texts, and handle this themselves. The rule is only for `ctype.h`.

**Why does everybody convert, when Linux can cope without it?** Because the program will perhaps run somewhere else tomorrow. And because even on Linux, the byte 255 is taken for `EOF`.
:::

## Three more from string.h [Deeper]

`strspn` and `strcspn` complete the set of functions that you need every day. These are left over:

| Function | Does | Remark |
|---|---|---|
| `strtok_r(s, set, &place)` | like `strtok`, but *you* keep the place | POSIX, so `-std=gnu17` |
| `strcoll(a, b)` | compares according to the habits of a language | [10-09](10-09-locale-and-wide-text.md) |
| `strxfrm(to, from, n)` | changes a text so that `strcmp` then sorts like `strcoll` | rare |

`strtok_r` solves the problem of the hidden variable. With it, two texts can be taken apart at the same time, for example lines, and the words in each line:

```c file=two-levels.c std=gnu17
#include <stdio.h>
#include <string.h>

int main(void)
{
    char text[] = "red green;light blue";
    char *line_place = NULL;

    for (char *line = strtok_r(text, ";", &line_place); line != NULL;
         line = strtok_r(NULL, ";", &line_place)) {
        char *word_place = NULL;

        for (char *word = strtok_r(line, " ", &word_place); word != NULL;
             word = strtok_r(NULL, " ", &word_place)) {
            printf("[%s] ", word);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=two-levels.c
[red] [green]
[light] [blue]
```

## The exact rules [Expert]

- The results of `isalpha`, `isupper`, `islower`, `isalnum`, `ispunct`, `isprint`, `isgraph`, `isspace`, `isblank` and `iscntrl` depend on the *locale* of the program. Without a call of `setlocale`, it is `"C"`, and then only the letters `A` to `Z` and `a` to `z` count. `isdigit` and `isxdigit` do not depend on it.
- `isspace` is true in the `"C"` locale for space, `\t`, `\n`, `\v`, `\f` and `\r`.
- `toupper` and `tolower` work byte by byte. A capital letter for `ß` or for UTF-8 is impossible with them.
- `strpbrk` takes a `const char *`, and in C17 hands back a `char *`, even if the text must not be changed. C23 has corrected this: the result has a `const` if the text has one.
- The functions of `ctype.h` may also exist as macros. They still calculate their argument only once, so `isdigit(getchar())` is allowed.
- `strspn` and `strcspn` go through the set for each character. For short sets, this does not matter. Glibc builds a table of 256 entries for longer ones.

## Exercises [Core]

Save your answers in `my-work/10-02/`, and check them from there with
`python3 ../../tools/try.py 10-02 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text = "aabbc-12";

    printf("%zu\n", strspn(text, "ab"));
    printf("%zu\n", strcspn(text, "0123456789"));
    printf("%zu\n", strspn(text, "b"));
    printf("%zu\n", strcspn(text, "xyz"));
    return 0;
}
```

```output for=ex1-start.c predict
4
6
0
8
```

Save it as `ex1.c`. Change only the four *sets* so that the program prints `5 5 0 8`, each number on a line of its own. Leave the function names and the text as they are. (There are several solutions.)

::: hint
For the first line: which letters must be in the set so that it goes up to the dash?
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text = "aabbc-12";

    printf("%zu\n", strspn(text, "abc"));
    printf("%zu\n", strcspn(text, "-"));
    printf("%zu\n", strspn(text, "b"));
    printf("%zu\n", strcspn(text, "xyz"));
    return 0;
}
```

```output for=ex1.c
5
5
0
8
```

The last two could stay as they were.
:::
:::

::: exercise 2 Complete the trimming
`trim` should cut off the white space at both ends of a text, without copying it. It hands back the address of the first character that is not a space, and cuts the end off by setting an end mark. Complete it, and save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* Removes white space at both ends. text is changed. */
static char *trim(char *text)
{
    /* your code here: 1. go forward, 2. go back from the end */
    return text;
}

int main(void)
{
    char a[] = "  dark grey \n";
    char b[] = "red";
    char c[] = " \t ";
    char d[] = "";

    assert(strcmp(trim(a), "dark grey") == 0);
    assert(strcmp(trim(b), "red") == 0);
    assert(strcmp(trim(c), "") == 0);
    assert(strcmp(trim(d), "") == 0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
For the start: `while (isspace((unsigned char)*text)) text++;` The loop stops at the end mark by itself, because `'\0'` is no space.
:::

::: hint
For the end: `size_t length = strlen(text);` and then make `length` smaller as long as it is larger than 0 and `text[length - 1]` is a space.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* Removes white space at both ends. text is changed. */
static char *trim(char *text)
{
    while (isspace((unsigned char)*text)) {
        text++;
    }

    size_t length = strlen(text);

    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        length--;
    }
    text[length] = '\0';
    return text;
}

int main(void)
{
    char a[] = "  dark grey \n";
    char b[] = "red";
    char c[] = " \t ";
    char d[] = "";

    assert(strcmp(trim(a), "dark grey") == 0);
    assert(strcmp(trim(b), "red") == 0);
    assert(strcmp(trim(c), "") == 0);
    assert(strcmp(trim(d), "") == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

If the memory of `text` came from `malloc`, you would have to keep the original address for `free`. `trim` hands back a different one.
:::
:::

::: exercise 3 Repair the password check
A password needs at least 8 characters, a capital letter, a digit and a special character such as `!` or `-` (`ispunct`; the program calls it a "sign"), and must not contain any white space. The program prints everything that is missing. There are four mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter args="Summer12"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    bool capital = false;
    bool digit = false;
    bool sign = false;

    if (argc != 2) {
        fprintf(stderr, "Usage: check PASSWORD\n");
        return 2;
    }

    const char *word = argv[1];

    for (int i = 0; word[i] != '\0'; i++) {
        char c = word[i];

        capital = isupper(c) == true;
        digit = isdigit(c) == true;
        sign = ispunct(c) == true;
    }
    if (strlen(word) < 8) {
        printf("too short\n");
    }
    if (!capital) {
        printf("no capital letter\n");
    }
    if (!digit) {
        printf("no digit\n");
    }
    if (!sign) {
        printf("no sign\n");
    }
    if (strspn(word, " \t\n") != strlen(word)) {
        printf("contains white space\n");
    }
    return 0;
}
```

::: hint
What does the variable `capital` contain after the loop? It knows only the *last* character.
:::

::: hint
When is there no white space in the text? If `strcspn` goes up to the end. The other two mistakes are in the calls of the `ctype.h` functions.
:::

::: solution
```c file=ex3.c args="Summer12"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    bool capital = false;
    bool digit = false;
    bool sign = false;

    if (argc != 2) {
        fprintf(stderr, "Usage: check PASSWORD\n");
        return 2;
    }

    const char *word = argv[1];

    for (int i = 0; word[i] != '\0'; i++) {
        unsigned char c = (unsigned char)word[i];

        capital = capital || isupper(c);
        digit = digit || isdigit(c);
        sign = sign || ispunct(c);
    }
    if (strlen(word) < 8) {
        printf("too short\n");
    }
    if (!capital) {
        printf("no capital letter\n");
    }
    if (!digit) {
        printf("no digit\n");
    }
    if (!sign) {
        printf("no sign\n");
    }
    if (word[strcspn(word, " \t\n")] != '\0') {
        printf("contains white space\n");
    }
    return 0;
}
```

```output for=ex3.c
no sign
```

```output for=ex3.c args="'my dog'"
too short
no capital letter
no digit
no sign
contains white space
```

```output for=ex3.c args="abc"
too short
no capital letter
no digit
no sign
```

The four: each character overwrote the result of the one before; `== true` with a function that hands back any number; no `unsigned char`; and `strspn` in place of `strcspn`. (For real programs, by the way, a long password is worth more than many rules about signs. And a password as an argument is visible to others.)
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`. It reads lines of a settings file from `stdin`, and prints key and value in brackets:

```
name = kitchen
name = kitchen
[name] [kitchen]
  target=21.5   # degrees
  target=21.5   # degrees
[target] [21.5]
# only a comment
# only a comment
no equals sign
no equals sign
line 4: no '='
```

(Each line appears twice here, because the terminal shows what is typed, and the program first repeats the line.)

Rules:

- First print the line as it was read. Lines have at most 78 characters.
- `#` begins a comment, up to the end of the line. White space around key and value is dropped. The value may contain spaces in the middle: `name = living room`.
- Lines that are then empty are passed over.
- Without `=`, print the message with the number of the line on `stdout`, and go on. The same if the key is empty.
- Use `strcspn` to cut, and the `trim` from exercise 2.

::: hint
The order matters: first cut off the comment, `line[strcspn(line, "#\r\n")] = '\0';`, then `trim`, and then look for the `=`.
:::

::: hint
`char *equals = strchr(text, '=');` If it is not `NULL`, set `*equals = '\0'`. Then `text` is the key and `equals + 1` is the value.
:::

::: solution
```c file=ex4.c input="name = kitchen\n  target=21.5   # degrees\n# only a comment\nno equals sign\n"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

enum { LINE_SIZE = 80 };

/* Removes white space at both ends. text is changed. */
static char *trim(char *text)
{
    while (isspace((unsigned char)*text)) {
        text++;
    }

    size_t length = strlen(text);

    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        length--;
    }
    text[length] = '\0';
    return text;
}

int main(void)
{
    char line[LINE_SIZE] = "";

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        line[strcspn(line, "\r\n")] = '\0';
        printf("%s\n", line);
        line[strcspn(line, "#")] = '\0';

        char *key = trim(line);

        if (key[0] == '\0') {
            continue;
        }

        char *equals = strchr(key, '=');

        if (equals == NULL || equals == key) {
            printf("line %d: no '='\n", number);
            continue;
        }
        *equals = '\0';
        printf("[%s] ", trim(key));
        printf("[%s]\n", trim(equals + 1));
    }
    return 0;
}
```

```output for=ex4.c
name = kitchen
name = kitchen
[name] [kitchen]
  target=21.5   # degrees
  target=21.5   # degrees
[target] [21.5]
# only a comment
# only a comment
no equals sign
no equals sign
line 4: no '='
```

```output for=ex4.c input="name = living room\n\n= 5\nempty =\n"
name = living room
name = living room
[name] [living room]


= 5
= 5
line 3: no '='
empty =
empty =
[empty] []
```
:::
:::

::: challenge 5 The first stage of a compiler
In [How a compiler works](09-01-how-a-compiler-works.md), the lexer cut a line into tokens. Write a small one: `ex5.c` gets a formula as an argument, and prints each token with its kind.

```
./ex5 "width2 * (3.5+x)"
name    width2
sign    *
sign    (
number  3.5
sign    +
name    x
sign    )
```

- A name begins with a letter or `_`, and goes on with letters, digits and `_`.
- A number begins with a digit, and consists of digits and points. (`1.2.3` is allowed for this lexer. The next stage of a compiler would complain.)
- Signs are single characters: `+-*/()`.
- White space separates, and is not printed.
- For anything else, print `unknown character at index N` on `stderr`, and return 1. Without exactly one argument, print `Usage: tokens FORMULA` on `stderr`, and return 2.

Write a function `size_t next_token(const char *text, enum kind *kind)` that hands back the length of the token at the start of `text`, or 0 if there is none that it knows.

::: hint
For names, a string with all permitted characters is practical: `strspn(text, NAME_CHARACTERS)`. Whether the first one is a digit has been decided before.
:::

::: hint
`strchr("+-*/()", c)` also finds the end mark, if `c` is `'\0'`! So first ask whether the text has ended.
:::

::: solution
```c file=ex5.c args="'width2 * (3.5+x)'"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define DIGITS "0123456789"
#define LETTERS "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_"
#define SIGNS "+-*/()"

enum kind { KIND_NAME, KIND_NUMBER, KIND_SIGN };

static const char *const kind_names[] = {
    [KIND_NAME] = "name", [KIND_NUMBER] = "number", [KIND_SIGN] = "sign"
};

/* The length of the token at the start of text, or 0. */
static size_t next_token(const char *text, enum kind *kind)
{
    if (*text == '\0') {
        return 0;
    }
    if (isdigit((unsigned char)*text)) {
        *kind = KIND_NUMBER;
        return strspn(text, DIGITS ".");
    }
    if (strchr(SIGNS, *text) != NULL) {
        *kind = KIND_SIGN;
        return 1;
    }
    *kind = KIND_NAME;
    return strspn(text, LETTERS DIGITS);
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: tokens FORMULA\n");
        return 2;
    }

    const char *p = argv[1] + strspn(argv[1], " \t\n");

    while (*p != '\0') {
        enum kind kind = KIND_NAME;
        size_t length = next_token(p, &kind);

        if (length == 0) {
            fprintf(stderr, "unknown character at index %td\n", p - argv[1]);
            return 1;
        }
        printf("%-7s %.*s\n", kind_names[kind], (int)length, p);
        p += length;
        p += strspn(p, " \t\n");
    }
    return 0;
}
```

```output for=ex5.c
name    width2
sign    *
sign    (
number  3.5
sign    +
name    x
sign    )
```

```output for=ex5.c args="'a1+$b'" exit=1
name    a1
sign    +
unknown character at index 3
```

```output for=ex5.c args="" exit=2
Usage: tokens FORMULA
```

`DIGITS "."` works because the compiler joins strings that stand next to each other. `strspn` with a list of letters is also safe for bytes above 127: they are not in the list, and are reported as unknown.
:::
:::

## Quiz [Core]

```quiz
Q: What is `strcspn("a;b", ",")`?
- [ ] `NULL`, because there is no comma :: The function hands back a length, never an address.
- [ ] 0 :: That would be so if the first character were a comma.
- [x] 3, the whole length :: Yes. No character from the set, so up to the end.
why: That is why it needs no special case.

Q: Which test says whether `s` (not empty) consists only of digits?
- [x] `s[strspn(s, "0123456789")] == '\0'` :: Yes. The first character that is no digit is the end mark.
- [ ] `strspn(s, "0123456789") > 0` :: That says only that it *begins* with a digit.
- [ ] `isdigit(s)` :: `isdigit` wants one character, and not a text.
why: The piece of digits must go up to the end.

Q: What is wrong with `if (isalpha(line[i]))` when `line` is an array of `char`?
- [ ] `isalpha` hands back an `int`, and not a `bool` :: For an `if`, that makes no difference.
- [x] `line[i]` can be negative, and then the behaviour is undefined :: Yes. `(unsigned char)line[i]`.
- [ ] Nothing :: With plain English text you notice nothing. That is what is so nasty about it.
why: Only 0 to 255 and `EOF` are allowed.

Q: A line ends with `\n`. Which function is true for it?
- [x] `isspace` :: Yes, for everything that makes a gap.
- [ ] `isblank` :: Only for space and tab.
- [ ] `isprint` :: It takes up no place on the screen.
why: `isblank` is for gaps within a line.

Q: What does `strcspn(text, "stop")` look for?
- [ ] The word `stop` :: For that, there is `strstr`.
- [ ] The letters `s`, `t`, `o`, `p` in this order :: The order in a set plays no role.
- [x] The first character that is `s`, `t`, `o` or `p` :: Yes.
why: The second argument is a set, written as a string.
```

## Summary [Core]

::: summary
- `ctype.h` asks about one single character. "Yes" is any number except for 0.
- Before each call, convert a `char` to `unsigned char`. Otherwise a byte above 127 is negative, and 255 looks like `EOF`.
- `strspn` measures how far only characters from the set go, and `strcspn` how far none of them occurs.
- The pattern: skip the gaps, measure the word, jump over it, skip the gaps. The text is not changed.
- The second argument is a set of characters, and not a word.
- Check with a list of what is allowed, and do not forget the empty text.

| To do this | Write this |
|---|---|
| ask about a character | `isalpha((unsigned char)c)` |
| change a letter | `c = (char)toupper((unsigned char)c);` |
| skip spaces | `p += strspn(p, " \t");` |
| length of the next word | `n = strcspn(p, " \t\n");` |
| print it without copying | `printf("%.*s", (int)n, p);` |
| only permitted characters? | `s[strspn(s, set)] == '\0'` |
| first one of several signs | `strpbrk(s, "+-*/")` |
:::

You can now find the piece of a text that looks like a number. But it is still a text: `"21.5"` is four characters. Turning it into a value sounds easy, and yet it is one of the places where most programs accept nonsense without noticing. How to do it properly is the topic of the next chapter.
