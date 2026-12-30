# Testing characters and text

A program should read a list of colours. Somebody has typed it in a hurry:

`  red,  green ;blue,,  dark grey `

There are too many spaces, two different separators, and an empty place between two commas. What would you like to have? Neat entries without the spaces around them: `red`, `green`, `blue` and `dark grey`. And for the empty place between the two commas, you want to decide yourself: keep it as an empty entry, or leave it out.

With loops of your own, this is a lot of work. You have to go through the text character by character, and must not run past its end anywhere. With two functions that you hardly know yet, it becomes short and safe. You will see them in this chapter: `strspn` and `strcspn`. Before that, you get to know the family of functions for single characters completely, and one rule that beginners often do not know.

::: goals
- Choose the right question from `ctype.h` for a character
- Say why a `char` has to become an `unsigned char` first
- Take a text apart with `strspn`, `strcspn` and `strpbrk`, without changing it
- Check a whole text in one line
:::

## The whole family [Core]

`ctype.h` contains twelve functions that ask a question about a character, such as "is it a digit?", and two that change it: `toupper` makes a capital letter, and `tolower` a small one. You know the most important ones from [String functions](06-10-string-functions.md). This program asks all twelve questions about some typical characters:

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
    /* unsigned char: the reason comes in the next section */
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
If a text comes from outside, it can contain control characters that change the colours of the terminal or delete lines. Before printing, replace everything for which `isprint` says no, for example with a dot. You did exactly this in the right column of your hex dump. (Letters such as `é` are also replaced by this, because `isprint` knows only ASCII here. For texts in other languages, use the wide functions.)
:::

### Building your own questions

The names in a C program begin with a letter or an underscore, and go on with letters, digits or underscores. There is no function in `ctype.h` that asks "may this character be in a name?" But you can build it from the ones that exist. `may_start` is right for the first character. For the others, digits are allowed as well:

```c file=names.c
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

static bool may_start(char c)
{
    return isalpha((unsigned char)c) || c == '_';
}

static bool is_name(const char *text)
{
    if (!may_start(text[0])) {
        return false;                       /* also for the empty text */
    }
    for (int i = 1; text[i] != '\0'; i++) {
        if (!may_start(text[i]) && !isdigit((unsigned char)text[i])) {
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

In front of each character, there is `(unsigned char)`, a conversion. Why is it there? This is the topic of the next section. The function `may_start` does this conversion inside. So whoever calls it does not have to think about it.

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

What happens without the conversion? To understand this, you need to know how such a function works inside. The library contains an array with one entry for each character. In the entry, it says whether the character is a letter, a digit, and so on. `isalpha(65)` looks at the entry with the index 65.

With -61 as the index, the function would read in front of the array. On Linux, you often notice nothing, because the makers of the library have put additional entries there on purpose. With another library, the function reads whatever happens to be in memory at this place, and gives a chance answer, or the program crashes. No tool warns you reliably: neither the compiler with `-Wall -Wextra` nor the sanitizers say anything here on Linux. So only the habit helps:

> **Between `ctype.h` and a `char`, there is always `(unsigned char)`.**

The conversion does not turn an `é` into a letter, by the way. The two bytes are now *allowed*, but `isalpha` answers "no" to both, because each of them is only half of a letter. `ctype.h` looks at single bytes. For letters in all languages, you need the wide functions from [Wide characters](06-15-wide-characters.md).

::: mental-model A row of 256 numbered hooks
Imagine a wall with a row of 256 hooks, numbered from 0 to 255. On each hook hangs a card, on which it says "letter", "digit" or "space". `isalpha(65)` goes to hook 65 and reads the card. That is all that such a function does, and why it is so fast.

There is no hook with the number -61. If you go 61 steps to the left of the first hook, you are in the room next door, and read whatever is written there. The conversion to `unsigned char` gives each byte its proper number, from 0 to 255.

**Where this breaks down:** in reality, there is one additional hook, for the number -1, because `EOF` is allowed. This leads to a second problem. The byte 255 in a `char` with a sign also has the value -1. So without the conversion, the character with the number 255 looks exactly like `EOF`. The next story shows what can follow from this.
:::

::: bug-story The letter that was no letter
Sendmail is a program that delivers e-mails. In 2003, it ran on a large part of all mail servers. In March of that year, its makers published an urgent correction. The security researcher Michal Zalewski had found a dangerous mistake in the function that takes e-mail addresses apart.

This function read an address character by character. It kept the present character in an `int` variable. Sometimes this variable had to be empty, for example at the start, when nothing had been read yet. For "empty", the programmers had chosen the value -1. This seemed safe, because no character has the number -1.

The function copied the characters into an array. Before it stored a character, it checked whether there was still room. But if the variable was "empty", there was nothing to store, and so it left out this check.

Now the mistake. The address came as an array of `char`, and on the usual computers, a `char` has a sign. So the byte 255 did not become 255 in the `int` variable, but -1. For the function, this meant "empty", although there was a real character. So it left out the check.

This alone would not have been so bad, because in this case nothing was stored. But a backslash was treated in a special way. In an address, it means: "take the next character as it is." So the function did not store a backslash at once. It remembered it, and stored it only in the next step, in another place in the code. At this place, there was no check, because its authors believed that the normal check had already been made. If the character after the backslash was the byte 255, this was not true.

So an attacker wrote an address with many pairs of backslash and byte 255. For each pair, the function stored a backslash without checking the room. In the end, it wrote far beyond the end of the array.

You know from [Strings](05-05-strings.md) what this can lead to: the attacker can run their own commands on the server. Here, it was enough to send an e-mail. Nobody on the server had to open it.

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
| `strspn(s, set)` | how many characters at the start are *in* the set? | `strspn("  red", " ")` | 2 |
| `strcspn(s, set)` | how many characters at the start are *not* in the set? | `strcspn("red, blue", " ,")` | 3 |

Both stop counting at the first character for which the answer changes. (`spn` stands for *span*, a stretch. The `c` in `strcspn` stands for *complement*, which means "everything that is not in the set".)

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
Skip the gaps with `strspn` -> Is anything left? -yes-> Measure the word with `strcspn` -> Use the word, and jump over it -> Skip the gaps with `strspn`
Is anything left? -no-> Finished [good]
```

Watch how `p` walks through the text. The values are those *before* the line is carried out:

```step-through for=words.c vars="p, length"
9 | jump over the first two spaces | p = 0x555555556004 "  red,  green ;blue" ; length = -
10 | is there still something? Yes | p = 0x555555556006 "red,  green ;blue" ; length = -
13 | strcspn has counted three characters up to the comma. Now they are printed | p = 0x555555556006 "red,  green ;blue" ; length = 3
14 | this line will move p by 3, behind the word | p = 0x555555556006 "red,  green ;blue" ; length = 3
15 | p has arrived at the gap. This line will jump over a comma and two spaces | p = 0x555555556009 ",  green ;blue" ; length = 3
13 | p stands on the next word, with 5 letters | p = 0x55555555600c "green ;blue" ; length = 5
15 | the next gap: a space and a semicolon | p = 0x555555556011 " ;blue" ; length = 5
13 | the last word | p = 0x555555556013 "blue" ; length = 4
15 | p stands on the end mark. strspn gives 0, p stays there, and the loop ends | p = 0x555555556017 "" ; length = 4
```

Two things make this pattern so reliable:

- **There is no special case.** At the end of the text, both functions hand back 0. What if no gap follows any more, as behind `blue`? Then `strcspn` counts up to the end of the text. There is never a `NULL` that you could forget to check.
- **The text is not changed.** `strtok`, which you know from [Building and splitting strings](06-12-building-and-splitting-strings.md), writes `'\0'` into it, and remembers the place in a hidden variable. Here, the text may be a `const char *`, and you can take apart two texts at the same time.

### The hurried list

In the program above, a space ends a word. For the list at the start of the chapter, this is wrong: it would make two entries out of `dark grey`. In this list, only a comma or a semicolon ends an entry. And two commas directly behind each other mean that there is an empty entry in between. So this program does four things for each entry: it jumps over the spaces in front, measures up to the next separator, leaves out the spaces behind, and then jumps over exactly *one* separator:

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

`dark grey` stays together, because the space is not in the set `",;"`. The spaces around it are gone. And the empty entry is there: `[]`. Do you need it? It depends. For a list of colours, no. Then write `if (end > 0)` in front of the `printf`, and only the four colours are printed. But suppose each line of a file contains a name, a street and a town, separated by commas. If somebody has no street, there are two commas directly behind each other. If you left out the empty entry, the town would suddenly be in the place of the street.

### Checking a whole text in one line

`strspn` can also answer the question "does this text consist *only* of permitted characters?" Take the text `12a4` and the digits as the set. `strspn` gives 2, because the first two characters are digits. So `text[2]` is the first character that does not fit, the `a`. And for `1234`, `strspn` gives 4, and `text[4]` is the end mark. So the rule is: if the character at this index is the end mark, all the characters before it were permitted:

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

Why does the function check for the empty text first? For `""`, `strspn` gives 0, and `text[0]` is the end mark. So without the check, the answer would be "yes, only digits", although there is not a single one. Such a list of what is *allowed* is safer than one of what is forbidden: you never think of everything.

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
A device gets a line such as `SET  LED 1` over a serial cable. The pattern with `strspn` and `strcspn` is made for this: no memory is requested, nothing is changed, and there is no hidden variable. The last point is important on a chip. There, urgent work can interrupt the program at any moment, for example because a new message has arrived. (Part 16 shows how.) Suppose the program is just taking a line apart with `strtok`, and the urgent work also uses `strtok`, for another line. Both use the same hidden variable. When the program goes on, it continues in the wrong line.

`isprint` is useful there, too. When somebody plugs the cable in or pulls it out, the device often receives a few random bytes. So throw away everything that is neither printable nor the end of a line. Then these bytes cannot do any harm.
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
- **`isdigit("7")`** with double quotes. `"7"` is a string, so an address is handed over, and not a character. GCC reports this. Write `isdigit('7')`.
- **`toupper(text)`** for a whole text. The function changes one single character, and hands the result back: `text[i] = (char)toupper((unsigned char)text[i]);`
- **`c >= 'a' && c <= 'z'`** for "is it a small letter?" With ASCII, this works. The standard does not guarantee that the letters lie next to each other. Only for the digits `'0'` to `'9'` is this guaranteed.
- **`isblank` when you want to remove white space from the end of a line.** A line from `fgets` ends with `\n`. For `isblank`, this is not a gap, so your loop stops at once and removes nothing. Take `isspace`.

::: wondering
**Why do the functions take an `int`, and not a `char`?** Because of `EOF`. There must be one value more than there are characters, and no `char` has room for it.

**Is `(unsigned char)` also necessary for `strchr` or `strspn`?** No. The functions of `string.h` do the conversion inside. The rule is only for `ctype.h`.

**On Linux, it usually works without the conversion. Why should I write it all the same?** Because your program will perhaps run on another system tomorrow. And because even on Linux, the byte 255 is taken for `EOF`.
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
- `isspace` is true in the `"C"` locale for six characters: space, tab `\t`, new line `\n`, carriage return `\r`, and two old control characters for printers, `\v` and `\f`.
- `toupper` and `tolower` work byte by byte. A capital letter for `ß` or for UTF-8 is impossible with them.
- `strpbrk` hands back a `char *` without `const`, even if your text is `const`. So the compiler does not stop you from changing a constant text with it. In the newer standard C23, this gap is closed: for a `const` text, the result is also `const`.
- The functions of `ctype.h` may also exist as macros. With many macros, an argument is calculated twice, and `isdigit(getchar())` would then read two characters. Here, you do not have to worry: the standard guarantees that the argument is calculated only once.
- How fast are `strspn` and `strcspn`? For each character of the text, they must find out whether it is in the set. A simple version would search the whole set each time. The one in glibc first makes a table with 256 entries, "in the set" or "not in the set", and then only looks there.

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
`trim` should cut off the white space at both ends of a text, without copying it. White space is everything for which `isspace` says yes, so also tabs and new lines. `trim` hands back the address of the first character that is not white space, and cuts the end off by setting an end mark. Complete it, and save the program as `ex2.c`.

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
A password needs at least 8 characters, a capital letter, a digit and a special character such as `!` or `-`, and must not contain any white space. (`ispunct` asks for special characters. In the program, the variable for this is called `sign`.) The program prints everything that is missing. There are four kinds of mistakes, and some of them occur several times. Save it as `ex3.c`.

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

(Each line appears twice here. The first one is what you type, and the second one is printed by the program.)

Rules:

- First print the line as it was read. Lines have at most 78 characters.
- `#` begins a comment, up to the end of the line. White space around key and value is dropped. The value may contain spaces in the middle: `name = living room`.
- Lines that are then empty are passed over.
- Without `=`, print the message with the number of the line on `stdout`, and go on. The same if the key is empty. An empty *value* is allowed. All lines are counted, also empty ones and comments.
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

Write a function `size_t next_token(const char *text, enum kind *kind)`, with `enum kind { KIND_NAME, KIND_NUMBER, KIND_SIGN };`. It looks at the start of `text`, stores in `*kind` which kind of token stands there, and hands back its length. If there is a character that belongs to no token, it hands back 0. (`main` asks before whether the text is already at its end.)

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
| only permitted characters? | `s[0] != '\0' && s[strspn(s, set)] == '\0'` |
| first one of several signs | `strpbrk(s, "+-*/")` |
:::

You can now find the piece of a text that looks like a number. But it is still a text: `"21.5"` is four characters. Turning it into a value sounds easy, and yet it is one of the places where most programs accept nonsense without noticing. How to do it properly is the topic of the next chapter.
