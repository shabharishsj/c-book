# Arithmetic

Seven children share 23 sweets. How many does each child get, and how many are left over?

You probably did not think of 3.2857. You thought: three each, and two are left. That is how people share things that cannot be cut, and it is also how C divides whole
numbers. If you share 23 by 7 in C, you get 3. It surprises almost everybody the first time, and later you will find it very useful.

::: goals
- Calculate with `+`, `-`, `*`, `/` and `%`
- Predict what happens when a division does not come out even
- Know in which order C calculates, and when to write brackets
- Use the short forms `+=` and `++`
- Never divide by zero
:::

## Five operators [Core]

A sign such as `+` that works something out is called an **operator**. The values on both sides are its *operands*. C has five for ordinary arithmetic:

```c file=sweets.c
#include <stdio.h>

int main(void)
{
    int sweets = 23;
    int children = 7;

    printf("sum:        %d\n", sweets + children);
    printf("difference: %d\n", sweets - children);
    printf("product:    %d\n", sweets * children);
    printf("each gets:  %d\n", sweets / children);
    printf("left over:  %d\n", sweets % children);
    return 0;
}
```

```output for=sweets.c
sum:        30
difference: 16
product:    161
each gets:  3
left over:  2
```

Multiplication is written with `*`, and you can never leave it out: `2a` is not C, it must be `2 * a`.

A piece of code that has a value, such as `sweets / children`, is called an **expression**. A single number is an expression, too, and so is a variable. Wherever C wants a value, you can
write an expression.

The first three lines hold no surprise. The last two belong together.

## Division and remainder [Core]

When both operands are `int`, `/` gives a whole number. **The part after the decimal point is thrown away.** It is not rounded: 23 / 7 is 3.28..., so you get 3, and 20 / 7 is 2.85..., so you
get 2.

What is left over is not lost. The operator `%` gives you the **remainder**: 23 % 7 is 2, because 3 times 7 is 21, and from 21 to 23 there are 2 more. Between two numbers, `%` has nothing to do with per cent, and nothing with the `%` in a format string. Read it as
"remainder of 23 divided by 7", or, as programmers say, "23 modulo 7".

| Expression | Value | Because |
|---|---|---|
| `23 / 7` | 3 | 7 fits three times into 23 |
| `23 % 7` | 2 | 23 - 3 * 7 |
| `21 % 7` | 0 | it fits exactly |
| `5 / 7` | 0 | 7 does not fit into 5 at all |
| `5 % 7` | 5 | so everything is left over |

The two always fit together: `(a / b) * b + a % b` gives `a` again. For 23 and 7, that is 3 * 7 + 2 = 23.

This pair does a job that you often need. It splits a number into larger and smaller units:

```flow alt="135 divided by 60 gives 2 hours. The remainder of 135 divided by 60 is 15 minutes."
135 minutes -> `135 / 60`: how often 60 fits -> 2 hours
135 minutes -> `135 % 60`: what is left over -> 15 minutes
```

```c file=minutes.c
#include <stdio.h>

int main(void)
{
    int total_minutes = 135;

    int hours = total_minutes / 60;
    int minutes = total_minutes % 60;

    printf("%d minutes are %d h %02d min\n", total_minutes, hours, minutes);
    return 0;
}
```

```output for=minutes.c
135 minutes are 2 h 15 min
```

`%` answers other questions as well:

- Is a number even? Then `number % 2` is 0.
- What is the last digit? `number % 10`.
- Does 3 divide it exactly? Then `number % 3` is 0.

::: mental-model The clock
It is 10 o'clock. What time is it in 5 hours? Not 15, but 3, at least on a clock with hands. When the hand passes the 12, it begins again. The remainder does the same: `15 % 12` is 3. A remainder walks around in a circle, and
`x % 12` is always between 0 and 11, if `x` is not negative.

**Where this breaks down:** a clock shows 12 where `%` gives 0. And with negative numbers, `%` does not go round the circle backwards. The Deeper section below shows what it does.
:::

```quiz
Q: What are `17 / 5` and `17 % 5`?
- [ ] 3.4 and 0 :: Both numbers are whole, so `/` gives a whole number.
- [ ] 2 and 3 :: The other way round: `/` says how often it fits, and `%` says what is left.
- [x] 3 and 2 :: Yes. 5 fits three times, and 17 - 15 = 2 are left.
why: Think of sharing: 17 sweets, 5 children, 3 each, 2 left.

Q: A train has wagons with 40 seats. 100 people want to travel. What does `100 / 40` tell you?
- [ ] How many wagons you need :: You need 3. The expression gives 2, and 20 people would stay behind.
- [x] How many wagons will be completely full :: Yes, 2. The rest, `100 % 40`, is 20 people.
- [ ] 2.5 wagons :: With whole numbers, the .5 is thrown away.
why: With positive whole numbers, the result of a division is never rounded up. If you need "how many boxes for all of it", you must add one when something is left.
```

## The order of calculation [Core]

C knows the rule from school: multiplication and division come before addition and subtraction. The `%` belongs to the first group. This order is called **precedence**. Operators of the same group work from left to right. What stands in round brackets is always worked out first.

```c file=order.c
#include <stdio.h>

int main(void)
{
    printf("%d\n", 2 + 3 * 4);
    printf("%d\n", (2 + 3) * 4);
    printf("%d\n", 20 - 5 - 3);
    printf("%d\n", 100 / 10 * 2);
    printf("%d\n", 7 / 2 * 2);
    return 0;
}
```

```output for=order.c
14
20
12
20
6
```

The last line deserves a second look. It is worked out from left to right: 7 / 2 is 3, and 3 * 2 is 6. The half was thrown away in the *first* step, and the second step cannot bring it back.

That gives you a rule for whole numbers: **multiply first, divide last.** `7 * 2 / 2` is 7.

::: tip When in doubt, write brackets
They cost nothing, and the next reader does not have to think. This book uses brackets wherever the order is not obvious from school.
:::

## Short forms [Core]

"Take a variable, calculate, and store the result in the same variable" is so common that C has a short form for it:

| Long | Short |
|---|---|
| `total = total + 5;` | `total += 5;` |
| `total = total - 5;` | `total -= 5;` |
| `total = total * 2;` | `total *= 2;` |
| `total = total / 2;` | `total /= 2;` |
| `total = total % 60;` | `total %= 60;` |

These are called **compound assignments**. And because adding or taking away exactly 1 is the most common case of all, it is even shorter: `count++;` adds 1, and `count--;` takes 1 away. The names are *increment* and *decrement*.

```c file=short.c
#include <stdio.h>

int main(void)
{
    int points = 10;

    points += 5;
    points *= 2;
    points++;
    points %= 7;
    points--;

    printf("%d\n", points);
    return 0;
}
```

Trace it on paper, and then type your prediction:

```output for=short.c predict
2
```

Check each step of your trace:

```step-through for=short.c vars="points"
7 | The start. | points = 10
8 | 10 + 5 | points = 15
9 | 15 * 2 | points = 30
10 | 30 + 1 | points = 31
11 | 31 divided by 7 is 4, and 3 are left. | points = 3
13 | 3 - 1 | points = 2
```

These short forms have one trap. In a compound assignment, the *whole* right side is worked out first. `total *= 2 + 3;` means `total = total * (2 + 3);`, so 5 times as much, and not `total * 2 + 3`.

## Division by zero [Core]

How many children get how many sweets if there are no children? The question has no answer, and C has none either. If you divide a whole number by 0, with `/` or with `%`, the behaviour is undefined.

On most PCs, the processor itself refuses, and Linux stops the process. This program prints only its first line:

```c file=zero.c broken exit=SIGFPE
#include <stdio.h>

int main(void)
{
    int sweets = 23;
    int children = 0;

    printf("Before\n");
    printf("%d\n", sweets / children);
    printf("After\n");
    return 0;
}
```

```output for=zero.c
Before
```

The line "After" is missing, because the process ended in the middle. If you start the program in a terminal, the shell tells you the reason:

```console match="Floating point exception" setup="gcc zero.c -o zero"
$ ./zero
Before
bash: line 3: 59041 Floating point exception   ./zero
```

In your terminal, the message may be shorter: `Floating point exception` is the important part. The 59041 is only the number of the process. The message itself is misleading. "Floating point" refers to numbers with a decimal point, and there are none in this program. It is an old name for all kinds of arithmetic trouble.

Do not rely on this stop. On a computer with an Arm processor, such as a newer Mac, the same division usually gives 0, and the program goes on with a wrong number. C allows both, and anything else as well.

GCC warns you only if it can see the zero, as in `23 / 0`. Here it said nothing. But there is a helper that watches a program while it runs. The option `-fsanitize=undefined` builds it in. You type it like the other options: `gcc -std=c17 -Wall -Wextra -Wpedantic -fsanitize=undefined zero.c -o zero`. Then the program itself reports what went wrong, with the line and the column:

```output for=zero.c tool=sanitizer match="division by zero" lines=1-2
Before
zero.c:9:27: runtime error: division by zero
```

A *runtime error* is a mistake that shows up while the program runs, not while it is compiled. After this message, Linux still stops the program, as before. But now you know the line.

You do not have to remember the option today. The script `try.py` uses it when it checks your exercises.

**Before you divide, ask yourself: can this be 0?** From Part 3 on, your program can check that itself.

::: bug-story One zero, one helpless ship
In September 1997, the American warship *Yorktown* was at sea off the coast of Virginia. It was testing a new computer system, which also controlled its engines.

1. The system stored some numbers about each fuel valve, for example how it was adjusted. A man on the ship had to correct such numbers for one valve, and typed a 0. The value 0 makes no sense there, but the system accepted it.
2. A program read this number and divided by it. The program stopped, as `zero.c` did.
3. The computers on the ship were connected, and other programs needed the results of the first one. So they failed as well.
4. One of these programs controlled the engines. So nobody could control the engines any more. The ship lay still in the water for almost three hours.

Typing a wrong number is a human mistake, and people will always make those. The real mistake was in the software. It should have checked the number before the
division, and it should have refused a 0.
:::

::: in-firmware Division costs time
A processor needs longer for a division than for an addition, and the smallest chips, such as those with an Arm Cortex-M0, cannot divide at all. The compiler then puts in a small piece of code that does it in many steps. You will still use `/` and `%`
in firmware. But in a piece of code that runs 100,000 times a second, firmware developers avoid them if they can.
:::

## Mistakes everyone makes [Core]

::: mistake A percentage that is always 0
```c file=percent.c broken
#include <stdio.h>

int main(void)
{
    int right = 18;
    int questions = 20;

    int percent = right / questions * 100;

    printf("%d%%\n", percent);
    return 0;
}
```

```output for=percent.c
0%
```

**What you see:** 0%, although 18 of 20 answers were right. GCC says nothing.

**Why:** the division comes first. 18 / 20 is 0 with whole numbers, and 0 * 100 is 0.

**Fixed:** multiply first:

```c file=percent-fixed.c
#include <stdio.h>

int main(void)
{
    int right = 18;
    int questions = 20;

    int percent = right * 100 / questions;

    printf("%d%%\n", percent);
    return 0;
}
```

```output for=percent-fixed.c
90%
```

**How to avoid it:** at every `/`, ask what happens to the part after the point.
:::

::: mistake Forgetting the brackets in an average
```c file=average.c broken
#include <stdio.h>

int main(void)
{
    int monday = 10;
    int tuesday = 20;

    printf("average: %d\n", monday + tuesday / 2);
    return 0;
}
```

```output for=average.c
average: 20
```

**What you see:** 20. The average of 10 and 20 cannot be 20.

**Why:** the division is done before the addition: 10 + 20 / 2 is 10 + 10.

**Fixed:** `(monday + tuesday) / 2`.

**How to avoid it:** work out one example by hand first. Then a wrong result catches your eye.
:::

Some shorter ones:

- **`x^2` for "x squared".** `^` exists in C, but it compares the bits of two numbers, and `5^2` gives 7. GCC does not always warn you. Write `x * x`.
- **`=+` in place of `+=`.** `total =+ 5;` is correct C, but it means "total becomes plus five", because you may write `+5` for 5, just as you write `-5`. The old value is lost, and GCC says nothing.
- **Expecting `/` to round.** 199 / 100 is 1.
- **`count + 1;`** changes nothing. You need `count += 1;` or `count++;`.
- **Results that become too large.** An `int` has a limit, and `*` reaches it quickly. [Part 4](04-06-integer-types-and-limits.md) shows what happens then.

::: wondering
**How do I get 3.2857 when I need it?** With another type, `double`. It is the topic of [the next chapter](02-05-numbers-with-a-decimal-point.md).

**Is `count++` faster than `count = count + 1`?** No. The compiler makes the same machine code from both. It is only shorter to write.

**Can I put `count++` into the middle of a calculation, such as `total = 5 * count++;`?** C allows it, but it is hard to read, and sometimes it is a mistake that nobody notices. Change one variable in each statement, and you are always safe.
:::

## Negative numbers [Deeper]

What is -7 / 2? It is -3.5, and C throws away the part after the point. That leaves -3, not -4. The result always moves *towards zero*.

What is the remainder then? The rule from above must still be true: `(a / b) * b + a % b` gives `a` again. For -7 and 2, that is -3 * 2 + ? = -7. So the remainder must be -1. In general, the remainder is negative if the *left* number is negative:

```c file=negative.c
#include <stdio.h>

int main(void)
{
    printf("%d %d\n", 7 / 2, 7 % 2);
    printf("%d %d\n", -7 / 2, -7 % 2);
    printf("%d %d\n", 7 / -2, 7 % -2);
    return 0;
}
```

```output for=negative.c
3 1
-3 -1
-3 1
```

This matters when you want to know whether a number is odd. If you ask "is the remainder of `n % 2` equal to 1?", you get a wrong answer for -7, because its remainder is -1. Ask "is it different from 0?", and the answer is always right. (How a program asks such questions
is the topic of [a later chapter](02-07-true-false-and-comparing.md).)

Not all languages do it like this. In the language Python, -7 divided by 2 gives -4, with a remainder of 1. In C89, the first C standard, each compiler could choose the direction. Since C99, the rule is fixed.

On a clock, you sometimes go back: what time was it 5 hours before 3 o'clock? `(3 - 5) % 12` gives -2, which is on no clock. So add 12 first: `(3 - 5 + 12) % 12` gives 10, the right answer. This works for up to 12 hours back.

## ++ in front or behind [Deeper]

`count++` and `++count` both add 1. The difference shows only if they stand inside a larger statement, such as `int x = count++;`. Then `x` gets the *old* value of `count`. With `int x = ++count;`, it gets the *new* one:

```c file=prefix.c
#include <stdio.h>

int main(void)
{
    int a = 5;
    int b = 5;

    int old_value = a++;
    int new_value = ++b;

    printf("a is %d, and we got %d\n", a, old_value);
    printf("b is %d, and we got %d\n", b, new_value);
    return 0;
}
```

```output for=prefix.c
a is 6, and we got 5
b is 6, and we got 6
```

As a statement of its own, there is no difference. Do not use `++` on a variable that appears a second time in the same statement, as in `a = a++;` or `printf("%d %d\n", a++, a);`. C does not say what is done first: storing the result, adding the 1, or reading `a` for the second value. That is undefined behaviour, and [a later chapter](04-10-order-in-expressions.md) explains why.

## Exercises [Core]

Save your answers in `my-work/02-04/`, and check them from there with
`python3 ../../tools/try.py 02-04 1`.

::: exercise 1 Predict, then change
Work out all five results on paper. Then save the program as `ex1.c` and run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("%d\n", 9 / 4);
    printf("%d\n", 9 % 4);
    printf("%d\n", 3 + 4 * 2);
    printf("%d\n", 9 / 4 * 4);
    printf("%d\n", 3 % 10);
    return 0;
}
```

```output for=ex1-start.c predict
2
1
11
8
3
```

Now add brackets in two of the lines, and nothing else, so that the third line prints 14 and the fourth prints 0.

::: hint
Which calculation has to come first in each case?
:::

::: hint
In the fourth line, 4 * 4 is 16. What is 9 / 16?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("%d\n", 9 / 4);
    printf("%d\n", 9 % 4);
    printf("%d\n", (3 + 4) * 2);
    printf("%d\n", 9 / (4 * 4));
    printf("%d\n", 3 % 10);
    return 0;
}
```

```output for=ex1.c
2
1
14
0
3
```
:::
:::

::: exercise 2 Complete the cash machine
A cash machine has to pay out 186 euros with as few notes and coins as possible. It has 50-euro notes, 20-euro notes, 5-euro notes and 1-euro coins. The first two are done. Save the program as `ex2.c` and complete it.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    int amount = 186;

    printf("50: %d\n", amount / 50);
    amount %= 50;

    printf("20: %d\n", amount / 20);
    amount %= 20;

    return 0;
}
```

::: hint
Trace the variable `amount`. What is left after the 20s?
:::

::: hint
The 5s follow the same pattern. After that, whatever is left is paid in 1s.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    int amount = 186;

    printf("50: %d\n", amount / 50);
    amount %= 50;

    printf("20: %d\n", amount / 20);
    amount %= 20;

    printf("5: %d\n", amount / 5);
    amount %= 5;

    printf("1: %d\n", amount);
    return 0;
}
```

```output for=ex2.c
50: 3
20: 1
5: 3
1: 1
```

Check: 3 * 50 + 1 * 20 + 3 * 5 + 1 = 186.
:::
:::

::: exercise 3 Repair the program
Three pupils got the marks 7, 8 and 9. A class wants to know the average of these marks, and how full its room is. The program should print `Average: 8` and `Full: 75%`. It has three mistakes, and GCC finds none of them. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int total = 0;

    total += 7;
    total += 8;
    total =+ 9;
    printf("Average: %d\n", total / 3);

    int people = 24;
    int seats = 32;
    printf("Full: %d%%\n", people / seats * 100 + 1);
    return 0;
}
```

::: hint
Trace `total` through the three additions. One of them does not add.
:::

::: hint
In the last line, somebody was surprised by the 0 and "repaired" it by adding 1. Remove that, and repair the real cause.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int total = 0;

    total += 7;
    total += 8;
    total += 9;
    printf("Average: %d\n", total / 3);

    int people = 24;
    int seats = 32;
    printf("Full: %d%%\n", people * 100 / seats);
    return 0;
}
```

```output for=ex3.c
Average: 8
Full: 75%
```

The mistakes: `=+` in place of `+=`; the division before the multiplication; and the `+ 1`, which hid the second mistake and did not solve it.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that turns 7384 seconds into hours, minutes and seconds, and prints them like a clock: `02:03:04`. Use good names, and let the program do all the calculating.

::: hint
An hour has 3600 seconds. What is left after the full hours?
:::

::: hint
Work out the hours first. Then split the rest into minutes and seconds, as in `minutes.c`.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    int total_seconds = 7384;

    int hours = total_seconds / 3600;
    int rest = total_seconds % 3600;
    int minutes = rest / 60;
    int seconds = rest % 60;

    printf("%02d:%02d:%02d\n", hours, minutes, seconds);
    return 0;
}
```

```output for=ex4.c
02:03:04
```
:::
:::

::: challenge 5 Let the program find the bits
In [the chapter on binary](01-06-binary-and-hex.md), you wrote numbers in binary by asking which places fit. There is a second way, which begins at the right end. In decimal, `number % 10` is the last digit, and `number / 10` is the number without its last digit. In binary, it is the same with 2: `number % 2` is the last bit, and `number / 2` is the number
without it.

Write a program that starts with `int number = 19;` and prints the five bits of this number, `10011`. Begin with the last bit, which has the place value 1, and print one bit on each line:

```
1s place:  1
2s place:  1
4s place:  0
8s place:  0
16s place: 1
```

All bits must be calculated.

::: hint
Trace it with 19: 19 % 2 is 1, then 19 / 2 is 9. What is 9 % 2?
:::

::: hint
After each `printf`, write `number /= 2;`.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    int number = 19;

    printf("1s place:  %d\n", number % 2);
    number /= 2;
    printf("2s place:  %d\n", number % 2);
    number /= 2;
    printf("4s place:  %d\n", number % 2);
    number /= 2;
    printf("8s place:  %d\n", number % 2);
    number /= 2;
    printf("16s place: %d\n", number % 2);
    return 0;
}
```

```output for=ex5.c
1s place:  1
2s place:  1
4s place:  0
8s place:  0
16s place: 1
```

From the bottom to the top, that is `10011`, or 16 + 2 + 1.
:::
:::

## Quiz [Core]

```quiz
Q: What does `17 % 5` give?
- [ ] 3 :: That is `17 / 5`, the whole-number division.
- [ ] 3.4 :: Both numbers are `int`, so nothing after a decimal point is kept.
- [x] 2 :: Yes. 5 fits into 17 three times, and 2 is left over.
why: `/` tells you how often it fits, and `%` gives the remainder.

Q: `int x = 4; x *= 2 + 1;` What is `x`?
- [x] 12 :: Yes: `x = x * (2 + 1)`.
- [ ] 9 :: That would be `x * 2 + 1`. In a compound assignment, the whole right side is worked out first.
- [ ] 8 :: The `+ 1` belongs to the right side as well.
why: Imagine brackets around everything on the right.

Q: How do you find out whether `year` can be divided by 4 without a rest?
- [ ] `year / 4` is 0 :: That is true only for years below 4.
- [ ] `year % 4` is 4 :: A remainder of a division by 4 is at most 3.
- [x] `year % 4` is 0 :: Yes. A remainder of 0 means that it fits exactly.
why: The remainder says what is left. Nothing left means that it comes out even.

Q: Your program works out `total / count`, and `count` is 0. What happens?
- [ ] The result is 0 :: On some computers it may look like that. You cannot rely on it.
- [x] Nobody can say in general. On many PCs the process is stopped :: Yes. The behaviour is undefined.
- [ ] The result is a very large number :: C makes no such promise.
why: Make sure that you never divide by 0. C does not catch it for you.
```

## Summary [Core]

::: summary
- `+`, `-`, `*`, `/` and `%` work with whole numbers. `/` throws away the part after the point.
- `a % b` is what is left over. `/` and `%` together split a number into units.
- `*`, `/` and `%` come before `+` and `-`. With whole numbers, multiply first and divide last.
- `total += 5` and `count++` are short forms for changing a variable.
- Division by zero is undefined behaviour. Ask yourself whether it can happen.

| To do this | Write this |
|---|---|
| hours from minutes | `total / 60` |
| the minutes that are left | `total % 60` |
| last digit | `number % 10` |
| percentage | `part * 100 / whole` |
| add 5 to a variable | `total += 5;` |
| add 1, take 1 away | `count++;`, `count--;` |
:::

Whole numbers are exact, but they cannot be cut into pieces. The next chapter brings in the numbers that can, and with them a surprise.
