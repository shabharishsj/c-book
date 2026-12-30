# Characters

What do you get if you subtract the letter A from the letter C?

In school, that is not a sensible question. In C, it has an answer, and the answer is 2. For the computer, a letter is not a letter at all. It is a number that somebody has agreed to
*show* as a letter.

::: goals
- Store single characters in variables of type `char`
- Explain what `'A'`, `"A"` and `65` have to do with each other
- Calculate with letters and digits
- Know the escape sequences for characters that you cannot type directly
:::

## Characters are numbers [Core]

For a single character, C has the type `char`, short for "character":

```c file=letter.c
#include <stdio.h>

int main(void)
{
    char grade = 'B';

    printf("%c\n", grade);
    printf("%d\n", grade);
    printf("%x\n", grade);
    return 0;
}
```

```output for=letter.c
B
66
42
```

A character stands between *single* quotes. `'B'` is called a **character constant**. With `%c`, `printf` shows the character.

But look at the second line of output. The same variable, printed with `%d`, is 66. The value has not changed between the two lines. The variable holds the number 66 all the time, and the specifier, `%c` or `%d`, decides whether you see it as a character or as a number. (Both accept a `char`, and both accept an `int`.) The third line shows
the same number in hex.

You have met these numbers before. In [the chapter on hex](01-06-binary-and-hex.md), the file with `Hi!` consisted of the bytes `48`, `69`, `21` and `0a`. A `char` is exactly one byte.

Which number stands for which character? For that, there is an agreement from the 1960s, called **ASCII**. It gives a number from 0 to 127 to every letter, digit and sign that an American typewriter needed. The numbers from 0 to 31 stand for *special characters* that have no picture, such as the new line. This is a part
of the table:

| Characters | Decimal | Hex |
|---|---|---|
| new line, `'\n'` | 10 | `0a` |
| space, `' '` | 32 | `20` |
| `'!'` | 33 | `21` |
| `'0'` to `'9'` | 48 to 57 | `30` to `39` |
| `'A'` to `'Z'` | 65 to 90 | `41` to `5a` |
| `'a'` to `'z'` | 97 to 122 | `61` to `7a` |

You do not need to learn these numbers. In your code, write `'A'` and not 65, so that everybody can read it. What you should remember is the *order*: the digits stand next to each other, the capital letters stand next to each other, and so do the small ones.

::: mental-model A drawer of numbered stamps
Imagine a drawer with 128 rubber stamps, numbered from 0 to 127. Stamp 65 prints an A, and stamp 33 prints a !. The computer never stores the picture. It stores the number of the stamp. Only when something is printed does somebody take out the stamp and press it on the paper.

**Where this breaks down:** there are far more than 128 characters in the world. For é, ß, 你 or an emoji, ASCII has no number. They are stored as two or more bytes each. [Part 6](06-14-unicode-and-utf-8.md) shows how that works. Until then, use only plain English letters, digits and signs for characters.
:::

```quiz
Q: `char c = 'a';` What does `printf("%d\n", c);` print?
- [x] `97` :: Yes. That is the number of the small a in ASCII.
- [ ] `a` :: `%d` asks for a number. For the letter, you need `%c`.
- [ ] Nothing. GCC reports an error :: A `char` holds a number, so `%d` is allowed.
why: The variable holds 97. The format string decides how it is shown.
```

## Calculating with characters [Core]

Because characters are numbers, you can calculate with them. And because the letters stand in order, the results make sense:

```c file=calculate.c
#include <stdio.h>

int main(void)
{
    char letter = 'A';

    printf("%c\n", letter + 1);
    printf("%d\n", 'C' - 'A');
    printf("%d\n", 'a' - 'A');

    letter++;
    letter += 2;
    printf("%c\n", letter);
    return 0;
}
```

```output for=calculate.c
B
2
32
D
```

Line by line:

- One step after A comes B.
- From A to C, it is two steps. That is the answer to the question at the beginning.
- In ASCII, a small letter stands 32 places after its capital letter. So `letter + 32` turns a capital into a small letter, and `letter - 32` goes back. This is only right for letters: `'?' + 32` gives some other sign, a `_`. (Later you will use ready-made functions that check this first.)
- The first `printf` only *calculated* `letter + 1`. The variable is still A. The last statements change it: `letter++` makes it B, and `letter += 2` makes it D.

### The digit and the number

Here is the most useful calculation of all. What is the difference between `7` and `'7'`?

| | `7` | `'7'` |
|---|---|---|
| What is it? | the number seven | the character that looks like a seven |
| Its value | 7 | 55 |
| Printed with `%d` | `7` | `55` |

When a user types a 7, or when a file contains one, your program gets the *character*, so 55. To calculate, you need the number. The digits stand in order, beginning with `'0'`. So the number is the distance from `'0'`:

```c file=digit.c
#include <stdio.h>

int main(void)
{
    char typed = '7';
    int value = typed - '0';

    printf("typed:    %d\n", typed);
    printf("value:    %d\n", value);
    printf("doubled:  %d\n", value * 2);
    printf("as digit: %c\n", 3 + '0');
    return 0;
}
```

```output for=digit.c
typed:    55
value:    7
doubled:  14
as digit: 3
```

```layers alt="The digits in a row with their numbers: '0' is 48, '1' is 49, and so on up to '7', which is 55. The distance from '0' to '7' is 7."
Character | `'0'` | `'1'` | `'2'` | `'3'` | `'4'` | `'5'` | `'6'` | `'7'`
Its number | 48 | 49 | 50 | 51 | 52 | 53 | 54 | 55
Distance from `'0'` | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7
```

So subtract `'0'` to get from the character to the number, and add `'0'` to get back.

This works for one digit, from 0 to 9. Longer numbers such as "42" consist of several characters. You will put one together in the last exercise.

## Characters you cannot type [Core]

Some characters have no picture, such as the new line. Others have a special job in C, such as the quotes. For both kinds, C uses the backslash, as you know from texts. The same escape sequences work in single quotes. In the code you type two signs, but the result is *one* character:

| Escape sequence | Number | Meaning |
|---|---|---|
| `'\n'` | 10 | new line |
| `'\t'` | 9 | tab: jump to the next column |
| `'\\'` | 92 | one backslash |
| `'\''` | 39 | one single quote |
| `'\"'` | 34 | one double quote; `'"'` works as well |
| `'\0'` | 0 | the character with the number 0; C uses it behind the scenes to mark the end of texts |

The rule for quotes is easy: only the kind of quote that stands at both ends needs a backslash inside. Between single quotes, that is the single one: `'\''`, but `'"'`. Between double quotes, it is the double one: `"\""`, but `"it's"`.

A tab, `\t`, jumps to the next *tab stop*. In a terminal, there is a tab stop after every eight characters: at the places 8, 16, 24 and so on. So the text after a tab begins at one of these places:

```c file=tabs.c
#include <stdio.h>

int main(void)
{
    char quote = '\'';

    printf("name\tage\n");
    printf("Ada\t36\n");
    printf("Charles\t79\n");
    printf("%cquoted%c\n", quote, quote);
    return 0;
}
```

```output for=tabs.c
name	age
Ada	36
Charles	79
'quoted'
```

Tabs are quick. But a name with eight letters or more reaches beyond the first tab stop, so its number jumps to the second one, and the columns are crooked. A width, as in `%-10s`, is more reliable.

The last one in the table, `'\0'`, looks useless. But the compiler puts it at the end of every text in double quotes, as a mark: "the text ends here". So `'A'` and `"A"` are not the same:

| | What it is | What is stored |
|---|---|---|
| `65` | the number 65 | 65 |
| `'A'` | a character | 65, so the same number |
| `"A"` | a text with one letter | two characters: 65, and then 0 as the end mark |

It will become very important in [the chapter on strings](05-05-strings.md). Do not confuse `'\0'` with `'0'`, the digit, whose number is 48.

::: fun-fact Why the last number is 127
The last character in ASCII is number 127. Its name is DEL, for "delete", and it is a special character without a picture. The other special characters have the numbers 0 to 31. Why is this one so far away from them?

In the early days, texts were stored on long strips of paper. For each character, a machine punched a row of holes into the paper. There were seven places in a row: a hole meant 1, and no hole
meant 0. An `A`, for example, is 65, or `1000001`: two holes.

What if you made a typing mistake? You could not close a hole again. But you could go back and punch all the holes that were still missing in this row. Then it had seven holes, `1111111`, and that is
127. So people agreed: a row with seven holes means "there was a mistake here", and the machines that read the paper skip it. Whatever the wrong character was, you could always turn it into this one.
:::

::: in-firmware Sending a 5
Chips often send their results over a wire to a PC, one byte at a time. (How that works comes much later. Here, only the bytes matter.) Suppose that the result is 5. If you send the byte 5, the terminal on the PC gets the character number 5, and that one has no picture. You see nothing, or a strange sign. You have to send `'5'`, so `5 + '0'`, the byte 53.

If a device seems to send nothing, do not believe it at once. Many programs for such wires can also show the bytes in hex. Often they are all there, only without the `+ '0'`.
:::

## Mistakes everyone makes [Core]

::: mistake Double quotes for a character
```c file=quotes.c should-fail
#include <stdio.h>

int main(void)
{
    char grade = "B";

    printf("%c\n", grade);
    return 0;
}
```

```output for=quotes.c tool=compiler
quotes.c: In function ‘main’:
quotes.c:5:18: error: initialization of ‘char’ from ‘char *’ makes integer from pointer without a cast [-Wint-conversion]
    5 |     char grade = "B";
      |                  ^~~
```

**Why:** `"B"` is a text, although it has only one letter. A text is something different from a character, and it does not fit into a `char`. The message uses many words from later chapters, and it mentions a cast. A cast is *not* the solution here. When you see this message next to a `char`, look at the quotes.

**Fixed:** `char grade = 'B';`

**How to avoid it:** single quotes for a single character, double quotes for a text.
:::

::: mistake Calculating with the digit in place of its value
```c file=sum.c broken
#include <stdio.h>

int main(void)
{
    char first = '3';
    char second = '4';

    printf("%d\n", first + second);
    return 0;
}
```

```output for=sum.c
103
```

**What you see:** 103 in place of 7.

**Why:** the characters have the numbers 51 and 52, and C adds those.

**Fixed:** `(first - '0') + (second - '0')`.

**How to avoid it:** if a result is too large by 48, or by twice 48, a `- '0'` is missing.
:::

Some shorter ones:

- **Several characters in single quotes**, such as `'AB'`. GCC warns: `multi-character character constant`. C allows it, but each compiler may decide what the value is, so it is useless. You probably wanted double quotes.
- **`'/n'` in place of `'\n'`.** That is the same mistake: two characters in single quotes.
- **`%s` for a `char`.** For `%s`, `printf` needs to know where in memory a text begins. It takes the number of your character for this place, for example place 66. There is no text there, and Linux will probably stop the program. GCC warns you.
- **An empty character**, `''`. There is no such thing, and GCC reports an error. A space is `' '`.
- **An umlaut or an accent in single quotes**, such as `'é'`. On Linux, it takes two bytes, so GCC says "multi-character" here as well.

::: wondering
**If a `char` is a number, can I use it for small numbers in general?** You can, but there are better types for that, and [Part 4](04-06-integer-types-and-limits.md) introduces them. For counting, use `int`.

**Does every computer use ASCII?** Nearly all. A few large computers from IBM use another table, in which the letters do not all stand next to each other. C itself promises only that the digits `'0'` to `'9'` stand in order, so `- '0'` works everywhere. Calculations with letters, such as `letter + 1`, work on every computer that uses ASCII, and so on
nearly all.

**Why does `letter + 1` print a letter, but `'C' - 'A'` a number?** Because of the format string: `%c` in one case and `%d` in the other. Both results are numbers.
:::

::: tip Let the program show you the number
If you want to know the number of a character, do not search the web for a table. `printf("%d\n", '?');` tells you in a few seconds.
:::

## All escape sequences [Deeper]

This is the rest of the list. Most of them come from the time of mechanical printers, and you will rarely need them:

| Escape sequence | Number | Meaning |
|---|---|---|
| `\a` | 7 | alert: a beep, if the terminal allows it |
| `\b` | 8 | one place back, so that the next character replaces the last one |
| `\v` | 11 | vertical tab: move the paper down to the next marked line |
| `\f` | 12 | a new page on a printer |
| `\r` | 13 | back to the beginning of the same line |
| `\?` | 63 | a question mark; helps against trigraphs |

`\r` is worth knowing for two reasons. Programs use it to overwrite a line, for example to show a percentage that counts up. And files from Windows end each line with `\r\n`, but files from Linux only with `\n`. If two texts look the same but a program says that they differ, an invisible `\r` is often the reason.

You can also give the number of any character directly. In hex, write `\x` and the hex digits. In octal, the number system with the place values 1, 8 and 64, write a backslash and up to three digits. 65 is 1 x 64 + 0 x 8 + 1, so `\101`:

```c file=numbers.c
#include <stdio.h>

int main(void)
{
    printf("%c %c %c\n", 'A', '\x41', '\101');
    printf("\x43 is short\n");
    return 0;
}
```

```output for=numbers.c
A A A
C is short
```

There is a trap in the hex form. It takes as many hex digits as it can get. Suppose that you want to print "Cafe" and write `"\x43afe"`. But `a`, `f` and `e` are hex digits, too. So C does not see `C` and "afe", but one number, `43afe`, which is much too large for a character. GCC warns you. The octal form ends after three digits at the latest.

## The type of 'A' [Expert]

You may be surprised that in C, `'A'` does not have the type `char`. It is an `int` with the value 65. In `char grade = 'A';`, this `int` is stored in a `char`, and it fits. In a calculation such as `grade + 1`, the `char` is turned into an `int` first, so the result is an `int`, too. That is why `%c` and `%d` accept both. In C++, `'A'` is a
`char`, and this is one of the small differences between the two languages.

The standard says that a `char` has at least 8 bits. On all usual computers, it has exactly 8. Whether it can hold negative numbers is implementation-defined, so each compiler decides and says so in its documentation. With GCC on a PC, it goes from -128 to 127. With GCC for Arm processors, it goes from 0 to 255. For ASCII, this makes no difference,
because all its numbers are below 128. For other bytes it does, and it has caused many bugs in programs that moved from one processor to another.

## Exercises [Core]

Save your answers in `my-work/02-06/`, and check them from there with
`python3 ../../tools/try.py 02-06 1`.

::: exercise 1 Predict, then change
What does each line print? The table above helps. Then save the program as `ex1.c` and run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    char c = 'E';

    printf("%c\n", c);
    printf("%d\n", c - 'A');
    printf("%c\n", c + 32);
    printf("%d\n", '9' - '0');
    printf("%c\n", '0' + 4);
    return 0;
}
```

```output for=ex1-start.c predict
E
4
e
9
4
```

Now change only the value of the variable, so that the second line of output is 25. What are the other lines?

::: hint
Which letter is 25 steps after A?
:::

::: hint
A is step 0. The alphabet has 26 letters.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    char c = 'Z';

    printf("%c\n", c);
    printf("%d\n", c - 'A');
    printf("%c\n", c + 32);
    printf("%d\n", '9' - '0');
    printf("%c\n", '0' + 4);
    return 0;
}
```

```output for=ex1.c
Z
25
z
9
4
```
:::
:::

::: exercise 2 Complete the secret code
In a very simple code, each letter is replaced by the one after it. This program should print the old letters and then the new ones. Save it as `ex2.c`, and complete it with *calculations*, not with new letters.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    char first = 'H';
    char second = 'A';
    char third = 'L';

    printf("%c%c%c\n", first, second, third);

    printf("%c%c%c\n", first, second, third);
    return 0;
}
```

::: hint
How do you get from one letter to the next?
:::

::: hint
Either change the three variables between the two `printf` lines, or calculate in the last `printf` itself.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    char first = 'H';
    char second = 'A';
    char third = 'L';

    printf("%c%c%c\n", first, second, third);

    first++;
    second++;
    third++;
    printf("%c%c%c\n", first, second, third);
    return 0;
}
```

```output for=ex2.c
HAL
IBM
```

HAL is the computer in the film *2001: A Space Odyssey*. The author of the story, Arthur C. Clarke, always said that the connection with the company was a coincidence.
:::
:::

::: exercise 3 Repair the program
This program should print these three lines. It has four mistakes: two in the variables, and two in the `printf` lines. Save it as `ex3.c`.

```
Seat: C7
Row number: 7
It's yours!
```

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    char seat = "C";
    char row = '7';
    char quote = ''';

    printf("Seat: %d%c\n", seat, row);
    printf("Row number: %d\n", row);
    printf("It%cs yours!\n", quote);
    return 0;
}
```

::: hint
GCC finds the mistakes in the quotes. Which sign has a special job between single quotes?
:::

::: hint
When it compiles, compare the output. One line shows a number where a letter should be, and another one shows 55 in place of 7.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    char seat = 'C';
    char row = '7';
    char quote = '\'';

    printf("Seat: %c%c\n", seat, row);
    printf("Row number: %d\n", row - '0');
    printf("It%cs yours!\n", quote);
    return 0;
}
```

```output for=ex3.c
Seat: C7
Row number: 7
It's yours!
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with one variable, `char letter = 'k';`. It prints three lines about this letter, and everything is calculated:

```
k is number 107
capital: K
place in the alphabet: 11
```

If you change `'k'` to `'c'`, all three lines must still be right. Try it.

::: hint
The first line needs the variable twice, once with `%c` and once with `%d`.
:::

::: hint
The place is the distance from `'a'`, plus one, because a is the first letter and not number 0.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    char letter = 'k';

    printf("%c is number %d\n", letter, letter);
    printf("capital: %c\n", letter - 'a' + 'A');
    printf("place in the alphabet: %d\n", letter - 'a' + 1);
    return 0;
}
```

```output for=ex4.c
k is number 107
capital: K
place in the alphabet: 11
```

`letter - 32` does the same as `letter - 'a' + 'A'`. The longer form says what it means, and nobody has to know the 32.
:::
:::

::: challenge 5 Two digits make a number
A user typed `4` and then `2`, and your program has them in two `char` variables. Build the `int` 42 from them, add 1, and then take the result apart into its digits again, with `/` and `%` from [the chapter on arithmetic](02-04-arithmetic.md). Print the digits as *characters*, with `%c`:

```
number: 42
plus one: 43
digits: 4 and 3
```

It must also work for `'1'` and `'9'`. Which result do you expect then?

::: hint
The first digit is worth ten times as much as the second one.
:::

::: hint
Turn each character into a number first: `tens - '0'`. For the last line, turn `number / 10` back into a character.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    char tens = '4';
    char ones = '2';

    int number = (tens - '0') * 10 + (ones - '0');
    printf("number: %d\n", number);

    number++;
    printf("plus one: %d\n", number);
    printf("digits: %c and %c\n", number / 10 + '0', number % 10 + '0');
    return 0;
}
```

```output for=ex5.c
number: 42
plus one: 43
digits: 4 and 3
```

This is how the library turns typed text into numbers, and numbers back into text. You will write the complete versions yourself later.
:::
:::

## Quiz [Core]

```quiz
Q: What is the difference between `'5'` and `5`?
- [ ] None. Both are the number five :: `'5'` is the character. Its number is 53.
- [x] `'5'` is a character with the number 53, and `5` is the number five :: Yes. `'5' - '0'` takes you from one to the other.
- [ ] `'5'` is a text :: A text stands between double quotes.
why: The quotes say "the character that looks like this".

Q: What does `printf("%c\n", 'a' + 3);` print?
- [ ] `a3` :: The `+` adds numbers. It does not join characters.
- [ ] `100` :: That is the value. But `%c` shows it as a character.
- [x] `d` :: Yes. Three steps after a.
why: 97 + 3 is 100, and character number 100 is d.

Q: Which one is correct for a single quote as a character?
- [x] `'\''` :: Yes. The backslash says that this quote belongs to the content.
- [ ] `'''` :: The second quote ends the character too early.
- [ ] `"'"` :: That is a text that consists of a quote.
why: Between single quotes, the single quote needs a backslash.

Q: Why should you write `'A'` in your code and not 65?
- [x] Because a reader understands it at once :: Yes. The number means nothing to most people.
- [ ] 65 is slower :: Both are the same for the processor.
- [ ] 65 gives a warning :: It does not. It is a correct value for a `char`.
why: Code is read more often than it is written.
```

## Summary [Core]

::: summary
- A `char` holds one byte, and a character is a number. ASCII says which number stands for which character.
- `%c` shows the character, and `%d` shows its number.
- `'A'` is a character, and `"A"` is a text.
- Letters and digits stand in order, so you can calculate with them.
- `'7'` is not 7. Subtract `'0'` to get the number.

| To do this | Write this |
|---|---|
| store a character | `char grade = 'B';` |
| the next letter | `letter + 1` |
| from a digit to its number | `digit - '0'` |
| from a number (0 to 9) to its digit | `number + '0'` |
| place in the alphabet, beginning with 0 | `letter - 'a'` |
| new line, tab, single quote | `'\n'`, `'\t'`, `'\''` |
:::

You can now store numbers, measurements and characters. In the next chapter you will learn to ask questions about them: is this larger than that, and are these two equal?
