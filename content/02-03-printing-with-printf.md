# Printing with printf

Here are two bills from a café, with the same three prices. Which one would you rather read?

```c file=receipts.c
#include <stdio.h>

int main(void)
{
    printf("Tea %d\nCake %d\nTable for two %d\n", 3, 12, 105);
    printf("\n");
    printf("%-14s%4d\n", "Tea", 3);
    printf("%-14s%4d\n", "Cake", 12);
    printf("%-14s%4d\n", "Table for two", 105);
    return 0;
}
```

```output for=receipts.c
Tea 3
Cake 12
Table for two 105

Tea              3
Cake            12
Table for two  105
```

In the second one, the names begin at the same place and the numbers end at the same place. Nobody counted any spaces. The strange-looking signs `%-14s` and `%4d` did it,
and at the end of this chapter you will be able to read and write them.

::: goals
- Put whole numbers, numbers with a decimal point and texts into your output
- Line them up in columns
- Choose how many digits stand after the decimal point
- Notice when the text and the values do not fit together
:::

## Gaps and values [Core]

You know the basic idea from [the chapter on variables](02-01-variables-and-int.md). `%d` is a gap, and `printf` fills it with a value. The text between the quotes is
called the **format string**. A gap in it, everything from the `%` to the letter, is a **conversion specification**, or *format specifier* for short.

The letter at the end says what kind of value goes in:

| Specifier | For | Example value | Prints |
|---|---|---|---|
| `%d` | whole numbers | `42` | `42` |
| `%f` | numbers with a decimal point | `2.5` | `2.500000` |
| `%s` | texts | `"tea"` | `tea` |
| `%c` | a single character | `'A'` | `A` |
| `%x` | whole numbers, in hex | `255` | `ff` |
| `%%` | nothing: it prints a `%` sign | | `%` |

A few remarks on this table:

- The *s* in `%s` stands for **string**, the usual word for a text in a program. A text between quotes, such as `"tea"`, is a string.
- In C, you always write a decimal *point*, as in `2.5`, never a comma. The next chapters teach you to calculate with such numbers. Here you only print them.
- Single characters stand between single quotes: `'A'`. They get [their own chapter](02-06-characters.md) as well.
- `%x` is for numbers that are not negative.

Here is each of them once:

```c file=kinds.c
#include <stdio.h>

int main(void)
{
    int age = 7;

    printf("The cat is %d years old.\n", age);
    printf("It weighs %f kg.\n", 4.2);
    printf("Its name is %s.\n", "Byte");
    printf("On the scale from A to F, it gets an %c.\n", 'A');
    printf("In hex, 255 is %x.\n", 255);
    printf("It sleeps 70%% of the day.\n");
    return 0;
}
```

```output for=kinds.c
The cat is 7 years old.
It weighs 4.200000 kg.
Its name is Byte.
On the scale from A to F, it gets an A.
In hex, 255 is ff.
It sleeps 70% of the day.
```

Notice that a value can be a variable, such as `age`, or stand there directly, such as `4.2`. It can also be a calculation: `printf("%d\n", age + 1);` prints 8.

The last `printf` has no value after the text. A `%%` is not a gap. It is only the way to write one `%`, just as `\\` is the way to write one backslash.

The values are matched with the gaps strictly from left to right:

```c file=order.c
#include <stdio.h>

int main(void)
{
    int hour = 9;
    int minute = 30;

    printf("%s starts at %d:%d in room %d.\n", "Maths", hour, minute, 12);
    return 0;
}
```

```output for=order.c
Maths starts at 9:30 in room 12.
```

::: mental-model A form with blank fields
The format string is a printed form: "Name: ____, age: ____". The values are what you write into the blank fields, one after the other.

**Where this breaks down:** if you write your name into the field for the age, somebody will notice and still understand you. `printf` does not. It takes the bytes of the value and reads them
in the way that the letter says. With the wrong letter, you get nonsense, or worse. More about that below.
:::

```quiz
Q: What does `printf("%d%%\n", 80);` print?
- [x] `80%` :: Yes. `%d` is filled with 80, and `%%` prints one percent sign.
- [ ] `80%%` :: Two percent signs in the format string print one.
- [ ] `%80` :: The gap comes first, and the sign follows it.
why: Read the format string from left to right: `%d`, then `%%`, then `\n`.
```

## Width: columns that line up [Core]

Between the `%` and the letter, you can write a number. It is the **width**: the smallest number of places that the value should take. (A place is the room for one character on the screen.) If the value is shorter, `printf` adds
spaces *in front of* it.

The places reserved in this way are called a *field*. In the next program, the `|` signs show where each field begins and ends:

```c file=width.c
#include <stdio.h>

int main(void)
{
    printf("|%d|\n", 42);
    printf("|%6d|\n", 42);
    printf("|%-6d|\n", 42);
    printf("|%06d|\n", 42);
    printf("|%2d|\n", 12345);
    return 0;
}
```

```output for=width.c
|42|
|    42|
|42    |
|000042|
|12345|
```

The first line has no width, so the number takes just the two places that it needs. For the other lines, this table shows what happens. The `-` and the `0` in front of the width are called **flags**. A flag switches on a special behaviour:

| Specifier | Effect |
|---|---|
| `%6d` | at least 6 places; the number stands on the right |
| `%-6d` | the minus moves the number to the left; the spaces come after it |
| `%06d` | the zero fills the places with zeros, not with spaces |
| `%2d` | 12345 needs five places, so it gets five |

::: tip Make the spaces visible
If a column does not line up, put a `|` before and after the specifier for a moment, as in this program. Then you see where the field begins and ends. Remove the signs when
it works.
:::

The last line of the program is important. **The width is a minimum. `printf` never cuts a number.** A wrong number would be worse than an ugly column.

Texts have a width as well. Usually you want texts on the left and numbers on the right:

```c file=table.c
#include <stdio.h>

int main(void)
{
    printf("%-10s %6s\n", "City", "Metres");
    printf("%-10s %6d\n", "Amsterdam", -2);
    printf("%-10s %6d\n", "Madrid", 667);
    printf("%-10s %6d\n", "La Paz", 3640);
    return 0;
}
```

```output for=table.c
City       Metres
Amsterdam      -2
Madrid        667
La Paz       3640
```

In each format string, there is a space between `%-10s` and `%6d`. It is ordinary text, so it is printed, too, and it separates the columns. The first line uses the same widths as the others, so the headings stand above their columns. (The numbers say how high each city lies above the sea, roughly. Amsterdam lies a
little below it.)

A common use of the zero is the time of day. The time five minutes after nine is written `09:05`, not `9:5`:

```c file=clock.c
#include <stdio.h>

int main(void)
{
    int hour = 9;
    int minute = 5;

    printf("%d:%d\n", hour, minute);
    printf("%02d:%02d\n", hour, minute);
    return 0;
}
```

```output for=clock.c
9:5
09:05
```

## Precision: digits after the point [Core]

`%f` prints six digits after the decimal point, whether you need them or not. To change that, write a point and a number in front of the `f`, such as `%.2f`. This is the **precision**, the number of digits after the point:

```c file=precision.c
#include <stdio.h>

int main(void)
{
    printf("%f\n", 3.14159);
    printf("%.2f\n", 3.14159);
    printf("%.0f\n", 3.14159);
    printf("%.1f\n", 9.96);
    printf("|%8.2f|\n", 3.14159);
    return 0;
}
```

```output for=precision.c
3.141590
3.14
3
10.0
|    3.14|
```

With `%.0f`, there are no digits after the point, and then the point itself is left out as well.

Look at the fourth line. 9.96 with one digit after the point becomes 10.0. `printf` *rounds*: 9.96 is nearer to 10.0 than to 9.9. It does not simply cut off the 6. The value itself does not change, only the way it is shown.

The last line uses width and precision together. `%8.2f` means: eight places altogether, two of them after the point. The point takes a place, too.

You can now read every part of a specifier. They always stand in this order. Here is `%-8.2f`, taken apart:

```layers alt="The parts of %-8.2f in their order. The percent sign: here begins a gap. The minus: a flag, the value stands on the left. The 8: the width, at least 8 places. The .2: the precision, two digits after the point. The f: a number with a decimal point."
`%` | here begins a gap | always needed
`-` | a flag: the value stands on the left | only if you want it
`8` | the width: at least 8 places in total | only if you want it
`.2` | the precision: 2 digits after the point | only if you want it
`f` | the kind of value: a number with a decimal point | always needed
```

```quiz
Q: You want to print prices up to 9999.99 in a column that ends on the right, with two digits after the point. Which specifier fits?
- [x] `%7.2f` :: Yes. Four digits, the point and two digits make seven places.
- [ ] `%4.2f` :: The width counts all places, also the point and the digits after it. 9999.99 needs seven.
- [ ] `%-7.2f` :: The minus moves the numbers to the left, so their points do not stand below each other.
why: Width is the total number of places. The precision is a part of it.
```

## When text and values do not fit [Core]

`printf` does not check whether the values fit the letters. If the format string contains a `%d`, it expects a whole number, whatever you really give it. In terms of C, the behaviour is undefined: the
rules promise nothing at all.

Luckily, GCC checks for you when it compiles, because `-Wall` includes `-Wformat`:

```c file=mismatch.c broken
#include <stdio.h>

int main(void)
{
    printf("Weight: %d kg\n", 4.2);
    return 0;
}
```

```output for=mismatch.c tool=compiler
mismatch.c: In function ‘main’:
mismatch.c:5:22: warning: format ‘%d’ expects argument of type ‘int’, but argument 2 has type ‘double’ [-Wformat=]
    5 |     printf("Weight: %d kg\n", 4.2);
      |                     ~^        ~~~
      |                      |        |
      |                      int      double
      |                     %f
```

The type `double` in the message is C's name for a number with a decimal point. So the message says: `%d` expects an `int`, but the value is a `double`. It even suggests the
correct letter. An "argument" is a value that you give to a function, as you give arguments to a command. The format string is argument 1, so 4.2 is
argument 2.

This program compiles, because it is only a warning. What it prints is not 4, and it may be something else each time. **Never ignore a format warning.** It is always a real mistake.

The other direction is wrong as well: `printf("%f\n", 5);` does not print 5.000000. For `%f`, you need `5.0`.

::: bug-story The network that switched off the Wi-Fi
Every Wi-Fi network has a name, and its owner can choose any text. In June 2021, a man whose job is to look for mistakes in software called his own network `%p%s%s%s%s%n`. Then he connected his
iPhone to it. From then on, the Wi-Fi of his phone did not work any more, with no network at all.

What had happened in the phone?

1. A program in the phone wanted to write a message that contains the name of the network.
2. A variable can hold a text, too, and you will learn that in Part 5. Suppose that the name of the network is in a variable called `name`. Then the right way is a gap for it: `printf("%s\n", name);`. Whatever the name
   is, it is only a value.
3. But the program in the phone used the name itself as the *format string*, as in `printf(name);`.
4. So it looked for gaps in the name, and found six of them. (`%p` and `%n` are specifiers, too.) There were no values for them. This is the undefined behaviour from above: the program read
   from places in memory that it must not use, and the operating system of the phone stopped it.
5. The phone remembers the names of its networks. So the program found the same name again at each new start, and was stopped again. Only when the owner deleted all network settings, the Wi-Fi came back.

Apple, which makes the iPhone, repaired it in July 2021. The lesson is a rule for all your programs: a text that comes from outside, such as a name that somebody has typed, must never be the format string. Write `printf("%s\n", name);`, never `printf(name);`.
:::

::: in-firmware Printing is expensive on a small chip
The machine code of a complete `printf` takes up many thousands of bytes, and a small chip may have room for only 32,000 bytes of program. So firmware often uses a smaller version of it. Some of those leave out `%f`, unless you ask for it, and
you see nothing where the number should be. If the output of a chip is missing its decimal numbers, this is the first thing to check. Often there is no screen either: the text goes over a wire to your
PC. That is the topic of [the chapter on UART](17-08-uart.md).
:::

## Mistakes everyone makes [Core]

::: mistake Fewer values than gaps
```c file=too-few.c broken
#include <stdio.h>

int main(void)
{
    int hour = 9;

    printf("%d:%d\n", hour);
    return 0;
}
```

```output for=too-few.c tool=compiler
too-few.c: In function ‘main’:
too-few.c:7:17: warning: format ‘%d’ expects a matching ‘int’ argument [-Wformat=]
    7 |     printf("%d:%d\n", hour);
      |                ~^
      |                 |
      |                 int
```

**What you see:** the first number is right, and the second one can be anything.

**Why:** the second `%d` finds no value. `printf` cannot notice that. It takes whatever happens to be in the place where the value should be.

**Fixed:** give each gap its value, `printf("%d:%d\n", hour, minute);`.

**How to avoid it:** count the gaps and the values before you compile. A value too many is reported as well: `too many arguments for format`.
:::

::: mistake A percent sign that is meant as text
```c file=percent.c broken
#include <stdio.h>

int main(void)
{
    printf("100% done\n");
    return 0;
}
```

```output for=percent.c tool=compiler
percent.c: In function ‘main’:
percent.c:5:18: warning: format ‘%d’ expects a matching ‘int’ argument [-Wformat=]
    5 |     printf("100% done\n");
      |                ~~^
      |                  |
      |                  int
```

**Why:** after a `%`, `printf` looks for a letter. A space may stand in between: it is a flag, though a rare one. So `printf` reads the `%`, the space and the `d` of "done" as one specifier, `% d`. That is why the message speaks of `%d`. It wants a
whole number, and there is none.

**Fixed:**

```c file=percent-fixed.c
#include <stdio.h>

int main(void)
{
    printf("100%% done\n");
    return 0;
}
```

```output for=percent-fixed.c
100% done
```

**How to avoid it:** in a format string, a lonely `%` is always a mistake. Write two.
:::

::: mistake Making columns by hand
```c file=by-hand.c broken
#include <stdio.h>

int main(void)
{
    int tea = 3;
    int cake = 12;

    printf("Tea    %d\n", tea);
    printf("Cake  %d\n", cake);
    return 0;
}
```

```output for=by-hand.c
Tea    3
Cake  12
```

**What you see:** today it looks fine. But the two numbers are prices, and prices change. If tea costs 10, the column is crooked.

**Why:** the spaces in the text are fixed, but the numbers are not all equally long.

**Fixed:** use a width, `printf("%-6s%3d\n", "Tea", tea);`.

**How to avoid it:** as soon as you count spaces in a format string, use a width.
:::

Some shorter ones:

- **`%2.f` in place of `%.2f`.** The first one means a width of 2 and no digits after the point.
- **`%` at the wrong end**, as in `d%`. The `%` always comes first.
- **A capital letter**, as in `%D`. The specifiers are small letters. (There are a few exceptions, such as `%X`, which prints hex with capital letters.)
- **A comma inside the quotes**, as in `printf("%d\n, hour");`. Then the variable is a part of the text, and the gap has no value.

::: wondering
**Can I ask for the width with a variable?** Yes, with a `*`. The Deeper section below shows how.

**Is there a specifier for binary?** Not in C17. C23 has `%b`, and newer versions of the library on Linux know it already. Otherwise print hex, and translate each digit into four bits.

**Why is it called `%d` and not `%i` for `int`?** `%i` exists, and `printf` treats it in the same way. `%d` is more common.
:::

## More about flags, width and precision [Deeper]

There are three more flags. `+` prints a sign for positive numbers, too. A space leaves room where the sign would be. And `#` writes `0x` in front of a hex number.

With a `*` in place of the width, `printf` takes the width from the values. It needs two values then: first the width, and then the number. The precision has a meaning for the other letters as well: for `%d` it is the smallest number of digits, and for `%s` the *largest* number of characters. So a text
can be cut, but only if you ask for it.

```c file=more-flags.c
#include <stdio.h>

int main(void)
{
    int width = 8;

    printf("|%+d|%+d|\n", 5, -5);
    printf("|% d|% d|\n", 5, -5);
    printf("|%#x|\n", 255);
    printf("|%*d|\n", width, 42);
    printf("|%.4d|\n", 42);
    printf("|%.3s|\n", "Wednesday");
    return 0;
}
```

```output for=more-flags.c
|+5|-5|
| 5|-5|
|0xff|
|      42|
|0042|
|Wed|
```

## puts, and what printf returns [Deeper]

For a plain text without gaps, there is a simpler function called `puts`. It prints the text and starts a new line by itself. You do not write a `\n`:

```c file=puts.c
#include <stdio.h>

int main(void)
{
    puts("No gaps, no backslash n.");
    int count = printf("Hello\n");
    printf("%d\n", count);
    return 0;
}
```

```output for=puts.c
No gaps, no backslash n.
Hello
6
```

The line `int count = printf("Hello\n");` does two things. First `printf` prints, as always. Then it hands back a number, which is stored in `count`. So `printf` hands back a number, just as `main` does. It is the number of characters that were printed, here five letters and the new line. Nearly everybody ignores it. If printing
fails, for example because the disk is full, the number is negative.

## %x and the sign [Expert]

Strictly speaking, `%x` expects an `unsigned int`, a whole number type without negative values, which you will meet in [Part 4](04-06-integer-types-and-limits.md). Giving it a non-negative `int`, such as 255, works on every common system, and most C
programmers do it. GCC accepts it silently, unless you add `-Wformat-signedness`. In code that has to be strictly correct, use a value of the type `unsigned int`.

There are more letters than this chapter shows, for example `%e` and `%g` for very large and very small numbers, `%p` for addresses and `%u` for `unsigned int`. There are also types for larger numbers than `int`, and they need extra letters, such as `%ld`. You will learn each of these letters together with its type, and
[an appendix](90-03-printf-and-scanf-formats.md) collects them all.

## Exercises [Core]

Save your answers in `my-work/02-03/`, and check them from there with
`python3 ../../tools/try.py 02-03 1`. Spaces count!

::: exercise 1 Predict, then change
Write down the exact output on squared paper, one character in each square. Then save the program as `ex1.c` and run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("[%5d]\n", 123);
    printf("[%-5d]\n", 123);
    printf("[%05d]\n", 123);
    printf("[%.1f]\n", 2.71);
    printf("[%6.1f]\n", 2.5);
    return 0;
}
```

```output for=ex1-start.c predict
[  123]
[123  ]
[00123]
[2.7]
[   2.5]
```

Now change the last *two* lines of output, so that both numbers have two digits after the point and take eight places.

::: hint
You only have to change something between the `%` and the `f`.
:::

::: hint
Width first, then the point, then the precision.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("[%5d]\n", 123);
    printf("[%-5d]\n", 123);
    printf("[%05d]\n", 123);
    printf("[%8.2f]\n", 2.71);
    printf("[%8.2f]\n", 2.5);
    return 0;
}
```

```output for=ex1.c
[  123]
[123  ]
[00123]
[    2.71]
[    2.50]
```
:::
:::

::: exercise 2 Complete the receipt
This program should print a receipt with two columns. The names take 12 places, on the left. The prices take 7 places, on the right, with two digits after the point. Save it as `ex2.c`, complete the format strings and add a
line for juice, which costs 2.80, between the other two.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("%s%f\n", "Sandwich", 6.5);
    printf("%s%f\n", "Ice cream", 12.25);
    return 0;
}
```

The result should look like this:

```
Sandwich       6.50
Juice          2.80
Ice cream     12.25
```

::: hint
All three lines use the same format string. Get one right, and copy it.
:::

::: hint
Texts on the left need a `-`. The prices need a width and a precision.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    printf("%-12s%7.2f\n", "Sandwich", 6.5);
    printf("%-12s%7.2f\n", "Juice", 2.8);
    printf("%-12s%7.2f\n", "Ice cream", 12.25);
    return 0;
}
```

```output for=ex2.c
Sandwich       6.50
Juice          2.80
Ice cream     12.25
```
:::
:::

::: exercise 3 Repair the weather report
This program should print the three lines below. It has four mistakes in three lines, and GCC gives one warning for each line. Save it as `ex3.c`.

```
Temperature: 18.5 degrees
Humidity: 60%
Wind: 12 km/h from the west
```

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int humidity = 60;
    int wind = 12;

    printf("Temperature: %d degrees\n", 18.5);
    printf("Humidity: %d%\n", humidity);
    printf("Wind: %d km/h from the %d\n", "west", wind);
    return 0;
}
```

::: hint
Go from message to message. Which kind of value does each gap get? The message about an "unknown conversion type character" means a single `%`: after it comes the `\n`, and `printf` does not know a specifier like that. The last line
has two mistakes.
:::

::: hint
`%f` alone prints six digits after the point. You want one.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int humidity = 60;
    int wind = 12;

    printf("Temperature: %.1f degrees\n", 18.5);
    printf("Humidity: %d%%\n", humidity);
    printf("Wind: %d km/h from the %s\n", wind, "west");
    return 0;
}
```

```output for=ex3.c
Temperature: 18.5 degrees
Humidity: 60%
Wind: 12 km/h from the west
```

The mistakes: `%d` for a number with a decimal point; a single `%`; and in the last line, the two values in the wrong order and `%d` for a text.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with three variables, `hours`, `minutes` and `seconds`, that hold 7, 5 and 9. Print them in these three forms:

```
07:05:09
7 h 5 min 9 s
Seconds: |  9|
```

::: hint
The first form needs a flag and a width for each number.
:::

::: hint
In the last form, the field between the two `|` is three places wide.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    int hours = 7;
    int minutes = 5;
    int seconds = 9;

    printf("%02d:%02d:%02d\n", hours, minutes, seconds);
    printf("%d h %d min %d s\n", hours, minutes, seconds);
    printf("Seconds: |%3d|\n", seconds);
    return 0;
}
```

```output for=ex4.c
07:05:09
7 h 5 min 9 s
Seconds: |  9|
```
:::
:::

::: challenge 5 A table of bytes
Print this table with [the hex numbers from Part 1](01-06-binary-and-hex.md). Use one variable called `number`. It starts at 10, and you change it with an assignment between the lines. The program works out the hex numbers. You do not.

```
| dec |  hex |
|  10 | 0x0a |
|  60 | 0x3c |
| 255 | 0xff |
```

::: hint
One format string works for all three rows. The variable appears twice after the comma.
:::

::: hint
For the hex number: the text `0x`, and then two places, filled with zeros.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    int number = 10;

    printf("| dec |  hex |\n");
    printf("| %3d | 0x%02x |\n", number, number);
    number = 60;
    printf("| %3d | 0x%02x |\n", number, number);
    number = 255;
    printf("| %3d | 0x%02x |\n", number, number);
    return 0;
}
```

```output for=ex5.c
| dec |  hex |
|  10 | 0x0a |
|  60 | 0x3c |
| 255 | 0xff |
```

You wrote nearly the same line three times. In [Part 3](03-06-counting-with-for.md), once will be enough.
:::
:::

## Quiz [Core]

```quiz
Q: What does `printf("%3d|", 12345);` print?
- [x] `12345|` :: Yes. The width is only a minimum.
- [ ] `123|` :: `printf` never cuts a number.
- [ ] `***|` :: Some other systems do that when a number does not fit. C does not.
why: If the value needs more places than the width, it gets them.

Q: Which line prints `Total: 7.50`?
- [x] `printf("Total: %.2f\n", 7.5);` :: Yes. The point makes the 2 a precision.
- [ ] `printf("Total: %d\n", 7.5);` :: `%d` is for whole numbers. GCC warns, and the output is nonsense.
- [ ] `printf("Total: %2f\n", 7.5);` :: That is a width of 2. You would see `7.500000`.
why: In front of the point stands the width, and after it the precision.

Q: GCC says `format ‘%d’ expects argument of type ‘int’, but argument 2 has type ‘double’`. What do you do?
- [ ] Nothing, it is only a warning :: The program would print nonsense. A format warning is always a real mistake.
- [x] Use `%f` for this value :: Yes. The value has a decimal point, so it needs the letter for such numbers.
- [ ] Add another value :: The number of values is right. The kind is wrong.
why: The letter in the format string and the type of the value have to match.

Q: How do you print a column of names that begins at the left?
- [ ] `%10s` :: Without a flag, the text stands on the right side of its field.
- [ ] `%.10s` :: That is a precision. For texts, it is the largest number of characters.
- [x] `%-10s` :: Yes. The minus moves it to the left.
why: The normal position is on the right, which is good for numbers. Texts usually need the `-`.
```

## Summary [Core]

::: summary
- A specifier is a gap in the format string. Its letter must match the value: `%d`, `%f`, `%s`, `%c`, `%x`.
- The order is: `%`, flags, width, point and precision, letter.
- The width is a minimum. Numbers are never cut.
- The precision of `%f` is the number of digits after the point. `printf` rounds.
- A format warning from GCC is always a real mistake.

| You write | You get |
|---|---|
| `%5d` | on the right, at least 5 places |
| `%-5d` | on the left, at least 5 places |
| `%05d` | filled with zeros |
| `%.2f` | two digits after the point |
| `%8.2f` | the same, in at least 8 places |
| `%-12s` | text on the left, at least 12 places |
| `%%` | one `%` |
:::

Your output now looks professional. In the next chapter, your programs will have more to print, because they learn to calculate properly.
