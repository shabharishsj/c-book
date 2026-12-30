# Values and constants

A cinema has 48 seats. The number stands in the program: in the loop that prints a plan of the seats, in the check whether the cinema is full, in the calculation of the income. Then the cinema is made larger. Now it has 72 seats, and somebody replaces every 48 in the source code by 72.

The next day, families have to pay 72 for their ticket. One of the 48s had nothing to do with seats. It was the price of a family ticket.

A number in the code does not say what it means. In this chapter, you give such numbers a name, and you make sure that nobody can change them by accident. C has three ways to do that. To understand the difference between them, we first need to look at a word that you have already met in error messages: *lvalue*.

::: goals
- Say which expressions can stand on the left side of an assignment
- Give a fixed value a name, with `const`, `enum` or `#define`
- Choose the right one of the three
- Explain why C sometimes rejects a `const` variable where a constant is needed
:::

## Places and values [Core]

Look at this assignment: `total = price * 2;`

Both sides are expressions, but C needs something different from each. From the right side, it needs a *value*. From the left side, it needs a *place* where the value can be stored.

An expression that stands for a place in memory is called an **lvalue**. (Think of "l" for "left" or for "location".) An expression that is only a value, without a place of its own, is sometimes called an *rvalue*, or simply a value:

| Expression | Place or only a value? | May it stand on the left of `=`? |
|---|---|---|
| `total` | a place | yes |
| `42` | only a value | no |
| `total + 1` | only a value: the result of a calculation | no |
| `total++` | only a value: the old one | no |
| `f(3)`, a call | only a value: what comes back | no |

```c file=not-an-lvalue.c should-fail
#include <stdio.h>

int main(void)
{
    int total = 5;

    total + 1 = 7;
    42 = total;
    printf("%d\n", total);
    return 0;
}
```

```output for=not-an-lvalue.c tool=compiler
not-an-lvalue.c: In function ‘main’:
not-an-lvalue.c:7:15: error: lvalue required as left operand of assignment
    7 |     total + 1 = 7;
      |               ^
not-an-lvalue.c:8:8: error: lvalue required as left operand of assignment
    8 |     42 = total;
      |        ^
```

Now you can read this message properly: "On the left of the `=`, a place is required."

A place can also be used on the *right* side. Then its value is read. That is why `total` can stand on both sides, and in `total = total + 1`, it means two different things: on the left the place, and on the right the value that lies there.

::: mental-model The locker and what is in it
`total` is a [locker](02-01-variables-and-int.md). On the left side of an `=`, you mean the locker itself: "put it *there*". On the right side, you mean what is in it.

`total + 1` is not a locker. It is a slip of paper with a number, which exists for a moment and is then thrown away. You cannot put anything into a slip of paper.

**Where this breaks down:** some places may be looked at, but nothing may be put in. They are like a locker with a glass door: you can see what is in it, but you cannot change it. Such a place is made with `const`, the topic of the next section.
:::

The same difference explains other messages as well. `&` needs a place, because only a place has an address: `scanf("%d", &total)` is fine, and `&42` is not. And `++` needs a place, because it stores something: `5++` makes no sense.

## const: a variable that nobody may change [Core]

With the word `const` in front of the type, you say: "after its first value, this variable must not be changed any more".

```c file=const.c
#include <stdio.h>

int main(void)
{
    const int seats = 48;
    const double tax_rate = 0.19;
    int sold = 31;

    printf("free seats: %d\n", seats - sold);
    printf("tax on 10.00: %.2f\n", 10.0 * tax_rate);
    return 0;
}
```

```output for=const.c
free seats: 17
tax on 10.00: 1.90
```

If somebody tries it all the same, the compiler refuses:

```c file=const-change.c should-fail
#include <stdio.h>

int main(void)
{
    const int seats = 48;

    seats = 72;
    printf("%d\n", seats);
    return 0;
}
```

```output for=const-change.c tool=compiler
const-change.c: In function ‘main’:
const-change.c:7:11: error: assignment of read-only variable ‘seats’
    7 |     seats = 72;
      |           ^
```

"Read-only" means: you may only read it. `seats` is still a place in memory, so an lvalue. But it is the locker with the glass door. After the declaration, nothing new can be put in.

That is the whole idea. `const` costs nothing while the program runs. It is a promise, and the compiler watches over it. It also helps the reader: whoever sees `const int seats`, knows at once that this value will still be the same a hundred lines further down.

Because it cannot be changed later, a `const` variable must get its value in the declaration.

`const` belongs to a small group of words that are added to a type and give it a further property. They are called **type qualifiers**. There are four of them in C: `const`, `volatile`, `restrict` and `_Atomic`. For now, you need only `const`. The other three have special purposes, which you cannot need yet. You will meet each one in its own place, and all of them together in [Part 13](13-23-all-types-and-specifiers.md).

**A good habit: write `const` whenever you know that a variable will not change.** It also works for values that are known only when the program runs, for example `const int days = days_in_month(month, year);`.

```quiz
Q: Which of these lines is an error?
- [ ] `const int n = read_number();` :: A `const` variable may get its value from a function. It only must not be changed afterwards.
- [x] `const int n = 5; n++;` :: Yes. `n++` stores a new value.
- [ ] `const int n = 5; int m = n + 1;` :: Here `n` is only read.
why: Reading is always allowed. After the declaration, writing is not.
```

## enum: names for whole numbers [Core]

The second way is for whole numbers only. After the word `enum` (short for "enumeration", a list), you write a pair of braces. In it stand names with their values, separated by commas, and at the end comes a semicolon. This can stand outside of all functions, so that all of them can use the names:

```c file=enum.c
#include <stdio.h>

enum { SEATS = 48, ROWS = 6, SEATS_PER_ROW = SEATS / ROWS };

int main(void)
{
    for (int row = 1; row <= ROWS; row++) {
        for (int seat = 1; seat <= SEATS_PER_ROW; seat++) {
            printf("o ");
        }
        printf("\n");
    }
    printf("%d seats\n", SEATS);
    return 0;
}
```

```output for=enum.c
o o o o o o o o
o o o o o o o o
o o o o o o o o
o o o o o o o o
o o o o o o o o
o o o o o o o o
48 seats
```

`SEATS` is not a variable. It has no place in memory, and it is no lvalue. It is only another way to write 48. The compiler knows its value already while it is compiling.

The values may be calculated, as in the third one, but only from other constants. If you leave out the values, the compiler counts by itself: the first name gets 0, the next one 1, the next one 2, and so on. That is handy for things that only have to be *different*:

```c file=levels.c
#include <stdio.h>

enum { LOW, MEDIUM, HIGH };

int main(void)
{
    int power = MEDIUM;

    switch (power) {
    case LOW:
        printf("saving energy\n");
        break;
    case MEDIUM:
        printf("normal\n");
        break;
    case HIGH:
        printf("full power\n");
        break;
    default:
        printf("unknown: %d\n", power);
        break;
    }
    return 0;
}
```

```output for=levels.c
normal
```

`case MEDIUM:` tells a reader much more than `case 1:`. (`enum` can do more than this. In [Part 8](08-04-enums-and-flags.md), you will make types of your own with it.)

By tradition, the names of constants consist of capital letters, with underscores between the words. Then everybody sees in the middle of the code: this is not a variable. A `const` *is* a variable, only one that does not change, so in this book its name keeps small letters.

## #define: text that is replaced [Core]

The third way is the oldest one, and you will see it in nearly every C program:

```c file=define.c
#include <stdio.h>

#define SEATS 48
#define TICKET_PRICE 9.50
#define CINEMA "Lumiere"

int main(void)
{
    printf("%s: %.2f\n", CINEMA, SEATS * TICKET_PRICE);
    return 0;
}
```

```output for=define.c
Lumiere: 456.00
```

You already know one kind of line that begins with `#`: `#include`. Such lines are not read by the compiler itself, but in a step that comes before it. This step is called the **preprocessor**. It works only on the *text* of your program. `#define SEATS 48` tells it: "From here on, replace the word `SEATS` by `48`, everywhere outside of quotes." (Only the whole word is replaced. `SEATS_PER_ROW` would stay as it is.)

```flow alt="You write SEATS times TICKET_PRICE. The preprocessor replaces the words by the text from the define lines: 48 times 9.50. The compiler sees only 48 times 9.50. It has never heard of SEATS."
You write: `SEATS * TICKET_PRICE` -> The preprocessor replaces the words, as in a text editor -> The compiler sees only: `48 * 9.50` -> The result: 456.00
```

A name that is defined like this is called a **macro**. Because it is only a replacement of text, it works for everything: whole numbers, `double`s, texts. But the preprocessor knows nothing about C. So you have to keep to two rules:

- There is **no `=`** and **no `;`** in the line. Whatever stands there becomes part of the replacement.
- A calculation needs **brackets around it**: `#define TOTAL (40 + 8)`. You will see why under "Mistakes everyone makes".

There is much more to macros. They are the topic of [Part 9](09-10-macros.md).

## Which one, when? [Core]

| | `const` variable | `enum` | `#define` |
|---|---|---|---|
| Kinds of values | all | whole numbers (`int`) | all |
| Has a type, follows the rules of scope | yes | yes | **no**, it is only text |
| May stand after `case` | **not in C17** | yes | yes |
| GDB, the tool for searching mistakes (Part 5), knows its name | yes | yes | often not |

Why may a `const` variable not stand after `case`? At some places, C needs a value that is known while the program is *compiled*. That is called a **constant expression**. You know one such place: the labels in a `switch`. And there, a `const` variable is not good enough:

```c file=case-const.c should-fail
#include <stdio.h>

int main(void)
{
    const int family = 4;
    int people = 4;

    switch (people) {
    case family:
        printf("family ticket\n");
        break;
    default:
        printf("single tickets\n");
        break;
    }
    return 0;
}
```

```output for=case-const.c tool=compiler
case-const.c: In function ‘main’:
case-const.c:9:5: error: case label does not reduce to an integer constant
    9 |     case family:
      |     ^~~~
```

In plain words, the message says: "what stands after `case` is not a constant whole number". This surprises many people. Is `family` not constant? For C, `const` means only "must not be changed". It does *not* mean "known in advance". `const int n = read_number();` is a `const` variable as well, and nobody knows its value before the program runs. So C17 has a simple rule: a variable is never a constant expression, whether it is `const` or not.

So this is a simple rule for choosing:

```flow alt="Is it a whole number that is fixed in the source code? Yes: enum. No: is it a value of some other type, or one that is known only when the program runs? Yes: const. No, for example a text: define."
Is it a whole number that you already know when you write the program? -yes-> `enum`
Is it a whole number that you already know when you write the program? -no-> Is it a number with a point, or a value that is known only when the program runs? -yes-> `const`
Is it a number with a point, or a value that is known only when the program runs? -no, it is a fixed text-> `#define`
```

So in the examples above, `const int seats = 48;` and `#define SEATS 48` were only there to show you how it is written. An `enum` would be the better choice for them, and a `const double` for the ticket price: it has a type, and it follows the rules of scope. In many existing programs, everything is done with `#define`. If you work on such a program, do it in the same way.

In C23, there is a fourth way that combines all advantages, `constexpr`. It is in [Part 13](13-19-c23-types.md).

## Magic numbers [Core]

A number in the code whose meaning one cannot see is called a **magic number**. Compare:

| With a magic number | With a name |
|---|---|
| `if (t > 86400)` | `if (seconds > SECONDS_PER_DAY)` |
| `price * 1.19` | `price * (1.0 + TAX_RATE)` |
| `case 27:` | `case KEY_ESCAPE:` (27 is the number of the Escape key) |

Not every number needs a name. In `total / 2` or `i = 0`, nothing is magic. A good test is this question: *could this number change one day, or would a reader ask where it comes from?* If yes, give it a name.

And names show relations. `SEATS_PER_ROW = SEATS / ROWS` says that the three belong together. If somebody changes `SEATS`, `SEATS_PER_ROW` changes by itself.

::: in-firmware The whole chip is full of constants
A program controls a chip by writing numbers to certain places, its *registers*. The maker of the chip supplies a file with thousands of `#define` lines: the place of each register, the meaning of each bit, the speed of the chip. Without them, a program would consist of numbers such as `0x40021018`, and nobody could read or check it.

And `const` saves memory there. A chip has two kinds of memory: a small one for variables, and a much larger one in which the program itself is stored, the *flash memory*. Data that is `const` can stay in the large one. If you forget the `const` for a thousand fixed numbers, they are copied into the small memory and can fill it completely. You will see how this works in [Part 16](16-09-linker-scripts.md).
:::

## Mistakes everyone makes [Core]

::: mistake A semicolon after #define
```c file=define-semicolon.c should-fail
#include <stdio.h>

#define SEATS 48;

int main(void)
{
    int free_seats = SEATS - 31;

    printf("%d\n", free_seats);
    if (free_seats < SEATS) {
        printf("something is sold\n");
    }
    return 0;
}
```

```output for=define-semicolon.c tool=compiler
define-semicolon.c: In function ‘main’:
define-semicolon.c:7:28: warning: statement with no effect [-Wunused-value]
    7 |     int free_seats = SEATS - 31;
      |                            ^
define-semicolon.c:3:17: error: expected ‘)’ before ‘;’ token
    3 | #define SEATS 48;
      |                 ^
define-semicolon.c:10:22: note: in expansion of macro ‘SEATS’
   10 |     if (free_seats < SEATS) {
      |                      ^~~~~
define-semicolon.c:10:8: note: to match this ‘(’
   10 |     if (free_seats < SEATS) {
      |        ^
```

**What you see:** strange messages in lines that look perfectly right.

**Why:** the `;` belongs to the replaced text. Line 7 becomes `int free_seats = 48; - 31;`. These are two statements: a declaration with a wrong value, and the lonely expression `- 31`, which has no effect. And line 10 becomes `if (free_seats < 48;) {`. For this one, GCC names line 3, because the wrong `;` stands there. The first `note` shows where the macro was used, and the second one, which opening bracket is still waiting for its partner.

**Fixed:** `#define SEATS 48`

**How to avoid it:** GCC shows you the replacement, with a `note` such as "in expansion of macro". If you read that word, look at the `#define` line first.
:::

::: mistake A calculation without brackets
```c file=define-brackets.c broken
#include <stdio.h>

#define SEATS 40 + 8

int main(void)
{
    printf("%d seats in two halls\n", 2 * SEATS);
    return 0;
}
```

```output for=define-brackets.c
88 seats in two halls
```

**What you see:** 88 in place of 96, and no warning.

**Why:** the text is replaced, not the value. The compiler sees `2 * 40 + 8`.

**Fixed:** `#define SEATS (40 + 8)`, or `enum { SEATS = 40 + 8 };`. With `enum`, the problem does not exist, because it is a real value.

**How to avoid it:** put brackets around every calculation in a `#define`.
:::

Some shorter ones:

- **`#define SEATS = 48`.** The `=` becomes part of the text, too. `x = SEATS;` becomes `x = = 48;`, and GCC reports an error in this line.
- **`const int n;` without a value.** It then has no value you may read, and because it is `const`, you cannot give it one later either.
- **Names that are only the number.** `#define FORTY_EIGHT 48` helps nobody. What will you do when it becomes 72?
- **Changing a `const` with a trick.** `scanf("%d", &seats)` also changes a variable. GCC warns if `seats` is `const`. If you do it all the same, the behaviour is undefined.

::: wondering
**Is a program with `const` faster?** Rarely. The compiler usually sees by itself that a variable does not change. `const` is for people.

**Where do I put the constants?** If only one function needs them, into this function. If several do, to the top of the file, below the `#include` lines. Constants are no danger there, because nobody can change them.

**Can I write `const` for parameters?** Yes, `int square(const int n)`. Then the function cannot change its own copy. It is rarely done, because it makes no difference for the caller. With pointers, it becomes very important, in [Part 6](06-05-const-correctness.md).
:::

::: tip Search before you replace
If you have to change a magic number in an old program, do not replace all of them at once. Look at each place, and give the number a name there. In the end, each name can be changed safely, in one single line.
:::

::: fun-fact When a parliament wanted to change a constant
The number pi is about 3.14159. You need it to calculate with circles. In 1897, a doctor in the US state of Indiana believed that he had found something new about the circle, and that all mathematicians were wrong. He wanted his discovery to become a law, and wrote a text for the parliament. He did not write directly what pi should be. But from his rules, one could calculate it, and one of the results was 3.2.

In the first of the two houses of the parliament, nobody understood the text, and all members voted for it. By chance, a professor of mathematics, Clarence Waldo, was in the building that day. He was horrified, and explained the matter to the members of the second house. They put the text aside, and it never became law.

Some constants cannot be changed, not even with a majority. In C, you would write `const double pi = 3.14159265358979;`.
:::

## Constant expressions in detail [Deeper]

These are the places at which C17 requires a constant expression for a whole number: `case` labels, the values in an `enum`, the condition of `_Static_assert`, and some sizes that you will meet with arrays in Part 5 and with bit-fields in Part 8.

`_Static_assert` is especially useful. It is an `assert` that is checked while the program is *compiled*. If the condition is false, there is no program:

```c file=static-assert.c
#include <limits.h>
#include <stdio.h>

enum { SEATS = 48, ROWS = 6 };

_Static_assert(SEATS % ROWS == 0, "all rows must have the same length");
_Static_assert(INT_MAX >= 1000000, "this program needs an int with more than 16 bits");

int main(void)
{
    printf("%d\n", SEATS / ROWS);
    return 0;
}
```

```output for=static-assert.c
8
```

This is the best way to write down assumptions about types and constants. The check costs nothing at run time, and it cannot be forgotten. (With the header `assert.h`, you may write `static_assert`.)

The first values of [global variables](04-03-scope-and-lifetime.md) must also be constant. For them, the rule is less strict: a `double` such as 9.5 is allowed as well.

## What GCC allows beyond that [Expert]

Global variables need a constant for their first value. If you write `const int a = 5;` and below it `int b = a;`, both outside of functions, then by the rules of C17, that is not allowed. GCC accepts it all the same, since version 8, and gives no warning. The standard permits a compiler to accept "other forms of constant expressions". Another compiler may refuse the same line.

C++ decided differently: there, a `const int` with a constant first value *is* a constant expression. A `case` with it is correct C++ and wrong C. This is one of the places where the two languages really differ.

A `const` variable may be placed by the compiler in a part of memory that the hardware protects against writing. If you then change it with a trick, the program is stopped with a segmentation fault. If the compiler has already used the value in calculations, nothing seems to happen at all, and the old value goes on being used in some places. Both are allowed, because the behaviour is undefined.

The constants of an `enum` have the type `int` in C17, and their values have to fit into it. In C23, they can be larger.

## Exercises [Core]

Save your answers in `my-work/04-11/`, and check them from there with
`python3 ../../tools/try.py 04-11 1`.

::: exercise 1 Predict, then change
Replace the macros on paper, exactly as text, before you calculate.

```c file=ex1-start.c
#include <stdio.h>

#define WIDTH 10
#define BORDER 2
#define INNER WIDTH - BORDER

int main(void)
{
    enum { DOUBLE_WIDTH = WIDTH * 2 };

    printf("%d\n", INNER);
    printf("%d\n", 3 * INNER);
    printf("%d\n", DOUBLE_WIDTH / 4);
    return 0;
}
```

```output for=ex1-start.c predict
8
28
5
```

Save it as `ex1.c`, and repair the one `#define` line so that the second number is 24. Then replace *all three* `#define`s by one `enum` at the top of the file. (`DOUBLE_WIDTH` may stay where it is.)

::: hint
What does the compiler see in the second `printf`?
:::

::: hint
In one `enum`, a later constant can use an earlier one.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

enum { WIDTH = 10, BORDER = 2, INNER = WIDTH - BORDER };

int main(void)
{
    enum { DOUBLE_WIDTH = WIDTH * 2 };

    printf("%d\n", INNER);
    printf("%d\n", 3 * INNER);
    printf("%d\n", DOUBLE_WIDTH / 4);
    return 0;
}
```

```output for=ex1.c
8
24
5
```
:::
:::

::: exercise 2 Complete the time table
Save this program as `ex2.c`. Complete the `enum`: add two more known numbers, the hours of a day and the days of a week. Then let the `enum` *calculate* the seconds of an hour, a day and a week from the others. In `main`, replace the three zeros after the texts by the right names. There must be no number in `main` except the 0 of `return`.

```c file=ex2-starter.c starter
#include <stdio.h>

enum {
    SECONDS_PER_MINUTE = 60,
    MINUTES_PER_HOUR = 60
};

int main(void)
{
    printf("an hour: %d s\n", 0);    /* ? */
    printf("a day: %d s\n", 0);      /* ? */
    printf("a week: %d s\n", 0);     /* ? */
    return 0;
}
```

::: hint
`SECONDS_PER_HOUR = SECONDS_PER_MINUTE * MINUTES_PER_HOUR`. What do you need for the day and the week?
:::

::: hint
A day has 24 hours. So the seconds of a day are the seconds of an hour times 24, and for the 24, there should be a name.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

enum {
    SECONDS_PER_MINUTE = 60,
    MINUTES_PER_HOUR = 60,
    HOURS_PER_DAY = 24,
    DAYS_PER_WEEK = 7,
    SECONDS_PER_HOUR = SECONDS_PER_MINUTE * MINUTES_PER_HOUR,
    SECONDS_PER_DAY = SECONDS_PER_HOUR * HOURS_PER_DAY,
    SECONDS_PER_WEEK = SECONDS_PER_DAY * DAYS_PER_WEEK
};

int main(void)
{
    printf("an hour: %d s\n", SECONDS_PER_HOUR);
    printf("a day: %d s\n", SECONDS_PER_DAY);
    printf("a week: %d s\n", SECONDS_PER_WEEK);
    return 0;
}
```

```output for=ex2.c
an hour: 3600 s
a day: 86400 s
a week: 604800 s
```
:::
:::

::: exercise 3 Repair the coffee machine
This program should print `strong: 28 g for 4 cups`. It has four mistakes that have to do with constants. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

#define CUPS = 4
#define NORMAL 6;
#define EXTRA 1

int main(void)
{
    const int strength = 1;
    const int grams;
    const int STRONG = 1;

    grams = CUPS * (NORMAL + EXTRA);

    switch (strength) {
    case STRONG:
        printf("strong: %d g for %d cups\n", grams, CUPS);
        break;
    default:
        printf("normal\n");
        break;
    }
    return 0;
}
```

::: hint
Two of the `#define` lines contain a sign that does not belong there.
:::

::: hint
When must a `const` variable get its value? And what may stand after `case`?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

#define CUPS 4
#define NORMAL 6
#define EXTRA 1

enum { STRONG = 1 };

int main(void)
{
    const int strength = 1;
    const int grams = CUPS * (NORMAL + EXTRA);

    switch (strength) {
    case STRONG:
        printf("strong: %d g for %d cups\n", grams, CUPS);
        break;
    default:
        printf("normal\n");
        break;
    }
    return 0;
}
```

```output for=ex3.c
strong: 28 g for 4 cups
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` for the cinema. It asks how many tickets are wanted and prints the price. All fixed numbers have names, and there is no other number in the functions except 0 and 1:

- The hall has 48 seats, and 31 of them are sold.
- A ticket costs 9.50. From 10 tickets on, there is a discount of 20 per cent on all of them.

```
Tickets: 12
12 tickets: 91.20
```

If more tickets are wanted than there are seats left, print `Only 17 seats left.` and return 0. For a wrong input or less than 1, return 1 without a message.

::: hint
Which values are whole numbers, and which ones are `double`? Which kind of constant fits for each?
:::

::: hint
Write a function `double price_for(int tickets)`. The discount can be written as `1.0 - DISCOUNT`.
:::

::: solution
```c file=ex4.c input="12\n"
#include <stdio.h>

enum { SEATS = 48, SOLD = 31, FREE_SEATS = SEATS - SOLD, GROUP_SIZE = 10 };

const double ticket_price = 9.50;
const double group_discount = 0.20;

double price_for(int tickets)
{
    double price = tickets * ticket_price;

    if (tickets >= GROUP_SIZE) {
        price *= 1.0 - group_discount;
    }
    return price;
}

int main(void)
{
    int tickets = 0;

    printf("Tickets: ");
    if (scanf("%d", &tickets) != 1 || tickets < 1) {
        return 1;
    }
    if (tickets > FREE_SEATS) {
        printf("Only %d seats left.\n", FREE_SEATS);
        return 0;
    }
    printf("%d tickets: %.2f\n", tickets, price_for(tickets));
    return 0;
}
```

```output for=ex4.c
Tickets: 12
12 tickets: 91.20
```

```output for=ex4.c input="9\n"
Tickets: 9
9 tickets: 85.50
```

```output for=ex4.c input="18\n"
Tickets: 18
Only 17 seats left.
```
:::
:::

::: challenge 5 Clean up a program full of magic
This program works. Rewrite it as `ex5.c`, so that a stranger can understand it. Use constants, good names and functions from [the beginning of this part](04-01-writing-functions.md). The output must stay the same.

```c file=magic.c
#include <stdio.h>

int main(void)
{
    for (int i = 0; i < 4; i++) {
        int t = 34 + i * 2;
        if (t >= 41) {
            printf("%d: 3\n", t);
        } else if (t >= 38) {
            printf("%d: 2\n", t);
        } else if (t >= 36) {
            printf("%d: 1\n", t);
        } else {
            printf("%d: 0\n", t);
        }
    }
    return 0;
}
```

```output for=magic.c
34: 0
36: 1
38: 2
40: 2
```

It belongs to a fever thermometer. The levels are: 0 too cold, 1 normal, 2 fever, 3 high fever.

::: hint
There are two groups of constants: the limits, and the levels. For the levels, `enum` can count by itself.
:::

::: hint
A function `int fever_level(int temperature)` hands back the level. The loop then needs only the first temperature, the last one and the step.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

enum { TOO_COLD, NORMAL, FEVER, HIGH_FEVER };

enum { NORMAL_FROM = 36, FEVER_FROM = 38, HIGH_FEVER_FROM = 41 };

enum { FIRST = 34, LAST = 40, STEP = 2 };

int fever_level(int temperature)
{
    if (temperature >= HIGH_FEVER_FROM) {
        return HIGH_FEVER;
    }
    if (temperature >= FEVER_FROM) {
        return FEVER;
    }
    if (temperature >= NORMAL_FROM) {
        return NORMAL;
    }
    return TOO_COLD;
}

int main(void)
{
    for (int temperature = FIRST; temperature <= LAST; temperature += STEP) {
        printf("%d: %d\n", temperature, fever_level(temperature));
    }
    return 0;
}
```

```output for=ex5.c
34: 0
36: 1
38: 2
40: 2
```
:::
:::

## Quiz [Core]

```quiz
Q: What is an lvalue?
- [x] An expression that stands for a place in memory :: Yes. Only into a place can something be stored.
- [ ] A value that is on the left side at the moment :: Also on the right side, a variable is an lvalue. It is about what the expression *is*.
- [ ] A large value :: The "l" has nothing to do with size.
why: Places on the one side, and mere values on the other.

Q: `#define LIMIT 10 + 5` and then `LIMIT * 2`. What is the value?
- [ ] 30 :: That would be right with brackets, `(10 + 5)`.
- [ ] An error :: `10 + 5 * 2` is correct C.
- [x] 20 :: Yes. The text becomes `10 + 5 * 2`.
why: The preprocessor replaces text. It knows nothing about values.

Q: Why does C17 not accept a `const int` variable in a `case` label?
- [ ] Because it is slower :: Speed is not the reason.
- [x] `const` only means "must not be changed", not "known during the translation" :: Yes. Use an `enum` constant.
- [ ] Because `switch` works only with `char` :: It works with all whole numbers.
why: The compiler needs the value while it translates.

Q: A fixed number of rows, 6, is used in several functions. What is the best choice in C17?
- [ ] A global variable `int rows = 6;` :: Then every function could change it.
- [x] `enum { ROWS = 6 };` :: Yes. It has a type and a scope, and it is a real constant.
- [ ] Writing 6 everywhere, with a comment :: The next change will miss one of the places.
why: For whole numbers, `enum` has all the advantages.
```

## Summary [Core]

::: summary
- An lvalue is a place in memory. Only a place can stand on the left of `=`, or after `&`.
- `const` protects a variable against changes. It is not a constant expression in C17.
- `enum` gives whole numbers a name, and these are real constants.
- `#define` replaces text before the compiler sees it. No `=`, no `;`, and brackets around calculations.
- Give a name to every number whose meaning is not obvious.

| To do this | Write this |
|---|---|
| a variable that does not change | `const double tax_rate = 0.19;` |
| a whole number constant | `enum { SEATS = 48 };` |
| names that are only different | `enum { LOW, MEDIUM, HIGH };` |
| a macro | `#define SEATS 48` |
| a macro with a calculation | `#define SEATS (40 + 8)` |
| a check while compiling | `_Static_assert(SEATS % ROWS == 0, "text");` |
:::

Numbers have names now. In the next chapter, you go in the opposite direction, as far down as possible: to the single bits of a number, and to the operators that can switch each of them on and off.
