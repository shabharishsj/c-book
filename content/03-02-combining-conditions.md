# Combining conditions

A leap year has a 29 February. Was 1900 a leap year? Many people say yes, because 1900 can be divided by 4. The program Excel, which millions of people use for tables with numbers, thinks so, too: it accepts the date 29 February 1900. But this day never existed. (Why Microsoft has not repaired this mistake in Excel is told further down.)

The full rule has three parts. "Can be divided" means here: without a remainder.

```flow alt="Can the year be divided by 4? No: not a leap year. Yes: can it be divided by 100? No: a leap year. Yes: can it be divided by 400? Yes: a leap year. No: not a leap year."
Can the year be divided by 4? -no-> Not a leap year, such as 2026
Can the year be divided by 4? -yes-> Can it be divided by 100? -no-> A leap year, such as 2024
Can it be divided by 100? -yes-> Can it be divided by 400? -yes-> A leap year, such as 2000
Can it be divided by 400? -no-> Not a leap year, such as 1900
```

One simple comparison is not enough for that. You need a way to join several of them, and at the end of this chapter, you will put the whole rule into one line.

::: goals
- Join conditions with "and", "or" and "not"
- Protect a division or another risky step with a condition in front of it
- Turn a complicated condition into its opposite without mistakes
- Choose between two values in a single expression
:::

## And, or, not [Core]

C has three **logical operators**. They work with true and false:

| Operator | Read it as | True when |
|---|---|---|
| `a && b` | a *and* b | both are true |
| `a \|\| b` | a *or* b | at least one is true |
| `!a` | *not* a | `a` is false |

```c file=logic.c
#include <stdio.h>

int main(void)
{
    int temperature = 17;
    int window_open = 1;

    if (temperature < 20 && window_open == 0) {
        printf("Heating on.\n");
    }
    if (temperature < 20 && window_open == 1) {
        printf("Close the window first!\n");
    }
    if (temperature < 5 || temperature > 40) {
        printf("The sensor may be broken.\n");
    }
    return 0;
}
```

```output for=logic.c
Close the window first!
```

Both parts of the first condition have to be true, but the window is open. So the block is skipped. The second one fits. The third asks for "or": 17 is neither below 5 nor above 40.

Here are all the cases:

| `a` | `b` | `a && b` | `a \|\| b` | `!a` |
|---|---|---|---|---|
| 0 | 0 | 0 | 0 | 1 |
| 0 | 1 | 0 | 1 | 1 |
| 1 | 0 | 0 | 1 | 0 |
| 1 | 1 | 1 | 1 | 0 |

Look at the last line for `||`. "Or" in C means "one of them, or both". In daily life, "tea or coffee?" usually means only one. C never means it that way.

The sign `|` is on your keyboard, often near the Enter key or together with `<`. You need two of them, and two `&` as well. A single `&` or `|` also exists in C, but it does something else.

### Between two limits

In [the chapter on comparing](02-07-true-false-and-comparing.md), you saw that `1 < x < 10` does not do what it seems to do. With `&&`, you can now ask whether a value lies between two limits:

```c file=between.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int mark = 50;
    char letter = 'q';

    bool valid = mark >= 0 && mark <= 100;
    bool small_letter = letter >= 'a' && letter <= 'z';

    printf("%d %d\n", valid, small_letter);
    return 0;
}
```

```output for=between.c
1 1
```

You have to name the variable twice. "`mark` is at least 0 and at most 100" becomes `mark >= 0 && mark <= 100`. The value of a logical operator is 1 or 0, so you can store it in a `bool`, like the answer to a comparison.

`!` is handy with a `bool`: `if (!valid)` reads "if not valid".

```quiz
Q: `x` is 15. Which condition is true?
- [ ] `x > 0 && x < 10` :: The second part is false, and "and" needs both.
- [x] `x < 0 || x > 10` :: Yes. The second part is true, and for "or", one is enough.
- [ ] `!(x > 10)` :: `x > 10` is true, so "not" makes it false.
why: Work out each comparison first, and then join the answers.
```

## C stops as soon as it knows [Core]

If you ask "Is it cold *and* is the window closed?", and it is not cold, you do not have to look at the window any more. The answer is no in any case. C works in exactly the same way:

- In `a && b`, if `a` is false, `b` is **not worked out at all**.
- In `a || b`, if `a` is true, `b` is not worked out at all.

This is called **short-circuit evaluation**: "evaluation" means working something out, and a "short circuit" is a shorter way. C guarantees it. The left side always comes first.

```flow alt="How a and b is worked out. Is a true? No: the result is 0, and b is never looked at. Yes: is b true? No: the result is 0. Yes: the result is 1."
`a && b`: first `a` -> Is `a` true? -no-> Result 0, and `b` is never looked at
Is `a` true? -yes-> Is `b` true? -no-> Result 0
Is `b` true? -yes-> Result 1
```

It saves time, but that is not the main point. It lets the left side *protect* the right side:

```c file=guard.c
#include <stdio.h>

int main(void)
{
    int total = 90;
    int count = 0;

    if (count != 0 && total / count >= 50) {
        printf("A good average.\n");
    } else {
        printf("No data, or a poor average.\n");
    }
    return 0;
}
```

```output for=guard.c
No data, or a poor average.
```

`count` is 0, so the division would be undefined behaviour. But it never happens. The condition on the left is false, and C stops there. If you exchange the two sides, the program divides by zero. The part on the left, `count != 0`, is often called a *guard*: it protects the division.

::: mental-model Two doors in a row
Think of `&&` as two doors, one behind the other. Behind the second one, there is something that is safe only for people who have passed the first. If the first door is closed, you never reach the second.

`||` is two doors side by side into the same room. If the left one is open, you go in, and nobody tries the right one.

**Where this breaks down:** a door does nothing when you look at it. An expression can do something, such as `count++`. If it stands on the right side, it may or may not happen. So do not put anything there that changes a variable.
:::

## The opposite of a condition [Core]

"If the mark is valid" is easy. What is the condition for "if the mark is *not* valid"? You have two ways. The safe one is to put `!` and brackets around everything:

```c
if (!(mark >= 0 && mark <= 100)) {
```

The other way is to replace each part by its opposite:

```c
if (mark < 0 || mark > 100) {
```

Look at what happened. `>=` became `<`, `<=` became `>`, and *`&&` became `||`*. The last step is the one that people forget. If something is not "at least 0 and at most 100", then it is below 0 *or* above 100. It can never be both.

This rule has a name, De Morgan's law, and it is easy to remember: **"not" replaces every comparison by its opposite, and it exchanges "and" and "or".** The opposite of `a < 5` is not `a > 5`, but `a >= 5`: if `a` is exactly 5, then `a < 5` is false, so its opposite must be true.

| Condition | Opposite |
|---|---|
| `a > 5` | `a <= 5` |
| `a == b` | `a != b` |
| `x && y` | `!x \|\| !y` |
| `x \|\| y` | `!x && !y` |

Watch the brackets. `!` is done before a comparison: `!mark >= 0` means `(!mark) >= 0`. `!mark` is 0 or 1, and both are at least 0, so this is always true.

## Which one comes first? [Core]

`&&` is worked out before `||`, just as `*` is worked out before `+`. So

`a || b && c` means `a || (b && c)`.

Hardly anybody is sure about this while reading. GCC warns you if you mix the two without brackets, and this book always writes them. Comparisons are done before both, so `a > 5 && b < 3` needs none.

With that, you can write the rule for leap years. A year can be divided by 4 if the remainder is 0, so `year % 4 == 0`. The rule says: *it can be divided by 4 and not by 100, or it can be divided by 400.*

```c file=leap.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int year = 1900;

    bool is_leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;

    printf("%d: %d\n", year, is_leap);
    return 0;
}
```

```output for=leap.c
1900: 0
```

Trace it for 1900: the remainder with 4 is 0, so true. The remainder with 100 is 0 as well, so the second part is false, and with it the whole bracket. 1900 % 400 is 300, so the last part is also false. The result is 0. Now try it on paper with 2000, 2024 and 2026. (The results are 1, 1 and 0.)

::: fun-fact The leap year that never was
If you type 29 February 1900 into Excel, it accepts this day, although it never existed. Why?

1. In the 1980s, most people used another program for tables, Lotus 1-2-3. It treated 1900 as a leap year, by mistake or to keep the program simple.
2. Then Microsoft made Excel. It wanted people to change to Excel and to take their old files with them. In both programs, a date is stored as a number: the number of days since the beginning of 1900.
3. But Lotus had counted one day that never existed. So from March 1900 on, all numbers in the old files were too large by 1. If Excel had calculated correctly, it would have shown each of these dates one day too late. So Microsoft copied the mistake on purpose.

It is still there today. Microsoft explains on its website why: now there are countless Excel files, and a repair would shift their dates by one day.
:::

## Choosing a value [Core]

Often you do not want to choose between two *actions*, but between two *values*. With `if`, that takes several lines. C has an operator for it that takes three expressions:

`condition ? value_if_true : value_if_false`

```c file=choose.c
#include <stdio.h>

int main(void)
{
    int a = 42;
    int b = 17;
    int apples = 1;

    int larger = a > b ? a : b;

    printf("larger: %d\n", larger);
    printf("%d %s\n", apples, apples == 1 ? "apple" : "apples");
    return 0;
}
```

```output for=choose.c
larger: 42
1 apple
```

It is called the **conditional operator**. Read line 9 as: "`larger` becomes: is `a` larger than `b`? Then `a`, otherwise `b`."

The second use shows its strength: it can stand in the middle of a `printf`. If there is exactly one apple, the value is the text `"apple"`, otherwise the text `"apples"`, and `%s` prints it. Only one of the two values is worked out, just as in an `if`.

Use it for short choices between two values. If you want to put one inside another, or if one part changes a variable, an `if` is clearer.

::: in-firmware Is this measurement possible?
Many sensors measure a temperature and hand it over as a number from 0 to 4095. If the wire of such a sensor has come off, it does not say "I am broken". It still delivers a number, often the smallest or the largest possible one, so 0 or 4095. If a thermostat believes that this is a real temperature, it may heat without end. So firmware checks first, with the measured number in the variable `reading`:

`if (reading > 0 && reading < 4095) { ... }`

Such a check is called a *plausibility check*. The question is always the same: is this value possible at all?
:::

## Mistakes everyone makes [Core]

::: mistake Leaving out the second comparison
```c file=either-or.c broken
#include <stdio.h>

int main(void)
{
    char answer = 'n';

    if (answer == 'y' || 'Y') {
        printf("You said yes.\n");
    }
    return 0;
}
```

```output for=either-or.c
You said yes.
```

**What you see:** the answer was no, but the program says yes. GCC gives no warning.

**Why:** in English, "if the answer is y or Y" is clear. C sees two separate conditions: `answer == 'y'`, and `'Y'`. A character is a number, here 89. It is not 0, so it counts as true, and "or" is satisfied.

**Fixed:**

```c file=either-or-fixed.c
#include <stdio.h>

int main(void)
{
    char answer = 'n';

    if (answer == 'y' || answer == 'Y') {
        printf("You said yes.\n");
    } else {
        printf("You said something else.\n");
    }
    return 0;
}
```

```output for=either-or-fixed.c
You said something else.
```

**How to avoid it:** on both sides of `||` and `&&`, there must be a complete question.
:::

::: mistake Mixing up "and" and "or" with "not"
```c file=not-or.c broken
#include <stdio.h>

int main(void)
{
    char answer = 'y';

    if (answer != 'y' || answer != 'n') {
        printf("Please answer y or n.\n");
    }
    return 0;
}
```

```output for=not-or.c
Please answer y or n.
```

**What you see:** the program complains about every answer, also about the right ones. Our usual options give no warning. There is one more that finds this mistake, `-Wlogical-op`:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -Wlogical-op not-or.c -o not-or
not-or.c: In function ‘main’:
not-or.c:7:23: warning: logical ‘or’ of collectively exhaustive tests is always true [-Wlogical-op]
    7 |     if (answer != 'y' || answer != 'n') {
      |                       ^~
```

**Why:** an answer cannot be `y` and `n` at the same time. So at least one of the two "not equal" is always true, and with "or", one is enough.

**Fixed:** `answer != 'y' && answer != 'n'`: it is not the one, *and* it is not the other.

**How to avoid it:** write down the opposite first, "the answer is y or n". Then turn it around with De Morgan's law.
:::

Some shorter ones:

- **`&` or `|` in place of `&&` or `||`.** These work with the single bits of numbers. Between two comparisons, whose results are 0 or 1, they even give the right result. But both sides are always worked out, so a guard does not protect you.
- **`5 < x < 10`.** This compares the answer of `5 < x`, 0 or 1, with 10. Use `x > 5 && x < 10`.
- **`if (!x == 5)`.** This asks whether `!x`, which is 0 or 1, is equal to 5. You want `x != 5`.
- **Conditions that are too long.** If you have to read a condition three times, give its parts names with `bool` variables.

::: wondering
**Is `a && b` faster than two `if`s, one inside the other?** They become the same machine code. `if (a) { if (b) { ... } }` and `if (a && b) { ... }` do the same. Choose the one that is easier to read, which is usually the second.

**Is there an "exactly one of them"?** Not as a logical operator. With two `bool` variables, you can write `a != b`: they are different, so exactly one is true.

**Why do people write `!!x`?** The first `!` turns a number into 0 or 1, and the second one turns it around again. So any number becomes a clean 0 or 1. Storing it in a `bool` is clearer.
:::

::: tip Give a name to a condition
Compare `if (hour >= 22 || hour < 6)` with these two lines: `bool is_night = hour >= 22 || hour < 6;` and `if (is_night)`. The second version explains itself, and you can print `is_night` when you search for a mistake.
:::

## Why this order is guaranteed [Deeper]

You know from [the last chapter of Part 2](02-08-when-c-makes-no-promise.md) that C often leaves the order open. For `f + g`, the compiler may work out either side first. `&&`, `||` and `? :` are exceptions. Here the standard says exactly: the left side first, completely, and then the right side, if it is needed at all.

So this is well defined:

```c file=ordered.c
#include <stdio.h>

int main(void)
{
    int tries = 0;

    if (printf("left\n") > 0 || printf("right\n") > 0) {
        tries++;
    }
    printf("%d\n", tries);
    return 0;
}
```

```output for=ordered.c
left
1
```

`printf` hands back the number of characters it has printed. On the left, that is 5, so the condition is already true, and "right" never appears.

The conditional operator has the same promise. In `count != 0 ? total / count : 0`, there is no division if `count` is 0. This is a common way to write a safe division in one line.

## The type of a ? b : c [Expert]

If the two values of a conditional operator have different number types, both are brought to a common type, whichever one is chosen. `1 ? 2 : 3.5` has the type `double` and the value 2.0. So `printf("%d\n", 1 ? 2 : 3.5);` is undefined behaviour, although the 2 is chosen: `%d` gets a `double`.

The conditional operator stands very low in the order of operators, just above the assignments. `a + b > 10 ? 1 : 0` therefore works without brackets. But suppose that `ok` is a `bool`, and you want to add 1 or 0 to 5. `5 + ok ? 1 : 0` means `(5 + ok) ? 1 : 0`. `5 + ok` is 5 or 6, so it is never 0, and the result is always 1. Inside larger expressions, put it in brackets.

A chain such as `a ? 1 : b ? 2 : 3` means `a ? 1 : (b ? 2 : 3)`. It can be read like `if`, `else if`, `else`. Some projects like them, and others forbid them.

## Exercises [Core]

Save your answers in `my-work/03-02/`, and check them from there with
`python3 ../../tools/try.py 03-02 1`.

::: exercise 1 Predict, then change
Work out the six values on paper. Then save the program as `ex1.c` and run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int a = 5;
    int b = 0;

    printf("%d\n", a > 3 && b > 3);
    printf("%d\n", a > 3 || b > 3);
    printf("%d\n", !(a > 3));
    printf("%d\n", b != 0 && a / b > 1);
    printf("%d\n", a > b ? a - b : b - a);
    printf("%d\n", (a == 5 && b == 5) || a > b);
    return 0;
}
```

```output for=ex1-start.c predict
0
1
0
0
5
1
```

Now change only the value of `b`, so that the first line prints 1 and the fifth line prints 2. There are two values that make the fifth line 2. Which one fits both?

::: hint
The fifth line always prints how far `a` and `b` are apart.
:::

::: hint
3 and 7 are both two steps away from 5. Which of them is larger than 3?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int a = 5;
    int b = 7;

    printf("%d\n", a > 3 && b > 3);
    printf("%d\n", a > 3 || b > 3);
    printf("%d\n", !(a > 3));
    printf("%d\n", b != 0 && a / b > 1);
    printf("%d\n", a > b ? a - b : b - a);
    printf("%d\n", (a == 5 && b == 5) || a > b);
    return 0;
}
```

```output for=ex1.c
1
1
0
0
2
0
```
:::
:::

::: exercise 2 Complete the roller coaster
You may ride if you are at least 140 cm tall *and* at least 10 years old, *or* if an adult is with you. Save this program as `ex2.c`, and replace the `false` by one condition.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int height_cm = 150;
    int age = 11;
    bool with_adult = false;

    bool may_ride = false;

    printf("may ride: %d\n", may_ride);
    return 0;
}
```

Test it with other values as well. Change one value at a time, and put it back afterwards: with 139 cm, or with 9 years, the ride is not allowed. With an adult, it is always allowed.

::: hint
Two of the three parts belong together. Put brackets around them.
:::

::: hint
`with_adult` is a `bool`, so it can stand in the condition as it is.
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int height_cm = 150;
    int age = 11;
    bool with_adult = false;

    bool may_ride = (height_cm >= 140 && age >= 10) || with_adult;

    printf("may ride: %d\n", may_ride);
    return 0;
}
```

```output for=ex2.c
may ride: 1
```
:::
:::

::: exercise 3 Repair the checks
This program should print the three lines below. It has three mistakes. (A vowel is one of the letters a, e, i, o and u.) The program divides by zero, so it may stop in the middle. Save it as `ex3.c`.

```
hour is valid
no data
it is a vowel
```

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int hour = 23;
    int total = 0;
    int count = 0;
    char letter = 'e';

    if (hour < 0 && hour > 23) {
        printf("hour is wrong\n");
    } else {
        printf("hour is valid\n");
    }

    if (total / count > 0 && count != 0) {
        printf("average above 0\n");
    } else {
        printf("no data\n");
    }

    if (letter == 'a' && letter == 'e' && letter == 'i' && letter == 'o' && letter == 'u') {
        printf("it is a vowel\n");
    }
    return 0;
}
```

::: hint
The first check looks right, but only because 23 is valid. Try it with 99. Can a number be below 0 *and* above 23?
:::

::: hint
In the second one, what has to be asked first? In the third one, how many letters can `letter` be at the same time?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int hour = 23;
    int total = 0;
    int count = 0;
    char letter = 'e';

    if (hour < 0 || hour > 23) {
        printf("hour is wrong\n");
    } else {
        printf("hour is valid\n");
    }

    if (count != 0 && total / count > 0) {
        printf("average above 0\n");
    } else {
        printf("no data\n");
    }

    if (letter == 'a' || letter == 'e' || letter == 'i' || letter == 'o' || letter == 'u') {
        printf("it is a vowel\n");
    }
    return 0;
}
```

```output for=ex3.c
hour is valid
no data
it is a vowel
```
:::
:::

::: exercise 4 From an empty file
A shop is open from Monday to Friday, from 9 to 18 o'clock, and on Saturday from 10 to 14 o'clock. On Sunday it is closed. Write a program `ex4.c` with `int day = 6;` (1 is Monday, and 7 is Sunday) and `int hour = 13;`. It prints `open` or `closed`. At exactly 18 or 14 o'clock, the shop is closed.

Before the code, write down at least six examples with their results.

::: hint
Make two `bool` variables, one for "open on a weekday" and one for "open on a Saturday".
:::

::: hint
Each of them needs a condition for the day and two for the hour, joined with `&&`. At the end, one of the two is enough.
:::

::: solution
```c file=ex4.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int day = 6;
    int hour = 13;

    bool open_weekday = day >= 1 && day <= 5 && hour >= 9 && hour < 18;
    bool open_saturday = day == 6 && hour >= 10 && hour < 14;

    if (open_weekday || open_saturday) {
        printf("open\n");
    } else {
        printf("closed\n");
    }
    return 0;
}
```

```output for=ex4.c
open
```
:::
:::

::: challenge 5 What day comes next?
Write a program that works out the next day. It begins with 28 February 2023, in three `int` variables, and prints:

```
28.02.2023 -> 01.03.2023
```

It should be right for *every* date from 2020 on. Test it with 28 February 2024, 30 April and 31 December. Print the first date before you change the variables.

::: hint
First find out how many days the month has. Most have 31. April, June, September and November have 30. And February needs the rule for leap years.
:::

::: hint
Then add 1 to the day. If the day is now too large, it becomes 1, and the month goes up by 1. What if the month is now 13?
:::

::: solution
```c file=ex5.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int day = 28;
    int month = 2;
    int year = 2023;

    bool is_leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    int days_in_month = 31;

    if (month == 4 || month == 6 || month == 9 || month == 11) {
        days_in_month = 30;
    } else if (month == 2) {
        days_in_month = is_leap ? 29 : 28;
    }

    printf("%02d.%02d.%d -> ", day, month, year);

    day++;
    if (day > days_in_month) {
        day = 1;
        month++;
    }
    if (month > 12) {
        month = 1;
        year++;
    }

    printf("%02d.%02d.%d\n", day, month, year);
    return 0;
}
```

```output for=ex5.c
28.02.2023 -> 01.03.2023
```
:::
:::

## Quiz [Core]

```quiz
Q: When is `a || b` false?
- [x] Only when both are false :: Yes.
- [ ] When one of them is false :: Then the other one can still be true.
- [ ] When both are true :: Then it is true. "Or" in C includes "both".
why: For "or", one true part is enough.

Q: `n` is 0. What happens in `if (n > 0 && 100 / n > 5)`?
- [ ] The program divides by zero :: The right side is never reached.
- [x] The left side is false, so the right side is not worked out :: Yes. That is the short circuit.
- [ ] C may choose which side to work out first :: Not with `&&`. Here the order is guaranteed.
why: The left side protects the right side.

Q: What is the opposite of `age >= 18 && has_ticket`?
- [ ] `age < 18 && !has_ticket` :: Then somebody who is 20 and has no ticket would not count. But the condition is false for them.
- [x] `age < 18 || !has_ticket` :: Yes. If only one of the two is missing, the whole condition is false.
- [ ] `age <= 18 || !has_ticket` :: The opposite of `>=` is `<`, without the equal sign.
why: Replace each part by its opposite, and exchange `&&` and `||`.

Q: What does `printf("%s\n", n % 2 == 0 ? "even" : "odd");` print for `n` equal to 7?
- [ ] `even` :: 7 % 2 is 1, so the condition is false.
- [ ] Both words :: Only one of the two values is used.
- [x] `odd` :: Yes. The value after the `:` is chosen.
why: Condition, `?`, value for true, `:`, value for false.
```

## Summary [Core]

::: summary
- `&&` needs both, `||` needs at least one, and `!` turns true into false.
- C works from the left, and stops as soon as the answer is known. So a check on the left can protect the right side.
- On both sides of `&&` and `||`, there must be a complete question.
- "Not" replaces each comparison by its opposite, and exchanges "and" and "or".
- `condition ? x : y` chooses between two values.

| To ask this | Write this |
|---|---|
| between 0 and 100 | `x >= 0 && x <= 100` |
| outside of it | `x < 0 \|\| x > 100` |
| y or Y | `c == 'y' \|\| c == 'Y'` |
| safe division | `count != 0 && total / count > 5` |
| the larger of two | `a > b ? a : b` |
| leap year | `(y % 4 == 0 && y % 100 != 0) \|\| y % 400 == 0` |
:::

Your programs can now make complicated decisions. But so far, you decide the values when you write the code. In the next chapter, somebody else does: the user, at the keyboard.
