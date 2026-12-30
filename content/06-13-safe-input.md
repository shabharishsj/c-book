# Safe input

How many wrong answers are there to the question "How old are you?" Try to think of some before you read on. `forty`. Nothing at all, only the Enter key. `4o`, with a letter in place of the zero. `-3`. `99999999999999`. `42 years`. `42.5`. Ctrl+D. A text with 5000 letters, because a cat is sleeping on the keyboard.

`scanf("%d", &age)` cannot cope with most of them. It takes `42.5` for 42 and leaves `.5` for the next question. With `forty`, it reads nothing, and the letters wait for the next `scanf`, which then fails as well. For the number that is too large, the behaviour is even undefined.

In this chapter, you build one function, `read_int`, which gets along with *all* of these. Together with two small helpers, it fits on one page, and you will use it in many programs from now on. For it, you need two tools: `fgets`, which reads a whole line and never writes too far, and `strtol`, which turns a text into a number and tells you exactly where it stopped.

::: goals
- Read a line with `fgets`, and deal with lines that are too long
- Turn a text into a number with `strtol`, and recognise all errors
- Know what `errno` is, and how to use it correctly
- Have a reusable function `read_int`
:::

## First the line, then its content [Core]

The most important idea of this chapter is a separation:

1. Read **a whole line** as a text. After that, nothing is left over, whatever was typed.
2. Take the text apart **in memory**. There, you can look at it as often as you like, and nobody has to wait.

```flow alt="Ask. Read a whole line with fgets. End of input? Then give up. Turn the text into a number with strtol. Is it a number, nothing else, and in the range? If yes, finished. If no, say what is wrong and ask again."
Print the question -> Read a whole line with `fgets` -> Is the input at its end? -yes-> Give up, and tell the caller [bad]
Is the input at its end? -no-> Is the line one number, and nothing else? -yes-> Is the number in the allowed range? -yes-> Finished: hand back the number [good]
Is the line one number, and nothing else? -no-> Say what is wrong -> Print the question
Is the number in the allowed range? -no-> Say what is wrong
```

With `scanf`, both happen at once, and that is where the trouble comes from: if something goes wrong in the middle, one half has been read, and the other half has not.

## fgets: a whole line, with a limit [Core]

`fgets(line, size, stdin)` reads characters up to and including the new line, but at most `size - 1`, and then sets an end mark. `stdin` stands for the *standard input*, so normally the keyboard. (With another word there, you will later read from files.)

```c file=line.c input="Ada Lovelace\n"
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[80] = "";

    printf("Name: ");
    if (fgets(line, sizeof line, stdin) == NULL) {
        printf("No input.\n");
        return 1;
    }
    line[strcspn(line, "\n")] = '\0';
    printf("Hello, %s!\n", line);
    return 0;
}
```

```output for=line.c
Name: Ada Lovelace
Hello, Ada Lovelace!
```

```output for=line.c input="" exit=1
Name: No input.
```

There are three things to know about it:

- **The new line is stored as well**, if there was room for it. The line with [`strcspn`](06-10-string-functions.md) removes it.
- **`NULL` means: there is nothing more.** This is the end of the input, for example after Ctrl+D, or an error.
- **An empty line is not the end.** If the user only presses Enter, `line` contains `"\n"`.

At last, you can read names with spaces, too.

### Lines that are too long

If a line has more characters than fit, `fgets` takes the first part. The rest waits in the input, and the next `fgets` would take it for a new line. How do you notice this? *There is no new line in the array.* Then read the rest and throw it away.

For this, there is `getchar()`. It reads a single character and hands it back as a number, or the special negative number `EOF` ("end of file") if the input has ended. That is why its result is stored in an `int` and not in a `char`: `EOF` must be different from every character.

```c file=long-line.c input="abcdefghijkl\nxyz\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Reads one line without its new line. Hands back false at the end of the input.
   The rest of a line that is too long is thrown away, and *cut becomes true. */
bool read_line(char *line, size_t size, bool *cut)
{
    *cut = false;
    if (fgets(line, (int)size, stdin) == NULL) {
        return false;
    }

    char *end = strchr(line, '\n');

    if (end != NULL) {
        *end = '\0';
        return true;
    }

    int c = getchar();

    while (c != '\n' && c != EOF) {
        *cut = true;
        c = getchar();
    }
    return true;
}

int main(void)
{
    char line[8] = "";
    bool cut = false;

    while (read_line(line, sizeof line, &cut)) {
        printf("[%s]%s\n", line, cut ? " (cut off)" : "");
    }
    return 0;
}
```

```output for=long-line.c
abcdefghijkl
[abcdefg] (cut off)
xyz
[xyz]
```

`cut` does not become `true` at once when the new line is missing. There are two cases in which nothing has been cut off: a line that fits exactly, so that only its new line had no room, and the last line of a file, if nobody pressed Enter behind it. So `cut` becomes `true` only if there really was another character. (`(int)size` is there because `fgets` wants an `int`.)

::: mental-model The secretary
`scanf` is like a clerk who tears single words off your letter and leaves the rest of it on the counter. The next question is then answered with this rest, and not with a new letter. `fgets` is like a secretary who takes the *whole* letter from you, puts it on the desk and then reads it calmly. If it is nonsense, it goes into the bin as a whole, and you may write a new one.

**Where this breaks down:** a secretary takes letters of any length. `fgets` has a desk of a certain size. What hangs over the edge, you have to clear away yourself.
:::

## strtol: a text becomes a number [Core]

`strtol(text, &end, 10)` ("string to long") reads a whole number at the beginning of the text and hands it back as a `long`. Spaces in front of it are skipped, and a sign is allowed. The 10 stands for the decimal system. The interesting part is the second argument: the function stores there the *address of the first character that no longer belongs to the number*.

```c file=strtol.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *texts[] = {"42", "  -7", "42 years", "4o", "forty", ""};

    for (size_t i = 0; i < sizeof texts / sizeof texts[0]; i++) {
        char *end = NULL;
        long n = strtol(texts[i], &end, 10);

        printf("%-9s value %3ld, read %td, rest [%s]\n", texts[i], n, end - texts[i], end);
    }
    return 0;
}
```

```output for=strtol.c
42        value  42, read 2, rest []
  -7      value  -7, read 4, rest []
42 years  value  42, read 2, rest [ years]
4o        value   4, read 1, rest [o]
forty     value   0, read 0, rest [forty]
          value   0, read 0, rest []
```

(`%td` prints the difference of two addresses.) This is where `end` points in the case of `42 years`:

```layers alt="The text 42 years, character by character. 4 and 2 belong to the number. end points to the space at place 2, the first character that no longer belongs to it."
Place | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8
Character | 4 | 2 | space | y | e | a | r | s | \0
| number | number | `end` | rest | rest | rest | rest | rest | rest
```

From `end`, you can see everything:

| Case | How to recognise it |
|---|---|
| no number at all | `end == text`: not a single character was used |
| something follows the number | `*end != '\0'` |
| the form is right | `end != text && *end == '\0'` (whether the number was too large, you will see in a moment) |

(`end` is an out parameter. Because it is itself a pointer, `strtol` needs the address of a pointer, so a [`char **`](06-06-pointers-to-pointers.md).)

There is an older function, `atoi(text)`. It does the same without `end`. For `"forty"`, it hands back 0, and for `"0"`, too. You cannot tell them apart. So do not use it.

### Too large: errno

What does `strtol` do with `99999999999999999999`? The number does not fit into a `long`. It hands back the largest possible value, `LONG_MAX`. But perhaps the user has typed exactly this number, and then it is right. From the result alone, you cannot tell the two cases apart. So `strtol` uses a second way to report the error: **`errno`**.

`errno` comes from the header `errno.h`. It is a kind of global variable in which functions of the library leave a number if something goes wrong. For "outside of the range", the number is called `ERANGE`. (In this program, the second argument is `NULL`. That is allowed, and means "I do not want to know where the number ended".)

```c file=errno.c
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    errno = 0;
    long n = strtol("99999999999999999999", NULL, 10);

    printf("largest value: %d, ERANGE: %d\n", n == LONG_MAX, errno == ERANGE);

    n = strtol("5", NULL, 10);
    printf("value %ld, errno still ERANGE: %d\n", n, errno == ERANGE);
    return 0;
}
```

```output for=errno.c
largest value: 1, ERANGE: 1
value 5, errno still ERANGE: 1
```

The first line says twice "yes": the result was the largest value, and `errno` was `ERANGE`. The second line shows the trap. After a call that *succeeds*, `errno` is **not** set back. The old number is still there. So the rule is:

1. Directly **before** the call: `errno = 0;`
2. Directly **after** the call: look at it. Other functions in between could change it.

And look at `errno` only if a function promises in its manual page, for example `man strtol`, to use it. More about it comes in [Part 9](09-15-errno-and-reporting-errors.md).

```quiz
Q: `long n = strtol("12abc", &end, 10);` What do you know afterwards?
- [ ] `n` is 0, because the text is not a number :: `strtol` takes what it can get. The beginning is a number.
- [ ] `errno` is `ERANGE` :: This is only for values that are too large or too small.
- [x] `n` is 12, and `end` points to the `a` :: Yes. Whether this counts as an error, you decide.
why: `end` tells you how far the number went.
```

## The function read_int [Core]

Now we put everything together. The function asks until the answer is right. (`for (;;)` is a loop without a condition. It ends only with one of the two `return`s.) It hands back `false` only if there is no more input at all:

```c file=read-int.c input="forty\n\n42 years\n99999999999999999999\n130\n  42  \n"
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool read_line(char *line, size_t size, bool *cut)
{
    *cut = false;
    if (fgets(line, (int)size, stdin) == NULL) {
        return false;
    }

    char *end = strchr(line, '\n');

    if (end != NULL) {
        *end = '\0';
        return true;
    }

    int c = getchar();

    while (c != '\n' && c != EOF) {
        *cut = true;
        c = getchar();
    }
    return true;
}

/* Is text a whole number from low to high, with nothing but spaces around it? */
bool parse_int(const char *text, int low, int high, int *result)
{
    char *end = NULL;

    errno = 0;
    long n = strtol(text, &end, 10);

    if (end == text || errno == ERANGE) {
        return false;
    }
    while (isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0' || n < low || n > high) {
        return false;
    }
    *result = (int)n;
    return true;
}

/* Asks until the answer is right. Hands back false at the end of the input. */
bool read_int(const char *question, int low, int high, int *result)
{
    char line[64] = "";
    bool cut = false;

    for (;;) {
        printf("%s (%d to %d): ", question, low, high);
        if (!read_line(line, sizeof line, &cut)) {
            return false;
        }
        if (!cut && parse_int(line, low, high, result)) {
            return true;
        }
        printf("Please type a whole number from %d to %d.\n", low, high);
    }
}

int main(void)
{
    int age = 0;

    if (!read_int("Your age", 0, 125, &age)) {
        printf("\nNo input.\n");
        return 1;
    }
    printf("Next year, you will be %d.\n", age + 1);
    return 0;
}
```

```output for=read-int.c
Your age (0 to 125): forty
Please type a whole number from 0 to 125.
Your age (0 to 125):
Please type a whole number from 0 to 125.
Your age (0 to 125): 42 years
Please type a whole number from 0 to 125.
Your age (0 to 125): 99999999999999999999
Please type a whole number from 0 to 125.
Your age (0 to 125): 130
Please type a whole number from 0 to 125.
Your age (0 to 125):   42
Next year, you will be 43.
```

Take a moment to look at the division of work:

| Function | Knows about |
|---|---|
| `read_line` | the keyboard, and nothing about numbers |
| `parse_int` | texts and numbers, and nothing about the keyboard. So it can be tested with `assert`. |
| `read_int` | the conversation with the user |

This is the separation that you know from [the thermostat](04-99-wrap-up.md). You will use `parse_int` again when a number comes from a file, or from the arguments of the program.

The conversion `(int)n` at the end is safe, because `n` lies between `low` and `high`, and both are `int`s.

::: in-firmware Commands from outside
A device that takes commands over a cable or by radio is exposed to every kind of nonsense: interference on the line, half messages, a technician who types too fast, and people who *want* to make it crash. The rules are the same as here: a buffer with a fixed limit, throw away the rest of lines that are too long, check everything, and only then act. Many of the known attacks on cameras, routers and cars began with a line that was longer than somebody had imagined.
:::

## Mistakes everyone makes [Core]

::: mistake Mixing scanf and fgets
```c file=mix.c broken input="42\nAda\n"
#include <stdio.h>

int main(void)
{
    int age = 0;
    char name[20] = "";

    printf("Age: ");
    if (scanf("%d", &age) != 1) {
        return 1;
    }
    printf("Name: ");
    if (fgets(name, sizeof name, stdin) == NULL) {
        return 1;
    }
    printf("[%s] is %d\n", name, age);
    return 0;
}
```

```output for=mix.c
Age: 42
Name: [
] is 42
```

**What you see:** the program does not wait for the name.

**Why:** `scanf` read the 42, but not the new line behind it. `fgets` finds this new line at once, and takes it for an empty line.

**Fixed:** read *everything* with `fgets`.

**How to avoid it:** one program, one way of reading. Do not mix the two.
:::

::: mistake Taking only the number seriously
```c file=only-number.c broken
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *input = "1.500";    /* somebody means one thousand five hundred */
    long amount = strtol(input, NULL, 10);

    printf("Paying %ld\n", amount);
    return 0;
}
```

```output for=only-number.c
Paying 1
```

**What you see:** 1 in place of 1500, and no message.

**Why:** with `NULL` as the second argument, you give up the information that something was left over.

**Fixed:** hand over `&end`, and check `*end`.

**How to avoid it:** never use `strtol` without `end` for input from people. If in doubt, ask again. Do not guess.
:::

Some shorter ones:

- **`while (!feof(stdin))`.** You will find this in many programs. `feof` says whether the end of the input has been reached. But that is known only *after* a failed attempt to read, so the loop runs once too often. Test the result of `fgets`, and nothing else.
- **Forgetting the new line at the end.** `strcmp(line, "quit")` is never 0 if `line` contains `"quit\n"`.
- **`errno` without setting it to 0 before.** Then you see an error of long ago.
- **`gets(line)`.** This is the old function for reading a line. It has no limit, so it writes beyond the end of the array if the line is too long. Since C11, it no longer exists, but you still find it in old texts.

::: wondering
**Why does the parameter `size` of `fgets` have the type `int`?** For historical reasons. For normal sizes, the cast is harmless.

**What does `strtol` do with other bases?** With 16, it reads hex, and also accepts `0x` in front. With 0, it looks at the beginning by itself: `0x` means hex, and a leading `0` means octal. So for people, always write 10.

**How do I read a `double`?** With `strtod(text, &end)`, also from `stdlib.h`. It works in the same way, without the base. For a number that is too large, such as `1e999`, it hands back infinity. Remember that it also accepts the words `nan` and `inf`. That is exercise 4.

**Must I copy these functions into each program?** For now, yes. In [Part 9](09-07-header-files.md), you learn how to put them into a file of their own and use them from everywhere.
:::

::: tip Test with a file of nonsense
Write all the wrong inputs that you can think of into a text file, one per line, and let your program read it with `./prog < nonsense.txt`. With the `<`, the program gets the content of the file as if somebody had typed it. Then you do not have to type it again after each change. This is how the recordings in this book were made, too.
:::

::: bug-story One share for 610,000 yen
A *share* is a small part of a company that one can buy and sell. On 8 December 2005, an employee of the Japanese bank Mizuho was to sell *one* share of the company J-Com for *610,000 yen*. What was typed in: sell *610,000* shares for *1 yen* each. The two numbers were in the wrong fields.

That was about 40 times more shares than existed at all. But the systems accepted the order. The bank tried several times to take it back, and that failed as well, because the computers of the stock exchange did not carry it out. Within a short time, others bought what they could get. So the bank had now sold many shares that it did not have, and that nobody could deliver. It had to buy shares back, at a much higher price than the one it had sold them for. In the end, it cost the bank at least 27 billion yen, more than 200 million dollars.

Both inputs were whole numbers. `strtol` would not have had anything to say against them. So checking the *form* is only the first half. The second half is the question whether the value *makes sense*: more shares than exist? A price of one yen? That is why `read_int` has the parameters `low` and `high`. Do not simply put in `INT_MIN` and `INT_MAX`.
:::

## Reading lines of any length [Deeper]

With a fixed array, there is always a limit. On Unix systems, there is the function `getline`, which makes the memory larger by itself when it is needed. It belongs to POSIX, and not to standard C. It uses dynamic memory, so you will understand it after [Part 7](07-03-growing-memory-safely.md), and there you will also write something similar yourself.

For answers of a person, a fixed limit is even an advantage. Nobody needs 5000 characters for an age. If more comes, something is wrong, and it is right to refuse it.

## Details about strtol and errno [Expert]

- `strtol` skips spaces, tabs and new lines at the beginning, and accepts a sign. If you do not want that, look at the first character yourself.
- `strtoul`, the version for unsigned numbers, also accepts a minus sign. `strtoul("-1", ...)` gives the largest value, without any error. For unsigned values, it is better to use `strtol` or `strtoll` with a range check.
- If `end` is `text`, the standard leaves it open whether `errno` is set. (POSIX allows `EINVAL`.)
- `long` has 64 bits on Linux and only 32 on Windows. For a comparison with `int` limits, both are enough, as long as `errno` is checked as well. For larger ranges, use `strtoll`.
- You can use `errno` like a variable, but behind the name, there may be something more complicated. In a program that does several things at once, each of these parts has an `errno` of its own.
- If `size` is 1, `fgets` reads nothing and only sets an end mark. If the input contains a character with the value 0, it is stored like any other, and `strlen` then sees only the part in front of it.
- If the program reads from a terminal, the *terminal* collects the line first. So the Backspace key works before your program sees anything at all. On Linux, such a line can have at most 4095 characters.

## Exercises [Core]

Save your answers in `my-work/06-13/`, and check them from there with
`python3 ../../tools/try.py 06-13 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *text = " 15,20;x";
    char *end = NULL;

    long a = strtol(text, &end, 10);
    printf("%ld [%s]\n", a, end);
    long b = strtol(end + 1, &end, 10);
    printf("%ld [%s]\n", b, end);
    long c = strtol(end + 1, &end, 10);
    printf("%ld [%s]\n", c, end);
    return 0;
}
```

```output for=ex1-start.c predict
15 [,20;x]
20 [;x]
0 [x]
```

Save it as `ex1.c`, and change only the text, so that the last line is `-3 []`.

::: hint
What does `strtol` hand back, and where does `end` point, if there is no number at all?
:::

::: hint
Behind the `;` must stand a number, and behind it nothing more.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *text = " 15,20;-3";
    char *end = NULL;

    long a = strtol(text, &end, 10);
    printf("%ld [%s]\n", a, end);
    long b = strtol(end + 1, &end, 10);
    printf("%ld [%s]\n", b, end);
    long c = strtol(end + 1, &end, 10);
    printf("%ld [%s]\n", c, end);
    return 0;
}
```

```output for=ex1.c
15 [,20;-3]
20 [;-3]
-3 []
```
:::
:::

::: exercise 2 Complete the yes or no
`parse_yes_no` should accept `y`, `yes`, `n` and `no`, no matter whether in capital or small letters, and store the answer. Everything else is refused. Save the program as `ex2.c`, and complete the function.

```c file=ex2-starter.c starter
#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool parse_yes_no(const char *text, bool *answer)
{
    return false;
}

int main(void)
{
    bool answer = false;

    assert(parse_yes_no("yes", &answer) && answer);
    assert(parse_yes_no("N", &answer) && !answer);
    assert(parse_yes_no("Y", &answer) && answer);
    assert(parse_yes_no("No", &answer) && !answer);
    assert(!parse_yes_no("yesterday", &answer));
    assert(!parse_yes_no("", &answer));
    assert(!parse_yes_no("maybe", &answer));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Make a copy in small letters first. How long may the text be at most, so that it can be right at all?
:::

::: hint
If `strlen(text) > 3`, refuse at once. Then an array of 4 places is enough for the copy, and the rest are four calls of `strcmp`.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool parse_yes_no(const char *text, bool *answer)
{
    char small[4] = "";
    size_t length = strlen(text);

    if (length >= sizeof small) {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        small[i] = (char)tolower((unsigned char)text[i]);
    }

    if (strcmp(small, "y") == 0 || strcmp(small, "yes") == 0) {
        *answer = true;
        return true;
    }
    if (strcmp(small, "n") == 0 || strcmp(small, "no") == 0) {
        *answer = false;
        return true;
    }
    return false;
}

int main(void)
{
    bool answer = false;

    assert(parse_yes_no("yes", &answer) && answer);
    assert(parse_yes_no("N", &answer) && !answer);
    assert(parse_yes_no("Y", &answer) && answer);
    assert(parse_yes_no("No", &answer) && !answer);
    assert(!parse_yes_no("yesterday", &answer));
    assert(!parse_yes_no("", &answer));
    assert(!parse_yes_no("maybe", &answer));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

The function has two answers: "did I understand it?" as the result, and "yes or no?" through the pointer.
:::
:::

::: exercise 3 Repair the sum
This program should add up whole numbers, one per line, until an empty line or the end of the input comes. Lines that are not a number are reported and ignored. For the input `5`, `x7`, `10`, `3 apples`, an empty line, it should print:

```
5
x7
not a number: x7
10
3 apples
not a number: 3 apples

sum 15
```

(What the user types is included.) There are four mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter input="5\nx7\n10\n3 apples\n\n"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char line[40] = "";
    long sum = 0;

    while (fgets(line, sizeof line, stdin) != NULL && strcmp(line, "") != 0) {
        char *end = NULL;

        long n = strtol(line, &end, 10);
        if (end == line && *end != '\0' && errno == ERANGE) {
            printf("not a number: %s\n", line);
        }
        sum += n;
    }
    printf("sum %ld\n", sum);
    return 0;
}
```

::: hint
What does `line` contain if the user presses only Enter? So the comparison with `""` in the head of the loop is never true. Remove the new line as the first thing in the body, and then leave the loop with `break` if the line is empty.
:::

::: hint
When is the line *not* a number: if all three conditions are true, or if one of them is? What must happen before `strtol`, so that `errno` says something? And when may `n` be added?
:::

::: solution
```c file=ex3.c input="5\nx7\n10\n3 apples\n\n"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char line[40] = "";
    long sum = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char *end = NULL;

        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0') {
            break;
        }

        errno = 0;
        long n = strtol(line, &end, 10);

        if (end == line || *end != '\0' || errno == ERANGE) {
            printf("not a number: %s\n", line);
        } else {
            sum += n;
        }
    }
    printf("sum %ld\n", sum);
    return 0;
}
```

```output for=ex3.c
5
x7
not a number: x7
10
3 apples
not a number: 3 apples

sum 15
```

```output for=ex3.c input="1\n2"
1
2
sum 3
```

(With many very large numbers, the sum itself could overflow. If you want to be exact, check it as in [Safe conversions](04-09-safe-conversions.md).)
:::
:::

::: exercise 4 From an empty file
Write the sister of `parse_int`:

`bool parse_double(const char *text, double low, double high, double *result)`

It uses `strtod(text, &end)`. It must also refuse the words `nan` and `inf`, which `strtod` accepts as [special values](04-14-strange-floating-point-values.md), and numbers with something behind them. Spaces around the number are allowed. Test it with `assert` for at least eight cases. Then the program asks for a temperature from -50 to 60, *once*, and prints it in Fahrenheit with one digit after the point:

```
Celsius: 21.5
70.7 F
```

If the input is not usable, it prints `Not usable.` and returns 1. The formula is `c * 9 / 5 + 32`. Save it as `ex4.c`.

::: hint
If you ask for the *allowed* range, `n >= low && n <= high`, `nan` and `inf` are refused all by themselves: every comparison with `nan` is false, and `inf` is larger than every normal `high`. That is also why you need no `errno` here.
:::

::: hint
Take `read_line` from this chapter, and refuse the line if `cut` is `true`.
:::

::: solution
```c file=ex4.c input="21.5\n"
#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool read_line(char *line, size_t size, bool *cut)
{
    *cut = false;
    if (fgets(line, (int)size, stdin) == NULL) {
        return false;
    }

    char *end = strchr(line, '\n');

    if (end != NULL) {
        *end = '\0';
        return true;
    }

    int c = getchar();

    while (c != '\n' && c != EOF) {
        *cut = true;
        c = getchar();
    }
    return true;
}

bool parse_double(const char *text, double low, double high, double *result)
{
    char *end = NULL;
    double n = strtod(text, &end);

    if (end == text) {
        return false;
    }
    while (isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0' || !(n >= low && n <= high)) {
        return false;
    }
    *result = n;
    return true;
}

static void test_parse_double(void)
{
    double x = 0.0;

    assert(parse_double("1.5", 0.0, 2.0, &x) && x == 1.5);
    assert(parse_double("  -2 ", -5.0, 5.0, &x) && x == -2.0);
    assert(parse_double("1e1", 0.0, 10.0, &x) && x == 10.0);
    assert(!parse_double("", 0.0, 1.0, &x));
    assert(!parse_double("abc", 0.0, 1.0, &x));
    assert(!parse_double("1.5x", 0.0, 2.0, &x));
    assert(!parse_double("3", 0.0, 2.0, &x));
    assert(!parse_double("nan", 0.0, 2.0, &x));
    assert(!parse_double("inf", 0.0, 2.0, &x));
}

int main(void)
{
    char line[64] = "";
    bool cut = false;
    double celsius = 0.0;

    test_parse_double();

    printf("Celsius: ");
    if (!read_line(line, sizeof line, &cut) || cut
        || !parse_double(line, -50.0, 60.0, &celsius)) {
        printf("Not usable.\n");
        return 1;
    }
    printf("%.1f F\n", celsius * 9.0 / 5.0 + 32.0);
    return 0;
}
```

```output for=ex4.c
Celsius: 21.5
70.7 F
```

```output for=ex4.c input="21,5\n" exit=1
Celsius: 21,5
Not usable.
```

```output for=ex4.c input="100\n" exit=1
Celsius: 100
Not usable.
```
:::
:::

::: challenge 5 The unbreakable calculator
Write a program that calculates lines such as `12 + 30`, until the input ends or an empty line comes. Allowed are `+`, `-`, `*` and `/` with two whole numbers of the type `int`. There may be spaces everywhere, or none at all. (A line that does not fit into an array of 100 places may be refused.) There is no prompt. For each line, exactly one answer comes:

- the result, if everything is right
- `overflow`, if the result does not fit into an `int`
- `division by zero`
- `cannot read this`, for everything else, also for numbers that do not fit into an `int`

Nothing that a user can type may make it crash or show a wrong result. Think of `-2147483648 / -1`, of `5 5`, of `1 + 2 + 3`, and of a line with 1000 characters.

::: hint
Go through the line with `strtol` and `end`: first number, skip spaces, one of the characters `+ - * /`, second number, skip spaces, end mark. Write a helper `bool take_int(const char **position, int *value)`. In it, `strtol(*position, &end, 10)` needs a variable `char *end` of its own, and afterwards, `*position = end` moves the caller's pointer.
:::

::: hint
Calculate in `long long`, and check afterwards whether the result fits. Even the product of two `int`s always fits into a `long long`.
:::

::: solution
```c file=ex5.c input="12 + 30\n7*-6\n1/0\n2147483647 + 1\n-2147483648 / -1\n5 5\n1 + 2 + 3\n99999999999 + 1\n9 / 2\n\n"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool read_line(char *line, size_t size, bool *cut)
{
    *cut = false;
    if (fgets(line, (int)size, stdin) == NULL) {
        return false;
    }

    char *end = strchr(line, '\n');

    if (end != NULL) {
        *end = '\0';
        return true;
    }

    int c = getchar();

    while (c != '\n' && c != EOF) {
        *cut = true;
        c = getchar();
    }
    return true;
}

static void skip_spaces(const char **position)
{
    while (isspace((unsigned char)**position)) {
        *position += 1;
    }
}

/* Reads an int at *position, and moves behind it and the spaces that follow. */
static bool take_int(const char **position, int *value)
{
    char *end = NULL;

    errno = 0;
    long n = strtol(*position, &end, 10);

    if (end == *position || errno == ERANGE || n < INT_MIN || n > INT_MAX) {
        return false;
    }
    *value = (int)n;
    *position = end;
    skip_spaces(position);
    return true;
}

static void calculate(const char *line)
{
    const char *p = line;
    int a = 0;
    int b = 0;
    long long result = 0;

    if (!take_int(&p, &a) || *p == '\0' || strchr("+-*/", *p) == NULL) {
        printf("cannot read this\n");
        return;
    }

    char sign = *p;

    p++;
    if (!take_int(&p, &b) || *p != '\0') {
        printf("cannot read this\n");
        return;
    }
    if (sign == '/' && b == 0) {
        printf("division by zero\n");
        return;
    }

    switch (sign) {
    case '+':
        result = (long long)a + b;
        break;
    case '-':
        result = (long long)a - b;
        break;
    case '*':
        result = (long long)a * b;
        break;
    default:
        result = (long long)a / b;
        break;
    }

    if (result < INT_MIN || result > INT_MAX) {
        printf("overflow\n");
    } else {
        printf("%lld\n", result);
    }
}

int main(void)
{
    char line[100] = "";
    bool cut = false;

    while (read_line(line, sizeof line, &cut) && line[0] != '\0') {
        if (cut) {
            printf("cannot read this\n");
        } else {
            calculate(line);
        }
    }
    return 0;
}
```

```output for=ex5.c
12 + 30
42
7*-6
-42
1/0
division by zero
2147483647 + 1
overflow
-2147483648 / -1
overflow
5 5
cannot read this
1 + 2 + 3
cannot read this
99999999999 + 1
cannot read this
9 / 2
4
```

```output for=ex5.c input="  3   -   -4  \n5-3\n+\n1 +\n"
  3   -   -4
7
5-3
2
+
cannot read this
1 +
cannot read this
```

`strchr("+-*/", c)` is a short way to ask "is it one of these?" But watch out: for the end mark, `strchr` finds something as well. That is why `*p == '\0'` is checked before.
:::
:::

## Quiz [Core]

```quiz
Q: `fgets(line, 10, stdin)` reads a line with 25 characters. What happens?
- [ ] The array overflows :: The limit prevents exactly this.
- [x] The first 9 characters are in `line`, and the rest is still waiting :: Yes. If you do nothing, the next `fgets` reads on there.
- [ ] `NULL` is handed back :: This is only for the end of the input, or an error.
why: You notice it because there is no new line in the array.

Q: Why does one set `errno = 0` before `strtol`?
- [x] Because a function that succeeds does not reset it, and an old error could still be in there :: Yes.
- [ ] Otherwise, `strtol` does not work :: It works, but you cannot interpret `errno` correctly.
- [ ] Because `errno` contains something random at the start :: At the start of the program, it is 0.
why: Set it before, look at it directly after.

Q: What is wrong with `atoi`?
- [ ] It is slower than `strtol` :: Speed is not the problem.
- [x] One cannot tell an error from the number 0 :: Yes. And with numbers that are too large, the behaviour is undefined.
- [ ] It works only with positive numbers :: It understands a minus sign.
why: A function that cannot report an error is not suitable for input.

Q: Why is `parse_int` a function of its own, and not a part of `read_int`?
- [ ] Because a function may have at most 20 lines :: There is no such rule in C.
- [x] It can be tested without a keyboard, and used for texts from files as well :: Yes.
- [ ] Because `strtol` cannot be used in a loop :: It can.
why: Decisions apart from input and output, as always.
```

## Summary [Core]

::: summary
- First read a whole line with `fgets`, then take it apart in memory.
- `fgets` never writes too far. It stores the new line, and hands back `NULL` at the end of the input.
- `strtol` with `&end` tells you whether there was a number, and what came after it.
- Set `errno` to 0 before the call, and look at it directly after. `ERANGE` means: does not fit.
- `read_line`, `parse_int` and `read_int` belong in your toolbox.

| To do this | Write this |
|---|---|
| read a line | `if (fgets(line, sizeof line, stdin) == NULL) ...` |
| remove the new line | `line[strcspn(line, "\n")] = '\0';` |
| text to number | `errno = 0; long n = strtol(text, &end, 10);` |
| was there a number? | `end != text` |
| nothing behind it? | `*end == '\0'` |
| ask until it is right | `read_int("Age", 0, 125, &age)` |
:::

Now `Ada` is no problem any more. But what if somebody is called `Zoë` or `李`? Then `strlen` suddenly counts more letters than you see. The next chapter explains why, and how all the writings of the world fit into an array of `char`.
