# Building and splitting strings

Many programs do only one thing in the end: they read a line of text, take it apart, calculate something, and put a new line together. For example, this line comes from a weather station:

`kitchen;20.5;43`

And this should come out of it: `kitchen: 20.5 C, 43 % humidity`. A short program does both:

```c file=station.c
#include <stdio.h>

int main(void)
{
    const char *line = "kitchen;20.5;43";
    char room[16] = "";
    double celsius = 0.0;
    int humidity = 0;
    char report[64] = "";

    if (sscanf(line, "%15[^;];%lf;%d", room, &celsius, &humidity) != 3) {
        printf("I cannot read this line.\n");
        return 1;
    }
    snprintf(report, sizeof report, "%s: %.1f C, %d %% humidity", room, celsius, humidity);
    printf("%s\n", report);
    return 0;
}
```

```output for=station.c
kitchen: 20.5 C, 43 % humidity
```

This is how `sscanf` takes the line apart:

```layers alt="The line kitchen;20.5;43, piece by piece: percent 15 bracket not semicolon reads kitchen into room. The semicolon in the format skips the semicolon. Percent lf reads 20.5 into celsius. Percent d reads 43 into humidity."
In the line | `kitchen` | `;` | `20.5` | `;` | `43`
In the format | `%15[^;]` | `;` | `%lf` | `;` | `%d`
Goes to | `room` | skipped | `celsius` | skipped | `humidity`
```

`snprintf` is `printf`, only that it writes into an array. `sscanf` is `scanf`, only that it reads from a text. So you already know nearly everything about them. (`%15[^;]` is new. It reads up to 15 characters, but only as far as the next semicolon. If the name of the room is longer than that, the next character is no `;`, so `sscanf` stops, and the program says that it cannot read the line. More about it soon.) What is new are the few things that can go wrong.

::: goals
- Put texts together with `snprintf`, and notice when they do not fit
- Read fixed formats with `sscanf`
- Split a line into fields, and know the dangers of `strtok`
- Recognise functions that do not belong to standard C
:::

## snprintf: printf into an array [Core]

`snprintf(to, size, format, ...)` writes at most `size` bytes into `to`, *including the end mark*. If `size` is at least 1, the end mark is always set. So this function does what many people wrongly expect from `strncpy`.

And it hands back something useful: how many characters the text **would have needed**, without the end mark. If this number is not smaller than `size`, something was cut off:

```c file=fits.c input="kitchen\n"
#include <stdbool.h>
#include <stdio.h>

bool make_label(char *to, size_t size, const char *room, int number)
{
    int needed = snprintf(to, size, "%s-%03d", room, number);

    return needed >= 0 && (size_t)needed < size;
}

int main(void)
{
    char room[16] = "";
    char label[10] = "";

    if (scanf("%15s", room) != 1) {
        return 1;
    }
    printf("%d [%s]\n", make_label(label, sizeof label, "hall", 7), label);
    printf("%d [%s]\n", make_label(label, sizeof label, room, 7), label);
    return 0;
}
```

```output for=fits.c
kitchen
1 [hall-007]
0 [kitchen-0]
```

The first line, `kitchen`, is what the user has typed. `hall-007` has 8 characters and fits into 10 places. `kitchen-007` would need 11 plus the end mark. You get `kitchen-0`, a correct string with an end mark, and `false` as a warning. (The result is negative only if there was an error in the conversion. That hardly ever happens. And in the `printf`, `label` is only an address: its letters are read after `make_label` has finished.)

| Function | Writes to | Checks the size |
|---|---|---|
| `printf(format, ...)` | the screen | |
| `snprintf(to, size, format, ...)` | an array | yes |
| `sprintf(to, format, ...)` | an array | **no**. Do not use it. |

`sprintf`, without the `n`, is older, and it knows no limit. For new programs, there is no reason for it.

### Building piece by piece

A text often grows in a loop. For that, remember how much has already been written, and let `snprintf` go on from there:

```c file=grow.c
#include <stdio.h>

int main(void)
{
    const int values[] = {3, 14, 159, 26};
    char line[64] = "";
    size_t used = 0;

    for (int i = 0; i < 4; i++) {
        int n = snprintf(line + used, sizeof line - used, "%s%d", i > 0 ? ", " : "", values[i]);

        if (n < 0 || (size_t)n >= sizeof line - used) {
            break;    /* full */
        }
        used += (size_t)n;
    }
    printf("[%s] %zu\n", line, used);
    return 0;
}
```

```output for=grow.c
[3, 14, 159, 26] 14
```

`line + used` is the place of the end mark, and `sizeof line - used` is what is left. The check must stand *before* the addition. Remember that `n` is not the number of characters that were written, but the number that would have been needed. If you added it without a check, `used` could become larger than the array, and the next subtraction would give a gigantic number.

::: mental-model Writing on a strip of paper
`snprintf` writes on a strip of paper that has a certain length. If the text is too long, it writes as much as fits, sets the end mark, and tells you with its result: "I would have needed 11 characters!" It never writes on the table beside the strip.

**Where this breaks down:** a cut-off sentence is noticed by everybody. A cut-off file name or amount of money looks quite normal. If you do not look at the result, nobody notices that something is missing.
:::

```quiz
Q: `char s[5]; int n = snprintf(s, sizeof s, "%d", 123456);` What do `s` and `n` contain?
- [ ] "12345" and 5 :: There would be no room for the end mark.
- [ ] "1234" and 4 :: The result is not what was written, but what would have been needed.
- [x] "1234" and 6 :: Yes. 4 digits and the end mark fit. 6 would have been needed.
why: If the result is not smaller than the size, something was cut off.
```

## sscanf: reading from a text [Core]

`sscanf(text, format, ...)` works like [`scanf`](03-03-reading-input-with-scanf.md), with the same letters, the same `&` and the same result: the number of values that were read. One big advantage: the text stays as it is. If it does not work in one way, you can try another one:

```c file=time.c
#include <stdbool.h>
#include <stdio.h>

bool read_time(const char *text, int *minutes)
{
    int h = 0;
    int m = 0;
    char unit = '\0';
    char extra = '\0';

    if (sscanf(text, "%d:%d%c", &h, &m, &extra) == 2) {
        /* 14:30 */
    } else if (sscanf(text, "%d %c%c", &h, &unit, &extra) == 2 && unit == 'h') {
        m = 0;    /* 14 h */
    } else {
        return false;
    }
    if (h < 0 || h > 23 || m < 0 || m > 59) {
        return false;
    }
    *minutes = h * 60 + m;
    return true;
}

int main(void)
{
    const char *tests[] = {"14:30", "9 h", "14:75", "14:30x", "noon"};

    for (size_t i = 0; i < sizeof tests / sizeof tests[0]; i++) {
        int minutes = -1;
        bool ok = read_time(tests[i], &minutes);

        printf("%-7s %d %d\n", tests[i], ok, minutes);
    }
    return 0;
}
```

```output for=time.c
14:30   1 870
9 h     1 540
14:75   0 -1
14:30x  0 -1
noon    0 -1
```

Look at the trick with `%c` at the end. If there is still something behind the minutes, `extra` is read as well, and the result is 3 and not 2. So you notice that `14:30x` is not a time. (The second format does not fit either: it reads 14, then the `:` as `unit` and the 3 as `extra`, so three values and not two.) Without this trick, `sscanf` would simply stop reading, and say nothing about the `x`.

For `9 h`, the `h` is read as a character and then compared. Why not simply with the format `"%d h"`? Because `sscanf` counts only the *values*. With `"%d h"`, the result would be 1 for `9 h`, and also for `9` and for `9 apples`. Whether the text behind the last value fitted, it does not tell you. So if a letter is important, read it with `%c`, and check it yourself.

### Up to a certain character: %[...]

`%s` reads up to the next *space*. With `%[^;]`, you read up to the next semicolon. In the square brackets stands a set of characters. `^` at the beginning means "all except these". And `0-9` means "from 0 to 9". (Strictly speaking, the meaning of this `-` is implementation-defined, but the usual libraries understand it in this way.)

| Format | Reads |
|---|---|
| `%15[^;]` | up to 15 characters that are not `;` |
| `%7[0-9]` | up to 7 digits, as a text |
| `%3[A-Z]` | up to 3 capital letters |

As with `%s`, the *limit* belongs in front, and the array needs one place more. An empty field is not read, and then `sscanf` stops: with `%[^;]`, at least one character must be there.

For numbers, `sscanf` has a weakness: with a number that is too large, such as `99999999999` with `%d`, the behaviour is undefined. For values that come from a user, there is something better: `strtol`, in [the next chapter](06-13-safe-input.md).

## Splitting a line [Core]

The pieces of such a line are called *fields*, and the character between them is the *separator*. If you do not know how many fields there will be, you need a loop. The library offers `strtok(text, separators)` for this. It hands back the address of the next field, or `NULL` if there is none left. The second argument is a text with all characters that count as separators, here only `;`. Look at an example first, and then at what is wrong with it:

```c file=strtok.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[] = "red;green;;blue";

    for (char *field = strtok(line, ";"); field != NULL; field = strtok(NULL, ";")) {
        printf("[%s]\n", field);
    }
    printf("line is now: [%s]\n", line);
    return 0;
}
```

```output for=strtok.c
[red]
[green]
[blue]
line is now: [red]
```

The first call gets the text. All further ones get `NULL`, which means: "go on with the same text". It works, but it has three surprises:

1. **It destroys the text.** It puts an end mark in the place of each separator that ends a field. So you must not hand a string literal to it, and afterwards, only the first field is left of `line`:

```layers alt="The array line, place by place. Before: r e d semicolon g r e e n semicolon. After the first two calls, the two semicolons have become end marks."
Before | r | e | d | ; | g | r | e | e | n | ;
After two calls | r | e | d | \0 | g | r | e | e | n | \0
```

2. **It swallows empty fields.** Between `green` and `blue`, there was an empty one. It is missing. In a table, everything behind it would be shifted into the wrong column.
3. **It has a memory.** Between the calls, it remembers the place in a hidden `static` variable. There is only *one*. If a function that you call in the loop uses `strtok` itself, both get mixed up.

For quick experiments with your own texts, it is fine. For data, a function without these surprises is better. With `strchr`, it is short. It looks for the next separator, and copies everything before it with `%.*s`. This format prints a certain number of characters of a text. It takes two arguments: first the number, as an `int`, and then the address.

```c file=next-field.c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Copies the next field from *position to field, and moves *position behind it.
   Hands back false if there is no field left. A field that is too long becomes
   empty: half a number would look like a real one. */
bool next_field(const char **position, char separator, char *field, size_t size)
{
    const char *start = *position;

    if (start == NULL) {
        return false;
    }

    const char *end = strchr(start, separator);
    size_t length = end != NULL ? (size_t)(end - start) : strlen(start);

    if (length < size) {
        snprintf(field, size, "%.*s", (int)length, start);
    } else {
        field[0] = '\0';    /* too long */
    }
    *position = end != NULL ? end + 1 : NULL;
    return true;
}

int main(void)
{
    const char *line = "red;green;;blue";
    const char *position = line;
    char field[10] = "";

    while (next_field(&position, ';', field, sizeof field)) {
        printf("[%s]\n", field);
    }
    printf("line is still: [%s]\n", line);
    return 0;
}
```

```output for=next-field.c
[red]
[green]
[]
[blue]
line is still: [red;green;;blue]
```

The text stays as it is, and the empty field is there. The place at which the next field begins is not hidden: it is in `position`, a variable of the *caller*. So two lines can be split at the same time, each with a variable of its own. (One weakness remains: the caller cannot tell a field that was too long from an empty one. If that is important, the function needs a third result.)

```flow alt="How do I take a line apart? Is the format fixed, with a known number of values? Then sscanf. If the number of fields is open, a loop with next_field. strtok only for own texts that may be destroyed."
You want to take a line apart -> Do you know how many values there are? -yes-> `sscanf`, and check the result
Do you know how many values there are? -no-> A loop with a function such as `next_field`
```

::: in-firmware Speaking with a GPS receiver
A GPS module sends its position once per second as a line of text: `$GPGGA,123519,4807.038,N,01131.000,E,1,08,...`. The third field is the position to the north, and the fifth one the position to the east. The eighth one, here `08`, is the number of satellites. If the receiver has not found any satellites yet, most of the fields are *empty*, so there are several commas next to each other. `strtok` swallows the empty ones. Then the values behind them move forward, and the program takes, for example, the number of satellites for the position. It is a typical mistake, and it appears only where the receiver sees no satellites, for example in a cellar.
:::

## Not everything is standard C [Core]

You will come across further functions in programs from the internet. If you use them with our option `-std=c17`, GCC says "implicit declaration", as if they did not exist. They do exist, but they do not belong to C17, and with this option, the header files show only what belongs to it:

| Function | Does | Where it comes from |
|---|---|---|
| `strdup(s)` | makes a copy in new memory (see [Part 7](07-02-dynamic-memory.md)) | POSIX, and in the standard since C23 |
| `strtok_r(s, sep, &state)` | `strtok` without a hidden memory | POSIX |
| `strcasecmp(a, b)` | compares, no matter whether capital or small letters | POSIX, in `strings.h` |
| `strnlen(s, max)` | `strlen` with a limit | POSIX |
| `strsep(&s, sep)` | like `strtok`, but with empty fields | BSD, glibc |

**POSIX** is the common standard of Unix systems, so of Linux and macOS. To use these functions, compile with `-std=gnu17` in place of `-std=c17`. This switches on the additions:

```c file=posix.c std=gnu17
#include <stdio.h>
#include <string.h>
#include <strings.h>

int main(void)
{
    char line[] = "a=1,b=2";
    char *outer = NULL;

    for (char *pair = strtok_r(line, ",", &outer); pair != NULL; pair = strtok_r(NULL, ",", &outer)) {
        char *inner = NULL;
        const char *name = strtok_r(pair, "=", &inner);
        const char *value = strtok_r(NULL, "=", &inner);

        printf("%s is %s\n", name, value);
    }
    printf("%d\n", strcasecmp("Yes", "YES") == 0);
    return 0;
}
```

```output for=posix.c
a is 1
b is 2
1
```

`strtok_r` needs a third argument: the address of a pointer of *yours*, in which it remembers the place. (Its value at the start does not matter.) Otherwise, it works like `strtok`: first the text, then `NULL` for "go on". Here, there are two splits, one inside the other, each with a pointer of its own. With `strtok`, this would not work. But remember that your program then no longer runs everywhere. On Windows with Microsoft's compiler, these functions are missing or have other names.

## Mistakes everyone makes [Core]

::: mistake Writing into the text that one is reading
```c file=self.c broken
#include <stdio.h>

int main(void)
{
    char line[32] = "abc";

    snprintf(line, sizeof line, "%s-%s", line, "def");
    printf("done\n");
    return line[0] == 'x';    /* only so that line is used */
}
```

```output for=self.c tool=compiler
self.c: In function ‘main’:
self.c:7:37: warning: ‘%s’ directive output may be truncated writing 3 bytes into a region of size between 0 and 31 [-Wformat-truncation=]
    7 |     snprintf(line, sizeof line, "%s-%s", line, "def");
      |                                     ^~         ~~~~~
self.c:7:5: note: ‘snprintf’ output between 5 and 36 bytes into a destination of size 32
    7 |     snprintf(line, sizeof line, "%s-%s", line, "def");
      |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
self.c:7:5: warning: ‘snprintf’ argument 4 overlaps destination object ‘line’ [-Wrestrict]
self.c:5:10: note: destination object referenced by ‘restrict’-qualified argument 1 was declared here
    5 |     char line[32] = "abc";
      |          ^~~~
```

**What you see:** a warning about overlapping. (You can ignore the word `restrict` in it, and the first message as well.) What is in `line` afterwards, nobody can say.

**Why:** `snprintf` begins to write while it still has to read. Source and target overlap, and the behaviour is undefined.

**Fixed:** append from the end: `size_t used = strlen(line);` and then `snprintf(line + used, sizeof line - used, "-%s", "def");`

**How to avoid it:** the target must not appear among the arguments.
:::

::: mistake strtok with a literal
```c file=literal.c broken exit=SIGSEGV
#include <stdio.h>
#include <string.h>

int main(void)
{
    char *line = "red;green";

    printf("start\n");
    printf("%s\n", strtok(line, ";"));
    return 0;
}
```

```output for=literal.c exit=SIGSEGV
start
```

**What you see:** a crash.

**Why:** `strtok` wants to put an end mark into the text, and the text is read-only.

**Fixed:** `char line[] = "red;green";`, or a function that does not change the text.

**How to avoid it:** always write `const char *` for the address of a text in quotes. Then GCC warns if you hand it to `strtok`. For the parameter of `strtok` is a `char *` without `const`, and that means: "I will change this."
:::

Some shorter ones:

- **Not checking the result of `sscanf`.** Then you calculate with the old values.
- **`printf(text)` with a text from outside.** If there is a `%` in it, `printf` takes it for a format. Always write `printf("%s", text)`. The same goes for `snprintf`.
- **`if (n >= sizeof s)` without a cast.** `n` is an `int`, and `sizeof` is unsigned. A negative `n` would become a gigantic number. So first ask for `n < 0`, and then convert: `(size_t)n >= sizeof s`.
- **Expecting `strtok` to find words such as `"and"`.** The second argument is a *set* of single characters, and not a text.

::: wondering
**Can I find out how long a text will become, without writing it?** Yes: `int n = snprintf(NULL, 0, format, ...);`. With the size 0, nothing is written, and the address may be `NULL`. This is useful together with dynamic memory.

**Is there a function that turns an `int` into a text?** Not in the standard. `itoa` exists only in some libraries. `snprintf(s, sizeof s, "%d", n)` is the usual way.

**What about a separator inside a field, as in `"Smith; John";42`?** Files with tables, often called CSV files, have rules for quotation marks. For them, `next_field` is not enough. You have to go through the text character by character and remember whether you are inside of quotation marks, or use a library.
:::

::: tip First the line, then the content
Separate the two questions "what does the line look like?" and "do the values make sense?". First take the line apart, and hand back `false` if the form is wrong. Then check the ranges. As in `read_time`: the format is right for `14:75`, but the time is not.
:::

::: bug-story The genes that became dates
A cell of the human body contains genes, and scientists give them short names. One was called SEPT1, and another one MARCH1. Scientists keep long lists of genes, and many of them use the program Excel for that, which works with tables. This is what happened when they opened such a list:

1. Excel looks at each text and tries to recognise what it is: a number, an amount of money, a date.
2. "SEPT1" looks like "September 1". So Excel turned it into a date, the first of September, and stored only the date. "MARCH1" became the first of March.
3. It did not ask, and it did not tell anybody.
4. When the list was saved, the name of the gene was gone.

In 2016, researchers looked through some thousands of published papers with such lists. In about a fifth of them, they found names that had been damaged in this way. The makers of the names gave up first: by 2020, 27 human genes had got new names because of this. MARCH1 is now called MARCHF1, and that does not look like a date.

A program that takes texts apart often has to guess what is meant. A good one reports what it could not recognise with certainty, and does not silently make something out of it.
:::

## Annex K and Microsoft's functions [Expert]

::: fun-fact strcpy_s and friends
If you use `strcpy` with Microsoft's compiler, you get a warning: use `strcpy_s` instead. With GCC on Linux, on the other hand, this function does not exist. How is that possible?

Microsoft wrote new versions of many functions, with a parameter for the size, and with a function that is called if something does not fit. In 2011, they came into the C standard as an *optional* part, which is called Annex K. But hardly anybody took it up. The C library of Linux (glibc) has decided against it, and Microsoft's own versions differ from the text of the standard in details, because they are older. In 2015, two experts summarised the experience in a paper for the committee that writes the standard, and recommended removing the annex. The committee could not agree. So it is still there, and hardly anywhere can you rely on it.

For portable programs, the answer is `snprintf`. It is in the standard since C99, and it exists everywhere.
:::

More details:

- With `%n`, `snprintf` and `printf` *write* the number of characters so far into a variable. Together with a format from outside, attackers can use it to change memory. Some systems switch it off.
- The precision in `%.*s` is an `int`. For lengths above `INT_MAX`, that does not work.
- `sscanf` calls `strlen` on the whole text in many libraries. If you read a long text piece by piece with it, you get the problem of [GTA Online](06-10-string-functions.md).
- With `-Wformat=2`, GCC warns about formats that are not literals.

## Exercises [Core]

Save your answers in `my-work/06-12/`, and check them from there with
`python3 ../../tools/try.py 06-12 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    char word[8] = "";
    int a = 0;
    int b = 0;
    int count = sscanf("12-34 apples", "%d-%d %7s", &a, &b, word);

    printf("%d %d %s\n", count, a + b, word);
    count = sscanf("56 pears", "%d-%d", &a, &b);
    printf("%d %d %d\n", count, a, b);
    return 0;
}
```

```output for=ex1-start.c predict
3 46 apples
1 56 34
```

Save it as `ex1.c`, and change only the first argument of the second `sscanf`, `"56 pears"`, so that the second line of the output is `2 56 -7`.

::: hint
In the second call, only the first value could be read. What does `b` contain then?
:::

::: hint
The minus sign in the format is read first. Then comes `%d`, and this may read a sign of its own.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    char word[8] = "";
    int a = 0;
    int b = 0;
    int count = sscanf("12-34 apples", "%d-%d %7s", &a, &b, word);

    printf("%d %d %s\n", count, a + b, word);
    count = sscanf("56--7 pears", "%d-%d", &a, &b);
    printf("%d %d %d\n", count, a, b);
    return 0;
}
```

```output for=ex1.c
3 46 apples
2 56 -7
```
:::
:::

::: exercise 2 Complete the amount of money
`format_money` should write an amount in cents as a text such as `12.05`, with a minus sign for debts, and hand back whether it fitted. Save the program as `ex2.c`, and complete the function.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool format_money(char *to, size_t size, long cents)
{
    return false;
}

int main(void)
{
    char s[8] = "";

    assert(format_money(s, sizeof s, 1205) && strcmp(s, "12.05") == 0);
    assert(format_money(s, sizeof s, 7) && strcmp(s, "0.07") == 0);
    assert(format_money(s, sizeof s, -50) && strcmp(s, "-0.50") == 0);
    assert(format_money(s, sizeof s, 999999) && strcmp(s, "9999.99") == 0);
    assert(!format_money(s, sizeof s, 1000000));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Which format prints 5 as `05`? And what do `-50 / 100` and `-50 % 100` give?
:::

::: hint
Handle the sign separately: print `"-"` or `""` with `%s`, and go on with the positive amount.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool format_money(char *to, size_t size, long cents)
{
    const char *sign = cents < 0 ? "-" : "";
    long amount = cents < 0 ? -cents : cents;
    int needed = snprintf(to, size, "%s%ld.%02ld", sign, amount / 100, amount % 100);

    return needed >= 0 && (size_t)needed < size;
}

int main(void)
{
    char s[8] = "";

    assert(format_money(s, sizeof s, 1205) && strcmp(s, "12.05") == 0);
    assert(format_money(s, sizeof s, 7) && strcmp(s, "0.07") == 0);
    assert(format_money(s, sizeof s, -50) && strcmp(s, "-0.50") == 0);
    assert(format_money(s, sizeof s, 999999) && strcmp(s, "9999.99") == 0);
    assert(!format_money(s, sizeof s, 1000000));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

(For `LONG_MIN`, `-cents` would overflow. Nobody has that many debts, but in a library function, you would have to think of it.)
:::
:::

::: exercise 3 Repair the settings
The program reads lines such as `volume=7` and should print:

```
volume -> 7
light -> 120
bad line: colour
bad line: speed=fast
```

There are four mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    const char *lines[] = {"volume=7", "light=120", "colour", "speed=fast"};
    char name[8] = "";
    int value = 0;

    for (int i = 0; i < 4; i++) {
        if (sscanf(lines[i], "%8[=]=%d", name, value)) {
            printf("%s -> %d\n", name, value);
        } else {
            printf("bad line: %s\n", lines[i]);
        }
    }
    return 0;
}
```

::: hint
GCC finds one of them. For another one, read the set in the square brackets aloud: which characters should be read?
:::

::: hint
What does `sscanf` hand back if only the name could be read? And how many letters fit into `name`?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    const char *lines[] = {"volume=7", "light=120", "colour", "speed=fast"};
    char name[8] = "";
    int value = 0;

    for (int i = 0; i < 4; i++) {
        if (sscanf(lines[i], "%7[^=]=%d", name, &value) == 2) {
            printf("%s -> %d\n", name, value);
        } else {
            printf("bad line: %s\n", lines[i]);
        }
    }
    return 0;
}
```

```output for=ex3.c
volume -> 7
light -> 120
bad line: colour
bad line: speed=fast
```

The four: the limit 8, the missing `^`, the missing `&`, and the comparison with 2.
:::
:::

::: exercise 4 From an empty file
A sensor writes lines with any number of measurements, separated by commas. A field may be empty, if a measurement has failed. Write a program `ex4.c` with a function

`int average_line(const char *line, double *average)`

It hands back how many *valid* numbers were in the line, and stores their average. A field is valid if it contains a number and nothing else. If there is none, the average is not changed.

Test it with `"1.5,2.5,,4.0"`, `",,"`, `""`, `"7"` and `"1,x,3,4z"`, and print for each line how many valid numbers there were, and behind it the average with two digits, if there is one:

```
3 2.67
0
0
1 7.00
2 2.00
```

::: hint
Take `next_field` from this chapter. For each field, `sscanf(field, "%lf%c", &value, &extra) == 1`.
:::

::: hint
With `"%lf%c"`, `sscanf` hands back 2 if there is still something behind the number. For an empty field, it hands back `EOF`, a negative number that means "the text has ended".
:::

::: solution
```c file=ex4.c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool next_field(const char **position, char separator, char *field, size_t size)
{
    const char *start = *position;

    if (start == NULL) {
        return false;
    }

    const char *end = strchr(start, separator);
    size_t length = end != NULL ? (size_t)(end - start) : strlen(start);

    if (length < size) {
        snprintf(field, size, "%.*s", (int)length, start);
    } else {
        field[0] = '\0';    /* too long */
    }
    *position = end != NULL ? end + 1 : NULL;
    return true;
}

int average_line(const char *line, double *average)
{
    char field[32] = "";
    double total = 0.0;
    int count = 0;

    while (next_field(&line, ',', field, sizeof field)) {
        double value = 0.0;
        char extra = '\0';

        if (sscanf(field, "%lf%c", &value, &extra) == 1) {
            total += value;
            count++;
        }
    }
    if (count > 0) {
        *average = total / count;
    }
    return count;
}

int main(void)
{
    const char *lines[] = {"1.5,2.5,,4.0", ",,", "", "7", "1,x,3,4z"};

    for (size_t i = 0; i < sizeof lines / sizeof lines[0]; i++) {
        double average = 0.0;
        int count = average_line(lines[i], &average);

        if (count > 0) {
            printf("%d %.2f\n", count, average);
        } else {
            printf("%d\n", count);
        }
    }
    return 0;
}
```

```output for=ex4.c
3 2.67
0
0
1 7.00
2 2.00
```
:::
:::

::: challenge 5 A letter from a template
Write a function

`bool fill_in(char *to, size_t size, const char *form, const char *const names[], const char *const values[], size_t count)`

The form contains gaps such as `{name}`. For each gap, the function looks for the name in the list `names`, and puts in the value from the same place in `values`. If the name does not exist, the gap stays as it is. If the result does not fit, or if a closing brace is missing, it hands back `false`.

For the form `Dear {name}, your order {number} costs {price}. {thanks}` with the names `name`, `number` and `price` and the values `Ada`, `42` and `12.05`, it should print:

```
Dear Ada, your order 42 costs 12.05. {thanks}
```

::: hint
Walk through the form with a pointer. For each character that is not a `{`, append this one character. For a `{`, look with `strchr` for the `}`.
:::

::: hint
For appending, write a helper as in "Building piece by piece", with `%.*s`: `append(to, size, &used, text, length)`. For comparing the name of the gap with a name in the list, you need the length *and* `strncmp`: both must be equally long.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool append(char *to, size_t size, size_t *used, const char *text, size_t length)
{
    int n = snprintf(to + *used, size - *used, "%.*s", (int)length, text);

    if (n < 0 || (size_t)n >= size - *used) {
        return false;
    }
    *used += (size_t)n;
    return true;
}

static const char *find_value(const char *name, size_t length, const char *const names[],
                              const char *const values[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        if (strlen(names[i]) == length && strncmp(names[i], name, length) == 0) {
            return values[i];
        }
    }
    return NULL;
}

bool fill_in(char *to, size_t size, const char *form,
             const char *const names[], const char *const values[], size_t count)
{
    size_t used = 0;

    assert(size > 0);
    to[0] = '\0';
    while (*form != '\0') {
        if (*form != '{') {
            if (!append(to, size, &used, form, 1)) {
                return false;
            }
            form++;
            continue;
        }

        const char *end = strchr(form, '}');

        if (end == NULL) {
            return false;
        }

        size_t length = (size_t)(end - form - 1);
        const char *value = find_value(form + 1, length, names, values, count);
        bool ok = value != NULL ? append(to, size, &used, value, strlen(value))
                                : append(to, size, &used, form, length + 2);

        if (!ok) {
            return false;
        }
        form = end + 1;
    }
    return true;
}

int main(void)
{
    const char *const names[] = {"name", "number", "price"};
    const char *const values[] = {"Ada", "42", "12.05"};
    char letter[80] = "";
    char small[4] = "";

    assert(fill_in(small, sizeof small, "{name}", names, values, 3));
    assert(strcmp(small, "Ada") == 0);
    assert(!fill_in(small, sizeof small, "{name}!", names, values, 3));
    assert(!fill_in(letter, sizeof letter, "{name", names, values, 3));

    if (fill_in(letter, sizeof letter, "Dear {name}, your order {number} costs {price}. {thanks}",
                names, values, 3)) {
        printf("%s\n", letter);
    }
    return 0;
}
```

```output for=ex5.c
Dear Ada, your order 42 costs 12.05. {thanks}
```

Something like this stands behind every automatic letter and behind many web pages.
:::
:::

## Quiz [Core]

```quiz
Q: How do you find out whether `snprintf` had to cut something off?
- [ ] The result is negative :: This is only for errors in the conversion.
- [ ] There is no end mark :: `snprintf` always sets one, if the size is above 0.
- [x] The result is not smaller than the size of the array :: Yes. It is the length that would have been needed.
why: The end mark needs a place, too. That is why "equal" also means "cut off".

Q: `sscanf("10,abc", "%d,%d", &a, &b)` hands back 1. What does that mean?
- [x] Only `a` has a new value :: Yes. `abc` is not a number, so reading stopped there.
- [ ] The text is right :: Then it would be 2.
- [ ] Nothing was read :: Then it would be 0.
why: The result counts the values that were really stored.

Q: Which surprise does `strtok` *not* have?
- [x] It writes beyond the end of the text :: Yes, it does not do this one. It only replaces separators.
- [ ] It changes the text :: It does that: it puts in end marks.
- [ ] It skips empty fields :: It does that, too.
why: The third real surprise is its hidden memory.

Q: GCC says "implicit declaration of function 'strdup'". What is the reason?
- [x] The function does not belong to C17, and with `-std=c17`, the headers hide it :: Yes. With `-std=gnu17`, it is visible.
- [ ] `string.h` is missing in any case :: It may be there, and the message comes nevertheless.
- [ ] The function does not exist on Linux :: It exists, as a part of POSIX.
why: `-std=c17` shows only what is in the standard.
```

## Summary [Core]

::: summary
- `snprintf` writes with a limit and always sets an end mark. If the result is not smaller than the size, something is missing.
- `sscanf` reads fixed formats from a text. Compare the result with the number of values that you expect.
- `strtok` changes the text, swallows empty fields and has a hidden memory. For data, use a function of your own.
- Never use a text from outside as a format.
- Functions such as `strdup` and `strcasecmp` come from POSIX. For them, `-std=gnu17`.

| To do this | Write this |
|---|---|
| number to text | `snprintf(s, sizeof s, "%d", n)` |
| append | `snprintf(s + used, sizeof s - used, ...)` |
| read up to a `;` | `%15[^;]` for an array with 16 places |
| nothing may follow | `sscanf(s, "%d%c", &n, &extra) == 1` |
| length without writing | `snprintf(NULL, 0, format, ...)` |
:::

One piece is still missing: a function that reads a number from the user and *never* fails, whatever is typed: letters, nothing, a number with 40 digits, a cat on the keyboard. You will build it in the next chapter, and after that, you will never have to use `scanf` again for user input.
