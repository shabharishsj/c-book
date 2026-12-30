# Choosing with switch

On 15 January 1990, about half of all long-distance telephone calls in the network of the American company AT&T failed, for nine hours. More than a hundred large computers connected the calls in this network, and all of them ran the same program. This is what happened:

```flow alt="One computer had a small problem and started again. When it was back, it sent a message to its neighbours: I am back. Because of a mistake in the program, this message made the neighbours start again. When they were back, they sent the same message to their neighbours."
One computer had a small problem and started again -> It sent the message "I am back" to its neighbours -> A mistake in the program: the message made the neighbours start again, too -> When they were back, they sent the message to their neighbours -> One computer after the other started again, over and over [bad]
```

The program was written in C. According to the reports that were published later, the mistake was a single `break` in a `switch`. It ended more than the programmer had in mind.

`switch` is a useful statement, and it is not difficult. But it has one habit that you must know. This chapter shows you both.

::: goals
- Choose one of many cases by the value of a single variable
- Know exactly what `break` does, and what happens without it
- Let several values share one case
- Decide when `switch` is better than `if`, and when it is not
:::

## One value, many cases [Core]

Many programs show a menu, and the user chooses with a letter. You could write a chain of `else if`. With `switch`, it looks like this:

```c file=menu.c input="o\n"
#include <stdio.h>

int main(void)
{
    char choice = '?';

    printf("(o)pen, (c)lose, (q)uit: ");
    if (scanf(" %c", &choice) != 1) {
        return 1;
    }

    switch (choice) {
    case 'o':
        printf("The door opens.\n");
        break;
    case 'c':
        printf("The door closes.\n");
        break;
    case 'q':
        printf("Goodbye.\n");
        break;
    default:
        printf("I do not know that.\n");
        break;
    }

    printf("Done.\n");
    return 0;
}
```

```output for=menu.c
(o)pen, (c)lose, (q)uit: o
The door opens.
Done.
```

```output for=menu.c input="x\n"
(o)pen, (c)lose, (q)uit: x
I do not know that.
Done.
```

Go through it piece by piece:

| Piece | Meaning |
|---|---|
| `switch (choice)` | look at the value of `choice` |
| `case 'o':` | if it is `'o'`, begin here. Note the colon, `:`, at the end |
| `break;` | leave the `switch`, and go on after its closing brace |
| `default:` | begin here if none of the cases fits |

`default` does the same job as the last `else`. You do not have to write it, but you should. It catches everything that you did not think of.

Notice the layout: the `case` lines stand directly below `switch`, and the statements move four spaces to the right. Some projects also indent the `case` lines.

::: mental-model A lift with labelled floors
Think of the page as a tall building. The first `case` is the top floor, and each further one is a floor below it. `switch` is the lift. The value tells it on which floor to stop, and there you get out. From then on, you walk *down the stairs*, floor by floor, past everything that comes. `break` is the door to the street. If there is no door on a floor, you go on
to the next one.

**Where this breaks down:** in a real building, you would notice that you have come to another floor, and you would stop. The program does not look at the `case` lines on its way down. It walks past them.
:::

## Without break, it goes on [Core]

This is the habit that surprises everybody. `case 1:` and `default:` are only **labels**: they mark a place in the code to which the program can jump. A label says where to *begin*, and not where to end. Here somebody forgot a `break`:

```c file=forgot-break.c broken
#include <stdio.h>

int main(void)
{
    int floor = 1;

    switch (floor) {
    case 1:
        printf("Shoes\n");
    case 2:
        printf("Toys\n");
        break;
    case 3:
        printf("Books\n");
        break;
    default:
        printf("No such floor\n");
        break;
    }
    return 0;
}
```

```output for=forgot-break.c
Shoes
Toys
```

This is the way of the program:

```flow alt="floor is 1, so the program jumps to case 1. It prints Shoes. There is no break, so it goes on into case 2 and prints Toys. There it finds a break and leaves the switch."
`floor` is 1: jump to `case 1` -> Print "Shoes" -> No `break` here: go on into `case 2` -> Print "Toys" -> `break`: leave the `switch`
```

It goes into `case 2`, although `floor` is not 2. This is called **fall-through**.

GCC knows how often this happens by mistake, and `-Wextra` includes a warning for it:

```output for=forgot-break.c tool=compiler
forgot-break.c: In function ‘main’:
forgot-break.c:9:9: warning: this statement may fall through [-Wimplicit-fallthrough=]
    9 |         printf("Shoes\n");
      |         ^~~~~~~~~~~~~~~~~
forgot-break.c:10:5: note: here
   10 |     case 2:
      |     ^~~~
```

"This statement may fall through" points to the last statement before the place where the `break` is missing. The `note` shows where the program goes on.

### Fall-through on purpose

Sometimes several values should do the same. Then you put their labels directly below each other:

```c file=days.c
#include <stdio.h>

int main(void)
{
    int month = 4;
    int days = 0;

    switch (month) {
    case 4:
    case 6:
    case 9:
    case 11:
        days = 30;
        break;
    case 2:
        days = 28;    // or 29 in a leap year
        break;
    default:
        days = 31;
        break;
    }

    printf("%d days\n", days);
    return 0;
}
```

```output for=days.c
30 days
```

For April, the program begins at `case 4`, walks past the next three labels, and arrives at `days = 30;`. Here GCC gives no warning, because there are no statements between the labels. This is normal and good style.

```quiz
Q: `int n = 2; switch (n) { case 1: printf("A"); case 2: printf("B"); case 3: printf("C"); break; default: printf("D"); }` What is printed?
- [x] `BC` :: Yes. It begins at `case 2`, falls into `case 3`, and leaves at the `break`.
- [ ] `B` :: There is no `break` after `B`, so the program goes on.
- [ ] `ABC` :: The program begins at the case that fits, not at the first one.
why: Find the label that fits, and then read down until the first `break`.
```

## What may stand after case [Core]

`switch` is not as free as `if`. There are three limits:

1. **The value must be a whole number.** `int` and `char` work, and `double` does not. A text does not work either.
2. **After `case`, there must be a constant**: something that the compiler can work out while it translates, such as `4`, `'q'` or `2 + 3`. A variable is not allowed, not even if its value never changes. (In the programs of others, you will see names in capital letters there, such as `case START:`. They are names for constants, and you will make some yourself in Part 4.)
3. **Each value may appear only once.**

And there is one thing that `switch` cannot do at all: ask for a range. There is no "case less than 10".

So how do you choose between the two?

| Situation | Better |
|---|---|
| one variable, compared with single values | `switch` |
| ranges, such as `points >= 90` | `if` |
| several variables, or conditions with `&&` | `if` |
| only two cases | `if` |
| a `double` or a text | `if` |

```flow alt="Do you compare one whole number with single, fixed values? No: use if. Yes: are there three or more cases? No: use if. Yes: use switch."
Do you compare one whole number with single, fixed values? -no-> `if`
Do you compare one whole number with single, fixed values? -yes-> Three or more cases? -no-> `if`
Three or more cases? -yes-> `switch`
```

If both are possible, take the one that is easier to read. A `switch` tells the reader at once: "Here, everything depends on this one value."

::: bug-story What the break ended
Back to the telephone network. This is the part of the program that dealt with a message from a neighbour. The original code was not published. According to the descriptions, it had roughly this form. (The names are invented.)

```c
switch (message) {
case FROM_NEIGHBOUR:
    if (there_is_room_for_the_message) {
        /* store the message */
    } else {
        break;
    }
    /* important work that is always needed */
    break;
}
```

The programmer seems to have thought that the `break` would end the *`if`*, and that the program would go on with the important work. But a `break` knows nothing about `if`. It ends the nearest `switch` (or, as you will soon see, the
nearest loop). So the program jumped to the end of the whole `switch`:

| | The programmer wanted | What really happened |
|---|---|---|
| there is no room | leave the `if`, then do the important work | leave the `switch`, and leave out the important work |

Because the important work was missing, some data in the computer was wrong. The computer noticed that and started again, to repair itself. Then it sent its message "I am back", and the same thing happened in the next one.

The code had been checked and tested before. But there was usually room for a message. It was missing only if a second message arrived very soon after the first one, while the computer was still busy with that. In the tests, this had not happened. So remember what a `break` does, and draw the way of the program on paper when `switch` and `if` are mixed.
:::

## Mistakes everyone makes [Core]

::: mistake Quotes forgotten in a menu
```c file=digit-case.c broken input="1\n"
#include <stdio.h>

int main(void)
{
    char choice = '?';

    printf("1 = tea, 2 = coffee: ");
    if (scanf(" %c", &choice) != 1) {
        return 1;
    }

    switch (choice) {
    case 1:
        printf("Tea\n");
        break;
    case 2:
        printf("Coffee\n");
        break;
    default:
        printf("Unknown\n");
        break;
    }
    return 0;
}
```

```output for=digit-case.c
1 = tea, 2 = coffee: 1
Unknown
```

**What you see:** the user types 1, and the program does not know it. There is no warning.

**Why:** `choice` holds the *character* `'1'`, which has the number 49. `case 1` asks for the number 1.

**Fixed:** `case '1':`, or read an `int` with `%d` instead.

**How to avoid it:** the variable and the cases must be of the same kind. A `char` needs quotes in every `case`.
:::

::: mistake A statement in front of the first case
```c file=before-case.c broken
#include <stdio.h>

int main(void)
{
    int floor = 1;

    switch (floor) {
        printf("You are on this floor:\n");
    case 1:
        printf("Shoes\n");
        break;
    default:
        printf("Unknown\n");
        break;
    }
    return 0;
}
```

```output for=before-case.c
Shoes
```

```output for=before-case.c tool=compiler
before-case.c: In function ‘main’:
before-case.c:8:9: warning: statement will never be executed [-Wswitch-unreachable]
    8 |         printf("You are on this floor:\n");
      |         ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
```

**What you see:** the first line is never printed.

**Why:** the program jumps from `switch` directly to the label that fits. Nothing in front of the first label ever runs.

**Fixed:** put the statement in front of the `switch`.

**How to avoid it:** between `switch (...) {` and the first `case`, there is nothing.
:::

Some shorter ones:

- **A semicolon after `case 1`.** It must be a colon. GCC reports `expected ‘:’`.
- **`case 1, 2, 3:`.** This does not exist. Write three labels.
- **`case x > 5:`.** GCC reports an error, because `x` is a variable, and only constants are allowed. A `switch` cannot ask "is it larger than 5?" Use `if`.
- **The same value twice.** GCC reports `duplicate case value`. This often happens when you copy a case and forget to change the number.
- **A misspelt `default`**, such as `defualt:`. In C, you may write a label with any name of your own in front of a statement. (You will see what for in [03-08](03-08-loops-you-can-trust.md).) So it compiles, but no value ever leads there. With `-Wall`, GCC warns: `label defined but not used`.

::: wondering
**Does the order of the cases matter?** Only if one falls into the next. Otherwise the program jumps directly to the right one. Choose an order that is easy to read, and put `default` at the end.

**Do I need a `break` in the last case?** No, because the `switch` ends there anyway. Write it all the same. If somebody adds a case below it later, nothing goes wrong.

**Is `switch` faster than `if`?** With many cases, sometimes. The compiler can build a table and jump directly to the right place. For your programs, it makes no difference. Decide by readability.
:::

::: tip Let `default` speak
If you believe that `default` can never be reached, let it print a message, such as `"unexpected value: %d"`. If it ever appears, you have found a mistake that would otherwise have stayed hidden.
:::

::: in-firmware The heart of many devices
A washing machine is always in one state: waiting, filling, washing, spinning. A `switch` with one case for each state is a very common way to write such a device in C. The program does the same thing again and again: it looks at the state, does the work for it, and decides whether to go on to the next state. (How a program repeats something is the topic of the next chapter.) This is called a *state machine*, and
[Part 18](18-06-state-machines.md) is about it. The thermostat that you will build at the end of this part will become one later, too.
:::

## Fall-through that is really wanted [Deeper]

Rarely, one case should do its own work and then *also* that of the next one. Then you need a fall-through with statements in between. To show that it is not a mistake, write the comment `/* fall through */`, and GCC is silent. It must contain these two words:

```c file=on-purpose.c
#include <stdio.h>

int main(void)
{
    int level = 2;

    switch (level) {
    case 3:
        printf("all details\n");
        /* fall through */
    case 2:
        printf("warnings\n");
        /* fall through */
    case 1:
        printf("errors\n");
        break;
    default:
        printf("nothing\n");
        break;
    }
    return 0;
}
```

```output for=on-purpose.c
warnings
errors
```

It is one of the few places where GCC reads a comment. C23 has a cleaner way, `[[fallthrough]];`, which you will see in [Part 13](13-20-c23-attributes-and-preprocessor.md).

## Declaring a variable in a case [Deeper]

In C17, a `case` label must be followed by a *statement*, and a declaration is not a statement. So this is not allowed:

```c
case 1:
    int price = 5;    /* not in C17 */
```

Put a block after the label. Then the variable belongs only to this case:

```c file=case-block.c
#include <stdio.h>

int main(void)
{
    int product = 1;

    switch (product) {
    case 1: {
        int price = 5;
        printf("tea: %d\n", price);
        break;
    }
    default:
        printf("unknown\n");
        break;
    }
    return 0;
}
```

```output for=case-block.c
tea: 5
```

C23 allows the declaration directly after the label. But even then, the block is a good idea. Without it, the variable would also exist in the cases below. If the program jumped directly to one of those, the line `int price = 5;` would never run. There would be memory for `price`, but nobody would have put a value into it.

## What a case label really is [Expert]

A `case` is a label for a jump, and nothing more. The body of a `switch` does not even have to be a block with a neat list of cases. The labels may stand inside of other statements in there. There is a famous piece of code that uses this, Duff's device. You will find it in [the last chapter of this part](03-08-loops-you-can-trust.md).

A `char` after `switch` is turned into an `int` before it is compared. This is a part of the *integer promotions*, a rule that you will learn in [Part 4](04-08-integer-conversions.md). GCC also knows `case 1 ... 9:` for a range. It is an extension, so `-Wpedantic` warns about it.

If the variable is of an enumeration type, which you will meet in [Part 8](08-04-enums-and-flags.md), GCC warns you, with `-Wall`, if you forgot one of the possible values. But it does so only if there is no `default`, because `default` catches the forgotten value. For that reason, some projects leave out `default` in this special case.

## Exercises [Core]

Save your answers in `my-work/03-04/`, and check them from there with
`python3 ../../tools/try.py 03-04 1`.

::: exercise 1 Predict, then change
Follow the way of the program with your finger. What does it print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int stars = 3;

    switch (stars) {
    case 5:
    case 4:
        printf("very good\n");
        break;
    case 3:
        printf("good\n");
        break;
    case 2:
    case 1:
        printf("not good\n");
        break;
    default:
        printf("no stars\n");
        break;
    }
    printf("stars: %d\n", stars);
    return 0;
}
```

```output for=ex1-start.c predict
good
stars: 3
```

Now change it: save it as `ex1.c`, and let it read the number with `Stars: ` as the question, as in [the last chapter](03-03-reading-input-with-scanf.md). If the user types something that is not a number, it returns 1 without a message. The rest stays as it is.

::: hint
You need a `printf` for the question and a checked `scanf`. Where do they have to stand?
:::

::: hint
Between the declaration and the `switch`.
:::

::: solution
```c file=ex1.c input="4\n"
#include <stdio.h>

int main(void)
{
    int stars = 0;

    printf("Stars: ");
    if (scanf("%d", &stars) != 1) {
        return 1;
    }

    switch (stars) {
    case 5:
    case 4:
        printf("very good\n");
        break;
    case 3:
        printf("good\n");
        break;
    case 2:
    case 1:
        printf("not good\n");
        break;
    default:
        printf("no stars\n");
        break;
    }
    printf("stars: %d\n", stars);
    return 0;
}
```

```output for=ex1.c
Stars: 4
very good
stars: 4
```

```output for=ex1.c input="9\n"
Stars: 9
no stars
stars: 9
```
:::
:::

::: exercise 2 Complete the traffic light
The program reads a letter, `r`, `y` or `g`, small or capital, and says what to do. Only red is done. Save it as `ex2.c` and complete it: yellow gives `Get ready.`, green gives `Go.`, and everything else gives `The light is broken. Be careful.`

```c file=ex2-starter.c starter input="G\n"
#include <stdio.h>

int main(void)
{
    char light = '?';

    printf("Light (r/y/g): ");
    if (scanf(" %c", &light) != 1) {
        return 1;
    }

    switch (light) {
    case 'r':
    case 'R':
        printf("Stop.\n");
        break;
    }
    return 0;
}
```

::: hint
Copy the block for red twice, and change the letters and the text.
:::

::: hint
"Everything else" has a label of its own.
:::

::: solution
```c file=ex2.c input="G\n"
#include <stdio.h>

int main(void)
{
    char light = '?';

    printf("Light (r/y/g): ");
    if (scanf(" %c", &light) != 1) {
        return 1;
    }

    switch (light) {
    case 'r':
    case 'R':
        printf("Stop.\n");
        break;
    case 'y':
    case 'Y':
        printf("Get ready.\n");
        break;
    case 'g':
    case 'G':
        printf("Go.\n");
        break;
    default:
        printf("The light is broken. Be careful.\n");
        break;
    }
    return 0;
}
```

```output for=ex2.c
Light (r/y/g): G
Go.
```

```output for=ex2.c input="y\n"
Light (r/y/g): y
Get ready.
```

```output for=ex2.c input="b\n"
Light (r/y/g): b
The light is broken. Be careful.
```
:::
:::

::: exercise 3 Repair the ticket machine
Children (`c`) pay 5, students (`s`) pay 8, and adults (`a`) pay 12. For an unknown letter, the program prints `Unknown.`, and after that a price of 0. The program has four mistakes. GCC does not show all of them at once: repair the first one, and compile again. Save it as `ex3.c`.

```c file=ex3-starter.c starter input="c\n"
#include <stdio.h>

int main(void)
{
    char group = '?';
    int price = 0;

    printf("Group (c/s/a): ");
    if (scanf(" %c", &group) != 1) {
        return 1;
    }

    switch (group) {
    case 'c';
        price = 5;
    case 's':
        price = 8;
        break;
    case "a":
        price = 12;
        break;
    defualt:
        printf("Unknown.\n");
        break;
    }

    printf("Price: %d\n", price);
    return 0;
}
```

::: hint
Two of the mistakes are in the sign after a label and in the kind of quotes.
:::

::: hint
When it compiles, read the warnings: one label is not used, and one case falls through.
:::

::: solution
```c file=ex3.c input="c\n"
#include <stdio.h>

int main(void)
{
    char group = '?';
    int price = 0;

    printf("Group (c/s/a): ");
    if (scanf(" %c", &group) != 1) {
        return 1;
    }

    switch (group) {
    case 'c':
        price = 5;
        break;
    case 's':
        price = 8;
        break;
    case 'a':
        price = 12;
        break;
    default:
        printf("Unknown.\n");
        break;
    }

    printf("Price: %d\n", price);
    return 0;
}
```

```output for=ex3.c
Group (c/s/a): c
Price: 5
```

```output for=ex3.c input="a\n"
Group (c/s/a): a
Price: 12
```

```output for=ex3.c input="z\n"
Group (c/s/a): z
Unknown.
Price: 0
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads a number from 1 to 7 and prints whether this day of the week is a working day or belongs to the weekend. 1 is Monday. Use a `switch` in which several labels share one text, so that `working day` and `weekend` each stand in the program only once.

```
Day (1-7): 6
weekend
```

For 1 to 5, it prints `working day`. For any other number, it prints `There is no such day.` and returns 1. If the input is not a number, it does the same. (For this text, you need a second `printf`, after the check of `scanf`.)

::: hint
Which days share the same text? Put their labels below each other.
:::

::: hint
In the `default` case, you can write `return 1;`. It ends `main`, so no `break` is needed after it.
:::

::: solution
```c file=ex4.c input="6\n"
#include <stdio.h>

int main(void)
{
    int day = 0;

    printf("Day (1-7): ");
    if (scanf("%d", &day) != 1) {
        printf("There is no such day.\n");
        return 1;
    }

    switch (day) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        printf("working day\n");
        break;
    case 6:
    case 7:
        printf("weekend\n");
        break;
    default:
        printf("There is no such day.\n");
        return 1;
    }
    return 0;
}
```

```output for=ex4.c
Day (1-7): 6
weekend
```

```output for=ex4.c input="3\n"
Day (1-7): 3
working day
```

```output for=ex4.c input="8\n" exit=1
Day (1-7): 8
There is no such day.
```

```output for=ex4.c input="Monday\n" exit=1
Day (1-7): Monday
There is no such day.
```
:::
:::

::: challenge 5 The calculator with a menu
In the last exercise of [the last chapter](03-03-reading-input-with-scanf.md), you wrote a calculator that reads a number, a sign such as `+`, and another number. Write it again with a `switch`, for the signs `+`, `-`, `*` and `/`. This time it works with `double`, and it has one more sign: `%` gives the remainder, but only for whole numbers. To find out whether both numbers are whole, compare each with its value
after a [cast to `int`](02-05-numbers-with-a-decimal-point.md).

```
Calculation: 7.5 / 2
= 3.75
```

Print results with two digits after the point. For a division by zero, also with `%`, print `Division by zero.` For `7.5 % 2`, print `Whole numbers only.` (For `7.5 % 0`, print this message, too, and not the one about zero. So test for whole numbers first.) For anything else that is wrong, print `I do not understand.` In all these cases, return 1. You may assume that the numbers are small enough for an `int`.

::: hint
`x == (int)x` is true if `x` is a whole number.
:::

::: hint
In the cases for `/` and `%`, begin with `if`s that end the program with `return 1;`. After them, you can calculate safely.
:::

::: solution
```c file=ex5.c input="7.5 / 2\n"
#include <stdio.h>

int main(void)
{
    double a = 0.0;
    double b = 0.0;
    char sign = '?';
    double result = 0.0;

    printf("Calculation: ");
    if (scanf("%lf %c %lf", &a, &sign, &b) != 3) {
        printf("I do not understand.\n");
        return 1;
    }

    switch (sign) {
    case '+':
        result = a + b;
        break;
    case '-':
        result = a - b;
        break;
    case '*':
        result = a * b;
        break;
    case '/':
        if (b == 0.0) {
            printf("Division by zero.\n");
            return 1;
        }
        result = a / b;
        break;
    case '%':
        if (a != (int)a || b != (int)b) {
            printf("Whole numbers only.\n");
            return 1;
        }
        if (b == 0.0) {
            printf("Division by zero.\n");
            return 1;
        }
        result = (int)a % (int)b;
        break;
    default:
        printf("I do not understand.\n");
        return 1;
    }

    printf("= %.2f\n", result);
    return 0;
}
```

```output for=ex5.c
Calculation: 7.5 / 2
= 3.75
```

```output for=ex5.c input="17 % 5\n"
Calculation: 17 % 5
= 2.00
```

```output for=ex5.c input="7.5 % 2\n" exit=1
Calculation: 7.5 % 2
Whole numbers only.
```

```output for=ex5.c input="1 / 0\n" exit=1
Calculation: 1 / 0
Division by zero.
```

```output for=ex5.c input="2 ^ 3\n" exit=1
Calculation: 2 ^ 3
I do not understand.
```

You may have been surprised by `a != (int)a`. In Part 2, you learned not to compare `double`s with `==`. Here it is fine, because nothing was calculated. The question is exactly "is there anything after the point?"
:::
:::

## Quiz [Core]

```quiz
Q: What does `break` do in a `switch`?
- [x] It leaves the `switch`, and the program goes on after its closing brace :: Yes.
- [ ] It ends the program :: That is what `return` does in `main`.
- [ ] It jumps to the next `case` :: That is what happens *without* a `break`, more or less.
why: `break` ends the nearest `switch` around it. An `if` in between does not count.

Q: When does the code after `default:` run?
- [ ] Always, at the end :: Only if the program jumps there or falls into it.
- [ ] When there is an error :: `default` is a normal label.
- [x] When no `case` fits :: Yes. (Or when the case above it falls through.)
why: It is the `else` of the `switch`.

Q: Which of these is better written with `if`?
- [ ] A menu with six letters :: One value, six fixed cases: that is made for `switch`.
- [ ] The number of days in a month :: That works well with `switch`.
- [x] A discount that depends on whether the price is above 100 :: Yes. A `case` cannot ask for a range.
why: `switch` compares with single constants only.

Q: `char c = '2'; switch (c) { case 2: printf("two"); break; default: printf("other"); }` What is printed?
- [ ] `two` :: `'2'` is the character, with the number 50.
- [ ] An error :: Both are whole numbers, so it compiles.
- [x] `other` :: Yes. `case '2':` would fit.
why: The digit and the number are different values.
```

## Summary [Core]

::: summary
- `switch` compares one whole number with fixed constants and jumps to the label that fits.
- Without `break`, the program goes on into the next case. GCC warns you about that.
- Several labels below each other share the same statements.
- `default` catches everything else. Always write it.
- For ranges, `double`s and conditions with several variables, use `if`.

| To do this | Write this |
|---|---|
| begin | `switch (choice) {` |
| one case | `case 'o':` ... `break;` |
| two values, one case | `case 'o':` `case 'O':` |
| everything else | `default:` ... `break;` |
| a variable only for this case | `case 1: { int x = 0; ... break; }` |
:::

Your programs can decide in every way you need now. But after one answer, they are finished. A real menu comes back and asks again. For that, a program has to repeat itself, and this is the next big step.
